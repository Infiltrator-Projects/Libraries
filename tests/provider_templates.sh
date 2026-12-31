#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
export LC_ALL=C
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
host=$(realpath "$1")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
catalog="$work/installed"
input="$work/file.without-a-known-extension"
mkdir "$catalog"
before=$(sha256sum "$host")

# Compile the C host before calling this script. Keep one process across changes.
coproc CLIENT { "$host" "$catalog" "$input"; }
pid=$CLIENT_PID
reader=${CLIENT[0]}
writer=${CLIENT[1]}
read -r -t 15 response <&"$reader"
[[ $response == ready ]]
request() {
    printf '%s\n' "$1" >&"$writer"
    read -r -t 15 response <&"$reader"
    [[ $response == ok ]]
    printf 'Passed running host request %s\n' "$1"
}

# Choose the new format only after the already-built consumer reports ready.
slug="test-$$-$RANDOM"
printf 'sample-image-%s\nABCD' "$slug" >"$input"
request missing
for family in clock calendar filesystem image video audio container archive compression document; do
    dir="$work/$family"
    bash tools/new-provider.sh "$family" "$slug" "$dir"
    make --no-print-directory -s -C "$dir" check
    module="$dir/build/sample-$family-$slug.so"
    case "$family" in
        clock|calendar|filesystem) ;;
        image) image=$module ;;
        *) cp "$module" "$catalog/$family.so" ;;
    esac
done

"$host" "$work/clock/build/sample-clock-$slug.so" "$work/calendar/build/sample-calendar-$slug.so" \
    "$work/filesystem/build/sample-filesystem-$slug.so" "sample-filesystem-$slug"
# A bad file and unrelated modules do not mask a valid match.
printf 'unloadable' >"$catalog/bad.so"
cp "$work/calendar/build/sample-calendar-$slug.so" "$catalog/other.so"
ln -s "$image" "$catalog/link.so"
cp "$image" "$catalog/.hidden.so"
request missing
cp "$image" "$catalog/opaque.so"
request preview
cp "$image" "$catalog/duplicate.so"
request ambiguous
rm "$catalog/duplicate.so"
request preview
# Build a test vector independently of all providers. Each layer is probed by content.
{
    printf 'sample-compression-%s\n' "$slug"
    while IFS= read -r -N1 c; do printf '\001%s' "$c"; done < <(
        printf 'sample-archive-%s\nsample-image-%s\nABCD' "$slug" "$slug"
    )
} >"$input"
request layers
printf 'sample-image-%s\nABCD' "$slug" >"$input"
rm "$catalog/opaque.so"
request missing
exec {writer}>&-
wait "$pid"
[[ $(sha256sum "$host") == "$before" ]]
printf 'Passed installation, removal, ambiguity and composition without rebuilding or restarting the host\n'

# Generation must reject invalid identities and must never replace an existing project.
for value in 'bad/id' 'a--b' '-dash' 'two words' '$(false)' 'UPPER' ''; do
    if bash tools/new-provider.sh image "$value" "$work/not-created" 2>/dev/null; then exit 1; fi
done
[[ ! -e $work/not-created ]]
if bash tools/new-provider.sh unknown valid "$work/not-created" 2>/dev/null; then exit 1; fi
if bash tools/new-provider.sh clock second "$work/image" 2>/dev/null; then exit 1; fi
[[ $(cat "$work/image/MODULE") == "sample-image-$slug" ]]
printf 'Passed generator validation and existing-directory preservation\n'
