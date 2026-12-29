#!/usr/bin/env python3
"""pictures.py zip GAME.DAT OUT.zip: the test game with two pictures of our own, packed the way the Spectrum Next compilation is.
pictures.py check DIR: the emulator's screens show them where they should be."""
import glob, random, struct, sys, zipfile

def picture(n, top, high):          # noise in 30 colours, so that it packs badly, and a frame. The border is colour 255
    r = random.Random(n)
    pal = [(r.randrange(8), r.randrange(8), r.randrange(8)) for _ in range(30)] + [(0, 0, 0)] * 226
    rows = [[255] * 320 for _ in range(256)]
    for y in range(high):
        for x in range(320):
            rows[top + y][x] = 29 if x in (0, 319) or y in (0, high - 1) else r.randrange(29) if x > 100 else (x + y) // 9 % 29
    return pal, rows
PICS = {501: (14, 96), 502: (14, 96)}

if sys.argv[1] == "zip":
    with zipfile.ZipFile(sys.argv[3], "w") as z:
        z.write(sys.argv[2], "level9.run/snowball/gamedata.dat")
        for n, (top, high) in PICS.items():
            pal, rows = picture(n, top, high)
            data = b"".join(bytes([r << 5 | g << 2 | b >> 1, b & 1]) for r, g, b in pal) + bytes(rows[y][x] for x in range(320) for y in range(256))
            z.writestr("level9.run/snowball/gfx/%d.nxi" % n, data)
else:
    def shown(path, n):
        with open(path, "rb") as f:
            d = f.read()
        head = d.split(None, 4)[:4]                 # P6, width, height, 255, one space or new line
        w = int(head[1]); d = d[-w * int(head[2]) * 3:]
        pal, rows = picture(n, *PICS[n])
        for y in range(96):
            for x in range(320):
                i = ((y + 2) * w + 104 + x) * 3
                # 3 bits a colour came back out of the screen's 5 or 6
                if tuple(v >> 5 for v in d[i:i + 3]) != pal[rows[14 + y][x]]:
                    return False
        return True
    f = sorted(glob.glob(sys.argv[2] + "/f*.ppm"))
    got = [[n for n in PICS if shown(p, n)] for p in f]
    want = [[501], [502], [], [502], []]
    print("ok   pictures on the screen" if got == want else "FAIL pictures on the screen: %s, not %s" % (got, want))
