#!/bin/bash
# Starts a finished build: the import screen without data, then three stages from the project folder, compared with pictures.json. bash native/desktop_check.sh <program> [--write]
P="$1"; R="$(cd "$(dirname "$0")/.." && pwd)"; T="$(mktemp -d)"; X=""; PY=python3; [ "$(uname)" = Linux ] && X="xvfb-run -a"
case "$(uname)" in MINGW*|MSYS*) R="$(cygpath -m "$R")"; T="$(cygpath -m "$T")"; PY=python; export MSYS_NO_PATHCONV=1 MSYS2_ARG_CONV_EXCL='*' MSYS2_ENV_CONV_EXCL='*'; export APPDATA="$(cygpath -w "$T")";; esac   # a file name goes to the program as it is
KSHOT="$T/import.rgba" KSAVE="$T/a.sv" XDG_DATA_HOME="$T/none" $X "$P" || exit 1
A="import=$T/import.rgba"; printf 'lang 0\n' > "$T/b.sv"
for s in "S001 1" "S004 1" "S014 0"; do set -- $s; KSCRIPT="100:shot=$T/$1.rgba 110:quit" KSAVE="$T/b.sv" $X "$P" "$R" $1 $2 || exit 1; A="$A $1=$T/$1.rgba"; done
$PY "$R/native/picture_check.py" $WRITE $A
