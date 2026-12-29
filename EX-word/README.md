# Level 9 for the Casio EX-word

Plays Level 9 text adventures, with their pictures, on the **XD-N4800** electronic dictionary, started from the Homebrew Launcher in
[Casio_Ex-word](https://github.com/BrettHallen/Casio_Ex-word). The interpreter is `../level9.c`. This folder is the screen, keys, pictures and
card. The only change to the interpreter is a few lines in `level9.c` and `level9.h`, used only when `PICTURE_FILES` is defined, that hand
picture numbers to this port. Other ports are not affected.

**Status (2026-12-29): works on a real XD-N4800, pictures included.** In the SH-4
emulator, sixteen walkthroughs, Lords of Time among them, print exactly the same text as the interpreter on a PC. Three multiple-choice games
were only tried for the first few choices.

Tested with the game files from Stefan Bylund's [Level 9 Compilation for the ZX Spectrum Next](https://github.com/stefanbylund/zxnext_level9)
(`level9.zip`). The games are copyright Level 9 Computing and are not included here: [how to get them](#2-the-games).

![The test game, in the emulator](preview.png)

## Set up the card

### 1. The launcher

You need the Homebrew Launcher on the dictionary and its SD card. [Casio_Ex-word](https://github.com/BrettHallen/Casio_Ex-word#install-and-run)
says how to install it. Then run KEYMAP from the launcher once, to make the key map (`KEYMAP.DAT` in `\HOMEBREW\`).

### 2. The games

The games are not in this repository. Get them from Stefan Bylund's Level 9 Compilation for the ZX Spectrum Next, which was made with the informal
approval of Mike Austin, one of the founders of Level 9:

1. Open the [compilation page](https://github.com/stefanbylund/zxnext_level9/tree/master/compilation).
2. Choose **DOWNLOAD COMPILATION (only the games)** and download `level9.zip`. If your browser unpacks it, the folder is just as good.

Or clone the whole of [zxnext_level9](https://github.com/stefanbylund/zxnext_level9) next to this repository, and the script finds it by itself.
The compilation has all 19 of Level 9's games. They are in 17 folders, because Lords of Time, Red Moon and The Price of Magik are one: Time and Magik.

### 3. Copy them across

`makecard.py` puts LEVEL9 and the games on the card and converts the pictures. It needs only Python 3.6 or later. Download or clone this repository, put the
dictionary's SD card in the computer, and run the script in this folder. On a Mac or Linux, with your card's name for `CARD` (`ls /Volumes` shows the names on a Mac):

```
cd Level9/EX-word
./makecard.py /Volumes/CARD ~/Downloads/level9.zip
```

On Windows, if the card is drive E:

```
cd Level9\EX-word
py makecard.py E:\ C:\Users\NAME\Downloads\level9.zip
```

- With a clone of zxnext_level9 next to this repository, leave out the last part: `./makecard.py /Volumes/CARD`.
- Instead of the card you can give any folder outside this repository, and copy the `HOMEBREW` and `LEVEL9` folders in it to the card later.
- It takes a few seconds and ends with `17 games in ...`. You can run it again at any time: it replaces the program and the games, and leaves saved games alone.

Eject the card, put it in the dictionary, start LEVEL9 from the launcher and choose a game. If the game has several files, choose one: normally the
first. For Lords of Time, choose MAGIK, then `GAMEDAT1.DAT`, and answer 1.

### By hand, or with other game files

Copy both folders in `card/` to the card root, make a folder in `\LEVEL9\` for each game, and copy its game files there. The folder's name
is what the list shows. A game in several parts needs all of them, with names that differ only in their last digit.

```
\LEVEL9\SNOWBALL\GAMEDATA.DAT, PICTURES.L9P
\LEVEL9\KNIGHT\GAMEDAT1.DAT, GAMEDAT2.DAT, GAMEDAT3.DAT, PICTURES.L9P
```

Folder names of up to 8 letters and digits are safest, because the unit may show a longer one shortened, such as `KNIGHT~1`. A game's saves
and scripts are in its own folder. Game files directly in `\LEVEL9\` work too, and each is its own line in the list.

### If something goes wrong

If the unit freezes, press RESET. The program writes nothing to the flash, and on the card only to `\LEVEL9\` and the folders in it.

## Keys

| Key | Does |
|---|---|
| A-Z | letters |
| 訳/決定 | Enter |
| 削除 | delete |
| left, right | move in the line. With SHIFT: to its start or end |
| up, down | commands typed before |
| page up, page down | look back at text that has scrolled off (the last 1,000 lines) |
| 戻る | empties the line |
| SHIFT + 戻る | leaves the game, after asking |
| 音声 | changes the touch pad between commands and symbols |
| SHIFT + 音声 | pictures off or on, to have the whole screen for text |

Tap SHIFT for one symbol, or hold it. Q to P give 1 to 0, N `.`, C `,`, Z `'`, D `-`, M `?`, K `"`, X `#`. When `[MORE]` appears, press any key.

`SAVE` and `RESTORE` ask for a name; Enter alone uses the game's own name. Some games ask for a word from their manual when you restore. The `#` commands in `../level9.txt` work too. `#play` reads a `.TXT` file from the game's folder.

Saved games can't be exchanged with other versions of the interpreter, which store them in their own byte order.

## Pictures

A picture is above the text and changes as the game goes on. The title picture of the later games fills the screen until you press a key. The games'
own commands (`WORDS` and `PICTURES`, or `TEXT` and `GRAPHICS`) work too. Without a picture file a game is played as text.

`makecard.py` packs a game's NXI pictures (320 x 256, from `gfx/` in the compilation) into one `PICTURES.L9P`; the script says how the file is made
up. The multiple-choice games have one for each part, such as `PICTURE2.L9P` for `GAMEDAT2.DAT`. Level 9's original picture files (`PICTURE.DAT`, and
the bitmaps of the Amiga and other versions) are not read.

## Build and test

`./build.sh` needs `gcc-sh-elf`, `binutils-sh-elf`, `libnewlib-sh-elf-dev`, `python3`, and a copy of Casio_Ex-word next to this
repository (or `CASIO=/path/to/it`), for the code that all EX-word programs share.

`tests/run.sh` plays seven sessions in Casio_Ex-word's SH-4 emulator with the XD-N4800's own ROM: play, save and restore, leaving a game,
a missing key map, a file that is not a game, games in folders, and pictures. `tests/mkgame.py` makes the test game,
and `tests/emu.py` adapts the emulator.

| File | What it is |
|---|---|
| `exword.c` | the `os_` functions of `../porting.txt`, and the list of games |
| `ex_term.c`, `font.h` | screen, keys and touch pad, from Casio_Ex-word's Forth |
| `ex_pic.c` | pictures |
| `makecard.py` | makes the folders for the card |
| `ex_card.c` | files on the card, and the C library's file calls |
