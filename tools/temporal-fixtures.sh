# SPDX-License-Identifier: GPL-3.0-or-later
# Run every record. Keep embedded newlines, empty strings and null fields intact.
check_vectors() {
  local library=$1 file vector fields count=0 group expected record
  shift
  for file in "$@"; do
    [[ -e $file || -e $file.args ]] || continue
    [[ -s $file && -s $file.args ]] || { echo "Incomplete fixture: $file" >&2; return 1; }
    group=0
    {
      read -r expected
      [[ $expected =~ ^[0-9]+$ ]] || return 1
      while IFS= read -r record; do
        [[ -n $record ]] || return 1
        mapfile -d '' -t fields < <(printf '%s' "$record" | base64 -d)
        ((${#fields[@]} > 0)) || return 1
        LANGUAGE=en_US LC_ALL=C.UTF-8 build/provider-check "$library" "$id" "$name" "${fields[@]}"
        ((group+=1))
      done
    } < "$file.args"
    ((group==expected)) || { echo "Wrong fixture count: $file" >&2; return 1; }
    ((count+=group))
  done
  printf '%s: %d native fixture checks passed\n' "$id" "$count"
}
