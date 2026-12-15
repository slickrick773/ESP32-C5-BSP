#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
#
# Scan a directory for content that must never be published from this
# repository: personal paths, email addresses, whole board addresses, positions
# and attribution notices.
#
#   tools/release/scan_content.sh DIR
#
# The release check runs it over the unpacked package, and CI runs it over a
# clean export of every pushed commit, so a slip is refused the day it is
# committed and not at the next release. It refuses any whole board address,
# real or made up: a test that needs one builds it from pieces.
#
# Third-party licence texts kept beside vendored code (files named LICENSE-*)
# are not scanned: they are not ours to reword. The repository's own LICENSE is.
#
# Every kind of hit is reported; the exit status is 1 if there was any.
set -euo pipefail

DIR="${1:?usage: scan_content.sh DIR}"
[[ -d "$DIR" ]] || { echo "CHECK FAILED: not a directory: $DIR" >&2; exit 1; }
DIR="$(cd "$DIR" && pwd)"

failed=0
scan() {  # scan "label" 'extended-regex'
  local hits
  hits="$(grep -rIilE --exclude='LICENSE-*' -- "$2" "$DIR" || true)"
  [[ -z "$hits" ]] && return 0
  echo "CHECK FAILED: $1 found in: $(echo "$hits" | sed "s|$DIR/||" | head -5 | tr '\n' ' ')" >&2
  failed=1
}
# (Written with bracketed letters so this file does not itself match: CI scans
#  every tracked file, this one included.)
scan "home-directory path"      '/[U]sers/[a-z]|/[h]ome/[a-z]+/|C:\\[U]sers\\'
scan "email address"            '[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[a-z]{2,}'
scan "full MAC address"         '([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}'
scan "GPS position (decimal)"   '-?[0-9]{1,3}\.[0-9]{4,}[[:space:]]*,[[:space:]]*-?[0-9]{1,3}\.[0-9]{4,}'
scan "GPS position (NMEA)"      '[0-9]{4,5}\.[0-9]{3,},[NSEW]'
scan "attribution trailer"      'co-[a]uthored-by|signed-[o]ff-by'
scan "generated-by notice"      '[g]enerated (with|by) '

exit "$failed"
