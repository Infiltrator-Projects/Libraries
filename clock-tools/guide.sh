#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copy the reviewed PDF from the exact pinned provider revision.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
bash "$root/common/tools/check-temporal-inputs.sh"
install -D -m 0644 "$root/docs/GUIDE.pdf" "${1:?PDF destination required}"
