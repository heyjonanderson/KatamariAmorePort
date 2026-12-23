#!/bin/sh
# Builds the test tools: sh native/build.sh OUTDIR
cd "$(dirname "$0")" || exit 1
gcc -std=c99 -O2 -ffp-contract=off -Wall -D_POSIX_C_SOURCE=200809L -o "$1/shot" shot.c kdraw.c kplay.c kfiles.c kextra.c kpac.c sim/ksim.c -lEGL -lGLESv2 -lm
