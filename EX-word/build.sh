#!/bin/sh
# Builds LEVEL9.BIN (the loader) and LEVEL9.BIG (the interpreter) in card/HOMEBREW/.
# Needs gcc-sh-elf, binutils-sh-elf, libnewlib-sh-elf-dev and python3, and a copy of https://github.com/BrettHallen/Casio_Ex-word
# for the screen, card and loader code that all EX-word programs share: next to this repository, or where CASIO says.
set -e
cd "$(dirname "$0")"
H=${CASIO:-../../Casio_Ex-word}/homebrew
[ -f "$H/big/big.h" ] || { echo "No Casio_Ex-word at $H. Set CASIO to its folder."; exit 1; }
OUT=card/HOMEBREW; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
mkdir -p $OUT card/LEVEL9
I="-I. -I$H/sdload -I$H/big -I$H/keymap"
F="-mb -m4a-nofpu -mdiv=call-div1 -O2 -std=gnu17 -ffunction-sections -fdata-sections -fsigned-char -DNO_SCAN_GRAPHICS -DPICTURE_FILES"
sh-elf-gcc $F -w -c ../level9.c -o "$T/level9.o"
for f in exword ex_term ex_card ex_pic; do sh-elf-gcc $F -Wall -Wextra -Wno-unused-function -Wno-attributes $I -c $f.c -o "$T/$f.o"; done
sh-elf-gcc $F -nostartfiles -T "$H/big/big.ld" -Wl,--gc-sections,-u,_big_main,--no-warn-rwx-segments,--defsym=__big_stack=0x40000 \
	"$H/big/bighdr.S" "$T"/*.o "$H/sdload/sys.S" "$H/explr/sysseek.S" -lm -lc -lgcc -o "$T/level9.elf"
[ "$MAP" ] && sh-elf-nm -n "$T/level9.elf" > "$MAP"
sh-elf-objcopy -O binary "$T/level9.elf" "$T/level9.raw"
python3 "$H/big/mkbig.py" "$T/level9.raw" $OUT/LEVEL9.BIG
L="-mb -m4a-nofpu -mdiv=call-div1 -mrenesas -Os -fno-tree-loop-distribute-patterns -ffreestanding -fno-builtin -nostdlib -Wall -Wextra -Wno-unused-function -I$H/sdload"
sh-elf-gcc $L -DNAME='"LEVEL9"' -T "$H/sdload/sdboot.ld" "$H/big/bigload.c" "$H/big/run.S" "$H/sdload/sys.S" -lgcc -o "$T/loader.elf"
sh-elf-objcopy -O binary "$T/loader.elf" $OUT/LEVEL9.BIN
ls -l $OUT/LEVEL9.BIN
