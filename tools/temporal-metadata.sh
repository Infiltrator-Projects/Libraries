# SPDX-License-Identifier: GPL-3.0-or-later
# Read only literal assignments. Never evaluate metadata as shell expressions.
temporal_metadata() {
  local line dep
  local -A seen=()
  local field value
  while IFS= read -r line; do
    [[ $line =~ ^(RESOURCE_NAME|PROVIDER_REPOSITORY|DEPENDENCIES)[[:space:]]*:=[[:space:]]*(.*)$ ]] || continue
    field=${BASH_REMATCH[1]}; value=${BASH_REMATCH[2]}
    [[ ! ${seen[$field]+found} ]] || return 1
    seen[$field]=1
    case "$field" in
      RESOURCE_NAME) name=$value;;
      PROVIDER_REPOSITORY) repository=$value;;
      DEPENDENCIES) read -ra build_deps <<<"$value";;
    esac
  done < Makefile
  [[ ${#seen[@]} == 3 && $repository =~ ^(Calendar|Clock)-[A-Za-z0-9-]+$ &&
     $name =~ ^[A-Za-z0-9][A-Za-z0-9\ -]*$ ]] || return 1
  id=${repository#*-}; id=${id,,}
  for dep in "${build_deps[@]}"; do
    case "$dep" in glib-2.0|icu-i18n) ;; *) echo "Unsupported build requirement: $dep" >&2; return 1;; esac
  done
}
requires() { local entry; for entry in "${build_deps[@]}"; do [[ $entry != "$1" ]] || return 0; done; return 1; }
temporal_metadata || { echo 'Invalid provider Makefile metadata' >&2; exit 1; }
