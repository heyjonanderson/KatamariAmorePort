#!/bin/bash
# Bump ?v= in the html pages for every script or style changed since a commit: tests/bumpcheck.sh <commit> (default HEAD)
cd "$(dirname "$0")/.."; base=${1:-HEAD}
for f in $(git diff --name-only "$base" -- '*.js' '*.css' | grep -v /); do
  for h in game.html menu.html viewer.html import.html import_worker.js; do
    old=$(git show "$base:$h" | grep -o "\b$f?v=[0-9]*" | head -1); new=$(grep -o "\b$f?v=[0-9]*" $h | head -1)
    [ -n "$new" ] && [ "$old" = "$new" ] && n=$(( ${new##*=} + 1 )) && sed -i "s/\b$f?v=[0-9]*/$f?v=$n/" $h && echo "$h $f $n"
  done
done; exit 0
