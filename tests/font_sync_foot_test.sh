#!/usr/bin/env bash

# font-sync.sh must rewrite only foot's [main] font, keep its size and leave [csd] alone.

set -euo pipefail

script=$1

fail() {
  printf '%s\n' "font_sync_foot_test: FAIL: $*" >&2
  exit 1
}

work_dir=$(mktemp -d)
trap 'rm -rf "$work_dir"' EXIT
# gsettings is global even with a private XDG_CONFIG_HOME: stub it out.
mkdir -p "$work_dir/bin" "$work_dir/config/foot"
printf '#!/bin/sh\nexit 0\n' >"$work_dir/bin/gsettings"
chmod +x "$work_dir/bin/gsettings"
ini="$work_dir/config/foot/foot.ini"
run() { PATH="$work_dir/bin:$PATH" XDG_CONFIG_HOME="$work_dir/config" bash "$script" "DejaVu Sans Mono" 400; }

# Replaces the font, keeps the size and the [csd] font.
printf '[main]\nfont=Old Font:size=14\npad=12x12\n\n[csd]\nfont=Title Font:size=9\n' >"$ini"
run
grep -qx 'font=DejaVu Sans Mono:style=[^:]*:size=14' "$ini" || fail "main font not replaced: $(cat "$ini")"
[[ $(grep -c '^font=' "$ini") == 2 ]] || fail "expected two font lines: $(cat "$ini")"
grep -qx 'font=Title Font:size=9' "$ini" || fail "csd font changed"
grep -qx 'pad=12x12' "$ini" || fail "other keys lost"

# Adds [main] when the keys have no section header; default size 12.
printf 'pad=4x4\n' >"$ini"
run
[[ $(head -1 "$ini") == '[main]' ]] || fail "no [main] header added"
grep -qx 'font=DejaVu Sans Mono:style=[^:]*:size=12' "$ini" || fail "default size not used: $(cat "$ini")"

# No foot.ini: nothing is created.
rm -f "$ini"
run
[[ ! -e $ini ]] || fail "created foot.ini"

echo "font_sync_foot_test: OK"
