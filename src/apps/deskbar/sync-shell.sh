#!/bin/sh
# Takes over the shell themes' headers from hDesktop's shell/ folder (they are the same files in both programs).
from=${1:-$HOME/Dev/hDesktop}/shell
here=$(dirname "$0")/shell
[ -d "$from" ] || { echo "no $from"; exit 1; }
cp "$from"/*.h "$from"/decor_helper.cpp "$here"/
echo "taken over from $from"
