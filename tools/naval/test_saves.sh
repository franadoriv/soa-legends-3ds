#!/bin/bash
# The test of the reader of saved games: builds port/host/naval_saves.c with tools/naval/saves_test.c and runs its cases,
# then shows the saved games of the memory card images given, which are only read. Linux (or WSL) with clang.
#
#   tools/naval/test_saves.sh [CARD...]
#
# 32 bits, as the port is; with the address and undefined-behaviour sanitizers where they exist for it.
set -u
cards=()
for card in "$@"; do cards+=("$(realpath "$card")"); done
cd "$(dirname "$0")/../.."
clang=${CLANG:-$(command -v clang-18 || command -v clang)}
folder=$(mktemp -d)
trap 'rm -rf "$folder"' EXIT
flags="-std=gnu99 -Wall -Wextra -g -O1 -fno-omit-frame-pointer -Iport/host"
sources="port/host/naval_saves.c port/host/naval_ships.c port/host/naval_gear.c tools/naval/saves_test.c"
built=
for way in "-m32 -fsanitize=address,undefined -fno-sanitize-recover=all" "-fsanitize=address,undefined \
-fno-sanitize-recover=all" "-m32" ""; do
    if "$clang" $flags $way $sources -o "$folder/saves_test" 2> "$folder/build.txt"; then
        built="$clang $way"
        break
    fi
    grep -E "warning:|error:" "$folder/build.txt" | grep "\.c:" && exit 1 # the source's fault, not the machine's
done
[ -n "$built" ] || { cat "$folder/build.txt"; exit 1; }
cat "$folder/build.txt"
echo "built with: $built"
"$folder/saves_test" || exit 1
[ ${#cards[@]} -eq 0 ] || "$folder/saves_test" "${cards[@]}"
