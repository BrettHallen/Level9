#!/usr/bin/env python3
"""mkgame.py OUT.DAT - makes a tiny game in Level 9's version 2 format, for the tests. It is our own text, not a Level 9 game.
Commands: LOOK, TURNS, SAVE, RESTORE, KEY (waits for a key), QUIT."""
import struct, sys

LONG = ' '.join(f'This is sentence {i} of a long description, there to fill the screen and to test the word wrap.' for i in range(1, 31))
msgs = {1: 'Test game.%%You are in a small test room. Type a command.%', 2: '%What now? ', 3: LONG + '%', 4: 'Turns so far: ', 5: '.%',
        6: 'I do not know that word.%', 7: 'Press a key.%', 8: 'You pressed character ', 9: 'Goodbye.%'}
def message(s):
    b = bytes(ord('_' if c == ' ' else c) - 0x1d for c in s)
    n = len(b) + 1
    return b'\0' * ((n - 1) // 255) + bytes([(n - 1) % 255 + 1]) + b
def text():
    out = b''
    for i in range(1, 256):
        s = msgs.get(i, 'nothing here')
        assert len(s) + 1 < 256 or i == 3
        out += message(s)
    return out
words = {'LOOK': 1, 'TURNS': 2, 'SAVE': 3, 'RESTORE': 4, 'KEY': 5, 'QUIT': 6}
dic = b''.join(w[:-1].encode() + bytes([ord(w[-1]) | 0x80, c]) for w, c in words.items()) + b'\0'

code = bytearray(); labels = {}; fixes = []
def op(*b): code.extend(b)
def label(n): labels[n] = len(code)
def jump(n, *b): op(*b); fixes.append((len(code), n)); op(0, 0)
def say(n): op(0x45, n)
op(0x48, 1, 11); say(1)
label('loop'); say(2); op(7, 1, 2, 3, 4); op(10, 11, 10)
for w, c in words.items(): jump(w, 0x18 | 0x40, 1, c)
say(6); jump('loop', 0)
label('LOOK'); say(3); jump('loop', 0)
label('TURNS'); say(4); op(3, 10); say(5); jump('loop', 0)
label('SAVE'); op(6, 3); jump('loop', 0)
label('RESTORE'); op(6, 4); jump('loop', 0)
label('KEY'); say(7)
label('wait'); op(0x48, 3, 20, 0x89, 0, 20, 6, 1, 0xc9, 1, 21); jump('wait', 0x18 | 0x40, 21, 0)
say(8); op(3, 21); say(5); jump('loop', 0)
label('QUIT'); say(9); op(0x20, 0xff)               # a jump to itself ends the game
for at, n in fixes: struct.pack_into('<H', code, at, labels[n])

md = 32; t = text(); d = md + len(t); a = d + len(dic); end = a + len(code)
ptr = [md, d, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8100, a]
body = t + dic + bytes(code)
head = struct.pack('<2H12HH', md, md, *ptr, end - 1) + bytes([sum(body) & 255, 0])
open(sys.argv[1], 'wb').write(head + body)
