#!/usr/bin/env bash

# El instalador copia la configuración de fábrica si falta, conserva la del usuario si así lo eligió y, al
# reemplazar, deja una copia fechada. Los comentarios quedan solo en el idioma elegido.
set -euo pipefail

installer=${1:?install.sh}
factory=${2:?packaging/defaults}

fail() {
  printf '%s\n' "install_place_test: FAIL: $*" >&2
  exit 1
}

work_dir=$(mktemp -d)
trap 'rm -rf "$work_dir"' EXIT

t() { printf '%s' "$2"; }
eval "$(sed -n '/^backup() {/,/^}/p;/^place() {/,/^}/p;/^localize() {/,/^}/p' "$installer")"
STAMP=test
ES=false

printf 'fábrica\n' >"$work_dir/src"
CONFIG_ACTION=keep
place "$work_dir/src" "$work_dir/new/dest" >/dev/null
[[ $(cat "$work_dir/new/dest") == fábrica ]] || fail "no copió lo que faltaba"

printf 'mía\n' >"$work_dir/mine"
place "$work_dir/src" "$work_dir/mine" >/dev/null
[[ $(cat "$work_dir/mine") == mía ]] || fail "keep pisó la configuración propia"

CONFIG_ACTION=replace
place "$work_dir/src" "$work_dir/mine" >/dev/null
[[ $(cat "$work_dir/mine") == fábrica ]] || fail "replace no copió la de fábrica"
[[ $(cat "$work_dir/mine.bak-test") == mía ]] || fail "replace no dejó la copia de seguridad"

# Toda la configuración de fábrica, en cada idioma: sin marcas, sin el otro idioma y sin perder código.
for lang in en es; do
  [[ $lang == es ]] && ES=true || ES=false
  place "$factory" "$work_dir/$lang" >/dev/null
  if grep -rnE '(--|//|#)\[(es|en)\]' "$work_dir/$lang"; then fail "quedaron marcas de idioma ($lang)"; fi
  code() { (cd "$1" && grep -rvhE '^[[:space:]]*(--|//|#)' . | sort); }
  [[ $(code "$factory") == "$(code "$work_dir/$lang")" ]] || fail "la selección de idioma cambió código ($lang)"
done
grep -q '^-- Cursor. Managed by OKARU' "$work_dir/en/hypr/oka/cursor.lua" || fail "cursor.lua no quedó en inglés"
grep -q '^-- Cursor. Administrado por OKARU' "$work_dir/es/hypr/oka/cursor.lua" || fail "cursor.lua no quedó en español"
# Cada comentario español tiene su par en inglés.
for f in $(grep -rlE '(--|//|#)\[(es|en)\]' "$factory"); do
  [[ $(grep -cE '^[[:space:]]*(--|//|#)\[es\]' "$f") == $(grep -cE '^[[:space:]]*(--|//|#)\[en\]' "$f") ]] || fail "comentarios sin par en $f"
done
echo "install_place_test: OK"
