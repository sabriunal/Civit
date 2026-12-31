#!/bin/sh
# Fails if a translation lacks a string of the sources.
set -e
cd "$1"
pot=$(mktemp)
trap 'rm -f "$pot"' EXIT
xgettext --files-from=po/POTFILES --from-code=UTF-8 --keyword=_ -o "$pot"
for lang in $(cat po/LINGUAS); do
    msgcmp "po/$lang.po" "$pot"
done
