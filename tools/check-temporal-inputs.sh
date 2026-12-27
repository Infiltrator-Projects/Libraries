#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# A source edit must not leave stale documentation or silently drop a fixture.
set -euo pipefail
cd "$(dirname "$0")/../.."
shopt -s nullglob
files=(Makefile SOURCE-MANIFEST.json docs/GUIDE.json docs/GUIDE.pdf)
for input in tests/*-cases.json; do files+=("$input" "$input.args"); done
[[ -s docs/RELEASE.sha256 && -f docs/GUIDE.pdf && ! -L docs/GUIDE.pdf &&
   $(head -c 5 docs/GUIDE.pdf) == '%PDF-' ]] || exit 1
sha256sum -- "${files[@]}" | cmp - docs/RELEASE.sha256 || {
  echo 'Stale build inputs. Refresh with common/tools/prepare-temporal-release.py on the release machine.' >&2
  exit 1
}
