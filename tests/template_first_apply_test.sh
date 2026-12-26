#!/usr/bin/env bash

# En un sistema limpio (sin configs previas) las plantillas GTK, btop y cava se aplican a la primera y sin errores.
set -euo pipefail

templates=${1:?assets/templates}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  printf '%s\n' "template_first_apply_test: FAIL: $*" >&2
  exit 1
}

export HOME="$tmp" XDG_CONFIG_HOME="$tmp/config" XDG_DATA_HOME="$tmp/data" XDG_DATA_DIRS=""
mkdir -p "$tmp/bin" "$XDG_DATA_HOME/themes/adw-gtk3" "$XDG_CONFIG_HOME"/{gtk-3.0,btop,cava}
# gsettings falso: anota lo que se escribe. pgrep falso: no toca los programas abiertos de quien corre la prueba.
printf '#!/bin/sh\n[ "$1" = list-schemas ] && echo org.gnome.desktop.interface\n[ "$1" = set ] && echo "$4" >"$HOME/gtk-theme"\nexit 0\n' >"$tmp/bin/gsettings"
printf '#!/bin/sh\nexit 1\n' >"$tmp/bin/pgrep"
printf '#!/bin/sh\n' | tee "$tmp/bin/btop" >"$tmp/bin/cava"
chmod +x "$tmp/bin/"*
export PATH="$tmp/bin:$PATH"

# gtk3 corre antes de que exista el CSS de gtk4.
echo x >"$XDG_CONFIG_HOME/gtk-3.0/okaru.css"
bash "$templates/gtk/apply.sh" light >/dev/null || fail "gtk3 sin gtk4"
grep -q '@import url("okaru.css")' "$XDG_CONFIG_HOME/gtk-3.0/gtk.css" || fail "gtk3 sin import"
[[ ! -e $XDG_CONFIG_HOME/gtk-4.0/gtk.css ]] || fail "gtk4 importado sin CSS"
[[ $(cat "$tmp/gtk-theme") == adw-gtk3 ]] || fail "tema GTK sin elegir"
echo x >"$XDG_CONFIG_HOME/gtk-4.0/okaru.css"
bash "$templates/gtk/apply.sh" light >/dev/null || fail "gtk4"
grep -q '@import url("okaru.css")' "$XDG_CONFIG_HOME/gtk-4.0/gtk.css" || fail "gtk4 sin import"

bash "$templates/btop/apply.sh" || fail btop
grep -qx 'color_theme = "okaru"' "$XDG_CONFIG_HOME/btop/btop.conf" || fail "btop sin tema"
bash "$templates/cava/apply.sh" || fail cava
grep -qx 'theme = "okaru"' "$XDG_CONFIG_HOME/cava/config" || fail "cava sin tema"

echo "template_first_apply_test: OK"
