#!/usr/bin/env bash
# 郁 OKARU Linux Shell — instalador para Arch Linux y derivadas, sin compilar nada.
#
#   curl -fsSL https://raw.githubusercontent.com/MrAndyVF/okaru/main/install.sh | bash
#
# Asistente en la terminal (con gum): elige componentes, revisa los paquetes, instala desde el repositorio
# pacman [okaru] (paquetes firmados) y deja la configuración de fábrica del compositor elegido, Hyprland
# o Niri (nada personal).
set -euo pipefail

readonly REPO_URL="https://github.com/MrAndyVF/okaru/releases/download/repo"
readonly KEY_URL="https://raw.githubusercontent.com/MrAndyVF/okaru/main/packaging/keys/okaru.asc"
# Huella de la llave que firma los paquetes; debe coincidir con packaging/keys/okaru.asc.
readonly KEY_FPR="1043639C3CDC77859031AAADBDE4201B61FDE527"
readonly DEFAULTS_ROOT="/usr/share/okaru/defaults"
readonly COMMON_PACKAGES=(foot xdg-desktop-portal-gtk noto-fonts ttf-liberation 7zip ttf-jetbrains-mono-nerd fastfetch starship
  firefox localsend gpu-screen-recorder slurp # localsend viene de Chaotic-AUR; los dos últimos, para el widget Captura
  # base-devel: compilar del AUR y plugins de Hyprland. El resto, Neovim (LazyVim): buscador, git, analizadores de
  # sintaxis (se compilan con gcc) y servidores de Mason (npm, unzip).
  base-devel neovim lazygit tree-sitter-cli ripgrep fd gcc nodejs npm unzip
  # adw-gtk-theme: sin él, las apps GTK3 (y las Qt, que lo siguen) no toman la paleta.
  adw-gtk-theme btop capitaine-cursors gtk-update-icon-cache yay) # gtk-update-icon-cache lo usa papirus-folders
# Las dependencias opcionales de la shell y de sus apps, para tener la experiencia completa. Fuera a propósito:
# snapd (solo está en el AUR) y paru (hace lo mismo que yay).
readonly FULL_PACKAGES=(
  networkmanager upower ddcutil bluez bluez-utils power-profiles-daemon      # shell
  pacman-contrib flatpak                                                     # Actualizaciones
  kdeconnect sshfs android-tools                                             # Teléfono
  gvfs gvfs-mtp gvfs-smb gvfs-nfs gvfs-wsdd ffmpegthumbnailer libreoffice-fresh # Files
  yt-dlp cups)                                                               # Valandy y PDF
# Chaotic-AUR (https://aur.chaotic.cx): llave y paquetes de su llavero y lista de espejos.
readonly CHAOTIC_KEY="3056513887B78AEB"
readonly CHAOTIC_CDN="https://cdn-mirror.chaotic.cx/chaotic-aur"
# Variantes de español que ofrece el instalador (locale:país).
readonly ES_LOCALES=("es_ES:España" "es_MX:México" "es_CO:Colombia" "es_AR:Argentina" "es_CL:Chile" "es_PE:Perú"
  "es_VE:Venezuela" "es_EC:Ecuador" "es_US:Estados Unidos")
# Lo básico de cada compositor: sesión, portal de capturas/compartir pantalla y, en Niri, apps X11.
readonly HYPR_PACKAGES=(hyprland hyprpm uwsm xdg-desktop-portal-hyprland)
readonly NIRI_PACKAGES=(niri xdg-desktop-portal-gnome xwayland-satellite)
# Papirus sale de los repos oficiales de PapirusDevelopmentTeam. El programa papirus-folders se ejecuta, así que va
# fijado a una versión y a su suma de verificación.
readonly PAPIRUS_URL="https://github.com/PapirusDevelopmentTeam"
readonly PAPIRUS_FOLDERS_VERSION="1.14.0"
readonly PAPIRUS_FOLDERS_SHA256="b30a6848a00690302accffc050549218b0b114d3178b28bd3a16891817821b06"
# VAUR: el AUR con los paquetes analizados antes de publicarse (https://vaur.butterfly.so).
readonly VAUR_URL="https://vaur.butterfly.so"
# gum (la interfaz) se descarga a una carpeta temporal y se verifica; no queda instalado.
readonly GUM_VERSION="2.0.2"
readonly GUM_SHA256="d842e06d93dbed90af48cb8dd10698db6f22e331fc40346bb37bbc753109edc2"

# Idioma de los mensajes previos a la pantalla de idioma: español si el locale lo es, inglés si no.
LANG_TAG=${OKARU_LANG:-${LC_ALL:-${LC_MESSAGES:-${LANG:-}}}}
[[ $LANG_TAG == es* ]] && ES=true || ES=false
SYSTEM_LOCALE=""
# t "español" "english" — imprime el texto del idioma activo.
t() { if $ES; then printf '%s' "$1"; else printf '%s' "$2"; fi; }

# Paleta OKARU
readonly C_PRIMARY="#7095C8" C_MUTED="#9AA4B2" C_OK="#7FA8C4" C_ERR="#D9707A" C_TEXT="#E6E9EF"

readonly OPT_NIRI="Niri"

STAMP=$(date +%Y%m%d-%H%M%S)
LOG="${XDG_CACHE_HOME:-$HOME/.cache}/okaru/install-$STAMP.log"
TMP="" GUM="" KEEPALIVE=""
WANT_GREETER=false SWITCH_DM="" CONFIG_ACTION=keep
COMPOSITOR=hyprland

plain_die() { printf '\e[31;1merror:\e[0m %s\n' "$*" >&2; exit 1; }

cleanup() {
  [[ -n $KEEPALIVE ]] && kill "$KEEPALIVE" 2>/dev/null
  [[ -n $TMP ]] && rm -rf "$TMP"
  return 0
}
trap cleanup EXIT

checks() {
  [[ $EUID -ne 0 ]] || plain_die "$(t "ejecútalo como tu usuario (pedirá la contraseña cuando haga falta), no como root." "run it as your user (it asks for the password when needed), not as root.")"
  command -v pacman >/dev/null || plain_die "$(t "este instalador es para Arch Linux y derivadas (no se encontró pacman)." "this installer is for Arch Linux and derivatives (pacman not found).")"
  [[ $(uname -m) == x86_64 ]] || plain_die "$(t "los paquetes de OKARU solo existen para x86_64." "OKARU packages only exist for x86_64.")"
  { : </dev/tty; } 2>/dev/null || plain_die "$(t "se necesita una terminal interactiva." "an interactive terminal is required.")"
  command -v sudo >/dev/null || plain_die "$(t "se necesita sudo." "sudo is required.")"
}

bootstrap_gum() {
  printf '\e[2m%s\e[0m\n' "$(t "Preparando el instalador…" "Preparing the installer…")"
  TMP=$(mktemp -d)
  local tarball="$TMP/gum.tar.gz"
  curl -fsSL "https://github.com/charmbracelet/gum/releases/download/v${GUM_VERSION}/gum_${GUM_VERSION}_Linux_x86_64.tar.gz" \
    -o "$tarball" || plain_die "$(t "no se pudo descargar gum (¿hay conexión a internet?)." "could not download gum (is there an internet connection?).")"
  echo "$GUM_SHA256  $tarball" | sha256sum -c --status || plain_die "$(t "gum descargado no coincide con su suma de verificación." "the downloaded gum does not match its checksum.")"
  tar -xzf "$tarball" -C "$TMP"
  GUM=$(find "$TMP" -type f -name gum -perm -u+x | head -n1)
  [[ -n $GUM ]] || plain_die "$(t "no se encontró gum dentro del archivo descargado." "gum was not found inside the downloaded archive.")"
  mkdir -p "$(dirname "$LOG")"
  : >"$LOG"
}

# --- Piezas de interfaz ---------------------------------------------------------------------------------

title() { "$GUM" style --bold --foreground "$C_PRIMARY" --margin "1 0 0 0" "$1"; }
note() { "$GUM" style --foreground "$C_MUTED" "$@"; }
confirm() {
  "$GUM" confirm --prompt.foreground "$C_PRIMARY" --selected.background "$C_PRIMARY" --selected.foreground "#0B0D11" "$@"
}
ok() { printf '  %s %s\n' "$("$GUM" style --foreground "$C_OK" ✓)" "$1"; }

banner() {
  clear
  local kanji name
  # El kanji 郁 sale del SVG del logo (okaru-greeter/assets/okaru.svg) rasterizado a medios bloques.
  kanji=$("$GUM" style --foreground "$C_PRIMARY" --bold --padding "0 3 0 1" \
    '      ██       ▄▄▄▄▄▄▄' \
    '  ▄██████████▄██▀▀▀███' \
    '     ██       ██   ██' \
    '   ▄█████████ ██  ██' \
    '  ▄███     ██ ██  ██' \
    '  ▀▀█████████ ██   ▀█▄' \
    '    ██▄▄▄▄▄██ ██    ██' \
    '    ██▀▀▀▀▀██ ██  ▄▄██' \
    '    ██     ██ ██ ▀▀▀▀' \
    '    ██  ▀███▀ ██')
  name=$("$GUM" join --vertical \
    "$("$GUM" style --foreground "$C_TEXT" --bold \
      ' ██████╗ ██╗  ██╗ █████╗ ██████╗ ██╗   ██╗' \
      '██╔═══██╗██║ ██╔╝██╔══██╗██╔══██╗██║   ██║' \
      '██║   ██║█████╔╝ ███████║██████╔╝██║   ██║' \
      '██║   ██║██╔═██╗ ██╔══██║██╔══██╗██║   ██║' \
      '╚██████╔╝██║  ██╗██║  ██║██║  ██║╚██████╔╝' \
      ' ╚═════╝ ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝ ╚═════╝ ')" \
    "$("$GUM" style --foreground "$C_MUTED" --italic --margin "1 0 0 1" "OKARU Linux Shell — $(t instalador installer)")")
  "$GUM" join --horizontal --align center "$kanji" "$name"
}

# Pantalla de error con las últimas líneas del registro; termina el instalador.
fail() {
  title "$("$GUM" style --foreground "$C_ERR" "$(t "La instalación falló" "Installation failed")")"
  "$GUM" style --foreground "$C_ERR" "$1"
  if [[ -s $LOG ]]; then
    printf '\n'
    note "$(t "Últimas líneas del registro:" "Last lines of the log:")"
    tail -n 15 "$LOG" | sed 's/^/  /'
    note "" "$(t "Registro completo" "Full log"): $LOG"
  fi
  exit 1
}

# run_step "Título" comando… — corre el comando guardando su salida en el registro y muestra en vivo
# las últimas líneas bajo un indicador de progreso, como un asistente gráfico.
run_step() {
  local label=$1 start pid rc=0 i=0 drawn=0 cols line
  shift
  local frames=(⠋ ⠙ ⠹ ⠸ ⠼ ⠴ ⠦ ⠧ ⠇ ⠏)
  printf '\n== %s\n' "$label" >>"$LOG"
  start=$(wc -l <"$LOG")
  "$@" >>"$LOG" 2>&1 </dev/null &
  pid=$!
  cols=$(($(tput cols 2>/dev/null || echo 80) - 6))
  printf '\e[?25l'
  while kill -0 "$pid" 2>/dev/null; do
    ((drawn)) && printf '\e[%dA' "$drawn"
    printf '\e[J  \e[38;2;112;149;200m%s\e[0m %s\n' "${frames[i++ % ${#frames[@]}]}" "$label"
    drawn=1
    while IFS= read -r line; do
      printf '    \e[2m%s\e[0m\n' "${line:0:cols}"
      drawn=$((drawn + 1))
    done < <(tail -n +$((start + 1)) "$LOG" | tr '\r' '\n' | grep -v '^[[:space:]]*$' | tail -n 6)
    sleep 0.12
  done
  wait "$pid" || rc=$?
  ((drawn)) && printf '\e[%dA\e[J' "$drawn"
  printf '\e[?25h'
  if ((rc)); then
    printf '  %s %s\n' "$("$GUM" style --foreground "$C_ERR" ✗)" "$label"
    fail "$(t "Falló" "Failed"): $label ($(t código code) $rc)"
  fi
  ok "$label"
}

# --- Pantallas ------------------------------------------------------------------------------------------

# Textos que dependen del idioma elegido, incluidos los propios de gum, que solo trae inglés: se cambia su
# encabezado y, en español, se oculta su ayuda de teclas.
language_texts() {
  OPT_HYPR="Hyprland ($(t "con" "with") uwsm)"
  OPT_GREETER="OKARU Greeter ($(t "pantalla de inicio de sesión" "login screen"))"
  export GUM_CHOOSE_HEADER
  GUM_CHOOSE_HEADER=$(t "↑/↓ para moverte, Enter para confirmar" "↑/↓ to move, Enter to confirm")
  if $ES; then export GUM_CHOOSE_SHOW_HELP=false GUM_CONFIRM_SHOW_HELP=false GUM_INPUT_SHOW_HELP=false; fi
}

# Idioma del instalador y del sistema; en español, también el país (formato de fechas, números y moneda).
choose_language() {
  banner
  title "Idioma / Language"
  local picked
  picked=$("$GUM" choose --cursor.foreground "$C_PRIMARY" --selected.foreground "$C_PRIMARY" \
    --header "↑/↓ + Enter" --no-show-help "Español" "English") || exit 0
  if [[ $picked == English ]]; then
    ES=false
    SYSTEM_LOCALE="en_US.UTF-8"
    language_texts
    return 0
  fi
  ES=true
  language_texts
  title "País"
  note "Define el idioma y el formato de fechas, números y moneda del sistema."
  local entry countries=()
  for entry in "${ES_LOCALES[@]}"; do countries+=("${entry#*:}"); done
  picked=$("$GUM" choose --cursor.foreground "$C_PRIMARY" --selected.foreground "$C_PRIMARY" "${countries[@]}") || exit 0
  for entry in "${ES_LOCALES[@]}"; do
    [[ ${entry#*:} == "$picked" ]] && SYSTEM_LOCALE="${entry%%:*}.UTF-8"
  done
  return 0
}

welcome() {
  banner
  local distro
  distro=$(. /etc/os-release 2>/dev/null && echo "${PRETTY_NAME:-Linux}")
  printf '\n'
  "$GUM" style --border rounded --border-foreground "$C_PRIMARY" --padding "0 2" "$(t Sistema System): $distro / $(uname -m)"
  title "$(t "QUÉ OBTIENES" "WHAT YOU GET")"
  if $ES; then
    "$GUM" style --foreground "$C_TEXT" \
      "  • OKARU Shell: barra, panel de control, lanzador, notificaciones y ajustes" \
      "  • Hyprland (con uwsm) o Niri, foot como terminal y okaru-files como gestor de archivos" \
      "  • Firefox, LibreOffice, LocalSend, btop y el repositorio Chaotic-AUR" \
      "  • Iconos Papirus con el color de la paleta y cursores Capitaine" \
      "  • Teléfono, Bluetooth, impresión, red y todo lo que usan las apps de OKARU" \
      "  • yay con VAUR: paquetes del AUR analizados antes de publicarse" \
      "  • Tema, barra, reglas de ventana (Steam, Heroic, Faugus…) y atajos de OKARU" \
      "  • foot, Neovim (LazyVim), fastfetch y starship con el estilo de OKARU" \
      "  • El idioma que elegiste para todo el sistema ($SYSTEM_LOCALE)" \
      "  • Paquetes firmados desde el repositorio [okaru]: se actualizan con pacman -Syu"
  else
    "$GUM" style --foreground "$C_TEXT" \
      "  • OKARU Shell: bar, control center, launcher, notifications and settings" \
      "  • Hyprland (with uwsm) or Niri, foot as terminal and okaru-files as file manager" \
      "  • Firefox, LibreOffice, LocalSend, btop and the Chaotic-AUR repository" \
      "  • Papirus icons in the palette's color and Capitaine cursors" \
      "  • Phone, Bluetooth, printing, network and everything OKARU's apps use" \
      "  • yay with VAUR: AUR packages analysed before they are published" \
      "  • OKARU's theme, bar, window rules (Steam, Heroic, Faugus…) and shortcuts" \
      "  • foot, Neovim (LazyVim), fastfetch and starship in OKARU's style" \
      "  • The language you picked for the whole system ($SYSTEM_LOCALE)" \
      "  • Signed packages from the [okaru] repository: updated with pacman -Syu"
  fi
  printf '\n'
  confirm --affirmative "$(t Continuar Continue)" --negative "$(t Salir Quit)" "$(t "¿Empezamos?" "Shall we start?")" || exit 0
}

choose_compositor() {
  title "Compositor"
  note "$(t "OKARU funciona sobre los dos; cada uno se instala con lo básico para funcionar." "OKARU runs on both; each one is installed with the basics it needs.")"
  local picked
  picked=$("$GUM" choose --cursor.foreground "$C_PRIMARY" --selected.foreground "$C_PRIMARY" \
    "$OPT_HYPR" "$OPT_NIRI") || exit 0
  [[ $picked == "$OPT_NIRI" ]] && COMPOSITOR=niri
  return 0
}

# Carpeta de configuración del compositor elegido y su nombre para mostrar.
config_target() { echo "${XDG_CONFIG_HOME:-$HOME/.config}/$([[ $COMPOSITOR == niri ]] && echo niri || echo hypr)"; }
compositor_name() { [[ $COMPOSITOR == niri ]] && echo Niri || echo Hyprland; }
defaults_dir() { echo "$DEFAULTS_ROOT/$([[ $COMPOSITOR == niri ]] && echo niri || echo hypr)"; }

choose_components() {
  title "$(t Componentes Components)"
  note "$(t "Espacio marca o desmarca, Enter confirma." "Space toggles, Enter confirms.")"
  local picked
  picked=$("$GUM" choose --no-limit --cursor.foreground "$C_PRIMARY" --selected.foreground "$C_PRIMARY" \
    --selected "$OPT_GREETER" "$OPT_GREETER") || exit 0
  [[ $picked == *"$OPT_GREETER"* ]] && WANT_GREETER=true
  return 0
}

authenticate() {
  title "$(t "Permisos de administrador" "Administrator permissions")"
  if ! sudo -n true 2>/dev/null; then
    local tries pass
    for tries in 1 2 3; do
      pass=$("$GUM" input --password --placeholder "$(t "contraseña de $USER" "password for $USER")" --prompt "🔒 ") || exit 0
      printf '%s\n' "$pass" | sudo -S -p '' -v 2>/dev/null && break
      unset pass
      ((tries == 3)) && fail "$(t "No se pudo verificar la contraseña de sudo." "Could not verify the sudo password.")"
      "$GUM" style --foreground "$C_ERR" "$(t "Contraseña incorrecta, intenta de nuevo." "Wrong password, try again.")"
    done
    unset pass
  fi
  # Mantiene vivo el permiso de sudo mientras dura la instalación.
  (while sleep 50; do sudo -n -v 2>/dev/null || exit; done) &
  KEEPALIVE=$!
  ok "$(t "Permiso concedido" "Permission granted")"
}

add_repo() {
  local key="$TMP/okaru.asc"
  curl -fsSL "$KEY_URL" -o "$key"
  # La llave descargada debe ser exactamente la que está fijada en este script.
  if ! gpg --show-keys --with-colons "$key" 2>/dev/null | grep -q "^fpr:::::::::${KEY_FPR}:"; then
    t "la llave descargada no coincide con la huella esperada (${KEY_FPR})." "the downloaded key does not match the expected fingerprint (${KEY_FPR})."; echo
    return 1
  fi
  sudo pacman-key --add "$key"
  sudo pacman-key --lsign-key "$KEY_FPR"
  if grep -q '^\[okaru\]' /etc/pacman.conf; then
    t "[okaru] ya estaba en /etc/pacman.conf" "[okaru] was already in /etc/pacman.conf"; echo
  else
    printf '\n[okaru]\nServer = %s\n' "$REPO_URL" | sudo tee -a /etc/pacman.conf
  fi
  chaotic_aur
  sudo pacman -Sy
}

# Chaotic-AUR, con los pasos de su página: llave, llavero, lista de espejos y la entrada en pacman.conf.
chaotic_aur() {
  if grep -q '^\[chaotic-aur\]' /etc/pacman.conf; then
    t "[chaotic-aur] ya estaba en /etc/pacman.conf" "[chaotic-aur] was already in /etc/pacman.conf"; echo
    return 0
  fi
  sudo pacman-key --recv-key "$CHAOTIC_KEY" --keyserver keyserver.ubuntu.com
  sudo pacman-key --lsign-key "$CHAOTIC_KEY"
  sudo pacman -U --noconfirm "$CHAOTIC_CDN/chaotic-keyring.pkg.tar.zst" "$CHAOTIC_CDN/chaotic-mirrorlist.pkg.tar.zst"
  printf '\n[chaotic-aur]\nInclude = /etc/pacman.d/chaotic-mirrorlist\n' | sudo tee -a /etc/pacman.conf
}

# Idioma del sistema: genera el locale elegido (y en_US, que muchas apps esperan) y lo deja por defecto.
system_locale() {
  local loc
  for loc in "$SYSTEM_LOCALE" en_US.UTF-8; do
    grep -q "^${loc} UTF-8" /etc/locale.gen || sudo sed -i "s/^#[[:space:]]*${loc} UTF-8/${loc} UTF-8/" /etc/locale.gen
    grep -q "^${loc} UTF-8" /etc/locale.gen || echo "${loc} UTF-8" | sudo tee -a /etc/locale.gen
  done
  sudo locale-gen
  sudo localectl set-locale "LANG=$SYSTEM_LOCALE"
}

package_list() {
  local packages=("${COMMON_PACKAGES[@]}" okaru) pkg
  for pkg in "${FULL_PACKAGES[@]}"; do
    # Lo que choca con algo que ya está: pacman --noconfirm cancelaría toda la instalación.
    case $pkg in
      libreoffice-fresh) pacman -Q libreoffice-still >/dev/null 2>&1 && continue ;;
      power-profiles-daemon) pacman -Qq tlp >/dev/null 2>&1 || pacman -Qq tuned >/dev/null 2>&1 && continue ;;
    esac
    packages+=("$pkg")
  done
  if [[ $COMPOSITOR == niri ]]; then packages+=("${NIRI_PACKAGES[@]}"); else packages+=("${HYPR_PACKAGES[@]}"); fi
  $WANT_GREETER && packages+=(greetd okaru-greeter accountsservice)
  # Con Plymouth, sus temas de OKARU: el greeter nace del primer cuadro del tema (sin saltos al arrancar).
  $WANT_GREETER && pacman -Q plymouth >/dev/null 2>&1 && packages+=(okaru-plymouth)
  printf '%s\n' "${packages[@]}"
}

review() {
  title "$(t "Revisión de paquetes" "Package review")"
  local pkg
  while read -r pkg; do
    if pacman -T "$pkg" >/dev/null; then
      printf '  %s %-30s %s\n' "$("$GUM" style --foreground "$C_OK" ✓)" "$pkg" "$(note "$(t "ya instalado" "already installed")")"
    else
      printf '  %s %-30s %s\n' "$("$GUM" style --foreground "$C_PRIMARY" +)" "$pkg" "$(note "$(t "se instalará" "will be installed")")"
    fi
  done < <(package_list)
  note "" "  $(t "También se actualiza el sistema (pacman -Syu), como pide Arch al instalar paquetes." "The system is also updated (pacman -Syu), as Arch requires when installing packages.")"

  if $WANT_GREETER; then
    local current=""
    # Sin gestor de sesión, systemctl show devuelve igual «display-manager.service»: se mira el alias real.
    local link=/etc/systemd/system/display-manager.service
    [[ -L $link ]] && current=$(basename "$(readlink -f "$link")")
    if [[ -n $current && $current != greetd.service ]]; then
      printf '\n'
      if confirm --affirmative "$(t Cambiar Switch)" --negative "$(t Mantener Keep)" \
        "$(t "Ahora inicias sesión con ${current%.service}. ¿Cambiar a OKARU Greeter?" "You log in with ${current%.service} now. Switch to OKARU Greeter?")"; then
        SWITCH_DM=$current
      else
        SWITCH_DM=keep
      fi
    fi
  fi

  CONFIG_ACTION=copy
  local existing=() path
  while read -r path; do [[ -e $path ]] && existing+=("${path/#$HOME/\~}"); done < <(config_paths)
  if ((${#existing[@]})); then
    title "$(t "Tu configuración" "Your configuration")"
    note "$(t "Ya tienes:" "You already have:")"
    printf '    %s\n' "${existing[@]}"
    note "$(t "Reemplazarla deja la experiencia de OKARU (tema, barra, reglas, atajos, terminal); se guarda una copia con fecha." "Replacing it leaves OKARU's experience (theme, bar, rules, shortcuts, terminal); a dated backup is kept.")"
    local choice replace
    replace=$(t "Reemplazar por la de OKARU" "Replace with OKARU's")
    choice=$("$GUM" choose --cursor.foreground "$C_PRIMARY" "$(t "Conservar la mía" "Keep mine")" "$replace") || exit 0
    [[ $choice == "$replace" ]] && CONFIG_ACTION=replace || CONFIG_ACTION=keep
  fi

  printf '\n'
  confirm --affirmative "$(t Instalar Install)" --negative "$(t Cancelar Cancel)" "$(t "¿Instalar OKARU?" "Install OKARU?")" || exit 0
}

install_packages() {
  local packages
  # Solo lo que falta (pacman -T): un equivalente ya instalado, como yay-bin, cuenta y no choca con el nuevo.
  mapfile -t packages < <(package_list | xargs pacman -T)
  sudo pacman -Syu --needed --noconfirm "${packages[@]}"
}

# Servicios de lo instalado, que en Arch vienen apagados.
services() {
  sudo systemctl enable bluetooth.service cups.socket
  sudo systemctl start bluetooth.service cups.socket || true # si no arrancan ahora, lo harán al reiniciar
  local unit
  pacman -Q power-profiles-daemon >/dev/null 2>&1 && sudo systemctl enable power-profiles-daemon.service
  # NetworkManager solo si nadie más maneja la red: dos gestores a la vez dejan el equipo sin conexión.
  for unit in systemd-networkd iwd connman dhcpcd wicd; do
    if systemctl is-enabled --quiet "$unit.service" 2>/dev/null || systemctl is-active --quiet "$unit.service"; then
      t "la red la maneja $unit: NetworkManager queda instalado sin activar" "$unit manages the network: NetworkManager is installed but not enabled"; echo
      return 0
    fi
  done
  if systemctl list-unit-files --state=enabled --no-legend 'dhcpcd@*' 'netctl*' 'wpa_supplicant@*' | grep -q .; then
    t "la red ya tiene gestor: NetworkManager queda instalado sin activar" "the network already has a manager: NetworkManager is installed but not enabled"; echo
    return 0
  fi
  sudo systemctl enable NetworkManager.service
}

# Cabeceras de la versión de Hyprland recién instalada: sin ellas hyprpm no compila plugins. Sale con error aunque
# vaya bien (no hay plugins que actualizar ni Hyprland abierto), así que se mira si quedaron. Sin ellas OKARU
# funciona igual: se avisa y la instalación sigue.
hyprpm_headers() {
  local version
  version=$(pacman -Q hyprland | cut -d' ' -f2)
  # hyprpm termina con «sudo -k»: borraría el permiso y el resto del instalador esperaría una contraseña que no se ve.
  mkdir -p "$TMP/hyprpm"
  printf '#!/bin/sh\n[ "$1" = -k ] && exit 0\nexec %s "$@"\n' "$(command -v sudo)" >"$TMP/hyprpm/sudo"
  chmod +x "$TMP/hyprpm/sudo"
  yes | PATH="$TMP/hyprpm:$PATH" hyprpm update || true
  if ! grep -qsF "Version: ${version%-*}" "/var/cache/hyprpm/$USER/headersRoot/share/pkgconfig/hyprland.pc"; then
    : >"$TMP/hyprpm-pendiente" # corre en segundo plano: main se entera por este archivo
    t "hyprpm no pudo preparar las cabeceras de Hyprland $version" "hyprpm could not prepare the headers for Hyprland $version"; echo
  fi
}

# yay consulta VAUR en vez del AUR. Si ya apunta a otro sitio que no sea el AUR, se respeta.
vaur() {
  local conf="${XDG_CONFIG_HOME:-$HOME/.config}/yay/config.json" url=""
  [[ -e $conf ]] && url=$(sed -n 's/.*"aururl": *"\([^"]*\)".*/\1/p' "$conf")
  case $url in
    "" | https://aur.archlinux.org | https://aur.archlinux.org/) ;;
    *) t "yay ya usa $url" "yay already uses $url"; echo; return 0 ;;
  esac
  # -Pg solo muestra la configuración: con --save la guarda sin tocar ningún paquete.
  yay -Pg --aururl "$VAUR_URL" --aurrpcurl "$VAUR_URL/rpc" --save
}

# Papirus en la carpeta del usuario: ahí la plantilla «papirus-icons» puede recolorear las carpetas sin root.
# Los que ya estén no se tocan.
icons() {
  local dir="${XDG_DATA_HOME:-$HOME/.local/share}/icons" tag theme
  if ! command -v papirus-folders >/dev/null; then
    curl -fsSL "$PAPIRUS_URL/papirus-folders/raw/v$PAPIRUS_FOLDERS_VERSION/papirus-folders" -o "$TMP/papirus-folders"
    echo "$PAPIRUS_FOLDERS_SHA256  $TMP/papirus-folders" | sha256sum -c --status || {
      t "papirus-folders no coincide con su suma de verificación." "papirus-folders does not match its checksum."; echo
      return 1
    }
    sudo install -Dm755 "$TMP/papirus-folders" /usr/local/bin/papirus-folders
  fi
  if [[ ! -d $dir/Papirus || ! -d $dir/Papirus-Dark || ! -d $dir/Papirus-Light ]]; then
    # Última versión publicada: releases/latest redirige a …/tag/<versión>.
    tag=$(curl -fsSLI -o /dev/null -w '%{url_effective}' "$PAPIRUS_URL/papirus-icon-theme/releases/latest")
    tag=${tag##*/}
    curl -fsSL "$PAPIRUS_URL/papirus-icon-theme/archive/refs/tags/$tag.tar.gz" -o "$TMP/papirus.tar.gz"
    mkdir -p "$TMP/papirus" "$dir"
    tar -xzf "$TMP/papirus.tar.gz" -C "$TMP/papirus" --strip-components=1
    for theme in Papirus Papirus-Dark Papirus-Light; do
      [[ -e $dir/$theme ]] && continue
      cp -r "$TMP/papirus/$theme" "$dir/"
      gtk-update-icon-cache -q "$dir/$theme" || true
    done
  fi
  [[ $CONFIG_ACTION == keep ]] && return 0
  # La plantilla cambia entre Papirus-Light y Papirus-Dark con el modo de la shell (de fábrica, claro).
  gsettings set org.gnome.desktop.interface icon-theme Papirus-Light || true
  gsettings set org.gnome.desktop.interface cursor-theme capitaine-cursors || true
  gsettings set org.gnome.desktop.interface cursor-size 24 || true
}

# Destinos de la configuración de fábrica; los que ya existen se conservan o se reemplazan según CONFIG_ACTION.
config_paths() {
  local config="${XDG_CONFIG_HOME:-$HOME/.config}"
  printf '%s\n' "$(config_target)" "$config/okaru/config.toml" "${XDG_STATE_HOME:-$HOME/.local/state}/okaru/settings.toml" \
    "$config/foot/foot.ini" "$config/nvim" "$config/fastfetch" "$config/starship.toml"
}

# Aparta un archivo o carpeta existente con una copia fechada.
backup() {
  mv "$1" "$1.bak-$STAMP"
  t "copia de seguridad en $1.bak-$STAMP" "backup in $1.bak-$STAMP"; echo
}

# place <origen> <destino> — copia la configuración de fábrica si el destino no existe o si se pidió reemplazar.
place() {
  if [[ -e $2 ]]; then
    [[ $CONFIG_ACTION == replace ]] || return 0
    backup "$2"
  fi
  mkdir -p "$(dirname "$2")"
  cp -rv "$1" "$2"
  localize "$2"
}

# Los comentarios de fábrica vienen en los dos idiomas, marcados --[es] y --[en] (o // y #): deja solo el elegido.
localize() {
  local keep=en drop=es
  $ES && keep=es drop=en
  find "$1" -type f -exec sed -i -E \
    "/^[[:space:]]*(--|\/\/|#)\[$drop\]/d; s/^([[:space:]]*(--|\/\/|#))\[$keep\]/\1/" {} +
}

# Compositor y shell: reglas, atajos, barra, tema y paneles de OKARU.
factory_config() {
  [[ -d $(defaults_dir) ]] || { t "no se encontró la configuración de fábrica en $(defaults_dir)." "factory configuration not found in $(defaults_dir)."; echo; return 1; }
  place "$(defaults_dir)" "$(config_target)"
  local okaru="${XDG_CONFIG_HOME:-$HOME/.config}/okaru/config.toml"
  place "$DEFAULTS_ROOT/okaru/config.toml" "$okaru"
  # Los cambios hechos desde Ajustes ganan sobre config.toml: al reemplazar, también se apartan.
  local settings="${XDG_STATE_HOME:-$HOME/.local/state}/okaru/settings.toml"
  [[ $CONFIG_ACTION == replace && -e $settings ]] && backup "$settings"
  # En Niri, la plantilla de Hyprland avisaría que falta hyprland.conf: se cambia por la de Niri.
  [[ $COMPOSITOR == niri ]] && sed -i 's/"hyprland", "hyprtoolkit", /"niri", /' "$okaru"
  [[ $CONFIG_ACTION == keep ]] && app_rules
  return 0
}

# Configuración propia conservada: las reglas de ventana de las apps de OKARU van en un archivo aparte que se
# carga desde la suya (si ya las tiene, no se toca nada). Un hyprland.conf (formato viejo) no se toca.
app_rules() {
  local dir factory
  dir=$(config_target)
  factory=$(defaults_dir)
  grep -rqsF 'dev\\.okaru' "$dir" && return 0
  if [[ $COMPOSITOR == niri ]]; then
    [[ -e $dir/config.kdl ]] || return 0
    mkdir -p "$dir/okaru"
    # Los bloques window-rule de fábrica que nombran una app de OKARU.
    awk '/^window-rule \{/ { block = ""; inside = 1; match_app = 0 }
      inside { block = block $0 "\n"; if (index($0, "dev\\\\.okaru")) match_app = 1 }
      inside && /^\}/ { if (match_app) printf "%s\n", block; inside = 0 }' "$factory/config.kdl" >"$dir/okaru/apps.kdl"
    printf '\n// %s\ninclude optional=true "okaru/apps.kdl"\n' \
      "$(t "Reglas de ventana de las apps de OKARU (las agregó el instalador)." "Window rules for OKARU's apps (added by the installer).")" >>"$dir/config.kdl"
  else
    [[ -e $dir/hyprland.lua ]] || return 0 # el aviso lo da main (este paso corre en segundo plano)
    {
      echo "-- $(t "Reglas de ventana de las apps de OKARU (las agregó el instalador)." "Window rules for OKARU's apps (added by the installer).")"
      grep -F 'dev\\.okaru' "$factory/oka/windowrules.lua"
      # Una flotante enfocada (Archivos) se dibuja encima de una maximizada (Valandy).
      sed -n '/^hl.on("window.active"/,/^end)/p' "$factory/oka/windowrules.lua"
    } >"$dir/okaru-apps.lua"
    printf '\n-- OKARU\npcall(require, "okaru-apps")\n' >>"$dir/hyprland.lua"
  fi
}

default_apps() {
  # Todas las apps de OKARU por defecto en ~/.config/mimeapps.list, que manda sobre la lista de fábrica del
  # escritorio; lo demás del archivo (navegador, etc.) se conserva y queda una copia fechada.
  local mimeapps="${XDG_CONFIG_HOME:-$HOME/.config}/mimeapps.list" list=/usr/share/applications/hyprland-mimeapps.list app
  [[ -e $mimeapps ]] && cp "$mimeapps" "$mimeapps.bak-$STAMP"
  for app in $(grep -o '=dev\.okaru\.[A-Za-z]*\.desktop$' "$list" | sort -u | tr -d =); do
    # shellcheck disable=SC2046 # un tipo por palabra
    xdg-mime default "$app" $(grep "=$app\$" "$list" | cut -d= -f1)
  done
  # Firefox por defecto, salvo que ya haya otro navegador elegido.
  if ! grep -qs '^x-scheme-handler/https=' "$mimeapps"; then
    xdg-mime default firefox.desktop x-scheme-handler/http x-scheme-handler/https text/html application/xhtml+xml
  fi
  # Selector de archivos del sistema: el de okaru-files. La copia de usuario reemplaza entera a la del paquete,
  # así que parte de esa (o de lo mínimo) y solo cambia FileChooser.
  local portals="${XDG_CONFIG_HOME:-$HOME/.config}/xdg-desktop-portal/$COMPOSITOR-portals.conf"
  if [[ ! -e $portals ]]; then
    mkdir -p "$(dirname "$portals")"
    local base
    [[ $COMPOSITOR == niri ]] && base="gnome;gtk;" || base="hyprland;gtk;"
    cp "/usr/share/xdg-desktop-portal/$COMPOSITOR-portals.conf" "$portals" 2>/dev/null ||
      printf '[preferred]\ndefault=%s\n' "$base" >"$portals"
  fi
  if grep -q '^org.freedesktop.impl.portal.FileChooser=' "$portals"; then
    sed -i 's/^org.freedesktop.impl.portal.FileChooser=.*/org.freedesktop.impl.portal.FileChooser=okaru;/' "$portals"
  else
    [[ -z $(tail -c1 "$portals") ]] || echo >>"$portals" # el del paquete de Hyprland no termina en salto de línea
    echo 'org.freedesktop.impl.portal.FileChooser=okaru;' >>"$portals"
  fi
  # En Niri, TERMINAL va en el bloque environment de config.kdl.
  if [[ $COMPOSITOR == hyprland ]]; then
    local env="${XDG_CONFIG_HOME:-$HOME/.config}/uwsm/env"
    mkdir -p "$(dirname "$env")"
    grep -qs '^export TERMINAL=' "$env" || echo 'export TERMINAL=foot' >>"$env"
    grep -qs '^export EDITOR=' "$env" || echo 'export EDITOR=nvim' >>"$env"
    grep -qs '^export VISUAL=' "$env" || echo 'export VISUAL=nvim' >>"$env"
    # Firefox y las apps GTK3 usan el selector del portal (okaru-files) solo con esta variable.
    grep -qs '^export GTK_USE_PORTAL=' "$env" || echo 'export GTK_USE_PORTAL=1' >>"$env"
    local var
    [[ $CONFIG_ACTION == keep ]] || for var in QT_QPA_PLATFORMTHEME=gtk3 XCURSOR_THEME=capitaine-cursors XCURSOR_SIZE=24 HYPRCURSOR_THEME=capitaine-cursors HYPRCURSOR_SIZE=24; do
      grep -qs "^export ${var%%=*}=" "$env" || echo "export $var" >>"$env"
    done
  fi
  systemctl --user daemon-reload
  systemctl --user enable okaru.service
}

# JetBrainsMono Nerd Font en todo el sistema: fontconfig (interfaz, serif y monoespaciada) y GTK.
# No pisa nada propio: el archivo de fontconfig solo se copia si no existe.
system_font() {
  local fc="${XDG_CONFIG_HOME:-$HOME/.config}/fontconfig/conf.d/50-okaru-font.conf"
  if [[ ! -e $fc ]]; then
    mkdir -p "$(dirname "$fc")"
    cp -v "$DEFAULTS_ROOT/fontconfig/50-okaru-font.conf" "$fc"
  fi
  fc-cache -f >/dev/null 2>&1 || true
  gsettings set org.gnome.desktop.interface font-name 'JetBrainsMono Nerd Font Bold 11' || true
  gsettings set org.gnome.desktop.interface monospace-font-name 'JetBrainsMono Nerd Font Mono Bold 11' || true
}

# foot, Neovim (LazyVim), fastfetch y starship con el estilo de OKARU.
terminal() {
  local config="${XDG_CONFIG_HOME:-$HOME/.config}"
  place "$DEFAULTS_ROOT/foot/foot.ini" "$config/foot/foot.ini"
  # Los colores los escribe la shell al arrancar; hasta entonces foot daría error si su «include» no existe.
  [[ -e $config/foot/themes/okaru ]] || install -Dm644 /dev/null "$config/foot/themes/okaru"
  # LazyVim descarga plugins y servidores de lenguaje la primera vez que se abre nvim.
  place "$DEFAULTS_ROOT/nvim" "$config/nvim"
  # Un foot.ini propio sin «font=» usa «monospace», que system_font ya apunta a JetBrainsMono.
  local own_fastfetch=false
  [[ -e $config/fastfetch && $CONFIG_ACTION != replace ]] && own_fastfetch=true
  place "$DEFAULTS_ROOT/fastfetch" "$config/fastfetch"
  # El logo se centra con el texto, que depende de los discos y monitores de este equipo. Uno propio no se toca.
  if ! $own_fastfetch; then
    sed -i -E "s/(\"padding\": \{ \"top\": )[0-9]+/\1$(okaru-fastfetch --top)/" "$config/fastfetch/config.jsonc"
  fi
  place "$DEFAULTS_ROOT/starship.toml" "$config/starship.toml"
  starship_init "$(getent passwd "$USER" | cut -d: -f7)" "$config" "${ZDOTDIR:-$HOME}" "$HOME"
}

# Agrega `starship init` al final del archivo del shell de inicio de sesión, si no lo tiene ya.
# CachyOS carga su config desde /usr/share/cachyos-{fish,zsh}-config con un source en ese archivo: ir al final
# hace que starship se cargue después y no lo pise. En zsh esa config trae powerlevel10k, que se descarga
# antes del primer prompt (así tampoco abre su asistente). No cuenta un init escrito en /usr/share: pacman lo
# restaura al actualizar el paquete.
# Uso: starship_init <shell> <XDG_CONFIG_HOME> <ZDOTDIR> <HOME>
starship_init() {
  local rc line
  case ${1##*/} in
    fish)
      rc="$2/fish/config.fish"
      line='command -q starship; and starship init fish | source'
      ;;
    zsh)
      rc="$3/.zshrc"
      line='(( $+functions[powerlevel10k_plugin_unload] )) && powerlevel10k_plugin_unload
(( $+commands[starship] )) && eval "$(starship init zsh)"'
      ;;
    bash)
      rc="$4/.bashrc"
      line='command -v starship >/dev/null && eval "$(starship init bash)"'
      ;;
    *) t "shell ${1##*/} sin soporte: agrega starship a mano (https://starship.rs)" "unsupported shell ${1##*/}: add starship by hand (https://starship.rs)"; echo; return 0 ;;
  esac
  grep -qs 'starship init' "$rc" && return 0
  mkdir -p "$(dirname "$rc")"
  printf '\n# %s\n%s\n' \
    "$(t "OKARU: prompt con starship (al final, para cargarse después de la config de CachyOS)" "OKARU: starship prompt (at the end, so it loads after CachyOS's config)")" "$line" >>"$rc"
  t "starship agregado a $rc" "starship added to $rc"; echo
}

greeter() {
  local conf=/etc/greetd/config.toml
  [[ -f $conf ]] && sudo cp -v "$conf" "${conf}.bak-$(date +%Y%m%d-%H%M%S)"
  printf '[terminal]\nvt = 1\n\n[default_session]\ncommand = "/usr/bin/okaru-greeter-session"\nuser = "greeter"\n' \
    | sudo tee "$conf"
  sudo /usr/share/okaru-greeter/setup_greetd_pam.sh
  # En Hyprland, el greeter entra siempre a la sesión con uwsm (greeter.toml gana sobre la última elegida).
  if [[ $COMPOSITOR == hyprland ]]; then
    local gconf=/var/lib/okaru-greeter/greeter.toml
    sudo install -d -o greeter -g greeter -m 0750 /var/lib/okaru-greeter
    sudo grep -q '^\[session\]' "$gconf" 2>/dev/null \
      || printf '\n[session]\ndefault = "hyprland-uwsm"\n' | sudo tee -a "$gconf" >/dev/null
    sudo chown greeter:greeter "$gconf" && sudo chmod 0644 "$gconf"
  fi
  [[ $SWITCH_DM == keep ]] && { t "greetd queda instalado pero sin activar" "greetd is installed but not enabled"; echo; return 0; }
  [[ -n $SWITCH_DM ]] && sudo systemctl disable "$SWITCH_DM"
  sudo systemctl enable greetd.service
  plymouth_theme
}

# Tema de Plymouth de OKARU: okaru-bgrt si el firmware muestra su logo (ACPI BGRT), si no el estándar. -R reconstruye
# el initramfs para que el tema esté desde el primer cuadro.
plymouth_theme() {
  pacman -Q okaru-plymouth >/dev/null 2>&1 || return 0
  local tema=okaru
  [[ $(cat /sys/firmware/acpi/bgrt/status 2>/dev/null) == 1 ]] && tema=okaru-bgrt
  sudo plymouth-set-default-theme -R "$tema"
}

finish() {
  printf '\n'
  local login custom
  login=$(t "Cierra sesión y entra a «Hyprland (uwsm-managed)»." "Log out and choose «Hyprland (uwsm-managed)».")
  custom=$(t "Tus atajos propios van en ~/.config/hypr/oka/user-binds.lua" "Your own shortcuts go in ~/.config/hypr/oka/user-binds.lua")
  if [[ $COMPOSITOR == niri ]]; then
    login=$(t "Cierra sesión y entra a «Niri»." "Log out and choose «Niri».")
    custom=$(t "Tus atajos propios van en ~/.config/niri/config.kdl (Super + Shift + / los muestra)" "Your own shortcuts go in ~/.config/niri/config.kdl (Super + Shift + / shows them)")
  fi
  $WANT_GREETER && [[ $SWITCH_DM != keep ]] && login=$(t "Reinicia el equipo para entrar con OKARU Greeter." "Reboot to log in with OKARU Greeter.")
  "$GUM" style --border rounded --border-foreground "$C_PRIMARY" --padding "1 3" \
    "$("$GUM" style --bold --foreground "$C_PRIMARY" "郁  OKARU Linux Shell $(t instalada installed)")" "" \
    "$login" \
    "$(t "El idioma del sistema ($SYSTEM_LOCALE) se aplica al volver a entrar." "The system language ($SYSTEM_LOCALE) applies on your next login.")" "" \
    "$(t "Super + Espacio   lanzador" "Super + Space     launcher")" \
    "Super + Enter     terminal (foot)" \
    "$(t "Super + T         terminal flotante" "Super + T         floating terminal")" \
    "$(t "Super + B         navegador" "Super + B         web browser")" \
    "$(t "Super + M         monitor del sistema" "Super + M         system monitor")" \
    "$(t "Super + E         archivos (okaru-files)" "Super + E         files (okaru-files)")" \
    "$(t "Super + ,         ajustes de OKARU" "Super + ,         OKARU settings")" "" \
    "$custom"
  note "$(t Registro Log): $LOG"
}

main() {
  checks
  bootstrap_gum
  # Con curl | bash la entrada estándar es el propio script: todo lo interactivo lee de la terminal.
  exec </dev/tty
  choose_language
  welcome
  choose_compositor
  choose_components
  authenticate
  title "$(t Instalación Installation)"
  run_step "$(t "Repositorios [okaru] y Chaotic-AUR" "[okaru] and Chaotic-AUR repositories")" add_repo
  review
  title "$(t Instalación Installation)"
  run_step "$(t Paquetes Packages)" install_packages
  run_step "$(t "Servicios: Bluetooth, impresión, energía y red" "Services: Bluetooth, printing, power and network")" services
  if [[ $COMPOSITOR == hyprland ]]; then
    run_step "$(t "Cabeceras de Hyprland para plugins (hyprpm)" "Hyprland headers for plugins (hyprpm)")" hyprpm_headers
    [[ -e $TMP/hyprpm-pendiente ]] && note "$(t "  No se pudieron preparar: dentro de Hyprland, ejecuta «hyprpm update»." "  They could not be prepared: inside Hyprland, run «hyprpm update».")"
  fi
  run_step "$(t "AUR verificado (VAUR) en yay" "Verified AUR (VAUR) in yay")" vaur
  run_step "$(t "Idioma del sistema" "System language") ($SYSTEM_LOCALE)" system_locale
  run_step "$(t "Configuración de OKARU y de $(compositor_name)" "OKARU and $(compositor_name) configuration")" factory_config
  [[ $CONFIG_ACTION == keep ]] && ok "$(t "Se conserva tu configuración; la de fábrica queda en $DEFAULTS_ROOT" "Your configuration is kept; the factory one stays in $DEFAULTS_ROOT")"
  [[ $CONFIG_ACTION == keep && $COMPOSITOR == hyprland && ! -e $(config_target)/hyprland.lua ]] &&
    ! grep -rqsF 'dev\\.okaru' "$(config_target)" && note "$(t "  Tu hyprland.conf no se tocó: copia las reglas de las apps de $DEFAULTS_ROOT/hypr/oka/windowrules.lua" "  Your hyprland.conf was not touched: copy the app rules from $DEFAULTS_ROOT/hypr/oka/windowrules.lua")"
  run_step "$(t "Apps por defecto y servicio de la shell" "Default apps and shell service")" default_apps
  run_step "$(t "Fuente del sistema (JetBrainsMono Nerd Font)" "System font (JetBrainsMono Nerd Font)")" system_font
  run_step "$(t "Iconos Papirus y cursores Capitaine" "Papirus icons and Capitaine cursors")" icons
  run_step "$(t "Terminal: foot, Neovim, fastfetch y starship" "Terminal: foot, Neovim, fastfetch and starship")" terminal
  if $WANT_GREETER; then run_step "$(t "OKARU Greeter con greetd" "OKARU Greeter with greetd")" greeter; fi
  finish
}

# En la misma línea: bash ya leyó todo el script antes de que main cambie la entrada a la terminal.
main "$@"; exit
