#!/usr/bin/env python3
"""Makes the bezels of GBMetadata.zip, the metadata pack for Game Boy and Game Boy Color games.

    tools/mkbezels.py fetch <cache>             download the sources, about 1.2 GB
    tools/mkbezels.py make <cache> <outdir>     make the bezels and <outdir>/GBMetadata.zip
                       [--only TEXT] [--sheet DIR] [--jobs N]

Sources, kept in <cache>, always in the same version:
  - the metadata pack as released with v0.18, put together by Gavin Knight. Everything in it except the
    bezels is taken over unchanged;
  - the artwork: the bezels of The Bezel Project, 1920 x 1080. The bezels of the pack of v0.18 are small
    versions of these;
  - the names and checksums of the games from No-Intro, by way of libretro-database;
  - logos, and box art for some games, from libretro-thumbnails.

What a bezel is made of:
  - the artwork left and right, over the full height, and mirrored on behind the logo of the game;
  - the screen cover of a Game Boy or Game Boy Color around the picture (160 x 144 at 80, 48);
  - the logo of the game at the top, and a small one at the bottom left that stays visible when the
    picture is enlarged to 240 x 216. A game without a logo gets its title in letters.

Files on the card, one per game file, named after its CRC32 (C is its first digit):

    /Metadata/GB/Images/Bezels/C/CRC.444, .555    320 x 240, RGB444 for DVI and RGB555 for HSTX

A file is the width and height (uint16 each), then the pixels (uint16 each), all little endian.

The artwork often has a logo of its own at the top. tools/bezels/artwork.tsv tells below which row it can be
used, and which side is used twice because the other one shows, for example, the back of the box. Change a
bezel that does not look good there. --sheet writes PNG overviews of all bezels.

Needs Python 3 with Pillow and numpy, and the fonts Liberation and Ubuntu (Ubuntu Linux: fonts-liberation
and fonts-ubuntu). Without the font Ubuntu the name of the system is written in Liberation.
"""
import argparse
import collections
import concurrent.futures as cf
import csv
import functools
import hashlib
import http.client
import json
import os
import posixpath
import queue
import re
import sys
import threading
import time
import unicodedata
import urllib.parse
import urllib.request
import warnings
import zipfile

import numpy as np
from PIL import Image, ImageDraw, ImageEnhance, ImageFilter, ImageFont, ImageOps

warnings.filterwarnings("ignore", "Palette images with Transparency")
HERE = os.path.dirname(os.path.abspath(__file__))
PACK = "https://github.com/PicoPlus-devel/pico-peanutGB/releases/download/v0.18/GBMetadata.zip"
PACK_SHA256 = "c9c3f86350646693ec21692ba78d92ca26a86a140aa2df82c9bd6c57d361bc8d"
SYSTEMS = {"GB": "Nintendo - Game Boy", "GBC": "Nintendo - Game Boy Color"}
RAW = "raw.githubusercontent.com"
DATABASE = "libretro/libretro-database", "75b018f679a938334ef4e3c4981e53ecfa6341fc"
ARTWORK = {"GB": ("thebezelproject/bezelproject-GB", "f6c55c77be77cf70c056f7af645523beabcc9cd6"),
           "GBC": ("thebezelproject/bezelproject-GBC", "f997ec72e2e3c1c766e193ba0630c1aec965fe66")}
THUMBS = {"GB": ("libretro-thumbnails/Nintendo_-_Game_Boy", "2b0fccaf232a82c1070fb0a003ab75a355fc077a"),
          "GBC": ("libretro-thumbnails/Nintendo_-_Game_Boy_Color", "6703a6c4eb38eb9f225abc3c09a012929ebf468f")}
UA = {"User-Agent": "Mozilla/5.0 (compatible; metadata-script)"}
CONNECTIONS = 5                                         # kept open: a name look-up for each, not for each file
FOLDER = "Metadata/GB/"
BEZELS = FOLDER + "Images/Bezels/"
W, H = 320, 240
Z = 4                                                   # shapes and letters are drawn at four times the size
SIDE, TALL = 338, 648                                   # a side of the artwork, above the consoles drawn in it
MEET = 20                                               # columns in which both sides blend, in the middle


# ---- the sources

def get(url):
    for attempt in range(5):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=60) as r:
                return r.read()
        except OSError as e:
            if getattr(e, "code", 0) == 404 or attempt == 4:
                raise
            time.sleep(2 + 3 * attempt)


def raw_path(repo, path):
    return f"/{repo[0]}/{repo[1]}/" + urllib.parse.quote(path)


def save(name, data):
    with open(name + ".part", "wb") as f:
        f.write(data)
    os.replace(name + ".part", name)


def artwork_file(cache, sha):
    return os.path.join(cache, "artwork", sha + ".png")


def picture_file(cache, picture):
    return os.path.join(cache, "pictures", picture[0] + "_" + re.sub(r"[^A-Za-z0-9.]+", "_", picture[1]))


def download(files):
    """files: (repository, path, name to save it as, git's checksum or None). Returns what failed.
    Some pictures of libretro-thumbnails are links there: a text file with the name of another picture."""
    todo = queue.Queue()
    for f in files:
        todo.put(f)
    failed = []

    def one(connection, repo, path, name, sha):
        at = path
        for _ in range(5):
            connection.request("GET", raw_path(repo, at), headers=UA)
            r = connection.getresponse()
            data = r.read()
            if r.status == 429 or r.status >= 500:
                raise http.client.HTTPException(f"status {r.status}")
            if r.status != 200:
                return f"status {r.status}"
            if data[:4] == b"\x89PNG":
                if sha and hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest() != sha:
                    return "the checksum differs"
                return save(name, data)
            if len(data) > 300:
                break
            at = posixpath.normpath(posixpath.join(posixpath.dirname(at), data.decode().strip()))
        return "not a picture"

    def work():
        connection, errors = None, 0
        while errors < 5:
            try:
                f = todo.get_nowait()
            except queue.Empty:
                return
            try:
                connection = connection or http.client.HTTPSConnection(RAW, timeout=60)
                e = one(connection, *f)
                errors = 0
                if e:
                    failed.append(f"{f[1]}: {e}")
            except (OSError, http.client.HTTPException):
                todo.put(f)
                connection, errors = None, errors + 1
                time.sleep(5 * errors)

    threads = [threading.Thread(target=work) for _ in range(CONNECTIONS)]
    for t in threads:
        t.start()
    while any(t.is_alive() for t in threads):
        time.sleep(1)
        print(f"\r{todo.qsize()} files to go   ", end="", file=sys.stderr, flush=True)
    print(file=sys.stderr)
    while not todo.empty():
        failed.append(todo.get()[1] + ": no connection")
    return failed


def fetch(cache):
    for d in ("dat", "artwork", "pictures"):
        os.makedirs(os.path.join(cache, d), exist_ok=True)
    name = os.path.join(cache, "pack.zip")
    if not os.path.exists(name):
        data = get(PACK)
        if hashlib.sha256(data).hexdigest() != PACK_SHA256:
            sys.exit("The metadata pack of v0.18 is not the expected file")
        save(name, data)
    for s in SYSTEMS.values():
        name = os.path.join(cache, "dat", s + ".dat")
        if not os.path.exists(name):
            save(name, get(f"https://{RAW}" + raw_path(DATABASE, f"metadat/no-intro/{s}.dat")))
    name = os.path.join(cache, "trees.json")
    if not os.path.exists(name):
        trees = {}
        for kind, repos in (("artwork", ARTWORK), ("thumbs", THUMBS)):
            for s, (repo, commit) in repos.items():
                t = json.loads(get(f"https://api.github.com/repos/{repo}/git/trees/{commit}?recursive=1"))
                if t["truncated"]:
                    sys.exit(f"GitHub does not give the whole list of {repo}")
                trees[f"{kind} {s}"] = {x["path"]: x["sha"] for x in t["tree"] if x["path"].endswith(".png")}
        save(name, json.dumps(trees).encode())
    games = read_games(cache)
    files = {(ARTWORK[g["art"][0]], g["art"][1], artwork_file(cache, g["sha"]), g["sha"]) for g in games.values() if g["art"]}
    count = len({f[2] for f in files})
    files = {f[2]: f for f in files}
    pictures = {g["logo"] for g in games.values()} | {g["box"] for g in games.values() if g["use"] == "box"}
    for p in pictures - {None}:
        files[picture_file(cache, p)] = THUMBS[p[0]], p[1], picture_file(cache, p), None
    failed = download(sorted(f for f in files.values() if not os.path.exists(f[2])))
    print(f"{len(games)} games, {count} artworks, {len(files) - count} pictures, {len(failed)} failed")
    for e in failed:
        print("  ", e)
    if failed:
        print("Run fetch again to get what is missing. A picture that is not found (status 404) does not exist there.")


# ---- the games: which logo, which artwork

def table(name):
    with open(os.path.join(HERE, "bezels", name), encoding="utf-8", newline="") as f:
        return [r for r in csv.reader(f, delimiter="\t", quoting=csv.QUOTE_NONE) if r and not r[0].startswith("#")]


def link_key(name):
    """The title as compared with the names of the pictures"""
    n = re.sub(r"\s*[\(\[][^)\]]*[\)\]]", "", name)
    n = unicodedata.normalize("NFKD", n).encode("ascii", "ignore").decode().lower()
    m = re.match(r"(.*), (the|a)( - .*)?$", n)
    if m:
        n = m[2] + " " + m[1] + (m[3] or "")
    return re.sub(r"[^a-z0-9]", "", re.sub(r"^the ", "", n.replace("&", "and").replace("_", "and")))


def title(g):
    """The title as it is written on a bezel, with the article in front"""
    n = re.sub(r"\s*\(.*", "", (g["dat"] or g["name"]).replace("ZZZ(notgame):", ""))
    return re.sub(r"^(.*), (The|Les|Le|La|A)( - .*)?$", lambda m: m[2] + " " + m[1] + (m[3] or ""), n)


def read_games(cache):
    """CRC -> sys, dat (No-Intro's title), name (the pack's title), logo and box (system, path), art (system,
    path) with its checksum sha, and how to use the artwork: use, top and soft, see artwork.tsv"""
    listed = {}
    for s, file in SYSTEMS.items():
        with open(os.path.join(cache, "dat", file + ".dat"), encoding="utf-8") as f:
            for m in re.finditer(r'game \(\s*name "([^"]+)".*?crc ([0-9A-Fa-f]{8})', f.read(), re.S):
                listed[m[2].upper()] = (s, m[1])
    with open(os.path.join(cache, "trees.json")) as f:
        trees = json.load(f)
    index = {}
    for s in SYSTEMS:
        for kind, tree, part in (("art", "artwork ", "/GameBezels/"), ("box", "thumbs ", "Named_Boxarts/"),
                                 ("logo", "thumbs ", "Named_Logos/")):
            exact = {os.path.basename(p)[:-4]: p for p in trees[tree + s] if part in p}
            loose = collections.defaultdict(list)
            for n, p in exact.items():
                loose[link_key(n)].append(p)
            index[s, kind] = exact, loose

    def find(systems, kind, names):
        for s in systems:
            exact, loose = index[s, kind]
            for n in names:
                for n in (n, re.sub(r'[&*/:`<>?\\|"]', "_", n)):      # libretro-thumbnails replaces these
                    if n in exact:
                        return s, exact[n]
            for n in names:
                if loose.get(link_key(n)):
                    region = lambda p: 0 if "Europe" in p else 1 if "USA" in p else 2 if "World" in p else 3
                    return s, min(loose[link_key(n)], key=lambda p: (region(p), p))
        return None

    use = {r[0]: r[1:] for r in table("artwork.tsv")}
    games = {}
    with zipfile.ZipFile(os.path.join(cache, "pack.zip")) as z:
        names = {}
        for f in z.namelist():
            m = re.match(FOLDER + r"(Descr|Images/160|Images/Bezels)/./(\w{8})\.(txt|555)$", f)
            if m:
                names.setdefault(m[2].upper(), "")
                if m[1] == "Descr":
                    t = re.search("<name>(.*?)</name>", z.read(f).decode("utf-8", "replace"))
                    names[m[2].upper()] = t[1] if t else ""
    for c, name in sorted(names.items()):
        s, dat = listed.get(c, ("", ""))
        both = [n for n in (dat, name) if n]
        art = find(("GBC", "GB") if s == "GBC" else ("GB", "GBC"), "art", both)
        s = s or (art[0] if art else "GB")
        order = ("GBC", "GB") if s == "GBC" else ("GB", "GBC")
        key = f"{art[0]}/{os.path.basename(art[1])[:-4]}" if art else c
        how, left, right, soft = use.get(key, ("-", 0, 0, "-"))
        games[c] = dict(sys=s, dat=dat, name=name, art=art, sha=art and trees["artwork " + art[0]][art[1]],
                        logo=find(order, "logo", both), box=find(order, "box", both),
                        use=how, top=(int(left), int(right)), soft=soft == "soft")
    return games


# ---- drawing

@functools.lru_cache(None)
def font(names, size):
    files = {f: os.path.join(r, f) for r, _, fs in os.walk("/usr/share/fonts") for f in fs}
    for n in names:
        if n in files:
            return ImageFont.truetype(files[n], size)
    sys.exit("Font not found: " + " or ".join(names))


def scaled(im, k):
    return im.resize((max(1, round(im.width * k)), max(1, round(im.height * k))), Image.LANCZOS)


def words(letters, size, space=1):
    """Letters in italics, each with its colour, for the name of the system"""
    f = font(("Ubuntu-BI.ttf", "LiberationSans-BoldItalic.ttf"), size * Z)
    im = Image.new("RGBA", (3000, size * Z * 2))
    d = ImageDraw.Draw(im)
    x = 20
    for ch, colour in letters:
        d.text((x, 10), ch, font=f, fill=colour)
        x += d.textlength(ch, font=f) + space * Z
    im = im.crop(im.getchannel("A").getbbox())
    return im.resize((max(1, im.width // Z), max(1, im.height // Z)), Image.LANCZOS)


def white(text):
    return [(ch, (236, 236, 240)) for ch in text]


COLOR = list(zip("COLOR", ((226, 54, 72), (150, 86, 214), (70, 190, 84), (240, 200, 50), (60, 150, 235))))


def shapes(back, draw):
    im = Image.new("RGBA", (W * Z, H * Z))
    draw(ImageDraw.Draw(im))
    im = im.resize((W, H), Image.LANCZOS)
    back.paste(im, (0, 0), im)


def box(*edges):
    return [e * Z for e in edges]


def shadow(back, edges, radius, blur, strength):
    m = Image.new("L", (W, H))
    ImageDraw.Draw(m).rounded_rectangle(edges, radius, fill=strength)
    back.paste((0, 0, 0), (0, 0), m.filter(ImageFilter.GaussianBlur(blur)))


def put(back, im, cx, cy, glow=None, strength=235):
    """im with its centre at cx, cy, and an edge in the colour glow"""
    layer = Image.new("RGBA", back.size)
    layer.paste(im, (cx - im.width // 2, cy - im.height // 2))
    alpha = layer.getchannel("A")
    if glow:
        g = alpha.filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.GaussianBlur(1.1))
        back.paste(glow, (0, 0), g.point(lambda v: min(255, v * 2)).point(lambda v: v * strength // 255))
    back.paste(layer, (0, 0), alpha)


def interest(im):
    """How much there is to see at each point: edges and colour, but not white areas"""
    a = np.asarray(im.convert("RGB"), np.float32)
    edges = np.abs(np.diff(a, axis=1)).sum(2)[1:] + np.abs(np.diff(a, axis=0)).sum(2)[:, 1:]
    colour = a.max(2) - a.min(2)
    pale = ((colour < 30) & (a.min(2) > 200))[1:, 1:]
    return np.minimum(edges, 90) * (~pale) + colour[1:, 1:] * .35


def half(im, right, top, k):
    """One side of the artwork, from row top on, enlarged k times, and mirrored on to just past the middle"""
    im = im.crop((0, top, SIDE, min(TALL, top + round(H / k)))).resize((round(SIDE * k), H), Image.LANCZOS)
    im = ImageEnhance.Sharpness(im).enhance(1.2)
    if right:                                           # worked on as a left side
        im = ImageOps.mirror(im)
    # 68 columns stay visible beside the screen: what matters goes in their middle. Characters are mostly in
    # the lower part of the picture
    t = np.asarray(interest(im), float)[95:225].sum(0)
    t = t - t.min() * .8
    weight = np.interp(np.arange(-8, 76), [-8, 0, 14, 54, 68, 76], [-.4, 0, 1, 1, 0, -.4])
    q = np.concatenate((np.full(8, t[0] * .5), t, np.zeros(80)))
    start = [float((q[x:x + 84] * weight).sum()) - x * t.sum() * .004 for x in range(max(0, min(40, im.width - 88)) + 1)]
    im = im.crop((int(np.argmax(start)), 0, im.width, H))
    out = Image.new("RGB", (W // 2 + MEET // 2, H))
    out.paste(im, (0, 0))
    if im.width < out.width:
        out.paste(ImageOps.mirror(im), (im.width, 0))
    return ImageOps.mirror(out) if right else out


def cover(back, system):
    """The part of the console around its screen"""
    shadow(back, (66, 37, 256, 214), 12, 4, 200)

    def draw(d):
        if system == "GB":
            fill, line = (74, 76, 94, 255), (120, 122, 142, 255)
            d.rounded_rectangle(box(68, 39, 252, 211), 7 * Z, fill=fill, outline=line, width=Z)
            d.rectangle(box(232, 191, 252, 211), fill=(0, 0, 0, 0))
            d.pieslice(box(210, 169, 252, 211), 0, 90, fill=fill)
            d.arc(box(210, 169, 252, 211), 0, 90, fill=line, width=Z)
            d.rectangle(box(76, 42, 244, 42.7), fill=(160, 40, 90, 255))
            d.rectangle(box(76, 44.4, 244, 45.1), fill=(48, 56, 140, 255))
            d.ellipse(box(71.5, 86, 75.5, 90), fill=(232, 40, 40, 255))
        else:
            d.rounded_rectangle(box(68, 39, 252, 211), 10 * Z, fill=(24, 24, 28, 255), outline=(84, 84, 92, 255), width=Z)
            d.ellipse(box(71.5, 86, 75.5, 90), fill=(232, 40, 40, 255))
            for k in range(3):
                d.arc(box(74, 84 - k * 1.5, 77 + k * 1.6, 92 + k * 1.5), -50, 50, fill=(120, 120, 128, 255), width=Z // 2)

    shapes(back, draw)
    ImageDraw.Draw(back).rectangle((79, 47, 240, 192), fill=(0, 0, 0))
    put(back, words(white("GAME BOY") + (white(" ") + COLOR if system == "GBC" else []), 9), 160, 202)


class Maker:
    def __init__(self, cache):
        self.cache = cache
        self.games = read_games(cache)

    def picture(self, p):
        name = p and picture_file(self.cache, p)
        return name if name and os.path.exists(name) else None

    def old(self, c):
        """A bezel of the old pack"""
        with zipfile.ZipFile(os.path.join(self.cache, "pack.zip")) as z:
            a = np.frombuffer(z.read(f"{BEZELS}{c[0]}/{c}.555"), "<u2", offset=4).reshape(H, W)
        a = np.stack([a >> 10 & 31, a >> 5 & 31, a & 31], -1) * 255 // 31
        return Image.fromarray(a.astype(np.uint8))

    def sides(self, c):
        """Both sides of the artwork, SIDE x TALL"""
        g = self.games[c]
        if g["use"] == "box":                           # the left and the right part of the box, without its top
            with Image.open(self.picture(g["box"])) as f:
                b = f.convert("RGB")
            w = b.width
            b = b.crop((0, b.height // 5, w, b.height))
            k = round(b.height * SIDE / TALL)
            parts = ((round(w * .12), 0, round(w * .12) + k, b.height), (w - k, 0, w, b.height))
            return [b.crop(p).resize((SIDE, TALL), Image.LANCZOS) for p in parts]
        if g["art"]:
            with Image.open(artwork_file(self.cache, g["sha"])) as f:
                im = f.convert("RGB")
            left, right = im.crop((0, 2, SIDE, TALL + 2)), im.crop((1920 - SIDE, 2, 1920, TALL + 2))
        else:                                           # not in The Bezel Project
            im = self.old(c)
            left, right = [im.crop(p).resize((SIDE, TALL), Image.LANCZOS) for p in ((0, 0, 56, 145), (264, 0, 320, 145))]
        if g["use"] == "L":
            right = ImageOps.mirror(left)
        if g["use"] == "R":
            left = ImageOps.mirror(right)
        return left, right

    def logo(self, c, width, height, wide):
        """The logo of the game, or its title when there is none or when it is not wide enough, and its brightness"""
        name = self.picture(self.games[c]["logo"])
        if name:
            with Image.open(name) as f:
                im = f.convert("RGBA")
            im = im.crop(im.getchannel("A").point(lambda v: 255 if v > 24 else 0).getbbox())
            if im.width / im.height >= wide:
                im = scaled(im, min(width / im.width, height / im.height))
                g, a = np.asarray(im.convert("L"), np.float32), np.asarray(im.getchannel("A"), np.float32)
                return im, (g * a).sum() / (a.sum() + 1)
        t = title(self.games[c])
        serif = ("LiberationSerif-Bold.ttf",)
        full = t.replace(" - ", ": ", 1)                # the whole title, or the part before the dash when that gets too small
        t = full if font(serif, 17 * Z).getlength(full) / Z <= width * 1.3 else t.split(" - ")[0]
        im = Image.new("RGBA", (6000, 60 * Z))
        ImageDraw.Draw(im).text((20, 10), t, fill=(242, 242, 246, 255), font=font(serif, min(17, height - 3) * Z))
        im = im.crop(im.getchannel("A").getbbox())
        return scaled(im, min(1 / Z, width / im.width)), 240

    def make(self, c):
        g = self.games[c]
        left, right = self.sides(c)
        k = max(H / (TALL - max(g["top"])), H / TALL)
        left, right = half(left, False, g["top"][0], k), half(right, True, g["top"][1], k)
        back = Image.new("RGB", (W, H))
        back.paste(left, (0, 0))
        m = Image.new("L", right.size, 255)
        m.paste(Image.linear_gradient("L").rotate(90).resize((MEET, H)), (0, 0))
        back.paste(right, (W - right.width, 0), m)
        # calmer and darker behind the logo
        calm = ImageEnhance.Brightness(back.filter(ImageFilter.GaussianBlur(3))).enhance(.5)
        m = Image.new("L", (W, H), 0)
        ImageDraw.Draw(m).rounded_rectangle((84, -30, 236, 60), 18, fill=235)
        back.paste(calm, (0, 0), m.filter(ImageFilter.GaussianBlur(14)))
        if g["soft"]:                                   # lettering that would show mirrored below the screen
            calm = ImageEnhance.Brightness(back.filter(ImageFilter.GaussianBlur(5))).enhance(.6)
            m = Image.new("L", (W, H), 0)
            ImageDraw.Draw(m).rectangle((84, 206, 236, H + 30), fill=255)
            back.paste(calm, (0, 0), m.filter(ImageFilter.GaussianBlur(8)))
        cover(back, g["sys"])

        def panels(d):                                  # at the bottom: the logo and the system
            for x in (1, 282):
                d.rounded_rectangle(box(x, 213, x + 37, 237), 4 * Z, fill=(18, 18, 21, 255), outline=(74, 74, 82, 255), width=Z)

        shapes(back, panels)
        im, light = self.logo(c, 35, 20, 0)
        put(back, im, 20, 225, (238, 240, 246) if light < 95 else None, 200)
        lines = (((white("GAME"), 7, 220), (white("BOY"), 7, 230)) if g["sys"] == "GB" else
                 ((white("GAME"), 6, 218), (white("BOY"), 6, 225), (COLOR, 6, 232)))
        for letters, size, y in lines:
            put(back, words(letters, size, 0), 301, y)
        im, light = self.logo(c, 190, 28, 1.15)
        put(back, im, 160, 20, (238, 240, 246) if light < 95 else (0, 0, 0))
        return back


def encode(im, bits):
    """RGB444 or RGB555 with the header, dithered so that a smooth change of colour shows no bands"""
    a = np.asarray(im.convert("RGB"), dtype=np.float32) * (((1 << bits) - 1) / 255)
    t = (np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]], dtype=np.float32) + 0.5) / 16
    a = a + np.tile(t, (H // 4, W // 4))[:, :, None]
    a = np.minimum(a.astype(np.uint16), (1 << bits) - 1)
    v = a[..., 0] << (2 * bits) | a[..., 1] << bits | a[..., 2]
    return np.array([W, H], "<u2").tobytes() + v.astype("<u2").tobytes()


# ---- the pack

MAKER = None


def start(cache):
    global MAKER
    MAKER = Maker(cache)


def job(task):
    group, outdir, thumb = task
    im = MAKER.make(group[0])
    for bits, ending in ((5, ".555"), (4, ".444")):
        data = encode(im, bits)
        for c in group:
            folder = os.path.join(outdir, BEZELS, c[0])
            os.makedirs(folder, exist_ok=True)
            with open(os.path.join(folder, c + ending), "wb") as f:
                f.write(data)
    return group, im.resize((180, 135), Image.LANCZOS) if thumb else None


def make(cache, outdir, only, sheet, jobs):
    start(cache)
    games = MAKER.games
    groups = collections.defaultdict(list)              # files that get the same bezel
    for c, g in games.items():
        if only and only.lower() not in title(g).lower():
            continue
        groups[g["sha"] or c, g["sys"], MAKER.picture(g["logo"]) or title(g)].append(c)
    missing = {g["art"][1] for g in games.values() if g["art"] and not os.path.exists(artwork_file(cache, g["sha"]))}
    missing |= {str(g["box"]) for g in games.values() if g["use"] == "box" and not MAKER.picture(g["box"])}
    if missing:
        sys.exit(f"{len(missing)} pictures are not in the cache. Run fetch first.")
    with cf.ProcessPoolExecutor(jobs, initializer=start, initargs=(cache,)) as ex:
        done = list(ex.map(job, [(g, outdir, bool(sheet)) for g in groups.values()], chunksize=8))
    print(f"{len(done)} bezels for {sum(len(g) for g, _ in done)} files")
    if sheet:
        os.makedirs(sheet, exist_ok=True)
        for s in SYSTEMS:
            part = sorted(((title(games[g[0]]), g[0], im) for g, im in done if games[g[0]]["sys"] == s), key=lambda x: x[:2])
            for n in range(0, len(part), 110):
                page = Image.new("RGB", (11 * 182, 10 * 152), (70, 72, 80))
                d = ImageDraw.Draw(page)
                for i, (name, c, im) in enumerate(part[n:n + 110]):
                    x, y = i % 11 * 182 + 1, i // 11 * 152 + 1
                    page.paste(im, (x, y))
                    d.text((x, y + 136), c + " " + name[:20].encode("latin1", "replace").decode("latin1"), fill=(255, 255, 255))
                page.save(os.path.join(sheet, f"{s}-{n // 110 + 1:02d}.png"))
    if only:
        return
    name = os.path.join(outdir, "GBMetadata.zip")
    count = 0
    with zipfile.ZipFile(os.path.join(cache, "pack.zip")) as old, \
            zipfile.ZipFile(name, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for i in old.infolist():
            if not i.is_dir() and not i.filename.startswith(BEZELS):
                z.writestr(zipfile.ZipInfo(i.filename, i.date_time), old.read(i), zipfile.ZIP_DEFLATED)
                count += 1
        for c in games:
            for ending in (".444", ".555"):
                f = f"{BEZELS}{c[0]}/{c}{ending}"
                z.write(os.path.join(outdir, f), f)
                count += 1
    print(f"{name}: {count} files, {os.path.getsize(name)} bytes")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="command", required=True)
    f = sub.add_parser("fetch")
    f.add_argument("cache")
    m = sub.add_parser("make")
    m.add_argument("cache")
    m.add_argument("outdir")
    m.add_argument("--only", metavar="TEXT", help="only games with TEXT in the title; makes no zip")
    m.add_argument("--sheet", metavar="DIR", help="write PNG overviews")
    m.add_argument("--jobs", type=int, default=os.cpu_count())
    a = p.parse_args()
    if a.command == "fetch":
        fetch(a.cache)
    else:
        make(a.cache, a.outdir, a.only, a.sheet, a.jobs)


if __name__ == "__main__":
    main()
