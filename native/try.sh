#!/bin/bash
P="$1"; T=$(mktemp -d); printf 'lang 0\n' > $T/s; for k in x c n m b f; do KT=$k KSCRIPT="100:shot=$T/$k.rgba 110:quit" KSAVE=$T/s $2 "$P" "$PWD" S001 1; echo "TRY $k"; python3 -c "
import sys; sys.argv=['x']
src=open('native/picture_check.py').read().split('args = [a for')[0]; __file__='native/picture_check.py'; exec(src); small('$T/$k.rgba')"; done
