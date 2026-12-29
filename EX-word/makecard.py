#!/usr/bin/env python3
"""Makes the folders for the SD card from the Level 9 Compilation for the ZX Spectrum Next.

    ./makecard.py OUT [level9.zip]

OUT is the SD card itself (on a Mac, such as /Volumes/NAME) or any other folder. The script puts in it
    HOMEBREW/   LEVEL9.BIN and LEVEL9.BIG, the interpreter
    LEVEL9/     a folder for each game, with its game files and its pictures in one file
level9.zip is "only the games" from https://github.com/stefanbylund/zxnext_level9/tree/master/compilation. The folder it unpacks to, or a clone
of that repository, will do as well. Without it the script looks for a clone next to this repository. Files that are there already are
replaced, but saved games are left alone.

The games are not ours to give away, so keep OUT outside this repository. Needs only Python 3.6 or later."""
import os, re, shutil, struct, sys, zipfile, zlib

HERE = os.path.dirname(os.path.abspath(__file__))
FOLDERS = {     # in the zip: on the card, where names of up to 8 letters are safest
    "adventure-quest": "QUEST", "archers": "ARCHERS", "colossal-adventure": "COLOSSAL", "dungeon-adventure": "DUNGEON",
    "emerald-isle": "EMERALD", "erik-the-viking": "ERIK", "gnome-ranger": "GNOME", "growing-pains-of-adrian-mole": "GROWING",
    "ingrids-back": "INGRID", "knight-orc": "KNIGHT", "lancelot": "LANCELOT", "return-to-eden": "EDEN", "scapeghost": "SCAPE",
    "secret-diary-of-adrian-mole": "DIARY", "snowball": "SNOWBALL", "time-and-magik": "MAGIK", "worm-in-paradise": "WORM"}

# ---- pictures. NXI: 256 colours of 2 bytes (RRRGGGBB, 0000000B), then 320 columns of 256 bytes
WIDE, HIGH = 320, 256

def read_nxi(data, name):
    if len(data) != 512 + WIDE * HIGH:
        sys.exit("%s is not a 320 x 256 NXI picture" % name)
    pal = []
    for i in range(256):
        a, b = data[2 * i], data[2 * i + 1] & 1
        r, g, b = a >> 5, a >> 2 & 7, (a & 3) << 1 | b
        pal.append((r << 2 | r >> 1) << 11 | (g << 3 | g) << 5 | (b << 2 | b >> 1))       # the EX-word's 5, 6 and 5 bits
    pix = data[512:]
    return pal, [pix[y::HIGH] for y in range(HIGH)]

def used_rows(rows):
    """the first row that is not all border, and the one after the last. The border's colour is the one in the bottom corner"""
    border = bytes([rows[-1][0]]) * WIDE
    full = [y for y in range(HIGH) if rows[y] != border]
    return (full[0], full[-1] + 1) if full else (0, 1)

def pack(pictures):
    """{number: NXI file} -> a .L9P file. All big-endian: "L9PC", version, how many; then for each picture its number, width, height,
    colours, and where its data is and how long; then the data: colours (RGB565) and pixels, as raw deflate"""
    read = {n: read_nxi(d, "%d.nxi" % n) for n, d in pictures.items()}
    # the same rows for all pictures of the game, so that the text below them stays in one place. The title has the screen to itself
    spans = [used_rows(rows) for n, (_, rows) in read.items() if n]
    top, end = min(s[0] for s in spans), max(s[1] for s in spans)
    index, body, at = b"", b"", 8 + 16 * len(read)
    for n in sorted(read):
        pal, rows = read[n]
        a, b = (top, end) if n else used_rows(rows)
        pix = b"".join(rows[a:b])
        # few of the 256 colours are used: number those again from 0
        seen = sorted(set(pix))
        pix = pix.translate(bytes(seen.index(i) if i in seen else 0 for i in range(256)))
        z = zlib.compressobj(9, zlib.DEFLATED, -15)
        data = z.compress(struct.pack(">%dH" % len(seen), *(pal[i] for i in seen)) + pix) + z.flush()
        index += struct.pack(">4H2I", n, WIDE, b - a, len(seen), at, len(data))
        body += data
        at += len(data)
    return b"L9PC" + struct.pack(">2H", 1, len(read)) + index + body

# ---- files
class Folder:
    """the zip after unpacking, with the two functions of ZipFile that we need"""
    def __init__(self, path):
        self.path = path
    def __enter__(self):
        return self
    def __exit__(self, *_):
        pass
    def namelist(self):
        return [os.path.relpath(os.path.join(d, f), self.path).replace(os.sep, "/") for d, _, files in os.walk(self.path) for f in files]
    def read(self, name):
        with open(os.path.join(self.path, name), "rb") as f:
            return f.read()

def find_games(given):
    """level9.zip, a folder with it, or the unpacked folder"""
    place = given or os.path.join(HERE, "..", "..", "zxnext_level9")
    for t in (place, os.path.join(place, "level9.zip"), os.path.join(place, "compilation", "level9.zip")):
        if os.path.isfile(t):
            if zipfile.is_zipfile(t):
                return t
            sys.exit("%s is not a zip file. Was the download complete?" % t)
    if given and os.path.isdir(given):
        return given
    sys.exit("No level9.zip at %s. Download it and give its place after OUT: see README.md." % os.path.normpath(place))

def put(path, data):
    with open(path, "wb") as f:
        f.write(data)

def main():
    if len(sys.argv) not in (2, 3) or sys.argv[1].startswith("-"):
        sys.exit(__doc__)
    out, source = os.path.abspath(sys.argv[1]), find_games(sys.argv[2] if len(sys.argv) == 3 else None)
    repo = os.path.realpath(os.path.join(HERE, ".."))
    if (os.path.realpath(out) + os.sep).startswith(repo + os.sep):
        sys.exit("OUT is inside this repository. The games must not end up in it: choose another folder.")
    if out.startswith("/Volumes/") and not os.path.isdir(os.sep.join(out.split(os.sep)[:3])):
        sys.exit("There is no card at %s." % out)
    os.makedirs(os.path.join(out, "HOMEBREW"), exist_ok=True)
    for f in ("LEVEL9.BIN", "LEVEL9.BIG"):
        shutil.copyfile(os.path.join(HERE, "card", "HOMEBREW", f), os.path.join(out, "HOMEBREW", f))
    with (Folder if os.path.isdir(source) else zipfile.ZipFile)(source) as z:
        names, done = z.namelist(), 0
        for game, folder in FOLDERS.items():
            files, pics = {}, {}
            for n in names:
                m = re.search(r"(?:^|/)%s/(?:(gamedat[a1-9]\.dat)|gfx/(?:(\d)/)?(\d+)\.nxi)$" % re.escape(game), n, re.I)
                if m and m.group(1):
                    files[m.group(1).upper()] = n
                elif m:
                    # the multiple-choice games have pictures for each part: PICTURE1.L9P goes with GAMEDAT1.DAT
                    pics.setdefault("PICTURE%s.L9P" % (m.group(2) or "S"), {})[int(m.group(3))] = n
            if not files:
                print("%-9s not in the zip" % folder)
                continue
            to = os.path.join(out, "LEVEL9", folder)
            os.makedirs(to, exist_ok=True)
            size = 0
            for f, n in files.items():
                put(os.path.join(to, f), z.read(n))
            for f, p in pics.items():
                data = pack({k: z.read(n) for k, n in p.items()})
                put(os.path.join(to, f), data)
                size += len(data)
            print("%-9s %d game file%s, %3d pictures (%d KB)" % (folder, len(files), " " if len(files) == 1 else "s", sum(map(len, pics.values())), size // 1024))
            done += 1
    if not done:
        sys.exit("%s has no Level 9 games in it" % source)
    print("%d game%s in %s" % (done, "" if done == 1 else "s", os.path.join(out, "LEVEL9")))

if __name__ == "__main__":
    main()
