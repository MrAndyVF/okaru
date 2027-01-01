# Changelog

Each version has an English and a Spanish section, grouped by type of change:
**Features**, **Fixes**, **Regressions** (something that worked before and broke), **Changes** (behaviour,
packaging or internals). Empty groups are left out. The publish workflow copies the section of the tagged
version into its GitHub release, and Settings → Home links to it.

Cada versión tiene una sección en inglés y otra en español, separadas por tipo de cambio:
**Novedades**, **Correcciones**, **Regresiones** (algo que funcionaba y se rompió), **Cambios**
(comportamiento, empaquetado o funcionamiento interno). Los grupos vacíos se omiten. El flujo de publicación
copia la sección de la versión etiquetada en su release de GitHub, y Ajustes → Inicio enlaza a él.

## [1.5.2] - 2027-01-01

### English

#### Fixes
- **Desktop layout** (Hyprland): a snapped window keeps its gap to the screen edges even when the app does not fit in
  that half, and Settings now fits in half of a 1920 px screen instead of ending up under the window next to it.
- **Settings**: the icons of the narrow sidebar are centered in their highlight instead of sitting to the left.

### Español

#### Correcciones
- **Layout Escritorio** (Hyprland): una ventana encajada conserva el espacio con los bordes aunque la app no quepa en esa
  mitad, y Ajustes ya cabe en media pantalla de 1920 px en vez de quedar debajo de la ventana de al lado.
- **Ajustes**: los iconos de la barra lateral estrecha quedan centrados en su recuadro, no pegados a la izquierda.

## [1.5.1] - 2026-12-31

### English

#### Features
- **System Monitor** (`okaru-monitor` 1.1.0): the graphs move continuously, each core has its own chart, and it opens at
  once with its last minute already drawn: the shell loads it hidden at login. On a laptop it does not measure while
  hidden, so the dedicated GPU can sleep.

#### Changes
- **Where two monitors meet, the pointer holds briefly** while you drag a window in the Desktop layout (Hyprland), so you
  can snap it there. Keep pushing, or move fast, to take it to the other monitor.
- **System monitor intervals** can go down to half a second in the configuration file.

#### Fixes
- **Desktop layout**: windows can be snapped at the edge two monitors share; no option appeared there.
- **Dock**: the window counter no longer shows a "2" for a moment when an app opens.

### Español

#### Novedades
- **Monitor del sistema** (`okaru-monitor` 1.1.0): los gráficos avanzan de forma continua, cada núcleo tiene su propio
  gráfico y abre al instante con el último minuto ya dibujado: el shell lo carga oculto al iniciar sesión. En un portátil
  no mide mientras está oculto, para que la gráfica dedicada pueda dormirse.

#### Cambios
- **Donde se unen dos monitores, el puntero se retiene un momento** al arrastrar una ventana en el layout Escritorio
  (Hyprland), para poder encajarla ahí. Si sigues empujando, o vas rápido, pasa al otro monitor.
- **Los intervalos del monitor del sistema** pueden bajar hasta medio segundo en el archivo de configuración.

#### Correcciones
- **Layout Escritorio**: las ventanas se pueden encajar en el borde que comparten dos monitores; ahí no salía ninguna
  opción.
- **Dock**: el contador de ventanas ya no muestra un "2" por un momento al abrir una app.

## [1.5.0] - 2026-12-31

### English

#### Features
- **System Monitor** (`okaru-monitor`), a new app with the look of the System panel: CPU, memory, GPU, network, cores and
  disks at a glance, and the list of processes, to search, sort, terminate or kill them.
- **Desktop layout with the dock** (Hyprland): while the dock is on in any monitor, windows float and stack like on a
  classic desktop and never end up over or under the dock or the bar. Click to focus and resize from the borders. It is
  the default with the dock and one more layout in the switcher (Super+Alt+Space).
  - **Turning the dock off brings your tiling back**: windows return to your layout in the order you saw them, and the
    ones whose rule floats, sizes or maximizes them go back to it. Focus and full screen are kept both ways.
  - **Snapping**: drag a window to the middle of a side for that half, or to its upper or lower part for a quarter. The
    bar gives the top half (its ends, the quarters) and the dock the bottom half; pushing against the top edge fills the
    whole area. A preview shows where it will land, and dragging the window away gives it back its size.
  - **Shared borders**: resizing a snapped window also resizes the ones next to it, and the gap stays the same.
  - **Every app opens the same way**: at the default size, even if you resized it last time. Window rules that set a size
    or maximize only apply in the other layouts.
- **Window previews in the dock**: rest the pointer on an open app to see its windows; click one to go to it or close it
  from there.
- **Drop files on the dock**: on the trash to delete them, or on an app to open them with it.
- **Terminate Process** and **Kill Process** in the dock menu of an open app (Hyprland), for the ones that stop
  responding.
- **Dock separator, recent apps and trash**: after the pinned apps, a thin line and then the last apps you used, the open
  ones and the trash, whose icon shows whether it has something in it. Its menu opens or empties it, with confirmation.
  Both parts can be turned off in Settings → Dock. Middle click, or **New Window** in the menu, opens another window of
  the app.
- **Separator widget** for the bar: a thin line between widgets, instead of a text widget with a "|".

#### Changes
- **Super+M, Ctrl+Alt+M and Ctrl+Alt+Delete open the System Monitor** instead of btop, also when updating, unless you had
  changed those shortcuts.
- **Updating also brings the new default window rules** (Hyprland and Niri), such as the System Monitor one, which opens
  like btop. They used to come only with the installer. Rules you edited stay as they are and the ones you delete do not
  come back.
- **Settings redesigned**, inspired by [Atmos](https://github.com/csfh/atmos): full-height sidebar with your profile, top
  bar with path and search, large page titles, and settings in open groups split by thin lines instead of nested cards.
  In narrow windows the sidebar becomes icons only. Selectors with four or more options go below their text.
- **Quieter controls in the shell and every app**: selection uses the soft accent tone, hover only lifts the surface, and
  solid accent is kept for the main action. Destructive and secondary buttons are toned down the same way. The chosen
  tab also has an accent line, so it stands out in light themes and translucent windows.
- **Control center editing**: compact tiles that keep their place, a toolbar for the chosen card (move, size, remove) as
  an alternative to dragging, full keyboard control and a list of cards to add grouped by type.
- **Panels are as tall as their content**, share the same header, and when there is nothing to show they say why and what
  to do. Capture and Workspace panels have a title and icon like the rest.
- **Icon-only buttons say what they do** when the pointer rests on them, in the shell and every app.
- **Forgetting a Wi-Fi network or Bluetooth device, stopping a process and clearing notifications** ask first, in the
  same button.

#### Fixes
- **Launcher**: right click on an app opens its menu to pin it to the dock; it did nothing.
- **GPU in the control center's System tab**: its card is there from the start and gets its data right away; it used to
  appear seconds later and push the others.
- **Menus** open with nothing highlighted: an option only lights up under the pointer or with the arrow keys. In the dock
  and the tray the highlight also jumped on the first mouse move, and the app name covered the dock menu.
- **Default apps**: Settings now recognises the current app of each type (it showed the first one in the list), and
  choosing another one works: the entry was saved without `.desktop` and the system ignored it.
- **Buttons no longer flash dark** when the pointer enters or leaves them.
- **Input settings**: empty Hyprland options no longer show `[[EMPTY]]`.
- **Ports**: "Exposed" no longer looks like a good sign, and the process name fits.
- **Profile without a photo**: the control center shows the button to choose one instead of an empty gap.
- **Cut-off text** in the Session, Weather and Media panels.

### Español

#### Novedades
- **Monitor del sistema** (`okaru-monitor`), una app nueva con el aspecto del panel Sistema: CPU, memoria, GPU, red,
  núcleos y discos de un vistazo, y la lista de procesos, para buscarlos, ordenarlos, terminarlos o matarlos.
- **Layout Escritorio con el dock** (Hyprland): con el dock activo en cualquier monitor, las ventanas flotan y se apilan
  como en un escritorio clásico y nunca quedan sobre ni bajo el dock o la barra. El foco va con el clic y se redimensionan
  desde los bordes. Es el predeterminado con el dock y un layout más del selector (Super+Alt+Space).
  - **Al apagar el dock vuelve tu mosaico**: las ventanas regresan a tu layout en el orden en que las veías, y las que
    tienen una regla que las hace flotar, les fija el tamaño o las maximiza vuelven a ella. El foco y la pantalla completa
    se conservan en los dos sentidos.
  - **Encaje**: arrastra una ventana al centro de un lateral para esa mitad, o a su parte alta o baja para un cuarto. La
    barra da la mitad superior (sus extremos, los cuartos) y el dock la inferior; empujando contra el borde de arriba
    ocupa toda el área. Una vista previa enseña dónde quedará y, al apartarla, la ventana recupera su tamaño.
  - **Bordes compartidos**: al redimensionar una ventana encajada también se ajustan las de al lado y el hueco se mantiene.
  - **Todas las apps se abren igual**: con el tamaño por defecto, aunque la última vez las redimensionaras. Las reglas de
    ventana que fijan un tamaño o maximizan solo se aplican en los otros layouts.
- **Miniaturas en el dock**: deja el puntero sobre una app abierta para ver sus ventanas; con un clic vas a una y también
  se cierran desde ahí.
- **Soltar archivos en el dock**: sobre la papelera para borrarlos, o sobre una app para abrirlos con ella.
- **Terminar proceso** y **Matar proceso** en el menú del dock de una app abierta (Hyprland), para las que dejan de
  responder.
- **Separador, apps recientes y papelera en el dock**: tras las apps fijadas, una línea fina y después las últimas que
  usaste, las abiertas y la papelera, cuyo icono indica si tiene algo. Su menú la abre o la vacía, con confirmación.
  Ambas partes se pueden quitar en Ajustes → Dock. El clic central, o **Nueva ventana** en el menú, abre otra ventana de
  la app.
- **Widget Separador** para la barra: una línea fina entre widgets, en vez de un widget de texto con "|".

#### Cambios
- **Super+M, Ctrl+Alt+M y Ctrl+Alt+Supr abren el Monitor del sistema** en vez de btop, también al actualizar, salvo que
  hubieras cambiado esos atajos.
- **Al actualizar también llegan las reglas de ventana nuevas de fábrica** (Hyprland y Niri), como la del Monitor del
  sistema, que se abre igual que btop. Antes solo las ponía el instalador. Las que hayas editado se quedan como están y
  las que borres no vuelven.
- **Ajustes rediseñado**, inspirado en [Atmos](https://github.com/csfh/atmos): barra lateral de alto completo con tu
  perfil, barra superior con ruta y búsqueda, títulos grandes, y ajustes en grupos abiertos separados por líneas finas
  en vez de tarjetas dentro de tarjetas. En ventanas angostas la barra lateral queda solo con iconos. Los selectores de
  cuatro opciones o más van debajo de su texto.
- **Controles más tranquilos en el shell y en todas las apps**: la selección usa el tono suave del acento, el puntero
  solo levanta la superficie y el acento sólido queda para la acción principal. Los botones destructivos y secundarios
  bajan de intensidad igual. La pestaña elegida lleva además una línea de acento, para que destaque en temas claros y
  ventanas translúcidas.
- **Edición del centro de control**: fichas compactas que no se mueven de sitio, una barra para la tarjeta elegida (mover,
  tamaño, quitar) como alternativa a arrastrar, control completo con teclado y lista de tarjetas por tipo para agregar.
- **Los paneles miden lo que ocupa su contenido**, comparten la misma cabecera y, si no hay nada que mostrar, dicen por qué
  y qué hacer. Captura y Workspace tienen título e icono como los demás.
- **Los botones de solo icono dicen qué hacen** al dejar el puntero encima, en el shell y en todas las apps.
- **Olvidar una red Wi-Fi o un dispositivo Bluetooth, detener un proceso y vaciar las notificaciones** preguntan antes, en
  el mismo botón.

#### Correcciones
- **Lanzador**: el clic derecho sobre una app abre su menú para fijarla en el dock; no hacía nada.
- **GPU en la pestaña Sistema del centro de control**: su tarjeta está desde el principio y recibe sus datos enseguida;
  antes aparecía unos segundos después y movía a las demás.
- **Los menús** se abren sin nada resaltado: una opción solo se enciende bajo el puntero o con las flechas. En el dock y
  la bandeja, además, el resaltado saltaba al primer movimiento y el nombre de la app tapaba el menú del dock.
- **Apps por defecto**: Ajustes ya reconoce la app actual de cada tipo (mostraba la primera de la lista), y elegir otra
  funciona: la entrada se guardaba sin `.desktop` y el sistema la ignoraba.
- **Los botones ya no parpadean en oscuro** al pasar o quitar el puntero.
- **Ajustes de entrada**: las opciones vacías de Hyprland ya no muestran `[[EMPTY]]`.
- **Puertos**: «Expuesto» ya no parece algo bueno, y el nombre del proceso cabe.
- **Perfil sin foto**: el centro de control muestra el botón para elegirla en vez de un hueco vacío.
- **Textos cortados** en los paneles Sesión, Clima y Multimedia.

## [1.4.6] - 2026-12-26

### English

#### Features
- **Complete clean install**: the installer adds everything OKARU's apps use (phone, Bluetooth, printing, network
  shares, previews), plus LibreOffice, btop and the Capitaine cursors, and turns on the services they need. Only the
  greeter is still asked about. Firefox is set as the default browser if there is none.
- **Papirus icons** in the palette's color, from the official PapirusDevelopmentTeam repositories.
- **yay uses [VAUR](https://vaur.butterfly.so)**, which analyses AUR packages before publishing them. If yay already
  points to another address, it is kept.
- **hyprpm ready to use**: the installer adds it and prepares the headers of the installed Hyprland version.
- **New default keybindings** (Hyprland and Niri): Super+T floating terminal, Super+B browser, Super+M, Ctrl+Alt+M and
  Ctrl+Alt+Del btop, Super+Alt+F fastfetch.
- **OKARU icon** redrawn, with the gradient of the active palette.

#### Fixes
- **GTK and Qt theme**: on a clean install apps did not take the palette. `adw-gtk-theme` was missing, Qt apps did not
  follow the GTK theme and the GTK 3 template failed if the GTK 4 file did not exist yet.
- **Templates**: btop and cava take the palette even without a previous config, and community templates are downloaded
  when the network connects if there was none at startup.
- **Terminals opened from keybindings** show foot's icon and are grouped with it in the dock, taskbar, workspaces and
  window switcher.
- **fastfetch**: the logo is centered with the text whatever the number of disks and monitors.
- **Default dock**: LocalSend shows its icon.
- **Installer language**: every text follows the language you choose.

#### Changes
- Default bar: updates to the left of the clock and notifications next to the weather. Bold system font, and foot with
  the palette and blur.
- The comments in the default config files are written in the language chosen in the installer.
- `okaru-update` speaks Spanish or English, following the session language.
- Default config: 8 options the shell no longer has were removed; they only produced warnings.

### Español

#### Novedades
- **Instalación limpia completa**: el instalador agrega todo lo que usan las apps de OKARU (teléfono, Bluetooth,
  impresión, carpetas de red, vistas previas), además de LibreOffice, btop y los cursores Capitaine, y activa los
  servicios que necesitan. Solo se sigue preguntando por el greeter. Firefox queda como navegador predeterminado si no
  hay otro.
- **Iconos Papirus** con el color de la paleta, desde los repositorios oficiales de PapirusDevelopmentTeam.
- **yay usa [VAUR](https://vaur.butterfly.so)**, que analiza los paquetes del AUR antes de publicarlos. Si yay ya apunta
  a otra dirección, se respeta.
- **hyprpm listo para usar**: el instalador lo agrega y prepara las cabeceras de la versión de Hyprland instalada.
- **Atajos de fábrica nuevos** (Hyprland y Niri): Super+T terminal flotante, Super+B navegador, Super+M, Ctrl+Alt+M y
  Ctrl+Alt+Supr btop, Super+Alt+F fastfetch.
- **Icono de OKARU** redibujado, con el degradado de la paleta activa.

#### Correcciones
- **Tema GTK y Qt**: en una instalación limpia las apps no tomaban la paleta. Faltaba `adw-gtk-theme`, las apps Qt no
  seguían el tema GTK y la plantilla de GTK 3 fallaba si el archivo de GTK 4 aún no existía.
- **Plantillas**: btop y cava toman la paleta aunque no tengan configuración previa, y las de la comunidad se descargan
  al conectar la red si no había al arrancar.
- **Las terminales abiertas con atajos** muestran el icono de foot y se agrupan con él en el dock, la barra de tareas,
  los espacios y el selector de ventanas.
- **fastfetch**: el logo queda centrado con el texto sin importar cuántos discos y monitores haya.
- **Dock de fábrica**: LocalSend muestra su icono.
- **Idioma del instalador**: todos los textos siguen el idioma elegido.

#### Cambios
- Barra de fábrica: actualizaciones a la izquierda del reloj y notificaciones junto al clima. Fuente del sistema en
  negrita, y foot con la paleta y blur.
- Los comentarios de los archivos de configuración de fábrica salen en el idioma elegido en el instalador.
- `okaru-update` habla español o inglés, según el idioma de la sesión.
- Configuración de fábrica: fuera 8 opciones que la shell ya no tiene; solo producían avisos.

## [1.4.5] - 2026-12-20

### English

#### Fixes
- **Animation preview** (Settings → Windows → Animations): the block did not move when clicked, and later jumped to
  the end when something else redrew the window. It now plays the style's curve as soon as you click it.

### Español

#### Correcciones
- **Vista previa de animaciones** (Ajustes → Ventanas → Animaciones): el bloque no se movía al hacer clic y luego
  saltaba al final cuando otra cosa redibujaba la ventana. Ahora recorre la curva del estilo apenas se hace clic.

## [1.4.4] - 2026-12-14

### English

#### Features
- **Seamless boot, login and logout**: the screen no longer shows the frozen Plymouth splash between the greeter
  and the desktop. On login the greeter's content leaves and its blurred wallpaper stays; that frame is copied to
  `/dev/fb0`, which the kernel shows until Hyprland takes the screen. Hyprland's background colour
  (`misc.background_color`) is the average tone of that frame (the shell writes it to `hypr/oka/fondo.lua` and the
  colour template applies it), and the first wallpaper fades from the blurred frame to the sharp one. On logout the
  shell has already left its blurred wallpaper in `/dev/fb0` and the greeter enters over it without fading from
  black.
- **OKARU Plymouth themes** (new `okaru-plymouth` package): `okaru-bgrt` (the firmware logo, the OKARU logo below
  and its own block spinner) and `okaru` (standard, for machines without a firmware logo). After boot the greeter
  starts from the first frame of the active theme, with the logos in the same place. The installer adds the package
  when Plymouth is present and picks `okaru-bgrt` if the firmware shows its logo, `okaru` otherwise.

### Español

#### Novedades
- **Arranque, inicio y cierre de sesión sin cortes**: ya no se ve la imagen congelada de Plymouth entre el greeter y
  el escritorio. Al iniciar sesión el contenido del greeter se va y queda su fondo desenfocado; ese cuadro se copia
  a `/dev/fb0`, que es lo que el kernel muestra hasta que Hyprland toma la pantalla. El color de fondo de Hyprland
  (`misc.background_color`) es el tono medio de ese cuadro (la shell lo escribe en `hypr/oka/fondo.lua` y la
  plantilla de colores lo aplica), y el primer fondo funde del cuadro desenfocado al nítido. Al cerrar sesión la
  shell ya dejó su fondo desenfocado en `/dev/fb0` y el greeter entra sobre él sin fundir desde negro.
- **Temas de Plymouth de OKARU** (paquete nuevo `okaru-plymouth`): `okaru-bgrt` (el logo del firmware, el logo de
  OKARU abajo y su propio giro de bloques) y `okaru` (estándar, para equipos sin logo del firmware). Tras el
  arranque el greeter nace del primer cuadro del tema activo, con los logos en el mismo lugar. El instalador agrega
  el paquete si hay Plymouth y elige `okaru-bgrt` si el firmware muestra su logo, si no `okaru`.

## [1.4.3] - 2026-12-05

### English

#### Features
- **Close with ✕ everywhere it belongs**: Settings, dialogs, pickers, clipboard, notifications, tabbed panels,
  capture and the setup wizard have a ghost ✕. Panels opened from a bar widget close by clicking outside and have
  none; the launcher closes with Esc or by clicking outside. Icon buttons in headers are ghost buttons too.
- **Lock screen and greeter without the pixel look**: JetBrains Mono and Tabler icons for text, field and actions.
  The OKARU logo keeps its pixel art and now has a vertical gradient from the palette (primary → tertiary), also in
  Settings → Home. The content enters in cascade and leaves in reverse order; the greeter fades to black before
  starting the session.
- New installs get **foot** as the terminal (the system font is applied to `foot.ini`) and **Neovim with
  LazyVim** themed like OKARU as the editor (`EDITOR`/`VISUAL = nvim`).

#### Changes
- Options that are fixed by design or that nothing read are gone: `shell.show_close_buttons`,
  `shell.session.grid` (the session menu is always a grid), `shell.settings_show_advanced`, panel placement,
  position and open-near-click (also for plugin panels), `shell.corner_radius_scale`, `shell.panel_anchor_bar`,
  the tray's `detached_panel`, every look key of the bar and of capsule groups, the bar `position` and per-monitor
  bars (`[bar.<name>.monitor.*]`). Config migration 29 removes them from `settings.toml`; in a hand-written
  `config.toml` they only log an "unknown setting" warning and can be deleted.
- The greeter depends on `ttf-jetbrains-mono-nerd` instead of `ttf-bigblueterminal-nerd`.
- Released with Archives 1.0.6 and Wallpapers 1.0.2 (✕ to close) and Text Editor 1.1.1 (the scrollbar can be
  dragged, and clicking the track jumps there).

### Español

#### Novedades
- **Cerrar con ✕ donde corresponde**: Ajustes, diálogos, selectores, portapapeles, notificaciones, paneles con
  pestañas, captura y el asistente inicial tienen una ✕ fantasma. Los paneles que salen de un widget de la barra se
  cierran al hacer clic fuera y no la llevan; el lanzador se cierra con Esc o con clic fuera. Los botones de icono
  de las cabeceras también son fantasma.
- **Bloqueo y greeter sin estética pixelada**: JetBrains Mono e iconos Tabler en textos, campo y acciones. El logo
  de OKARU conserva su arte pixelado y ahora lleva un degradado vertical de la paleta (primario → terciario), también
  en Ajustes → Inicio. El contenido entra en cascada y sale en orden inverso; el greeter funde a negro antes de
  iniciar la sesión.
- Las instalaciones nuevas traen **foot** como terminal (la fuente del sistema se aplica a `foot.ini`) y **Neovim
  con LazyVim** con el tema de OKARU como editor (`EDITOR`/`VISUAL = nvim`).

#### Cambios
- Fuera las opciones fijas por diseño o que nada leía: `shell.show_close_buttons`, `shell.session.grid` (el menú
  de sesión siempre es un grid), `shell.settings_show_advanced`, la ubicación, posición y abrir junto al clic de
  los paneles (también de los plugins), `shell.corner_radius_scale`, `shell.panel_anchor_bar`, `detached_panel` de
  la bandeja, todas las claves de aspecto de la barra y de los grupos de cápsulas, `position` de la barra y las
  barras por monitor (`[bar.<name>.monitor.*]`). La migración 29 las borra de `settings.toml`; en un `config.toml`
  escrito a mano solo dan un aviso de «unknown setting» y se pueden borrar.
- El greeter depende de `ttf-jetbrains-mono-nerd` en vez de `ttf-bigblueterminal-nerd`.
- Sale con Comprimidos 1.0.6 y Fondos de pantalla 1.0.2 (✕ para cerrar) y Editor de texto 1.1.1 (la barra de
  desplazamiento se arrastra y un clic en el riel salta ahí).

## [1.4.2] - 2026-11-28

### English

#### Regressions
- Dragging files out of an archive into Files (1.4.1) kept the drag open until the extraction finished: meanwhile
  the bar, Files, the Cancel button of Archives and the shake-to-find cursor ignored the mouse. The drop now ends
  right away and the files arrive when they are extracted.

### Español

#### Regresiones
- Arrastrar archivos de un comprimido a Archivos (1.4.1) dejaba el arrastre abierto hasta terminar de extraer:
  mientras tanto la barra, Archivos, el botón Cancelar de Comprimidos y el cursor al agitar ignoraban el ratón.
  Ahora soltar termina enseguida y los archivos llegan cuando están extraídos.

## [1.4.1] - 2026-11-28

### English

#### Fixes
- Apps: dropping files from another app no longer gives up after 2 seconds. The list is read in the background
  (the window does not freeze), so dragging out of a big archive in Archives now copies once it is extracted.

#### Changes
- Apps API: the drag `prepare` callback receives `ready(ok)` and the source sends the paths when it is done;
  `ready(false)` sends nothing.
- Released with Files 1.3.1 (archives with a password) and Archives 1.0.4 (extract through symlinks, progress).

### Español

#### Correcciones
- Apps: soltar archivos desde otra app ya no se rinde a los 2 segundos. La lista se lee en segundo plano (la
  ventana no se congela), así que arrastrar desde un comprimido grande en Comprimidos copia al terminar de extraer.

#### Cambios
- API de las apps: el `prepare` del arrastre recibe `ready(ok)` y el origen envía las rutas al terminar;
  `ready(false)` no envía nada.
- Sale con Archivos 1.3.1 (comprimidos con contraseña) y Comprimidos 1.0.4 (extraer a través de enlaces, progreso).

## [1.4.0] - 2026-11-25

### English

#### Features
- **New Applications module in Settings** with three tabs:
  - **Installed**: every app with its icon; open it, pin it to the dock, hide it from the launcher (and show it again)
    and see its details: source (pacman, AUR, Flatpak or Snap), package, version, size and desktop file. From there
    it can also be **uninstalled** (asks for a second click; pkexec for pacman and Snap). The list only builds the
    rows on screen, so it opens instantly.
  - **Default apps**: browser, email, file manager, text editor, images, video, music, PDF and archives, each with
    the apps that can open it. Saved in `~/.config/mimeapps.list`.
  - **File types**: pick an app and see the types it opens, with their extensions (`.png .jpg…`), which app opens
    each one today and a switch to make it the default (or "Use for all").
- Launcher: **right-click an app to pin it to the dock** (or unpin it).
- Control center: in edit mode, **drag a card by its title** onto another to move it there (the arrows remain for
  the keyboard).
- Settings: the module list **fills the whole height** of the sidebar, and every group of a page is an always-open
  card in one scrolling column; subsections are chosen only with the tabs at the top, as in Applications.

#### Changes
- **Square everywhere**: switches, slider thumbs and tracks, radio buttons, scrollbars, indicators, progress bars,
  gauges, dots and avatars lose their pill or circle shape, in the shell and in every app.
- **2 px borders across the system** (cards, buttons, switches, inputs, menus and popups), in the Omarchy style.
- Panels, notifications and the OSD default to a **border in the theme accent** (`primary`); buttons keep theirs.
- **Softer shadows** for panels and popups (wider blur, 4 px offset, 28 % default opacity), so they no longer look
  like a second thick border.
- Settings: the option to expand every group (`shell.settings_expand_all_groups`) is gone, since groups no longer
  fold (migration 28 removes it).
- Released with Files 1.3.0, Valandy 1.1.4, Archives 1.0.3, Text Editor 1.1.0, PDF 1.0.2 and Emoji 1.0.1.
- Core: `okaru::apps` (mimeapps.list, globs2 extensions, hiding apps, owning package), `DesktopEntry::mimeTypes`,
  `pinned_apps::setPinned`, `VirtualListAdapter::onSecondaryActivate`, `ScrollView::setFillViewport`;
  `Style::borderWidth` is now 2. New test `okaru_apps`.
- CI for the app repos: `packaging/ci/instalar-nucleo.sh` builds okaru-core from an unpublished okaru ref, used when
  an app repo carries a `.okaru-core-ref` file.

#### Fixes
- Weather: the rain/snow effect of the current conditions no longer covers the card border.
- Tests: the configuration round-trip test compares by value, not text, so a newer toml++ printing the same number
  differently no longer fails it.

### Español

#### Novedades
- **Nuevo módulo Aplicaciones en Ajustes** con tres pestañas:
  - **Instaladas**: cada app con su icono; se puede abrir, fijar en el dock, ocultar del lanzador (y volver a
    mostrar) y ver sus detalles: origen (pacman, AUR, Flatpak o Snap), paquete, versión, tamaño y archivo .desktop.
    Desde ahí también se puede **desinstalar** (pide un segundo clic; pkexec para pacman y Snap). La lista solo arma
    las filas que se ven, así que abre al instante.
  - **Apps por defecto**: navegador, correo, gestor de archivos, editor de texto, imágenes, video, música, PDF y
    comprimidos, cada uno con las apps que pueden abrirlo. Se guarda en `~/.config/mimeapps.list`.
  - **Tipos de archivo**: eliges una app y ves los tipos que abre, con sus extensiones (`.png .jpg…`), qué app abre
    hoy cada uno y un interruptor para que sea la predeterminada (o «Usar para todos»).
- Lanzador: **clic derecho sobre una app para fijarla en el dock** (o quitarla).
- Centro de control: en el modo edición, **arrastra una tarjeta por su título** sobre otra para moverla ahí (las
  flechas siguen para el teclado).
- Ajustes: la lista de módulos **ocupa todo el alto** de la barra lateral, y cada grupo de una página es una tarjeta
  siempre abierta en una sola columna con scroll; las subsecciones se eligen solo con las pestañas de arriba, como
  en Aplicaciones.

#### Cambios
- **Todo cuadrado**: interruptores, botón y pista de los sliders, botones de radio, barras de scroll, indicadores,
  barras de progreso, medidores, puntos y avatares dejan la forma de píldora o círculo, en la shell y en todas las
  apps.
- **Bordes de 2 px en todo el sistema** (tarjetas, botones, interruptores, entradas, menús y ventanas emergentes),
  al estilo Omarchy.
- Paneles, notificaciones y OSD traen de fábrica un **borde con el acento del tema** (`primary`); los botones
  conservan el suyo.
- **Sombras más suaves** en paneles y ventanas emergentes (difuminado más amplio, desplazamiento de 4 px, opacidad
  de fábrica del 28 %), para que ya no parezcan un segundo borde grueso.
- Ajustes: desaparece la opción de expandir todos los grupos (`shell.settings_expand_all_groups`), porque los grupos
  ya no se pliegan (la migración 28 la quita).
- Sale junto con Archivos 1.3.0, Valandy 1.1.4, Comprimidos 1.0.3, Editor de texto 1.1.0, PDF 1.0.2 y Emoji 1.0.1.
- Núcleo: `okaru::apps` (mimeapps.list, extensiones de globs2, ocultar apps, paquete dueño), `DesktopEntry::mimeTypes`,
  `pinned_apps::setPinned`, `VirtualListAdapter::onSecondaryActivate`, `ScrollView::setFillViewport`;
  `Style::borderWidth` pasa a 2. Prueba nueva `okaru_apps`.
- CI de los repos de apps: `packaging/ci/instalar-nucleo.sh` compila okaru-core desde un ref de okaru sin publicar;
  se usa cuando el repo de una app trae un archivo `.okaru-core-ref`.

#### Correcciones
- Clima: el efecto de lluvia o nieve de las condiciones actuales ya no tapa el borde de la tarjeta.
- Pruebas: la prueba de ida y vuelta de la configuración compara valores y no texto, así que un toml++ más nuevo
  que escribe el mismo número de otra forma ya no la hace fallar.

## [1.3.10] - 2026-11-22

### English

#### Features
- **The wallpaper picker prepares its thumbnails in the background**: right after the session starts, the resident
  picker caches the thumbnail of every wallpaper of its folder on disk, at each screen's card size, so the first open
  already finds them. Two threads of their own at the lowest priority do it (they never slow down what is on screen
  or a game) and then sleep; later only new wallpapers are processed.

#### Fixes
- Files: **emptying the trash no longer shows "Items in the trash may not be modified"** for every file inside a
  trashed folder. The trash only lets its top-level items be deleted (each one with everything inside), so folders are
  no longer walked.

#### Changes
- Core: `ThumbnailService::warmDiskCache()`, disk-only thumbnails on low-priority threads.

### Español

#### Novedades
- **El selector de fondos prepara sus miniaturas en segundo plano**: al iniciar la sesión, el selector residente deja
  en la caché en disco la miniatura de cada fondo de su carpeta, al tamaño de tarjeta de cada pantalla, así que la
  primera apertura ya las encuentra. Lo hacen dos hilos propios con la prioridad más baja (no frenan lo que se ve ni
  un juego) que luego se duermen; después solo se procesan los fondos nuevos.

#### Correcciones
- Archivos: **vaciar la papelera ya no muestra «Items in the trash may not be modified»** por cada archivo de una
  carpeta enviada a la papelera. La papelera solo deja borrar sus elementos de primer nivel (cada uno con todo lo que
  contiene), así que ya no se recorren las carpetas.

#### Cambios
- Núcleo: `ThumbnailService::warmDiskCache()`, miniaturas solo a disco en hilos de baja prioridad.

## [1.3.9] - 2026-11-22

### English

#### Features
- **New wallpaper picker, okaru-wallpaper-picker** (Super + Y, the bar widget, the dashboard, Settings): your
  wallpapers in a full-screen carousel over the blurred desktop (every screen is blurred, the carousel stays on the
  focused one). Arrows, the wheel or a click browse it with a spring animation; Enter or a click on the centered one
  applies it to **all screens** by default, and the wallpaper transition is born from that image. A toolbar searches
  by name and chooses the folder (root, one subfolder or all of them), the order (name, date, random) and the screen.
  The star (or Ctrl + F) marks favorites, which come first and carry their own theme mode and palette. Thumbnails of
  the whole folder are cached on disk, and the shell decodes the image you stop on, so applying starts at once. It
  stays resident (started hidden shortly after the shell), so Super + Y opens it in a frame or two.
- IPC: `wallpaper-favorite add|remove|theme|palette`, `wallpaper-preload <path>` and `wallpaper-set --origin x,y`
  (the transition starts at that point of the desktop).

#### Fixes
- Dropdowns of layer-shell apps (the emoji picker's category) no longer highlight a row the pointer never touched:
  Hyprland sends a stray motion with the parent's coordinates when the popup takes its grab.
- **Shake to find the cursor works with a panel open**: the big cursor follows the pointer instead of appearing in
  random places, and the click that shrinks it no longer closes the panel.
- The Settings window opens 1280 px wide, so every row of tabs fits.

#### Changes
- OkaruApp: apps can stay resident (hide/show, SIGUSR1 toggles them), and full-screen layer apps can blur the
  desktop behind them and on the other screens.
- The old wallpaper panel is removed, with its options `shell.panel.wallpaper_show_names`, `wallpaper_placement`,
  `wallpaper_position` and `open_near_click_wallpaper` (migration 27 drops them from `settings.toml`).
  `panel-toggle wallpaper` now opens the picker app. The `okaru` package pulls in `okaru-wallpaper-picker`.

### Español

#### Novedades
- **Nuevo selector de fondos, okaru-wallpaper-picker** (Super + Y, el widget de la barra, el dashboard, Ajustes):
  tus fondos en un carrusel a pantalla completa sobre el escritorio desenfocado (se desenfocan todas las pantallas;
  el carrusel queda en la del foco). Las flechas, la rueda o un clic lo recorren con una animación elástica; Enter o
  un clic en el central lo aplica en **todas las pantallas** por defecto, y la transición del fondo nace desde esa
  imagen. Una barra busca por nombre y elige la carpeta (la principal, una subcarpeta o todas), el orden (nombre,
  fecha, aleatorio) y la pantalla. La estrella (o Ctrl + F) marca favoritos, que van primero y llevan su propio modo
  de tema y paleta. Las miniaturas de toda la carpeta quedan en caché en disco y el shell decodifica la imagen en la
  que te detienes, así que aplicar empieza al instante. Queda residente (la shell lo arranca oculto poco después de
  iniciar), así que Super + Y lo abre en uno o dos cuadros.
- IPC: `wallpaper-favorite add|remove|theme|palette`, `wallpaper-preload <ruta>` y `wallpaper-set --origin x,y`
  (la transición nace en ese punto del escritorio).

#### Correcciones
- Los selectores desplegables de las apps layer-shell (la categoría del selector de emojis) ya no marcan una fila
  que el puntero no tocó: Hyprland manda un movimiento suelto con las coordenadas del padre al tomar el grab.
- **Agitar para encontrar el cursor funciona con un panel abierto**: el cursor grande sigue al puntero en vez de
  aparecer en sitios al azar, y el clic que lo encoge ya no cierra el panel.
- La ventana de Ajustes se abre con 1280 px de ancho, para que quepa cada fila de pestañas.

#### Cambios
- OkaruApp: las apps pueden quedar residentes (ocultar/mostrar; SIGUSR1 las alterna) y las de capa a pantalla
  completa pueden desenfocar el escritorio detrás y en las demás pantallas.
- Se quita el panel de fondos viejo, con sus opciones `shell.panel.wallpaper_show_names`, `wallpaper_placement`,
  `wallpaper_position` y `open_near_click_wallpaper` (la migración 27 las borra de `settings.toml`).
  `panel-toggle wallpaper` ahora abre la app. El paquete `okaru` trae `okaru-wallpaper-picker`.

## [1.3.8.1] - 2026-11-22

### English

#### Fixes
- **The emoji picker opens on the monitor you are using.** It always appeared on the first (left) monitor; layer
  surfaces of OKARU apps now let the compositor place them on the focused one.
- Default window rules: **CachyOS Package Installer 2.0 floats again** (centered, 1300×800). Its window class
  changed from `org.cachyos.cachyos-pi` to `cachyos-pi`; both are matched, in Hyprland and Niri.

### Español

#### Correcciones
- **El selector de emojis se abre en el monitor que estás usando.** Siempre aparecía en el primero (el de la
  izquierda); las superficies layer-shell de las apps de OKARU ahora dejan que el compositor las ponga en el que
  tiene el foco.
- Reglas de ventana de fábrica: **CachyOS Package Installer 2.0 vuelve a abrirse flotante** (centrado, 1300×800).
  Su clase de ventana cambió de `org.cachyos.cachyos-pi` a `cachyos-pi`; se reconocen las dos, en Hyprland y Niri.

## [1.3.8] - 2026-11-22

### English

#### Features
- **okaru-launcher**, a new minimal launcher in the spirit of Raycast/oma-cast (Super + Space): a card with a large
  search field, **Suggestions** (the apps you use most), **Commands** and **Applications**, and the keys drawn as
  keycaps in the footer. **Enter on an app that is already open focuses its window**; Shift + Enter opens a new one.
  Opening is faster (the apps are read once shortly after the shell starts).
- **Spotlight style** for the launcher (Settings → Launcher → Style): only a slim search bar until you type; the
  results unfold downward.
- **Commands** in the launcher: Keyboard shortcuts, Settings, Emojis, Clipboard, Session and Wallpapers, found by
  name or keyword in English and Spanish.
- **Keyboard shortcuts view** (Super + /, or from the launcher): a short list of OKARU's built-in functions with
  short descriptions and the keys you bound to them (recognized by what each bind does), plus your own binds that
  carry a `description`.
- **Emoji picker: okaru-emoji**, its own app and package (Super + .): emojis with recents and skin tones, GIFs from
  KLIPY, kaomojis and symbols. It opens centered and **clicking an item pastes it where you were typing while the
  picker stays open**; Enter pastes and closes. Pressing the shortcut again closes it.
- **Removable devices**: connecting a USB drive, an external disk or a phone in file-transfer mode shows a small
  notification with an **Open** button that mounts it and opens it in Files; removing it shows another one.
- Accessibility: **enlarge the cursor when you shake the mouse** (Settings → Appearance → Accessibility, on by
  default, Hyprland only). The shell draws your own cursor theme, growing and following the mouse across monitors;
  it shrinks when you calm down or click.

#### Changes
- The launcher no longer has the calculator, the `/prefix` providers (wallpapers, windows, panels, session,
  updates), the app grid, categories, pinned apps or the plugin `[[launcher_provider]]` entries; those parts of
  OKARU keep their own panels and apps (Calculator, the wallpaper and session panels…). `okaru dmenu` stays.
  Its configuration is now only `style`, `width`, `track_usage` and `auto_paste`; old keys in `config.toml` only show
  an "unknown setting" warning.
- Plugins: the `launcher.*` API and `[[launcher_provider]]` entries were removed.
- Packaging: the OKARU apps are rebuilt **tied to the system libraries they were built against**, like the shell
  in 1.3.7, and `okaru` now depends on `okaru-emoji`.

### Español

#### Novedades
- **okaru-launcher**, un lanzador nuevo y minimalista al estilo Raycast/oma-cast (Super + Espacio): una tarjeta con
  un buscador grande, **Sugerencias** (las apps que más usas), **Comandos** y **Aplicaciones**, y las teclas
  dibujadas como teclas en el pie. **Enter sobre una app ya abierta enfoca su ventana**; Shift + Enter abre otra.
  Abre más rápido (las apps se leen una vez poco después de arrancar la shell).
- **Estilo Spotlight** para el lanzador (Ajustes → Lanzador → Estilo): solo una barra delgada hasta que escribes;
  los resultados se despliegan hacia abajo.
- **Comandos** en el lanzador: Atajos de teclado, Ajustes, Emojis, Portapapeles, Sesión y Fondos, que se encuentran
  por nombre o palabra clave en inglés y español.
- **Vista de atajos de teclado** (Super + /, o desde el lanzador): una lista corta de las funciones de fábrica de
  OKARU con descripciones breves y las teclas que tienes asignadas (se reconocen por lo que hace cada atajo), más
  tus propios atajos que lleven `description`.
- **Selector de emojis: okaru-emoji**, app y paquete propios (Super + .): emojis con recientes y tonos de piel, GIF
  de KLIPY, kaomojis y símbolos. Se abre centrado y **al hacer clic en algo se pega donde estabas escribiendo y el
  selector sigue abierto**; Enter pega y cierra. El mismo atajo lo cierra.
- **Dispositivos extraíbles**: al conectar una USB, un disco externo o un teléfono en modo transferencia de archivos
  aparece una notificación pequeña con el botón **Abrir**, que lo monta y lo abre en Archivos; al quitarlo avisa
  también.
- Accesibilidad: **agrandar el cursor al agitar el ratón** (Ajustes → Apariencia → Accesibilidad, activado de
  fábrica, solo en Hyprland). La shell dibuja tu propio tema de cursor, que crece y sigue al ratón entre monitores;
  encoge cuando te calmas o al hacer clic.

#### Cambios
- El lanzador ya no tiene la calculadora, los proveedores con `/prefijo` (fondos, ventanas, paneles, sesión,
  actualizaciones), la rejilla de apps, las categorías, las apps fijadas ni las entradas `[[launcher_provider]]` de
  los plugins; esas partes de OKARU conservan sus propios paneles y apps (Calculadora, los paneles de fondos y de
  sesión…). `okaru dmenu` se queda. Su configuración queda en `style`, `width`, `track_usage` y `auto_paste`; las
  claves viejas en `config.toml` solo muestran el aviso «unknown setting».
- Plugins: se quitaron la API `launcher.*` y las entradas `[[launcher_provider]]`.
- Empaquetado: las apps de OKARU se recompilan **atadas a las bibliotecas del sistema con las que se compilaron**,
  como la shell en la 1.3.7, y `okaru` ahora depende de `okaru-emoji`.

## [1.3.7] - 2026-11-20

### English

#### Fixes
- **A system update no longer leaves the login screen and the shell unable to start.** libjxl 0.13 renamed its
  library (`libjxl.so.0.12` → `0.13`) and the greeter, built against the old one, exited at boot: the screen stayed
  black and flickering. libjxl (JPEG XL images and screenshots) is now loaded when first needed, from any
  installed release from 0.7 on; without it only JPEG XL images fail.

#### Changes
- Packaging: **OKARU and the greeter are tied to the system libraries they were built against.** When an update
  would rename one of them, pacman refuses it and names the OKARU package that needs it, instead of breaking the
  system; it goes through once OKARU is published rebuilt. Libraries that declare their name to pacman are tied to
  that name (`libxml2.so=16-64`); libqalculate, libical and md4c, which do not, to their major.minor version.

### Español

#### Correcciones
- **Una actualización del sistema ya no deja sin arrancar la pantalla de inicio de sesión ni la shell.** libjxl
  0.13 cambió el nombre de su biblioteca (`libjxl.so.0.12` → `0.13`) y el greeter, compilado contra la anterior, se
  cerraba al arrancar: la pantalla quedaba en negro parpadeando. libjxl (imágenes JPEG XL y capturas) ahora se carga
  al usarse por primera vez, desde cualquier versión instalada a partir de la 0.7; sin ella solo fallan las
  imágenes JPEG XL.

#### Cambios
- Empaquetado: **OKARU y el greeter quedan atados a las bibliotecas del sistema con las que se compilaron.** Si una
  actualización le cambiaría el nombre a alguna, pacman se niega y dice qué paquete de OKARU la necesita, en vez de
  romper el sistema; pasa en cuanto se publica OKARU recompilado. Las bibliotecas que le declaran su nombre a pacman
  se atan a ese nombre (`libxml2.so=16-64`); libqalculate, libical y md4c, que no lo hacen, a su versión
  mayor.menor.

## [1.3.6] - 2026-11-18

### English

#### Features
- Installer: **every OKARU app becomes the default** for its file types in `~/.config/mimeapps.list`, which wins
  over the desktop's list (a dated backup is kept, and the rest of the file stays). Before, older associations,
  such as images with another viewer, kept winning.
- Installer: when you **keep your own configuration**, the window rules of the OKARU apps are added in a separate
  file loaded from yours (`hypr/okaru-apps.lua` or `niri/okaru/apps.kdl`), only once. An old-format
  `hyprland.conf` is not touched; the installer says where to copy the rules from.
- Installer and Niri default config: **Firefox and GTK3 apps use the Files picker** (`GTK_USE_PORTAL=1` in
  `uwsm/env` and in Niri's `environment`).

#### Fixes
- Apps: **Shift + mouse wheel scrolls sideways** (PDF reader, text editor, Files and every list that scrolls
  sideways), as in GTK and Qt.
- Text editor: **closing with unsaved changes shows the save prompt right away**. Before, the window froze until the
  next click, because it stopped drawing as soon as the close request arrived.

#### Changes
- Files 1.2.0 (Show in folder from browsers, folder picker that goes into folders), Valandy 1.1.1 (YouTube songs
  in playlists, damaged state set aside), Viewer 1.0.1 (dragging a zoomed image) and Player 1.0.1 (click to pause).
  Their changes are in their own repositories.

### Español

#### Novedades
- Instalador: **todas las apps de OKARU quedan por defecto** para sus tipos de archivo en `~/.config/mimeapps.list`,
  que manda sobre la lista del escritorio (queda una copia fechada y se conserva el resto del archivo). Antes seguían
  ganando asociaciones viejas, como las imágenes con otro visor.
- Instalador: al **conservar tu propia configuración**, las reglas de ventana de las apps de OKARU se agregan en un
  archivo aparte que se carga desde la tuya (`hypr/okaru-apps.lua` o `niri/okaru/apps.kdl`), una sola vez. Un
  `hyprland.conf` del formato viejo no se toca; el instalador indica de dónde copiar las reglas.
- Instalador y configuración de fábrica de Niri: **Firefox y las apps GTK3 usan el selector de Archivos**
  (`GTK_USE_PORTAL=1` en `uwsm/env` y en el `environment` de Niri).

#### Correcciones
- Apps: **Shift + rueda del mouse desplaza en horizontal** (lector PDF, editor de texto, Archivos y cualquier lista
  con desplazamiento lateral), como en GTK y Qt.
- Editor de texto: **al cerrar con cambios sin guardar, el aviso aparece de inmediato**. Antes la ventana se quedaba
  congelada hasta el siguiente clic, porque dejaba de dibujar en cuanto llegaba el pedido de cierre.

#### Cambios
- Archivos 1.2.0 (Mostrar en la carpeta desde los navegadores, selector que entra en las carpetas), Valandy 1.1.1
  (canciones de YouTube en las listas, estado dañado apartado), Visor 1.0.1 (arrastrar la imagen ampliada) y
  Reproductor 1.0.1 (clic para pausar). Sus cambios están en sus propios repositorios.

## [1.3.5] - 2026-11-17

### English

#### Fixes
- Hyprland (default config): a focused floating window is drawn above a maximized or fullscreen one. Before, a
  floating window opened before a maximized one (Files under Valandy) stayed hidden behind it even with focus.

#### Changes
- Files 1.1.1 updates the drives' used space while open, and Valandy 1.1.0 brings playlists by source and only
  YouTube Music songs. Their changes are in their own repositories.

### Español

#### Correcciones
- Hyprland (configuración de fábrica): una ventana flotante enfocada se dibuja encima de una maximizada o en
  pantalla completa. Antes, una flotante abierta antes que una maximizada (Archivos debajo de Valandy) quedaba
  oculta detrás aunque tuviera el foco.

#### Cambios
- Archivos 1.1.1 actualiza el espacio de los discos con la ventana abierta, y Valandy 1.1.0 trae listas por origen y
  solo canciones de YouTube Music. Sus cambios están en sus propios repositorios.

## [1.3.4] - 2026-11-16

### English

#### Features
- Valandy (`okaru-music`), OKARU's new music player, joins the `[okaru]` repository and is installed with OKARU:
  local library, lyrics and covers, Jellyfin and Subsonic servers, optional YouTube Music (with `yt-dlp`) and
  recommendations. Its changes are in its own repository.

### Español

#### Novedades
- Valandy (`okaru-music`), el nuevo reproductor de música de OKARU, entra al repositorio `[okaru]` y se instala con
  OKARU: biblioteca local, letras y carátulas, servidores Jellyfin y Subsonic, YouTube Music opcional (con `yt-dlp`)
  y recomendaciones. Sus cambios están en su propio repositorio.

## [1.3.3] - 2026-11-16

### English

#### Changes
- Palettes: only OKARU is bundled. Catppuccin, Tokyo Night, Ayu, Dracula, Eldritch, Gruvbox, Kanagawa, Nord and
  Rosé Pine now live in the okaru-palettes store, rewritten from each theme's official colors, together with ten
  new ones (Catppuccin Frappé/Macchiato, Tokyo Night Storm/Moon, Everforest, Solarized, Atom One, GitHub, Nightfox
  and Monokai). If you had one of them selected, it switches to the store version automatically.
- Fastfetch: the OKARU version is read without `pacman -Q` (about 67 ms → 9 ms) and the logo kanji has a gradient
  that follows the theme.

### Español

#### Cambios
- Paletas: solo OKARU viene integrada. Catppuccin, Tokyo Night, Ayu, Dracula, Eldritch, Gruvbox, Kanagawa, Nord y
  Rosé Pine pasan a la tienda okaru-palettes, reescritas desde los colores oficiales de cada tema, junto con diez
  nuevas (Catppuccin Frappé/Macchiato, Tokyo Night Storm/Moon, Everforest, Solarized, Atom One, GitHub, Nightfox y
  Monokai). Si tenías una elegida, pasa sola a la de la tienda.
- Fastfetch: la versión de OKARU se lee sin `pacman -Q` (de ~67 ms a ~9 ms) y el kanji del logo tiene un degradado
  que sigue al tema.

## [1.3.2] - 2026-11-16

### English

#### Changes
- Files: before copying, the total size is counted with a single query per file (type and size come with the folder
  listing), so large copies start sooner, most noticeably on hard disks and NTFS drives.

### Español

#### Cambios
- Archivos: antes de copiar, el tamaño total se cuenta con una sola consulta por archivo (el tipo y el tamaño llegan
  con el listado de la carpeta), así que las copias grandes empiezan antes, sobre todo en discos mecánicos y en NTFS.

## [1.3.1.1] - 2026-11-15

### English

#### Fixes
- `okaru msg plugins list` no longer freezes the shell while a plugin store update is running: local catalog reads
  no longer wait for the update's lock.
- Community templates from other stores (the old noctalia.dev ones) are removed from the cache, so Settings only lists
  OKARU's own templates; an enabled template that is no longer in the store is kept.
- Publishing: the apps are rebuilt with a new package release every time the core changes, so `pacman -Syu` updates
  them together with `okaru-core` (1.3.1 could not be installed because of this).

#### Changes
- The PKGBUILD no longer lists the optional dependencies of the Claude Code, Cursor and Icons plugins: they come
  from the plugin store, which shows the dependencies of each plugin.

### Español

#### Correcciones
- `okaru msg plugins list` ya no congela la shell mientras se actualiza la tienda de plugins: las lecturas locales del
  catálogo ya no esperan el candado de la actualización.
- Las plantillas de comunidad de otras tiendas (las antiguas de noctalia.dev) se borran de la caché, así que Ajustes solo
  lista las plantillas propias de OKARU; una plantilla activa que ya no esté en la tienda se conserva.
- Publicación: las apps se vuelven a compilar con una nueva versión de paquete cada vez que cambia el núcleo, así que
  `pacman -Syu` las actualiza junto con `okaru-core` (por esto la 1.3.1 no se podía instalar).

#### Cambios
- El PKGBUILD ya no lista las dependencias opcionales de los plugins Claude Code, Cursor e Iconos: vienen de la tienda
  de plugins, que muestra las dependencias de cada uno.

## [1.3.1] - 2026-11-15

### English

#### Fixes
- Community templates and palettes now always update from OKARU's own stores (`okaru-templates`, `okaru-palettes`).
  Downloaded templates used to be frozen as "local forks" that always won over the store, so they never updated; on
  a fresh install even the store's own templates froze from the second start. The leftover local catalog is removed
  once.
- An enabled template that gets updated is applied again right away, instead of waiting for the next palette change.
- Files a template no longer ships (hooks from older versions) are removed from its cache.

#### Changes
- The Claude Code, Cursor and Icons plugins moved from the shell to the plugin store (`okaru-plugins`) with the same
  ids, so their settings are kept; OKARU installs and updates them from there. The "Built-in" group in Settings →
  Plugins is gone.
- The 16 community templates were rewritten from scratch for OKARU (Claude Code, Discord, fastfetch, Heroic,
  LibreOffice, lsd, micro, Neovim, OBS, Papirus folders, Prism Launcher, Starship, Steam, Telegram, Zed, Zen):
  live reload where the app supports it, marked and reversible edits, and no repeated work when nothing changed.
- The plugin lifecycle test no longer clones the store from GitHub (it failed intermittently on slow networks).

### Español

#### Correcciones
- Las plantillas y paletas de la comunidad se actualizan siempre desde las tiendas propias de OKARU
  (`okaru-templates`, `okaru-palettes`). Las plantillas descargadas quedaban congeladas como «copias locales» que
  siempre ganaban a la tienda, así que nunca se actualizaban; en una instalación nueva, desde el segundo arranque se
  congelaban incluso las de la propia tienda. El catálogo local que quedaba se borra una vez.
- Una plantilla activa que se actualiza se vuelve a aplicar al momento, sin esperar al siguiente cambio de paleta.
- Los archivos que una plantilla ya no trae (hooks de versiones anteriores) se borran de su caché.

#### Cambios
- Los plugins Claude Code, Cursor e Iconos pasaron de la shell a la tienda de plugins (`okaru-plugins`) con los
  mismos ids, así que se conservan sus ajustes; OKARU los instala y actualiza desde ahí. Desaparece el grupo
  «Integrados» de Ajustes → Plugins.
- Las 16 plantillas de la comunidad se escribieron desde cero para OKARU (Claude Code, Discord, fastfetch, Heroic,
  LibreOffice, lsd, micro, Neovim, OBS, carpetas de Papirus, Prism Launcher, Starship, Steam, Telegram, Zed, Zen):
  recarga en vivo donde la app lo permite, cambios marcados y reversibles, y sin trabajo repetido cuando nada cambió.
- La prueba del ciclo de vida de plugins ya no clona la tienda desde GitHub (fallaba a veces con red lenta).

## [1.3.0] - 2026-11-14

### English

#### Changes
- Each app now lives in its own repository and package: `okaru-calc`, `okaru-view`, `okaru-play`, `okaru-edit`,
  `okaru-pdf`, `okaru-files` and `okaru-archive` (github.com/MrAndyVF/okaru-<app>). They build against `okaru-core`,
  have their own versions and changelogs, and are published in the same `[okaru]` repository. `okaru` depends on all
  of them, so `pacman -Syu` installs them automatically; nothing changes in how they look or work.
- The publish workflow builds the core, the shell, the greeter and every app (each from the latest tag of its
  repository) in one run.
- `okaru-core` declares `nlohmann-json`, which its headers need to build apps.
- The optional dependencies of the apps (7-Zip, CUPS, gvfs, video thumbnails, office previews) moved to their packages.

### Español

#### Cambios
- Cada app vive ahora en su propio repositorio y paquete: `okaru-calc`, `okaru-view`, `okaru-play`, `okaru-edit`,
  `okaru-pdf`, `okaru-files` y `okaru-archive` (github.com/MrAndyVF/okaru-<app>). Se compilan contra `okaru-core`,
  tienen su propia versión y changelog, y se publican en el mismo repositorio `[okaru]`. `okaru` depende de todas, así
  que `pacman -Syu` las instala solo; no cambia nada en cómo se ven ni cómo funcionan.
- El flujo de publicación compila en una sola ejecución el núcleo, la shell, el greeter y todas las apps (cada una
  desde la última etiqueta de su repositorio).
- `okaru-core` declara `nlohmann-json`, que sus cabeceras necesitan para compilar apps.
- Las dependencias opcionales de las apps (7-Zip, CUPS, gvfs, miniaturas de video, vista previa de oficina) pasaron a
  sus paquetes.

## [1.2.4] - 2026-11-14

### English

#### Changes
- The core is now a private shared library (`/usr/lib/okaru/libokaru-core.so`) used by the shell and every app,
  instead of each binary carrying its own static copy; what the apps share with each other (the file view and the PDF
  reader) lives in `libokaru-apps.so`. Binaries are much smaller and the apps no longer compile each other’s code.
- New `okaru-core` package (libraries, headers, pkg-config files and shared resources); `okaru` depends on its exact
  version. `pacman -Syu` installs it automatically. This prepares moving each app to its own repository.
- Each app ships its own translations (`/usr/share/okaru/apps/<app>/translations`); the core catalog keeps only
  what is shared.
- Packages are built without LTO, and the CI caches compilation (ccache + mold): checks now take about 2 minutes
  instead of 18–28. The version and install paths moved from a compiler flag on every file to a generated header,
  so bumping the version recompiles 5 files instead of the whole core.

#### Fixes
- Packaging: generating the shell completions failed to find the core library (it would have broken publishing).

### Español

#### Cambios
- El núcleo es ahora una biblioteca compartida privada (`/usr/lib/okaru/libokaru-core.so`) que usan la shell y todas
  las apps, en lugar de llevar cada binario su propia copia estática; lo que comparten las apps entre sí (la vista de
  archivos y el lector PDF) va en `libokaru-apps.so`. Los binarios pesan mucho menos y ninguna app compila código de
  otra.
- Paquete nuevo `okaru-core` (bibliotecas, cabeceras, pkg-config y recursos compartidos); `okaru` depende de su
  versión exacta. `pacman -Syu` lo instala solo. Prepara el paso de cada app a su propio repositorio.
- Cada app trae sus propias traducciones (`/usr/share/okaru/apps/<app>/translations`); el catálogo del núcleo solo
  conserva lo compartido.
- Los paquetes se compilan sin LTO y la CI guarda lo compilado (ccache + mold): las verificaciones tardan unos
  2 minutos en lugar de 18–28. La versión y las rutas de instalación pasaron de una opción del compilador en todos
  los archivos a una cabecera generada: subir la versión recompila 5 archivos en lugar de todo el núcleo.

#### Correcciones
- Empaquetado: al generar el autocompletado de la terminal no se encontraba la biblioteca del núcleo (habría roto la
  publicación).

## [1.2.3] - 2026-11-13

### English

#### Features
- Native VPN (replaces the vpn-manager plugin), inside OKARU's network management:
  - **VPN** tab in the control center (`okaru-vpn`): connect/disconnect, default VPN (star), details of the active
    one (state, device, IP, gateway, DNS), edit and delete.
  - Create and edit VPNs in OKARU itself, for every installed NetworkManager protocol (FortiSSL, OpenVPN, OpenConnect,
    vpnc, L2TP, PPTP, IPsec, SSTP) and WireGuard, with per-protocol fields plus advanced `key=value` options; import
    `.ovpn`, WireGuard `.conf` and Cisco `.pcf` files. Passwords are not stored in the profile: OKARU asks for them when
    connecting.
  - Auto-connect on untrusted networks with a trusted-networks list (Settings → Services → VPN and the VPN tab); off
    by default.
  - `vpn` bar widget (click: VPN tab; right click: connect or disconnect the default VPN) and a `VPN` control center
    shortcut (available, not added by default).
- Updates: “Clear update history” button in the history card (two clicks to confirm).

#### Fixes
- Updates: the history only showed updates made from the panel; it now also reads `/var/log/pacman.log`, so updates
  made with pacman, yay or cachy-update appear too (without duplicates), and “updated … ago” follows them.
- Updates: the activity graph was empty (its bars had no width).

#### Changes
- Config migration 25: the vpn-manager plugin’s widget, panel, shortcut and settings move to the native ones; its
  trusted networks and default VPN are imported once. The plugin is removed, and so is the `nm-connection-editor`
  optional dependency.

### Español

#### Novedades
- VPN nativa (reemplaza al plugin vpn-manager), dentro de la gestión de red de OKARU:
  - Pestaña **VPN** en el centro de control (`okaru-vpn`): conectar y desconectar, VPN por defecto (estrella), detalles
    de la activa (estado, dispositivo, IP, puerta de enlace, DNS), editar y borrar.
  - Crear y editar VPN desde OKARU mismo, para todos los protocolos de NetworkManager instalados (FortiSSL, OpenVPN,
    OpenConnect, vpnc, L2TP, PPTP, IPsec, SSTP) y WireGuard, con campos por protocolo y opciones avanzadas
    `clave=valor`; importar archivos `.ovpn`, `.conf` de WireGuard y `.pcf` de Cisco. Las contraseñas no se guardan en
    el perfil: OKARU las pide al conectar.
  - Autoconexión en redes que no son de confianza, con lista de redes de confianza (Ajustes → Servicios → VPN y la
    pestaña VPN); apagada de fábrica.
  - Widget `vpn` en la barra (clic: pestaña VPN; clic derecho: conectar o desconectar la VPN por defecto) y atajo
    `VPN` del centro de control (disponible, no incluido de fábrica).
- Actualizaciones: botón «Borrar el historial de actualizaciones» en la tarjeta del historial (dos clics para confirmar).

#### Correcciones
- Actualizaciones: el historial solo mostraba lo actualizado desde el panel; ahora también lee `/var/log/pacman.log`,
  así que aparece lo actualizado con pacman, yay o cachy-update (sin duplicados), y «actualizado hace…» lo sigue.
- Actualizaciones: el gráfico de actividad salía vacío (sus barras no tenían ancho).

#### Cambios
- Migración 25 de la configuración: el widget, el panel, el atajo y los ajustes del plugin vpn-manager pasan a los
  nativos; sus redes de confianza y su VPN por defecto se importan una vez. El plugin se retira, y también la
  dependencia opcional `nm-connection-editor`.

## [1.2.2] - 2026-11-13

### English

#### Features
- New app: **Archives** (`okaru-archive`), OKARU's own archive manager (libarchive, plus 7-Zip only where libarchive
  falls short):
  - Opens zip, 7z, rar, tar.*, iso, cab, deb and more in the same list view as Files; double-click enters folders or
    opens a file with its app.
  - Extract everything or the selection, to any folder, optionally into a folder named after the archive, asking
    before replacing; drag files out to any app (they are extracted on drop).
  - Passwords: AES zip, encrypted 7z (including encrypted names) and rar through 7-Zip, with the password sent on
    stdin; optional “Remember in the keyring”.
  - Edit zip, 7z and tar.*: add files (button or drop), new folders, rename (F2) and delete (Del). rar is read-only.
  - Create zip, 7z, tar.gz, tar.xz or tar.zst with four compression levels, AES-256 password and split volumes.
  - Test integrity, zip comment and properties.
  - Default app for archives; Files’ “Compress…” opens its dialog.
- Files: dragging shows the thumbnails or icons of the dragged files and how many there are.
- Files: “Clear recent history” on Recent (sidebar menu and the folder background).
- PDF reader: “Clear history” under the recent documents.
- PDF reader: fill in forms (text fields typed in place, checkboxes, radio buttons and lists), highlight or underline
  the selected text, and save (Ctrl+S) or save as (Ctrl+Shift+S); a dot in the title marks unsaved changes and closing
  asks before discarding them.

#### Fixes
- PDF forms with non-embedded Helvetica, Arial, Times or Courier rendered with spaced letters and missing glyphs: those
  families now map to the metric-compatible Liberation fonts (JetBrains Mono stays everywhere else).
- Checked boxes in PDF forms showed an empty square: ZapfDingbats now maps to D050000L from `gsfonts` (new dependency).
- PDF reader: the error shown when a file passed on the command line could not be opened was untranslated.
- Updates: with yay, updating stopped at yay’s “Packages to exclude” menu, which looked stuck. Now, like cachy-update,
  it skips that menu and the PKGBUILD reviews; the terminal only asks pacman’s [Y/n] confirmation.

#### Changes
- Installer: adds `ttf-liberation` and `7zip`. Package: `libarchive` dependency and `7zip` optional dependency.
- Default Hyprland and Niri rules float Archives (900×620).

### Español

#### Novedades
- App nueva: **Comprimidos** (`okaru-archive`), el gestor de comprimidos propio de OKARU (libarchive, y 7-Zip solo
  donde libarchive no llega):
  - Abre zip, 7z, rar, tar.*, iso, cab, deb y más con la misma vista de lista que Archivos; el doble clic entra en
    las carpetas o abre el archivo con su app.
  - Extrae todo o la selección, en cualquier carpeta, opcionalmente dentro de una con el nombre del comprimido, y
    pregunta antes de reemplazar; arrastra archivos hacia cualquier app (se extraen al soltar).
  - Contraseñas: zip AES, 7z cifrado (también los nombres) y rar mediante 7-Zip, con la contraseña por stdin;
    opción «Recordar en el llavero».
  - Edita zip, 7z y tar.*: agregar archivos (botón o soltando), carpetas nuevas, renombrar (F2) y borrar (Supr).
    Los rar son de solo lectura.
  - Crea zip, 7z, tar.gz, tar.xz o tar.zst con cuatro niveles de compresión, contraseña AES-256 y volúmenes.
  - Prueba de integridad, comentario del zip y propiedades.
  - App por defecto para los comprimidos; «Comprimir…» de Archivos abre su diálogo.
- Archivos: al arrastrar se ven las miniaturas o iconos de lo arrastrado y cuántos son.
- Archivos: «Borrar historial de recientes» en Recientes (menú del panel lateral y fondo de la carpeta).
- Lector PDF: «Borrar historial» debajo de los documentos recientes.
- Lector PDF: rellenar formularios (campos de texto escribiendo encima, casillas, opciones y listas), resaltar o
  subrayar el texto seleccionado, y guardar (Ctrl+S) o guardar como (Ctrl+Mayús+S); un punto en el título marca los
  cambios sin guardar y al cerrar pregunta antes de descartarlos.

#### Correcciones
- Los formularios PDF con Helvetica, Arial, Times o Courier sin incrustar salían con letras separadas y glifos
  perdidos: esas familias van ahora a Liberation, de medidas compatibles (JetBrains Mono sigue en todo lo demás).
- Las casillas marcadas de los formularios PDF salían como un cuadro vacío: ZapfDingbats va ahora a D050000L de
  `gsfonts` (dependencia nueva).
- Lector PDF: el error al no poder abrir un archivo pasado por la línea de comandos salía sin traducir.
- Actualizaciones: con yay, la actualización se detenía en su menú «Packages to exclude», que parecía colgado. Ahora,
  como cachy-update, salta ese menú y las revisiones de PKGBUILD; en la terminal solo pregunta la confirmación [S/n] de
  pacman.

#### Cambios
- Instalador: agrega `ttf-liberation` y `7zip`. Paquete: dependencia `libarchive` y opcional `7zip`.
- Las reglas de fábrica de Hyprland y Niri dejan flotante a Comprimidos (900×620).

## [1.2.1] - 2026-11-13

### English

#### Features
- New app: **Files** (`okaru-files`), OKARU's own file manager built on GIO/gvfs, with the shell's look:
  - List (sortable columns), icons and columns views; tabs; two panes (F3); filter and search in subfolders;
    breadcrumbs and an editable path bar; per-folder view and sort (alphabetical, folders first by default).
  - Sidebar with places (including Projects from `XDG_PROJECTS_DIR`), GTK bookmarks shared with Nautilus and
    the file chooser, drives with free space, mount, unmount and eject, network and trash.
  - Copy, move, link, trash, restore and delete with progress, conflict dialog (replace, skip, keep both,
    merge) and undo/redo; clipboard compatible with other file managers; drag and drop to and from any app.
  - Thumbnails from the shared freedesktop cache (images, PDF, video, audio, Office and more), folder colors
    (Papirus variants or recolored icons, OKARU accent included) and custom icons.
  - Preview in the columns view and Quick Look (Space): photos with zoom and pan, PDF, Word/Excel/PowerPoint
    and OpenDocument files (through LibreOffice) and text.
  - Phone storage through KDE Connect, Connect to server (SMB, SFTP, FTP, WebDAV, NFS) with passwords kept in
    the keyring, encrypted drives, and Send to (LocalSend, KDE Connect, Bluetooth, Telegram, email).
  - Batch rename, compress and extract (zip, tar, 7z, rar, iso…), Open with, properties, open a terminal
    here (kitty-floating with your login shell).
  - System file chooser: an xdg-desktop-portal backend (`FileChooser=okaru` in `<desktop>-portals.conf`).
- Native updates (the arch-updater plugin is now part of OKARU): the `updates` bar widget (reload icon, with
  an alert when a reboot is needed), the updates panel and `/arch` in the launcher. Checks pacman, AUR (yay or
  paru), Flatpak and Snap; updates with `okaru-update` in a terminal or in the background with a live log;
  history with rollback from the package cache, download size and an activity graph. Options in Settings →
  Services.

- Notification history grouped by app: one card per app with its count (`App · N`); the stack button shows the
  rest below it, and the trash on a closed group clears the whole group.

#### Fixes
- Notification action buttons are smaller and no longer cut their labels (they used to stretch evenly): in the
  popup they line up with the text, in the history they are centered.
- Installer: on Niri the stock templates are Niri's instead of Hyprland/Hyprtoolkit.
- Installer: the greeter logs into Hyprland with uwsm by default.

#### Changes
- Default file associations now include the media player (video and audio) and Files (folders).
- Files replaces Nautilus out of the box: the installer no longer installs Nautilus, Super+E opens Files,
  the dock pins it, folders open with it and it is the system file chooser.
- The arch-updater widget, panels, settings and history move to the native ones automatically (config
  migration 24).
- Default Hyprland and Niri rules float Files (1300×800) and its file chooser (1000×680).
- Optional dependencies for Files: gvfs and its backends (smb, nfs, mtp, wsdd), ffmpegthumbnailer and
  LibreOffice.
- Apps: dragging files out of an app is now possible (shared drop code), and windows accept a literal title.

### Español

#### Novedades
- App nueva: **Archivos** (`okaru-files`), el explorador de archivos propio de OKARU sobre GIO/gvfs, con la
  estética de la shell:
  - Vistas de lista (columnas ordenables), iconos y columnas; pestañas; dos paneles (F3); filtro y búsqueda
    en subcarpetas; migas y ruta editable; vista y orden por carpeta (de fábrica alfabético, carpetas
    primero).
  - Panel lateral con lugares (incluida Proyectos de `XDG_PROJECTS_DIR`), marcadores de GTK compartidos con
    Nautilus y el selector, unidades con espacio libre, montar, desmontar y expulsar, red y papelera.
  - Copiar, mover, enlazar, papelera, restaurar y borrar con progreso, diálogo de conflictos (reemplazar,
    omitir, conservar ambos, combinar) y deshacer/rehacer; portapapeles compatible con otros exploradores;
    arrastrar y soltar hacia y desde cualquier app.
  - Miniaturas de la caché compartida de freedesktop (imágenes, PDF, video, audio, Office y más), colores de
    carpeta (variantes de Papirus o iconos recoloreados, incluido el acento de OKARU) e iconos propios.
  - Previsualización en la vista de columnas y vista rápida (Espacio): fotos con zoom y arrastre, PDF,
    Word/Excel/PowerPoint y OpenDocument (con LibreOffice) y texto.
  - Almacenamiento del teléfono por KDE Connect, Conectar a servidor (SMB, SFTP, FTP, WebDAV, NFS) con
    contraseñas en el llavero, unidades cifradas y Enviar a (LocalSend, KDE Connect, Bluetooth, Telegram,
    correo).
  - Renombrado en lote, comprimir y extraer (zip, tar, 7z, rar, iso…), Abrir con, propiedades y abrir una
    terminal aquí (kitty-floating con tu shell).
  - Selector de archivos del sistema: un backend de xdg-desktop-portal (`FileChooser=okaru` en
    `<escritorio>-portals.conf`).
- Actualizaciones nativas (el plugin arch-updater pasa a ser parte de OKARU): el widget `updates` de la barra
  (icono de recarga, con aviso cuando hace falta reiniciar), el panel de actualizaciones y `/arch` en el
  lanzador. Revisa pacman, AUR (yay o paru), Flatpak y Snap; actualiza con `okaru-update` en una terminal o en
  segundo plano con registro en vivo; historial con reversión desde la caché de paquetes, tamaño de descarga y
  gráfico de actividad. Opciones en Ajustes → Servicios.

- Historial de notificaciones agrupado por app: una tarjeta por app con su número (`App · N`); el botón de pila
  muestra el resto debajo y la papelera de un grupo cerrado lo borra entero.

#### Correcciones
- Los botones de acción de las notificaciones son más pequeños y ya no cortan su texto (antes se estiraban a
  partes iguales): en el aviso se alinean con el texto y en el historial van centrados.
- Instalador: en Niri las plantillas de fábrica son las de Niri en vez de Hyprland/Hyprtoolkit.
- Instalador: el greeter entra por defecto a Hyprland con uwsm.

#### Cambios
- Las asociaciones de fábrica incluyen ahora el reproductor (video y audio) y Archivos (carpetas).
- Archivos reemplaza a Nautilus de fábrica: el instalador ya no instala Nautilus, Super+E abre Archivos, el
  dock lo fija, las carpetas se abren con él y es el selector de archivos del sistema.
- El widget, los paneles, los ajustes y el historial de arch-updater pasan solos a los nativos (migración 24
  de la configuración).
- Las reglas de fábrica de Hyprland y Niri dejan flotante a Archivos (1300×800) y a su selector (1000×680).
- Dependencias opcionales de Archivos: gvfs y sus backends (smb, nfs, mtp, wsdd), ffmpegthumbnailer y
  LibreOffice.
- Apps: ya se pueden arrastrar archivos fuera de una app (código común de soltar) y las ventanas aceptan un
  título literal.

## [1.2.0] - 2026-11-10

### English

#### Features
- The installer now leaves OKARU exactly as it is meant to look, on Hyprland and on Niri (without plugins or
  anything personal):
  - Bar: workspaces and media on the left; clock and weather in the center; tray, cat, phone, microphone,
    capture and control center on the right. This is also the default bar in the shell.
  - Light theme taken from the wallpaper (Material tonal spot) with the GTK, Qt, kitty, btop, cava and
    community templates (Steam, Heroic, Discord, Zen, LibreOffice, Neovim, Zed, starship, fastfetch…).
  - Control center cards, floating panels, notifications, OSD, dock and idle settings.
  - kitty configuration (padding, blur, cursor trail, powerline tabs, JetBrainsMono Bold).
  - Hyprland: niri-like scrolling layout, spring animations and slightly translucent windows.
  - Window rules for Steam (popups, main window, friends list, dialogs, toasts, games in fullscreen),
    Heroic, Faugus, Prism Launcher, the native Epic Games Launcher, Nautilus, LocalSend, file pickers and
    system utilities.
- The installer asks for the language (and, in Spanish, the country) and sets it as the system language.
- The installer adds the Chaotic-AUR repository and installs Firefox, LocalSend and what the Capture widget
  needs (gpu-screen-recorder, slurp).
- If you already have a configuration, the installer keeps it or replaces all of it (compositor, OKARU,
  Settings changes, kitty, fastfetch, starship) with a dated backup.
- Apps: open a file by dropping it from the file manager onto the calculator, viewer, player, editor or
  document viewer.
- Media player: MPRIS support, so the bar, `playerctl` and the media keys control it.

#### Changes
- Settings: the search field sits above the side menu, aligned with it; «Reset Page» moved to the header.
- Settings on Niri no longer shows the pages that only edit Hyprland (windows, input, environment,
  Hyprland plugins and diagnostics, Hyprland startup commands).
- New descriptions for the Settings modules.
- Without the phone component, the installer leaves the phone widget out of the bar.

### Español

#### Novedades
- El instalador deja OKARU tal como debe verse, en Hyprland y en Niri (sin plugins ni nada personal):
  - Barra: workspaces y multimedia a la izquierda; reloj y clima al centro; bandeja, gato, teléfono,
    micrófono, captura y centro de control a la derecha. También es la barra de fábrica de la shell.
  - Tema claro sacado del fondo (Material tonal spot) con las plantillas de GTK, Qt, kitty, btop, cava y de
    la comunidad (Steam, Heroic, Discord, Zen, LibreOffice, Neovim, Zed, starship, fastfetch…).
  - Tarjetas del centro de control, paneles flotantes, notificaciones, OSD, dock e inactividad.
  - Configuración de kitty (márgenes, desenfoque, estela del cursor, pestañas powerline, JetBrainsMono Bold).
  - Hyprland: layout scrolling tipo niri, animaciones con resortes y ventanas un poco translúcidas.
  - Reglas de ventana para Steam (popups, ventana principal, amigos, diálogos, avisos, juegos a pantalla
    completa), Heroic, Faugus, Prism Launcher, Epic Games Launcher nativo, Nautilus, LocalSend, selectores
    de archivos y utilidades del sistema.
- El instalador pregunta el idioma (y, en español, el país) y lo deja como idioma del sistema.
- El instalador agrega el repositorio Chaotic-AUR e instala Firefox, LocalSend y lo que necesita el widget
  Captura (gpu-screen-recorder, slurp).
- Si ya tienes configuración, el instalador la conserva o la reemplaza toda (compositor, OKARU, cambios de
  Ajustes, kitty, fastfetch, starship) con una copia fechada.
- Apps: abre un archivo soltándolo desde el explorador sobre la calculadora, el visor, el reproductor, el
  editor o el visor de documentos.
- Reproductor: soporte MPRIS, así la barra, `playerctl` y las teclas multimedia lo controlan.

#### Cambios
- Ajustes: la búsqueda va encima del menú lateral, alineada con él; «Restablecer página» pasó al encabezado.
- En Niri, Ajustes ya no muestra las páginas que solo editan Hyprland (ventanas, entrada, entorno, plugins y
  diagnóstico de Hyprland, comandos de inicio de Hyprland).
- Descripciones nuevas de los módulos de Ajustes.
- Sin el componente de teléfono, el instalador deja fuera de la barra el widget del teléfono.

## [1.1.1] - 2026-11-09

### English

#### Features
- Two new OKARU apps, with the same look as the others (your color theme, font and scale, live):
  - **Text Editor** (`okaru-edit`), modeled on GNOME Text Editor: tabs, find and replace, go to line, undo
    and redo, smart indentation, comment lines (Ctrl+/), move and duplicate lines, word wrap, line numbers,
    unsaved-changes warning, recent files, and the open files come back next time. Syntax highlighting for
    HTML, XML, JSON, JSONC, TOML, CSS, conf/ini, Lua, KDL and CSV, with colors taken from your palette. JSON,
    JSONC, TOML and XML are checked as you type and the line with the error is marked; JSON, JSONC and XML
    can be formatted (Ctrl+Shift+F), and CSV can be shown as a table. Saving is atomic and keeps the file's
    permissions and symlinks; Latin-1 files are converted to UTF-8; files changed outside the editor reload.
  - **Document Viewer** (`okaru-pdf`), modeled on Papers and built on poppler: tabs, a sidebar with page
    thumbnails or the document outline, continuous scrolling in one or two columns, zoom (fit width, fit page,
    steps, Ctrl+wheel under the pointer), rotate, night mode, search the whole document with every result
    highlighted, go to a page by number or by its printed label, select and copy text, links, password-
    protected PDFs, properties, printing through CUPS (printer, copies, page range, two-sided) and a
    presentation mode (F5). It remembers the page and zoom of every file. Even very large documents open
    and scroll smoothly.
- Photos open with the Image Viewer, also on a fresh install: it now handles 69 image types (adding EXR,
  JPEG 2000, PSD, DDS, PCX, SGI, Sun raster, WBMP, XBM, APNG and every camera RAW format), and OKARU ships
  default apps for Hyprland and Niri: images to the viewer, text files to the editor and PDF to the document
  viewer. Whatever you choose in `~/.config/mimeapps.list` still wins.
- Niri and Hyprland default configuration: the editor and the document viewer open floating and centered.

#### Fixes
- Text drawn with markup colors (for example highlighted code) kept its colors instead of being tinted with a
  single one.

#### Changes
- New package dependency: `poppler-glib`. Optional: `cups` to print from the document viewer.
- Tabs are a shared component of the apps (editor and document viewer).
- If you already have OKARU's configuration, add the rules for `dev.okaru.Editor` and `dev.okaru.Pdf` from
  `/usr/share/okaru/defaults`.

### Español

#### Novedades
- Dos apps nuevas de OKARU, con el mismo aspecto que las demás (tu tema de color, fuente y escala, en vivo):
  - **Editor de texto** (`okaru-edit`), inspirado en GNOME Text Editor: pestañas, buscar y reemplazar, ir a
    una línea, deshacer y rehacer, sangría automática, comentar líneas (Ctrl+/), mover y duplicar líneas,
    ajuste de línea, números de línea, aviso de cambios sin guardar, archivos recientes, y los archivos
    abiertos vuelven la próxima vez. Resaltado de HTML, XML, JSON, JSONC, TOML, CSS, conf/ini, Lua, KDL y
    CSV, con colores sacados de tu paleta. JSON, JSONC, TOML y XML se validan mientras escribes y se marca la
    línea del error; JSON, JSONC y XML se pueden formatear (Ctrl+Shift+F), y un CSV se puede ver como tabla.
    Guarda de forma atómica respetando los permisos y los enlaces del archivo; los archivos en Latin-1 pasan
    a UTF-8; si el archivo cambia desde fuera, se recarga.
  - **Visor de documentos** (`okaru-pdf`), inspirado en Papers y hecho sobre poppler: pestañas, barra
    lateral con miniaturas de las páginas o el índice del documento, desplazamiento continuo en una o dos
    columnas, zoom (ajustar al ancho o a la página, pasos, Ctrl+rueda bajo el puntero), girar, modo nocturno,
    buscar en todo el documento con cada resultado resaltado, ir a una página por número o por su número
    impreso, seleccionar y copiar texto, enlaces, PDF con contraseña, propiedades, imprimir con CUPS
    (impresora, copias, rango de páginas, doble cara) y modo presentación (F5). Recuerda la página y el zoom
    de cada archivo. Hasta los documentos muy grandes abren y se desplazan con fluidez.
- Las fotos se abren con el visor de imágenes, también en una instalación nueva: ahora maneja 69 tipos de
  imagen (se suman EXR, JPEG 2000, PSD, DDS, PCX, SGI, Sun raster, WBMP, XBM, APNG y todos los RAW de cámara),
  y OKARU trae apps por defecto para Hyprland y Niri: imágenes al visor, texto al editor y PDF al visor de
  documentos. Lo que elijas en `~/.config/mimeapps.list` sigue mandando.
- Configuración de fábrica de Hyprland y Niri: el editor y el visor de documentos abren flotantes y
  centrados.

#### Correcciones
- El texto dibujado con colores en el markup (por ejemplo, código resaltado) conserva sus colores en vez de
  teñirse de uno solo.

#### Cambios
- Dependencia nueva del paquete: `poppler-glib`. Opcional: `cups` para imprimir desde el visor de documentos.
- Las pestañas son un componente compartido de las apps (editor y visor de documentos).
- Si ya tienes la configuración de OKARU, agrega las reglas de `dev.okaru.Editor` y `dev.okaru.Pdf` desde
  `/usr/share/okaru/defaults`.

## [1.1.0] - 2026-11-09

### English

#### Features
- OKARU now has its own apps. Each one is a separate program with OKARU's look: it follows your color theme
  (light/dark and palette, live), your font and your scale, and uses your Validate/Cancel keys.
  - **Calculator** (`okaru-calc`), modeled on GNOME Calculator: basic, advanced, financial (GNOME's ten
    functions), programming (binary/octal/decimal/hex, word size, AND/OR/XOR/NOT, shifts, bit panel) and
    conversion modes (every libqalculate unit and currency, including less common ones such as the Colombian
    peso, with exchange rates updated on demand). Live result preview, history, `ans`, variables
    (`name = value`) and preferences (angle unit, number format, decimal places, trailing zeroes, thousands
    separators).
  - **Image Viewer** (`okaru-view`): browses the folder of the image you open, zooms under the pointer with
    the wheel, keys or double click, drag to pan, rotate, fullscreen, properties with camera data, copy, set as
    wallpaper, move to trash and show in folder. Opens PNG, JPEG, GIF and WebP (animated too), JXL, HEIF/AVIF,
    BMP, ICO, QOI, TGA, PNM, TIFF, XPM, ICNS, sharp SVG at any zoom and camera RAW. Large photos load at screen
    size first and the next and previous images are decoded ahead, so browsing is instant.
  - **Media Player** (`okaru-play`), on mpv: every format ffmpeg plays, GPU decoding, audio and subtitle
    tracks, speed, volume, the folder as a playlist that moves on by itself, fullscreen, cover and tags for
    music, and it resumes where you left off. The controls hide when the pointer is still or outside the
    window.
- Niri: display settings follow the monitor (make, model and serial) instead of the port it is plugged into,
  and a disconnected monitor keeps its settings.
- Terminal: an OKARU starship prompt of its own (user, path, git status with counters, command duration,
  per-language icons, 郁 as the symbol).

#### Fixes
- fastfetch showed some icons as blanks (PC, CPU, GPU, RAM, system, kernel, WM, terminal, font and Update);
  the kanji is centered again.
- Text fields that ask for right alignment now get it (the value next to the sliders in the desktop widgets
  editor).

#### Changes
- New package dependencies: `mpv`, `exiv2`, `gdk-pixbuf2`, `libraw`, `libjpeg-turbo` and `wl-clipboard`.
- The shell writes the active palette to `~/.local/state/okaru/palette.json`, which the apps follow.
- The default Hyprland and Niri configuration opens the apps floating and centered. If you already have
  OKARU's configuration, add the rules for `dev.okaru.Calculator`, `dev.okaru.Viewer` and `dev.okaru.Player`
  from `/usr/share/okaru/defaults`.

### Español

#### Novedades
- OKARU ahora tiene apps propias. Cada una es un programa aparte con el aspecto de OKARU: sigue tu tema de
  color (claro/oscuro y paleta, en vivo), tu fuente y tu escala, y usa tus teclas de validar y cancelar.
  - **Calculadora** (`okaru-calc`), inspirada en la de GNOME: modos básico, avanzado, financiero (las diez
    funciones de GNOME), programación (binario/octal/decimal/hexadecimal, tamaño de palabra,
    AND/OR/XOR/NOT, desplazamientos, panel de bits) y conversión (todas las unidades y divisas de
    libqalculate, también las menos comunes como el peso colombiano, con tasas de cambio que se actualizan al
    pedirlas). Vista previa del resultado mientras escribes, historial, `ans`, variables (`nombre = valor`) y
    preferencias (unidad de ángulo, formato de números, decimales, ceros finales, separador de miles).
  - **Visor de imágenes** (`okaru-view`): recorre la carpeta de la imagen que abres, acerca bajo el puntero
    con la rueda, el teclado o doble clic, se mueve arrastrando, gira, pantalla completa, propiedades con los
    datos de la cámara, copiar, usar como fondo de pantalla, mover a la papelera y mostrar en la carpeta. Abre
    PNG, JPEG, GIF y WebP (también animados), JXL, HEIF/AVIF, BMP, ICO, QOI, TGA, PNM, TIFF, XPM, ICNS, SVG
    nítido a cualquier zoom y RAW de cámara. Las fotos grandes cargan primero al tamaño de la pantalla y la
    siguiente y la anterior se decodifican de antemano, así que pasar de una a otra es inmediato.
  - **Reproductor multimedia** (`okaru-play`), sobre mpv: todos los formatos que reproduce ffmpeg,
    decodificación por GPU, pistas de audio y subtítulos, velocidad, volumen, la carpeta como lista que avanza
    sola, pantalla completa, portada y datos de la música, y retoma donde lo dejaste. Los controles se ocultan
    con el puntero quieto o fuera de la ventana.
- Niri: los ajustes de pantalla siguen al monitor (marca, modelo y serie) en vez del puerto donde está
  conectado, y un monitor desconectado conserva sus ajustes.
- Terminal: un prompt de starship propio de OKARU (usuario, ruta, estado de git con contadores, duración de
  los comandos, iconos por lenguaje, 郁 como símbolo).

#### Correcciones
- fastfetch mostraba algunos iconos en blanco (PC, CPU, GPU, RAM, sistema, kernel, WM, terminal, fuente y
  Update); el kanji vuelve a quedar centrado.
- Los campos de texto que piden alineación a la derecha ahora la tienen (el valor junto a los deslizadores en
  el editor de widgets del escritorio).

#### Cambios
- Dependencias nuevas del paquete: `mpv`, `exiv2`, `gdk-pixbuf2`, `libraw`, `libjpeg-turbo` y `wl-clipboard`.
- La shell escribe la paleta activa en `~/.local/state/okaru/palette.json`, que siguen las apps.
- La configuración de fábrica de Hyprland y Niri abre las apps flotantes y centradas. Si ya tienes la
  configuración de OKARU, agrega las reglas de `dev.okaru.Calculator`, `dev.okaru.Viewer` y `dev.okaru.Player`
  desde `/usr/share/okaru/defaults`.

## [1.0.5] - 2026-11-09

### English

#### Features
- fastfetch and starship in OKARU's style, based on Omarchy's: fastfetch shows the 郁 kanji next to the
  Hardware, Software and Age / Uptime / Update boxes, and the starship prompt uses 郁. The installer adds both
  packages and copies their configuration only if you don't have one.
- The installer adds `starship init` at the end of your login shell's file (fish, zsh or bash), after the
  CachyOS config it sources, so it is not overridden; on zsh it unloads CachyOS's powerlevel10k.
- The installer speaks English and Spanish: it follows the system language, and `OKARU_LANG=en` or
  `OKARU_LANG=es` forces one (`curl -fsSL …/install.sh | OKARU_LANG=en bash`).

#### Fixes
- The launcher's profile picture was blurry with photos that are not square; it now loads at double size,
  like the control center.

#### Changes
- The shell no longer writes `[session.power]` and `[[session.actions]]` to the greeter's `sync.toml`; the
  greeter has not used them since 1.0.4.

### Español

#### Novedades
- fastfetch y starship con el estilo de OKARU, basados en los de Omarchy: fastfetch muestra el kanji 郁 junto a
  las cajas Hardware, Software y Age / Uptime / Update, y el prompt de starship usa 郁. El instalador agrega
  los dos paquetes y copia su configuración solo si no tienes una.
- El instalador agrega `starship init` al final del archivo de tu shell de inicio de sesión (fish, zsh o bash),
  después del source de la config de CachyOS, para que no lo pise; en zsh descarga el powerlevel10k de CachyOS.
- El instalador habla inglés y español: sigue el idioma del sistema, y `OKARU_LANG=en` u `OKARU_LANG=es` fuerza
  uno (`curl -fsSL …/install.sh | OKARU_LANG=en bash`).

#### Correcciones
- La foto de perfil del lanzador se veía borrosa con fotos que no son cuadradas; ahora se carga al doble de
  tamaño, como en el centro de control.

#### Cambios
- La shell ya no escribe `[session.power]` ni `[[session.actions]]` en el `sync.toml` del greeter, que no los
  usa desde la 1.0.4.

## [1.0.4] - 2026-11-08

### English

#### Features
- Screen recording: while recording, the Capture widget shows the elapsed time and buttons to pause/resume and
  finish. The time does not advance while paused. The capture panel has the same Pause/Resume button, and
  `okaru msg capture-pause-toggle` can be bound to a shortcut.
- Panels now appear with a quick fade, like Omarchy (about 140 ms in, 110 ms out), instead of unfolding
  downwards.
- Session menu: actions are confirmed by holding their button, their key or Enter for 300 ms, as in dux-shell.
  The button fills while held; releasing early shows "Hold to confirm".
- Font weight: Settings → Appearance → Interface has a Font Weight selector that lists only the weights the
  chosen font has. All shell text follows it and bold text keeps its difference.
- Apply font to the whole system (on by default): changing the font or its weight also applies it to GTK, Qt
  (qt5ct/qt6ct), kitty (open windows reload, so starship and other terminal apps follow), VS Code, Zed and
  ghostty, using the font's Mono variant for terminals and editors.
- JetBrainsMono Nerd Font is the default font of the shell, and the installer sets it for the whole system
  (fontconfig, GTK and kitty).
- The Hyprland screen-sharing picker (xdg-desktop-portal-hyprland 1.5) follows the OKARU palette through the
  new Hyprtoolkit template.

#### Fixes
- File pickers that apps open without the portal (for example Epic Games Launcher) now float, centered, at
  900×600.
- The System panel cut the CPU load and disk names ("CP…", "… tra"); it is now wider.
- Capture widget icons were one pixel lower than the other bar icons.
- With a heavier font, the Settings sidebar cut its descriptions; it now widens to fit.
- Greeter: Tab and Enter could reach the hidden power buttons of the old panel (shut down, reboot).

#### Changes
- Settings: the "Override" badge is gone; settings changed from their default show only the revert icon,
  the same control as the OKARU pages, with the confirmation in the same row.
- Lock screen: removed the old login box, the lock screen widgets editor (and its
  `lockscreen-widgets-edit/exit/toggle-edit` commands) and `lockscreen.tint_intensity`; config migration 22
  drops them from `settings.toml`.
- Session menu: `countdown_seconds` was removed (config migration 23).
- Greeter: removed the old panel, its menus, clock and power buttons, and the options `[clock]`,
  `[appearance].hide_logo`, `password_style`, `power_buttons_position` and `scheme_selector_position`.
  Keyboard: Enter logs in, F3 / Shift+F3 change the session.
- New dependency: `ttf-jetbrains-mono-nerd`.
- Internal cleanup: about 8,000 lines of unused code removed between the shell and the greeter.

### Español

#### Novedades
- Grabación de pantalla: mientras graba, el widget Captura muestra el tiempo y botones para pausar/reanudar y
  terminar. El tiempo no avanza en pausa. El panel de captura tiene el mismo botón Pausar/Reanudar, y
  `okaru msg capture-pause-toggle` se puede asignar a un atajo.
- Los paneles aparecen con un fundido rápido, como en Omarchy (unos 140 ms al abrir y 110 ms al cerrar), en
  lugar de desplegarse hacia abajo.
- Menú de sesión: las acciones se confirman manteniendo presionado su botón, su tecla o Enter durante 300 ms,
  como en dux-shell. El botón se llena mientras tanto; si se suelta antes, avisa «Mantén presionado para
  confirmar».
- Grosor de la letra: Ajustes → Apariencia → Interfaz tiene un selector de grosor con solo los pesos que tiene
  la fuente elegida. Todo el texto de la shell lo sigue y la negrita conserva su diferencia.
- Aplicar la fuente a todo el sistema (activado por defecto): al cambiar la fuente o su grosor se aplica
  también en GTK, Qt (qt5ct/qt6ct), kitty (las ventanas abiertas se recargan, así que starship y demás apps de
  terminal la siguen), VS Code, Zed y ghostty, con la variante Mono para terminales y editores.
- JetBrainsMono Nerd Font es la fuente por defecto de la shell, y el instalador la configura en todo el sistema
  (fontconfig, GTK y kitty).
- El selector para compartir pantalla de Hyprland (xdg-desktop-portal-hyprland 1.5) sigue la paleta de OKARU con
  la nueva plantilla Hyprtoolkit.

#### Correcciones
- Los selectores de archivos que las apps abren sin el portal (por ejemplo Epic Games Launcher) ahora flotan,
  centrados, a 900×600.
- El panel Sistema cortaba la carga de CPU y los nombres de los discos («CP…», «… tra»); ahora es más ancho.
- Los iconos del widget Captura quedaban un píxel más abajo que los demás iconos de la barra.
- Con una letra más gruesa, la barra lateral de Ajustes cortaba sus frases; ahora se ensancha para que quepan.
- Greeter: Tab y Enter podían llegar a los botones de energía ocultos del panel antiguo (apagar, reiniciar).

#### Cambios
- Ajustes: ya no aparece la etiqueta «Override»; los ajustes cambiados respecto al valor por defecto solo
  muestran el icono de revertir, el mismo control de las páginas de OKARU, con la confirmación en la misma fila.
- Pantalla de bloqueo: se quitaron la caja de login antigua, el editor de widgets del bloqueo (y sus comandos
  `lockscreen-widgets-edit/exit/toggle-edit`) y `lockscreen.tint_intensity`; la migración 22 los borra de
  `settings.toml`.
- Menú de sesión: se quitó `countdown_seconds` (migración 23).
- Greeter: se quitaron el panel antiguo, sus menús, el reloj y los botones de energía, y las opciones `[clock]`,
  `[appearance].hide_logo`, `password_style`, `power_buttons_position` y `scheme_selector_position`. Teclado:
  Enter inicia sesión, F3 / Shift+F3 cambian de sesión.
- Nueva dependencia: `ttf-jetbrains-mono-nerd`.
- Limpieza interna: unas 8.000 líneas de código sin uso eliminadas entre la shell y el greeter.

## [1.0.3] - 2026-11-07

### English

#### Features
- New lock screen in the style of Omarchy: the wallpaper heavily blurred under a dark veil, the 郁 + OKARU
  logo from the installer (kanji in the accent color), the user and password in a pixel font, and logout,
  suspend, reboot and shutdown as pixel icons.
- The greeter has the same design as the lock screen, with a session selector at the bottom (click or scroll).
- Settings → Home shows the 郁 + OKARU logo at the top.
- Control center: change the profile picture from the profile card (hover the photo; up to 6 MB).
- Niri: Settings → Displays and Workspaces now work on Niri. OKARU writes its own `niri/okaru/outputs.kdl` and
  `workspaces.kdl`, checked with `niri validate`, and offers to add the two `include` lines to `config.kdl`.
- Settings → Home shows Niri and its version as the compositor.

#### Fixes
- The profile picture in the control center looked blurry.
- The weather panel cut the day names in the forecast and wrapped the time zone onto two lines.
- On Niri, Settings → Home showed the compositor as "Not detected".

#### Changes
- Keyring secrets are now stored as OKARU (`dev.okaru.Secret`); the ones saved under the old name are migrated
  automatically the first time they are read.
- New dependency: `ttf-bigblueterminal-nerd` (okaru and okaru-greeter).
- Lock screen: stronger blur by default; the tint and lock screen widgets settings were removed because the new
  design no longer shows them.
- Settings: removed per-monitor bar options and bar capsule styles that could no longer take effect.
- The stock Niri config includes the OKARU display and workspace files.

### Español

#### Novedades
- Pantalla de bloqueo nueva al estilo de Omarchy: el fondo de pantalla muy desenfocado bajo un velo oscuro,
  el logo 郁 + OKARU del instalador (el kanji en el color de acento), el usuario y la contraseña en tipografía
  pixelada, y cerrar sesión, suspender, reiniciar y apagar como iconos pixelados.
- El greeter tiene el mismo diseño que la pantalla de bloqueo, con un selector de sesión abajo (clic o rueda).
- Ajustes → Inicio muestra el logo 郁 + OKARU arriba.
- Centro de control: cambiar la foto de perfil desde la tarjeta de perfil (pasar el puntero por la foto;
  hasta 6 MB).
- Niri: Ajustes → Pantallas y Workspaces ya funcionan en Niri. OKARU escribe sus propios
  `niri/okaru/outputs.kdl` y `workspaces.kdl`, comprobados con `niri validate`, y ofrece añadir las dos líneas
  `include` a `config.kdl`.
- Ajustes → Inicio muestra Niri y su versión como compositor.

#### Correcciones
- La foto de perfil del centro de control se veía borrosa.
- El panel del clima cortaba los nombres de los días del pronóstico y partía la zona horaria en dos líneas.
- En Niri, Ajustes → Inicio mostraba el compositor como "No detectado".

#### Cambios
- Los secretos del llavero se guardan ahora como OKARU (`dev.okaru.Secret`); los guardados con el nombre
  anterior se migran solos la primera vez que se leen.
- Nueva dependencia: `ttf-bigblueterminal-nerd` (okaru y okaru-greeter).
- Pantalla de bloqueo: más desenfoque por defecto; se quitaron de Ajustes el tinte y los widgets de la pantalla
  de bloqueo, que el diseño nuevo ya no muestra.
- Ajustes: se quitaron opciones de la barra por monitor y estilos de cápsulas que ya no podían tener efecto.
- La configuración de fábrica de Niri incluye los archivos de pantallas y workspaces de OKARU.

## [1.0.2] - 2026-11-06

### English

#### Features
- The installer lets you choose the compositor, Hyprland (with uwsm) or Niri, and installs the basics for
  each one (Niri: `xdg-desktop-portal-gnome` and `xwayland-satellite`).
- Stock Niri config with OKARU's keybindings and window rules, copied to `~/.config/niri` when Niri is
  chosen.
- On Hyprland, the default bar includes the layout widget.
- Settings → Home → What's new links to the changelog of the latest release.
- Each version now has its own GitHub release with this changelog in English and Spanish.

#### Fixes
- Publishing from a `v*` tag failed with "invalid reference: origin/main".
- The new layout keybindings had Spanish descriptions in the stock config.
- Error messages shown in Settings (Hyprland, startup apps) were in Spanish with the interface in English.
- The keybindings page shows the Layouts, "Focus and move", Audio and Apps sections with translated names.

#### Regressions
- Since 1.0.1, the focus/move and per-layout keybindings were listed under Other instead of Windows.

### Español

#### Novedades
- El instalador deja elegir el compositor, Hyprland (con uwsm) o Niri, e instala lo básico de cada uno
  (Niri: `xdg-desktop-portal-gnome` y `xwayland-satellite`).
- Configuración de fábrica de Niri con los atajos y reglas de ventana de OKARU, copiada a `~/.config/niri`
  al elegir Niri.
- En Hyprland, la barra por defecto incluye el widget de layout.
- Ajustes → Inicio → Novedades enlaza al changelog de la última release.
- Cada versión tiene su propio release en GitHub con este changelog en inglés y en español.

#### Correcciones
- Publicar desde una etiqueta `v*` fallaba con "invalid reference: origin/main".
- Los atajos nuevos de layouts tenían la descripción en español en la configuración de fábrica.
- Los mensajes de error de Ajustes (Hyprland, aplicaciones de inicio) salían en español con la interfaz en
  inglés.
- La página de atajos muestra traducidas las secciones Layouts, "Foco y mover", Audio y Aplicaciones.

#### Regresiones
- Desde la 1.0.1, los atajos de foco/mover y los que dependen del layout aparecían en Otros en lugar de
  Ventanas.

## [1.0.1] - 2026-11-06

### English

#### Features
- Hyprland layouts (scrolling, dwindle, master, monocle): `Super+Alt+Space` / `Super+Alt+Shift+Space`
  cycles them, with an OSD and a new `hypr_layout` bar widget.
- Setting in Windows → Layout to change the layout of the current workspace only or of the whole
  system; per-workspace layouts survive restarts.
- Layout-aware keybindings: `Super+R`, `Super+Shift+R`, `Super+=`/`-`, `Super+Ctrl+Return`,
  `Super+Alt+=`/`-` and `Super+P`.
- Native phone integration through KDE Connect: bar widget, panel, control center card, automatic
  clipboard and recent images (replaces the Luau phone-connect module).
- VPN credentials are asked in OKARU's own dialog, without a terminal.
- Sound panel with per-application volume and system sounds; devices update live in Settings.
- OKARU's own palette (muted blues over greys and black) and identity: 郁 wallpaper, kanji logo.
- Installer through `curl` and a signed pacman repository `[okaru]`.
- OKARU's polkit agent is enabled by default.

#### Fixes
- Scrolling layout: focus and swap with `Super+arrows` now work while a window is maximized or after
  turning a floating window into a tiled one.
- On a clean install, workspaces start at 1 and the built-in modules are enabled.
- Missing dependencies (Noto fonts, accountsservice with the greeter, build dependencies).
- The installer detects the session manager by its real alias.

#### Changes
- The last references to noctalia.dev were removed.
- Optional dependencies of the built-in modules are declared in the package.
- Required CI checks on `main`; package versions come only from `v*` tags.

### Español

#### Novedades
- Layouts de Hyprland (scrolling, dwindle, master, monocle): `Super+Alt+Space` / `Super+Alt+Shift+Space`
  los recorre, con OSD y un nuevo widget de barra `hypr_layout`.
- Opción en Ventanas → Distribución para cambiar el layout solo del workspace actual o de todo el sistema;
  los layouts por workspace se conservan tras reiniciar.
- Atajos según el layout: `Super+R`, `Super+Shift+R`, `Super+=`/`-`, `Super+Ctrl+Return`,
  `Super+Alt+=`/`-` y `Super+P`.
- Integración nativa del teléfono con KDE Connect: widget de barra, panel, tarjeta del centro de control,
  portapapeles automático e imágenes recientes (reemplaza el módulo Luau phone-connect).
- Las credenciales de VPN se piden en el diálogo propio de OKARU, sin terminal.
- Panel de sonido con volumen por aplicación y sonidos del sistema; los dispositivos se actualizan en vivo
  en Ajustes.
- Paleta propia de OKARU (azules apagados sobre grises y negro) e identidad: wallpaper 郁, logo en kanji.
- Instalador por `curl` y repositorio pacman firmado `[okaru]`.
- El agente polkit de OKARU viene activado por defecto.

#### Correcciones
- Layout scrolling: el foco y el intercambio con `Super+flechas` funcionan con una ventana maximizada o tras
  pasar una flotante a mosaico.
- En una instalación limpia los workspaces empiezan en 1 y los módulos integrados quedan activados.
- Dependencias que faltaban (fuentes Noto, accountsservice con el greeter, dependencias de compilación).
- El instalador detecta el gestor de sesión por su alias real.

#### Cambios
- Se quitaron las últimas referencias a noctalia.dev.
- El paquete declara las dependencias opcionales de los módulos integrados.
- Checks de CI obligatorios en `main`; la versión del paquete sale solo de las etiquetas `v*`.

## [1.0.0] - 2026-11-03

### English

#### Features
- First release of OKARU as an independent project.

### Español

#### Novedades
- Primera versión de OKARU como proyecto independiente.
