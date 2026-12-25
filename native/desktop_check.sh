#!/bin/bash
# Starts a finished build: the import screen without data, then three stages from the project folder, compared with pictures.json. bash native/desktop_check.sh <program> [--write]
P="$1"; R="$(cd "$(dirname "$0")/.." && pwd)"; T="$(mktemp -d)"; X=""; [ "$(uname)" = Linux ] && X="xvfb-run -a"
KSHOT="$T/import.rgba" KSAVE="$T/a.sv" XDG_DATA_HOME="$T/none" $X "$P" || exit 1
A="import=$T/import.rgba"; printf 'lang 0\n' > "$T/b.sv"
for s in "S001 1" "S004 1" "S014 0"; do set -- $s; KSCRIPT="100:shot=$T/$1.rgba 110:quit" KSAVE="$T/b.sv" $X "$P" "$R" $1 $2 || exit 1; A="$A $1=$T/$1.rgba"; done
python3 "$R/native/picture_check.py" $WRITE $A
