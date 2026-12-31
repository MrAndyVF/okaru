--[es] Reglas de ventana. Administrado por OKARU (Ajustes → Reglas).
--[en] Window rules. Managed by OKARU (Settings → Rules).

--[es] Notificaciones de apps sin robar el foco
--[en] App notifications do not steal focus
hl.window_rule({ match = { title = "(?i)notification|toast" }, no_initial_focus = true })

-- Picture in picture
hl.window_rule({ match = { title = "^(Picture in picture|Picture-in-Picture)$" }, float = true, pin = true })

--[es] Ajustes y diálogos de OKARU
--[en] OKARU settings and dialogs
hl.window_rule({ match = { class = "^dev\\.okaru\\.Okaru" }, float = true, size = { 1280, 920 } })
--[es] Apps de OKARU
--[en] OKARU apps
hl.window_rule({ match = { class = "^dev\\.okaru\\.Calculator$" }, float = true, center = true, size = { 440, 760 } })
hl.window_rule({ match = { class = "^dev\\.okaru\\.Viewer$" }, float = true, center = true, size = { 1000, 720 } })
hl.window_rule({ match = { class = "^dev\\.okaru\\.Player$" }, float = true, center = true, size = { 1100, 700 } })
hl.window_rule({ match = { class = "^dev\\.okaru\\.Editor$" }, float = true, center = true, size = { 1100, 760 } })
hl.window_rule({ match = { class = "^dev\\.okaru\\.FilePicker$" }, float = true, center = true, size = { 1000, 680 } })
hl.window_rule({ match = { class = "^dev\\.okaru\\.Files$" }, float = true, center = true, size = { 1300, 800 } })
hl.window_rule({ match = { class = "^dev\\.okaru\\.Archive$" }, float = true, center = true, size = { 900, 620 } })
hl.window_rule({ match = { class = "^dev\\.okaru\\.Monitor$" }, float = true, center = true, opacity = 0.85, size = { 1550, 950 } })
hl.window_rule({ match = { class = "^dev\\.okaru\\.Pdf$" }, float = true, center = true, size = { 760, 960 }, opacity = 1 })
--[es] Valandy: todo el espacio, fuera del mosaico
--[en] Valandy: the whole workspace, outside the tiling
hl.window_rule({ match = { class = "^dev\\.okaru\\.Music$" }, maximize = true })

--[es] Una flotante enfocada se dibuja encima de la maximizada o en pantalla completa (Hyprland la deja debajo si
--[en] A focused floating window is drawn above a maximized or fullscreen one (Hyprland leaves it below if it
--[es] se abrió antes: Archivos quedaba tapado por Valandy)
--[en] was opened first: Files ended up hidden behind Valandy)
hl.on("window.active", function(w)
	if w and w.floating then
		hl.dispatch(hl.dsp.window.alter_zorder({ mode = "top", window = "address:" .. w.address }))
	end
end)

--[es] Terminal flotante (Super+T)
--[en] Floating terminal (Super+T)
hl.window_rule({ match = { class = "^foot-floating$" }, float = true, center = true, opacity = 0.85, size = { 1550, 950 } })
--[es] Terminal en mosaico (Super+Enter)
--[en] Tiled terminal (Super+Enter)
hl.window_rule({ match = { class = "^foot-tiling$" }, opacity = 0.85 })
--[es] Fastfetch (Super+Alt+F): del tamaño de su contenido, que fija foot
--[en] Fastfetch (Super+Alt+F): sized to its content, set by foot
hl.window_rule({ match = { class = "^okaru-fastfetch$" }, float = true, center = true, opacity = 0.85 })

-- LocalSend
hl.window_rule({ match = { class = "^org\\.localsend\\.localsend_app$" }, float = true, center = true, size = { 600, 800 } })

--[es] Selector de archivos del portal y selector de pantalla para compartir
--[en] Portal file chooser and screen-sharing picker
hl.window_rule({ match = { class = "^xdg-desktop-portal(-gtk)?$" }, float = true, center = true, size = { 900, 600 } })
--[es] Selectores que la app abre por su cuenta, sin portal (p. ej. Epic Games Launcher)
--[en] File choosers an app opens itself, without the portal (e.g. Epic Games Launcher)
hl.window_rule({ match = { title = "^(Open File|Open Files|Open Folder|Select File|Select Folder|Save File|Save As|Abrir archivo|Abrir carpeta|Seleccionar archivo|Seleccionar carpeta|Guardar como)$" }, float = true, center = true, size = { 900, 600 } })
hl.window_rule({ match = { class = "^(hyprland-share-picker)$" }, float = true, center = true, size = { 750, 500 } })

--[es] Steam: los popups flotan, la ventana principal va en mosaico a todo lo ancho
--[en] Steam: popups float, the main window is tiled at full width
hl.window_rule({ match = { class = "^steam$" }, float = true })
hl.window_rule({ match = { class = "^steam$", title = "^Steam$" }, tile = true, scrolling_width = 1 })
hl.window_rule({ match = { class = "^steam$", title = "^Friends List" }, size = { 400, 700 } })
--[es] Chats y diálogos: Steam recuerda tamaños de pantalla completa. Solo con título: los menús desplegables
--[en] Chats and dialogs: Steam remembers fullscreen sizes. Only with a title: drop-down menus
--[es] (título vacío) deben quedar donde Steam los pone
--[en] (empty title) must stay where Steam puts them
hl.window_rule({ match = { class = "^steam$", title = "^.+$", float = true }, max_size = { 1000, 850 }, center = true })
hl.window_rule({ match = { class = "^steam$", title = "^notificationtoasts" }, pin = true, no_initial_focus = true })
--[es] Juegos de Steam en pantalla completa
--[en] Steam games in fullscreen
hl.window_rule({ match = { class = "^steam_app_" }, fullscreen = true })

--[es] Launchers de juegos en mosaico a todo lo ancho (Heroic, Faugus, Prism y Epic Games Launcher nativo)
--[en] Game launchers tiled at full width (Heroic, Faugus, Prism and native Epic Games Launcher)
hl.window_rule({ match = { class = "^(heroic|io\\.github\\.Faugus\\.faugus-launcher|org\\.prismlauncher\\.PrismLauncher|EpicGamesLauncher)$" }, tile = true, scrolling_width = 1 })

--[es] Utilidades del sistema flotantes y centradas
--[en] System utilities, floating and centered
hl.window_rule({
	match = { class = "^(pavucontrol|blueman-manager|nm-connection-editor|org\\.gnome\\.FileRoller|org\\.gnome\\.DiskUtility|com\\.github\\.wwmm\\.easyeffects|org\\.kde\\.kdeconnect\\.app|nwg-look|qt[56]ct|goverlay|org\\.cachyos\\.(KernelManager|scx-manager|hello|cachyos-pi)|cachyos-pi|nvidia-settings|btrfs-assistant|io\\.missioncenter\\.MissionCenter)$" },
	float = true,
	center = true,
	size = { 1100, 720 },
})

--[es] Superficies de la shell: sin animaciones de Hyprland (la shell tiene las suyas)
--[en] Shell surfaces: no Hyprland animations (the shell has its own)
hl.layer_rule({ name = "shell", match = { namespace = "^okaru-(bar-.+|notification|dock|panel|attached-panel|osd|window-switcher)$" }, no_anim = true })
