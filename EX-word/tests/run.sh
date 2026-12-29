#!/bin/sh
# Plays a small test game of our own (mkgame.py) in Casio_Ex-word's SH-4 emulator with the XD-N4800's own ROM.
# Usage: tests/run.sh [path/to/C468_NOR.BIN]. CASIO says where Casio_Ex-word is, as for build.sh. Every line should start with "ok".
# Logs, pictures of both screens and the files written to the card: out/NAME/. Needs cc, python3 and Pillow besides what build.sh needs.
cd "$(dirname "$0")" || exit 1
T=$PWD; C=${CASIO:-../../../Casio_Ex-word}; C=$(cd "$C" 2>/dev/null && pwd) || { echo "No Casio_Ex-word. Set CASIO to its folder."; exit 1; }
export CASIO="$C" N4800="${1:-$C/XD-N4800/NOR/C468_NOR.BIN}"
case $N4800 in /*) ;; *) N4800=$PWD/$N4800;; esac
[ -f "$N4800" ] || { echo "dump not found: $N4800"; exit 1; }
rm -rf out; mkdir out
MAP=$T/out/map ../build.sh >out/build.txt 2>&1 || { cat out/build.txt; exit 1; }
python3 emu.py "$C/homebrew/gwbasic/tests/emu_gw.c" out/emu.c && cc -O2 -w -o out/emu out/emu.c || { echo "FAIL emulator"; exit 1; }
python3 mkgame.py out/TESTGAME.DAT || exit 1
export KM=$C/homebrew/forth/tests/KEYMAP.DAT SEEN=$(awk '$3=="_seen"{print $1}' out/map)
play() {   # name, then more files for the card. Types play/NAME.txt
	n=$1; shift; mkdir -p "out/$n/eframes"
	(cd "out/$n" && MAX=600 timeout 300 ../emu "$T/../card/HOMEBREW/LEVEL9.BIN" "$T/../card/HOMEBREW/LEVEL9.BIG" "$@" <"$T/play/$n.txt" >log 2>&1)
	python3 "$C/homebrew/gwbasic/tests/view.py" "out/$n/eframes" "out/$n/sheet.png" 0 9 2>/dev/null
}
ok() {   # name, then lines that must be in the log
	n=$1; shift; l=out/$n/log; bad=
	for w; do grep -qF -- "$w" $l || bad="$bad [$w]"; done
	grep -q "RAM changed: 0,.*interrupts on" $l && grep -q "returned -2" $l || bad="$bad [did not end well]"
	if [ "$bad" ]; then echo "FAIL $n:$bad"; else echo "ok   $n"; fi
}
G=$T/out/TESTGAME.DAT
printf 'turns\r\nxyzzy\r\nturns\r\n' >out/SCRIPT.TXT
head -c 3000 "$C/README.md" >out/JUNK.DAT
L=$T/out/LEVEL9; mkdir -p "$L/ONE" "$L/TWO" "$L/EMPTY"           # one game file, two parts, none
cp "$G" "$L/ONE/GAMEDATA.DAT"; cp "$G" "$L/TWO/PART1.DAT"; cp "$G" "$L/TWO/PART2.DAT"; cp out/SCRIPT.TXT "$L/ONE"; cp out/SCRIPT.TXT "$L/EMPTY"
play folders "$KM" "$L/TWO/PART2.DAT" "$L/ONE/SCRIPT.TXT" "$L/ONE/GAMEDATA.DAT" "$G" "$L/TWO/PART1.DAT" "$L/EMPTY/SCRIPT.TXT" &
CARD=$(mktemp -d); trap 'rm -rf "$CARD"' EXIT              # makecard.py wants a place outside the repository
python3 pictures.py zip "$G" out/level9.zip && ../makecard.py "$CARD" out/level9.zip >out/makecard.txt || echo "FAIL makecard.py"
play pictures "$KM" "$CARD"/LEVEL9/SNOWBALL/* &
play text "$KM" "$G" & play save "$KM" "$G" & play leave "$KM" "$G" & play nomap "$G" & play files "$KM" "$G" "$T/out/JUNK.DAT" "$T/out/SCRIPT.TXT" & wait
ok text "Type a command." "I do not know that word." "Turns so far: 2." "[MORE]" "sentence 30 of a long" "You pressed character 65."
ok save "Game saved." "Turns so far: 5." "Game restored." "card: TESTGAME.SAV 4880" "card: SECOND.SAV 4880" "Replace the older saved game?"
ok leave "Leave this game?" "Game Terminated" "Turns so far: 2."
ok nomap
ok files "JUNK.DAT" "Unable to locate valid Level 9 game" "Turns so far: 3."
ok folders "There is no game file in this folder." "(Enter = GAMEDATA)" "create ONE\\SAVE.TMP" "Game restored." "Turns so far: 4." \
	"(Enter = PART2)" "card: ONE\\GAMEDATA.SAV 4880" "card: TWO\\PART2.SAV 4880"
grep -q "card: .*TMP" out/folders/log && echo "FAIL folders: SAVE.TMP was left"
ok pictures "#PICTURE 502" "sentence 30 of a long" "SNOWBALL"
python3 pictures.py check out/pictures/eframes
