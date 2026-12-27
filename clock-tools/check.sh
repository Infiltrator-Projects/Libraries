#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
cd "$(dirname "$0")/../.."
lib=$(realpath "${1:?library required}")
authorities=${2:-}
. common/tools/temporal-metadata.sh
testbin=build/provider-check
bash common/tools/check-temporal-inputs.sh
mkdir -p build
${CC:-cc} -std=c11 -Wall -Wextra -Wpedantic -Werror -Icommon/include -o "$testbin" common/clock-tools/provider_check.c -ldl
files=(tests/reference-cases.json tests/accuracy-cases.json)
if [[ $authorities == --authorities ]]; then files=(tests/authority-cases.json); fi
. common/tools/temporal-fixtures.sh
check_vectors "$lib" "${files[@]}"
