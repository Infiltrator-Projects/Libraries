#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Execute original provider fixtures through the stable ABI in native C++17.
set -euo pipefail
cd "$(dirname "$0")/../.."
library=$(realpath "${1:?Shared object required}")
audit=${2:-}
. common/tools/temporal-metadata.sh
bash common/tools/check-temporal-inputs.sh
mkdir -p build
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -Icommon/include \
  -o build/provider-check common/calendar-tools/provider_check.cpp -ldl
cases=(tests/reference-cases.json tests/accuracy-cases.json)
if [[ $audit == --authorities ]]; then cases=(tests/authority-cases.json); fi
. common/tools/temporal-fixtures.sh
check_vectors "$library" "${cases[@]}"
