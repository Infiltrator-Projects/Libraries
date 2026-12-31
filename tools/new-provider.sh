#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Generate one standalone starter. No network access or modifications to Common.
set -euo pipefail
export LC_ALL=C
if (( $# != 3 )); then
    echo "Usage: $0 FAMILY LOWERCASE-ID NEW-DIRECTORY" >&2
    echo "Families: filesystem clock calendar image video audio container archive compression document" >&2
    exit 2
fi
family=$1
slug=$2
dest=$3
root=$(cd -- "$(dirname -- "$0")/.." && pwd -P)
templates=$root/provider-templates
case "$family" in
    filesystem) headers=(filesystem_module_v2) ;;
    clock|calendar)
        headers=(temporal temporal_resource temporal_runtime)
        if [[ $family == clock ]]; then
            headers+=(temporal_clock_resource)
        else
            headers+=(temporal_calendar)
        fi ;;
    image|video|audio|container|archive|compression|document)
        headers=(datatype_v1 datatype_contract_v1) ;;
    *) echo "Unrecognised provider family" >&2; exit 2 ;;
esac
id="sample-$family-$slug"
if [[ ! $slug =~ ^[a-z0-9]+(-[a-z0-9]+)*$ || ${#id} -gt 63 ]]; then
    echo "Use lowercase letters, digits and single hyphens. Sample IDs allow 63 characters in total." >&2
    exit 2
fi
[[ -n $dest && ! -e $dest && ! -L $dest ]] || { echo "Choose a new directory" >&2; exit 2; }
# Publish a complete tree in a single rename. Never merge with an existing project.
parent=$(dirname -- "$dest")
[[ -d $parent ]] || { echo "The parent directory must already exist" >&2; exit 2; }
stage=$(mktemp -d -- "$parent/.provider.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
mkdir -- "$stage/include" "$stage/include/infiltratr" "$stage/tests"
for h in "${headers[@]}"; do
    cp -- "$root/include/infiltratr/$h.h" "$stage/include/infiltratr/"
done
cp -- "$root/LICENSE" "$templates/Makefile" "$stage/"
cp -- "$templates/$family.cpp" "$stage/provider.cpp"
cp -- "$templates/verify/host.hpp" "$stage/tests/"
cp -- "$templates/verify/$family.cpp" "$stage/tests/check.cpp"
case "$family" in
    clock|calendar|filesystem) ;;
    *) cp -- "$templates/datatype.hpp" "$stage/"
       cp -- "$templates/verify/data.hpp" "$stage/tests/" ;;
esac
cat >"$stage/identity.hpp" <<EOF
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#define PROVIDER_EXPORT extern "C" __attribute__((visibility("default")))
#define SAMPLE_ID "$id"
#define SAMPLE_LABEL "Sample $family ($slug)"
EOF
printf '%s\n' "$id" >"$stage/MODULE"
printf '0.0.1\n' >"$stage/VERSION"
printf '/build/\n' >"$stage/.gitignore"
sed -e "s/@ID@/$id/g" -e "s/@FAMILY@/$family/g" "$templates/Starter.md" >"$stage/README.md"
(cd -- "$stage" && sha256sum include/infiltratr/*.h > CONTRACT.sha256)
mv -nT -- "$stage" "$dest"
[[ ! -d $stage ]] || { echo "Destination appeared while generating" >&2; exit 1; }
trap - EXIT
printf 'Created %s starter in %s\n' "$family" "$dest"
