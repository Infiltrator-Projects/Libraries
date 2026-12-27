# SPDX-License-Identifier: GPL-3.0-or-later
# Recreate the exact qualification record from this checkout and both files.
# Only trusted checkout fields supply filenames or release arguments.
. common/tools/temporal-metadata.sh
commit=${GITHUB_SHA:?}
version=$(<VERSION)
slug=${repository,,}
[[ ${GITHUB_REPOSITORY##*/} == "$repository" && $version =~ ^[0-9]+[.][0-9]+[.][0-9]+$ ]] || exit 1
expected_deb="infiltrator-${slug}_${version}_amd64.deb"
expected_run="${slug}-${version}-native-installer.run"
assets=("$expected_run" "$expected_deb")
if [[ $expected_deb < $expected_run ]]; then assets=("$expected_deb" "$expected_run"); fi
for file in "${assets[@]}"; do [[ -f "release/$file" && ! -L "release/$file" ]] || exit 1; done
bash common/tools/temporal-contract.sh release | cmp - "$contract" || {
  echo 'Release identity or qualified bytes changed' >&2
  exit 1
}
