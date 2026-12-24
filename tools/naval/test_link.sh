#!/bin/bash
# The test of the link between two captains: builds port/host/naval_link.c with tools/naval/link_test.c and runs its
# cases, all at the same time. Linux (or WSL) with clang and Python 3.
#
#   tools/naval/test_link.sh [CASE...]        NAVAL_TEST_LOG=1: also what each link says of itself
#   NAVAL_TEST_RELAY=FILE.py: another relay than relay.py (worker/local.py, the one for Cloudflare)
#
# 32 bits, as the port is; with the address and undefined-behaviour sanitizers where they exist for it.
set -u
cd "$(dirname "$0")/../.."
clang=${CLANG:-$(command -v clang-18 || command -v clang)}
folder=$(mktemp -d)
trap 'rm -rf "$folder"' EXIT
flags="-std=gnu99 -Wall -Wextra -g -O1 -fno-omit-frame-pointer -DNAVAL_LINK_TEST -Iport/host"
sources="port/host/naval_link.c tools/naval/link_test.c"
built=
for way in "-m32 -fsanitize=address,undefined -fno-sanitize-recover=all" "-fsanitize=address,undefined \
-fno-sanitize-recover=all" "-m32" ""; do
    if "$clang" $flags $way $sources -o "$folder/link_test" -lpthread 2> "$folder/build.txt"; then
        built="$clang $way"
        break
    fi
    grep -E "warning:|error:" "$folder/build.txt" | grep "\.c:" && exit 1 # the source's fault, not the machine's
done
[ -n "$built" ] || { cat "$folder/build.txt"; exit 1; }
cat "$folder/build.txt"
echo "built with: $built"

names=("$@")
[ ${#names[@]} -gt 0 ] || mapfile -t names < <("$folder/link_test")
begin=$SECONDS
for name in "${names[@]}"; do
    (
        start=$(date +%s%N)
        timeout -k 2 55 "$folder/link_test" "$name" "${NAVAL_TEST_RELAY:-tools/naval/relay.py}" > "$folder/$name.txt" 2>&1
        echo "$? $((($(date +%s%N) - start) / 1000000))" > "$folder/$name.end"
    ) &
done
wait
failed=0
for name in "${names[@]}"; do
    read -r status time < "$folder/$name.end"
    if [ "$status" = 0 ]; then
        echo "ok      $name (${time} ms)"
    else
        echo "FAILED  $name (${time} ms, status $status)"
        failed=$((failed + 1))
    fi
    cat "$folder/$name.txt"
done
echo "$((${#names[@]} - failed)) of ${#names[@]} cases passed in $((SECONDS - begin)) s"
[ "$failed" = 0 ]
