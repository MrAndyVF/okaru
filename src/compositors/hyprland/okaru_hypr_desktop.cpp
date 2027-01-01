#include "compositors/hyprland/okaru_hypr_desktop.h"

#include "compositors/hyprland/hyprland_runtime.h"
#include "compositors/hyprland/okaru_hypr_layouts.h"
#include "compositors/hyprland/okaru_hypr_options.h"
#include "config/config_types.h"
#include "core/log.h"

#include <algorithm>

namespace okaru::hypr {
  namespace {

    constexpr Logger kLog("hypr-desktop");

    // Las etiquetas sobreviven a la recarga. TAG marca las ventanas que hizo flotar este layout, para devolver al
    // mosaico solo esas y no los diálogos que ya flotaban; RULE guarda lo que daba su regla ("1300x800" o "max").
    constexpr std::string_view kCommon = R"lua(
local LAYOUT, TAG, RULE = "lua:okaru-desktop", "okaru-desktop", "okaru-rule-"
local function run(dispatcher) hl.dispatch(dispatcher) end
local function sel(w) return "address:" .. w.address end
local function on_desktop(w) return w.workspace ~= nil and w.workspace.tiled_layout == LAYOUT end
local function untag(w, tag) run(hl.dsp.window.tag({ tag = "-" .. tag, window = sel(w) })) end
local function fullscreen(w, mode)
	run(hl.dsp.window.fullscreen_state({ internal = mode, client = mode, window = sel(w) }))
end
-- De izquierda a derecha: así vuelven al mosaico en el orden en que se veían.
local function windows()
	local list = hl.get_windows()
	table.sort(list, function(a, b)
		if a.at.x ~= b.at.x then return a.at.x < b.at.x end
		return a.at.y < b.at.y
	end)
	return list
end
-- Deja cada ventana como estaría sin este layout: en el mosaico o, si su regla la hace flotar, con el tamaño que le da.
local function release(list)
	local active, full = hl.get_active_window(), {}
	for _, w in ipairs(list) do
		local ours, rule = false, nil
		for _, tag in ipairs(w.tags or {}) do
			if tag == TAG then
				ours = true
				untag(w, tag)
			elseif tag:sub(1, #RULE) == RULE then
				rule = tag:sub(#RULE + 1)
				untag(w, tag)
			end
		end
		if ours or rule then
			local mode = w.fullscreen or 0
			if mode ~= 0 then fullscreen(w, 0) end
			local width, height = (rule or ""):match("^(%d+)x(%d+)$")
			if ours then
				if w.floating then run(hl.dsp.window.float({ action = "off", window = sel(w) })) end
			elseif width and w.floating then
				run(hl.dsp.window.resize({ x = tonumber(width), y = tonumber(height), window = sel(w) }))
				run(hl.dsp.window.center({ window = sel(w) }))
			end
			if mode == 0 and rule == "max" then mode = 1 end
			if mode ~= 0 then full[#full + 1] = { w, mode } end
		end
	end
	for _, f in ipairs(full) do fullscreen(f[1], f[2]) end -- al final: colocar otra ventana lo quitaría
	if active and #full > 0 then run(hl.dsp.focus({ window = sel(active) })) end
end
)lua";

    constexpr std::string_view kInstall = R"lua(
if okaru_desktop then return okaru_desktop() end
local STEP = 32
local before, pending = nil, false
local tiled = {} -- ventanas encajadas y el tamaño que tenían antes
local grabbed = nil -- la que mueve o redimensiona el ratón
local follow, on_border = hl.get_config("input.follow_mouse"), hl.get_config("general.resize_on_border")
local click_focus = false
local full = {} -- pantalla completa de cada ventana al entrar: Hyprland la quita al cambiar de layout
for _, w in ipairs(hl.get_windows()) do full[w.address] = w.fullscreen end

local function logical_size(m)
	local w, h = m.width / m.scale, m.height / m.scale
	if m.transform % 2 == 1 then return h, w end
	return w, h
end

-- Área libre del monitor: sin barra, sin dock y sin el borde de la ventana.
local function area(m)
	local r, b = m.reserved, hl.get_config("general.border_size")
	local w, h = logical_size(m)
	return {
		x = math.floor(m.x + r.left + b), y = math.floor(m.y + r.top + b),
		w = math.floor(w - r.left - r.right - 2 * b), h = math.floor(h - r.top - r.bottom - 2 * b),
	}
end

local function place(w, b)
	if w.size.x ~= b.w or w.size.y ~= b.h then
		run(hl.dsp.window.resize({ x = b.w, y = b.h, window = sel(w) }))
	end
	run(hl.dsp.window.move({ x = b.x, y = b.y, window = sel(w) }))
end

-- Sitio de una ventana nueva: siempre el mismo tamaño, centrada, en cascada si otra ya empieza ahí.
local function box(w, a)
	local b = { w = math.floor(a.w * 0.6), h = math.floor(a.h * 0.75) }
	b.x, b.y = a.x + (a.w - b.w) // 2, a.y + (a.h - b.h) // 2
	local others = w.workspace and hl.get_workspace_windows(w.workspace) or {}
	for _ = 1, #others do
		local taken = false
		for _, o in ipairs(others) do
			if o.floating and o.address ~= w.address
				and math.abs(o.at.x - b.x) < STEP / 2 and math.abs(o.at.y - b.y) < STEP / 2 then
				taken = true
			end
		end
		if not taken then break end
		b.x, b.y = b.x + STEP, b.y + STEP
		if b.x + b.w > a.x + a.w then b.x = a.x end
		if b.y + b.h > a.y + a.h then b.y = a.y end
	end
	return b
end

-- El mismo espacio entre ventanas que con los bordes (Ajustes → Espacio con los bordes).
local function zone_gap()
	local g = hl.get_config("general.gaps_out")
	return type(g) == "table" and g.top or tonumber(g) or 0
end

-- Devuelve la ventana al área libre. `trim` recorta en vez de mover: es lo que se espera al redimensionar.
local function fit(w, trim)
	if not w.floating or w.pinned or (w.fullscreen or 0) ~= 0 or not w.monitor or not on_desktop(w) then return end
	if w.xwayland and w.title == "" then return end -- menús de X11: los coloca la app
	local a, x, y, ww, hh = area(w.monitor), w.at.x, w.at.y, w.size.x, w.size.y
	if tiled[w.address] then -- si su mínimo no cabe en la zona, Hyprland la agranda hacia los dos lados y pisa el margen
		local g = zone_gap()
		a = { x = a.x + g, y = a.y + g, w = a.w - 2 * g, h = a.h - 2 * g }
	end
	if trim then
		local right, bottom = math.min(x + ww, a.x + a.w), math.min(y + hh, a.y + a.h)
		x, y = math.max(x, a.x), math.max(y, a.y)
		ww, hh = math.max(right - x, 120), math.max(bottom - y, 80)
	end
	ww, hh = math.min(ww, a.w), math.min(hh, a.h)
	x = math.max(a.x, math.min(x, a.x + a.w - ww))
	y = math.max(a.y, math.min(y, a.y + a.h - hh))
	if x ~= w.at.x or y ~= w.at.y or ww ~= w.size.x or hh ~= w.size.y then
		place(w, { x = x, y = y, w = ww, h = hh })
	end
end

local RULED = "okaru-ruled"

-- Guarda lo que daba la regla antes de cambiarlo, para dejarla igual al salir de este layout. Devuelve si la ventana
-- tiene regla y si es la primera vez que se guarda.
local function remember(w)
	local ruled = false
	for _, tag in ipairs(w.tags or {}) do
		if tag:sub(1, #RULE) == RULE then return true, false end
		ruled = ruled or tag == RULED or tag == RULED .. "*"
	end
	if not ruled then return false, false end
	local rule = (w.fullscreen == 1 or full[w.address] == 1) and "max" or w.floating and string.format("%dx%d", w.size.x, w.size.y)
	if rule then run(hl.dsp.window.tag({ tag = "+" .. RULE .. rule, window = sel(w) })) end
	return true, rule ~= nil
end

-- `reset`: ventana con regla que entra ahora a este layout; se le da el tamaño por defecto en vez del de su regla.
local function adopt(w, reset)
	if not w or not w.mapped or w.pinned or not w.monitor or not on_desktop(w) then return end
	if reset and w.fullscreen == 1 then fullscreen(w, 0) end
	if (w.fullscreen or 0) ~= 0 then return end
	if w.floating then
		if reset then place(w, box(w, area(w.monitor))) else fit(w) end
	else
		local b = box(w, area(w.monitor))
		run(hl.dsp.window.float({ action = "on", window = sel(w) }))
		run(hl.dsp.window.tag({ tag = "+" .. TAG, window = sel(w) }))
		place(w, b)
	end
end

-- Las reglas de Ajustes → Reglas que fijan el tamaño o maximizan no cuentan en este layout: todas las apps se abren igual.
-- Hyprland no dice qué regla tocó a una ventana, así que se releen y cada una deja además una etiqueta.
local function mark_ruled()
	local real, specs, noop = hl, {}, nil
	noop = setmetatable({}, { __index = function() return noop end, __call = function() return noop end })
	hl = setmetatable({ window_rule = function(spec) specs[#specs + 1] = spec; return noop end }, getmetatable(noop))
	local name = "oka.windowrules"
	local loaded = package.loaded[name]
	package.loaded[name] = nil
	pcall(require, name)
	package.loaded[name] = loaded
	hl = real
	for _, spec in ipairs(specs) do
		if spec.match and spec.enabled ~= false and ((spec.float and spec.size) or spec.maximize) then
			pcall(hl.window_rule, { match = spec.match, tag = "+" .. RULED })
		end
	end
end

local function opened(w)
	if w and w.monitor and not w.pinned and on_desktop(w) then adopt(w, (remember(w))) end
end

-- Con ventanas apiladas el foco va con el clic: si siguiera al puntero, cruzarlo traería otra ventana al frente.
local function mode()
	local ws = hl.get_active_workspace()
	local on = ws ~= nil and ws.tiled_layout == LAYOUT
	if on == click_focus then return end
	click_focus = on
	hl.config({
		input = { follow_mouse = (on and follow == 1) and 2 or follow },
		general = { resize_on_border = on or on_border },
	})
end

local function sync()
	mode()
	if before then return end -- a mitad de un arrastre no se toca nada
	local list, reset, left = windows(), {}, {}
	for _, w in ipairs(list) do -- antes de tocar ninguna: hacer flotar una quita el maximizado de las demás
		if not on_desktop(w) then
			left[#left + 1] = w
		elseif not w.pinned then
			reset[w.address] = select(2, remember(w))
		end
	end
	release(left)
	for _, w in ipairs(list) do adopt(w, reset[w.address]) end
	for _, w in ipairs(list) do
		if full[w.address] == 2 and w.fullscreen ~= 2 and on_desktop(w) then fullscreen(w, 2) end
	end
	full = {}
end

local function later()
	if pending then return end
	pending = true
	hl.timer(function() pending = false; sync() end, { timeout = 120, type = "oneshot" })
end

-- Zona de encaje bajo el puntero: {columna, fila} con -1 / 0 / 1 (0 = todo ese eje). En los laterales, el centro da la
-- mitad y los tramos de arriba y abajo, los cuartos. Arriba (la barra) y abajo (el dock), media pantalla a lo ancho o
-- cuartos hacia los lados; empujar hasta el borde superior, toda el área.
local BAND, TOP_FULL = 24, 8
local function zone(p)
	local m = p and hl.get_monitor_at(p.x, p.y)
	if not m then return nil end
	local w, h = logical_size(m)
	local x, y, r = p.x - m.x, p.y - m.y, m.reserved
	local left = x < math.max(BAND, r.left)
	local right = x >= w - math.max(BAND, r.right)
	local top = y < math.max(BAND / 2, r.top)
	local bottom = y >= h - math.max(BAND, r.bottom)
	local col = (left or x < w * 0.25) and -1 or (right or x > w * 0.75) and 1 or 0
	if left or right then
		return { m = m, col = col, row = (top or y < h / 3) and -1 or (bottom or y > h * 2 / 3) and 1 or 0 }
	elseif top then
		return { m = m, col = col, row = (col == 0 and y < TOP_FULL) and 0 or -1 }
	elseif bottom then
		return { m = m, col = col, row = 1 }
	end
end

-- Donde se unen dos pantallas el puntero no choca con nada: al arrastrar una ventana se retiene en el borde hasta
-- empujar PUSH píxeles, para poder encajarla ahí. Un movimiento rápido los supera de una vez y pasa sin frenarse.
-- Devuelve dónde queda el puntero.
local PUSH = 80
local home, pushed = nil, 0 -- pantalla en la que va el arrastre y cuánto se ha empujado contra su borde
local function hold(p)
	local m = p and hl.get_monitor_at(p.x, p.y)
	if not m then return p end
	if home and home.name ~= m.name then
		local x = math.max(home.x, math.min(p.x, home.x + home.w - 1))
		local y = math.max(home.y, math.min(p.y, home.y + home.h - 1))
		pushed = pushed + math.max(math.abs(p.x - x), math.abs(p.y - y))
		if pushed < PUSH then
			run(hl.dsp.cursor.move({ x = x, y = y }))
			return { x = x, y = y }
		end
		pushed = 0
	elseif not zone(p) then
		pushed = 0
	end
	local w, h = logical_size(m)
	home = { name = m.name, x = m.x, y = m.y, w = w, h = h }
	return p
end

local function zone_box(z)
	local a, b, g = area(z.m), hl.get_config("general.border_size"), zone_gap()
	local function span(start, size, side)
		start, size = start + g, size - 2 * g
		if side == 0 then return start, size end
		local half = (size - g - 2 * b) // 2
		return side < 0 and start or start + size - half, half
	end
	local r = {}
	r.x, r.w = span(a.x, a.w, z.col)
	r.y, r.h = span(a.y, a.h, z.row)
	return r
end

local function changes(w, o)
	return o.x ~= w.at.x or o.y ~= w.at.y, o.w ~= w.size.x or o.h ~= w.size.y
end

-- Solo una ventana sigue al ratón: la primera que cambia desde que se pulsó.
local function grab()
	for _, w in ipairs(hl.get_windows()) do
		local o = before[w.address]
		if o and w.floating and (w.fullscreen or 0) == 0 and (not grabbed or grabbed == w.address) then
			local moved, resized = changes(w, o)
			if moved or resized then
				grabbed = w.address
				return w, o, resized
			end
		end
	end
end

-- Al redimensionar una ventana encajada, las que comparten esa línea divisoria se ajustan con ella y el hueco se
-- mantiene. Devuelve el sitio de cada una (también el de `w`, ya limitado para que ninguna quede minúscula).
local MIN = { w = 240, h = 160 }
local function linked(w, o)
	local out = {}
	if not tiled[w.address] then return out end
	local gap = zone_gap() + 2 * hl.get_config("general.border_size")
	local now = { x = w.at.x, y = w.at.y, w = w.size.x, h = w.size.y }
	local function near(a, b) return math.abs(a - b) <= 4 end
	local function axis(pos, len, cpos, clen)
		local function shift(line, delta, side)
			if delta == 0 then return end
			-- side[ventana] = "low" si la línea es su final, "high" si es su principio
			local group, queue, both = { [w.address] = side }, { w.address }, false
			while #queue > 0 do
				local from = table.remove(queue)
				local a = before[from]
				for address, b in pairs(before) do
					if not group[address] and tiled[address] and b.ws == o.ws
						and b[cpos] < a[cpos] + a[clen] and a[cpos] < b[cpos] + b[clen] then
						local other = group[from] == "low" and "high" or "low"
						if near(other == "low" and b[pos] + b[len] or b[pos] - gap, line) then
							group[address], both = other, true
							queue[#queue + 1] = address
						end
					end
				end
			end
			if not both then return end
			for address, which in pairs(group) do
				local room = before[address][len] - MIN[len]
				if which == "low" then delta = math.max(delta, -room) else delta = math.min(delta, room) end
			end
			for address, which in pairs(group) do
				local b = before[address]
				local r = out[address] or (address == w.address and now) or { x = b.x, y = b.y, w = b.w, h = b.h }
				if which == "low" then
					r[len] = b[pos] + b[len] + delta - r[pos]
				else
					local last = r[pos] + r[len]
					r[pos] = b[pos] + delta
					r[len] = last - r[pos]
				end
				out[address] = r
			end
		end
		local start, last = now[pos] - o[pos], now[pos] + now[len] - o[pos] - o[len]
		shift(o[pos] - gap, start, "high")
		shift(o[pos] + o[len], last, "low")
	end
	axis("x", "w", "y", "h")
	axis("y", "h", "x", "w")
	return out
end

local function follow_resize(w, o, done)
	local places = linked(w, o)
	for _, other in ipairs(hl.get_windows()) do
		local r = places[other.address]
		if r and (done or other.address ~= w.address)
			and (r.x ~= other.at.x or r.y ~= other.at.y or r.w ~= other.size.x or r.h ~= other.size.y) then
			place(other, r)
		end
	end
	return places[w.address] ~= nil
end

-- La shell dibuja la vista previa: "x y ancho alto", con el borde incluido, o vacío para quitarla.
local shown = ""
local function preview(z)
	local text = ""
	if z then
		local r, b = zone_box(z), hl.get_config("general.border_size")
		text = string.format("%d %d %d %d", r.x - b, r.y - b, r.w + 2 * b, r.h + 2 * b)
	end
	if text ~= shown then
		shown = text
		run(hl.dsp.event("okaru-tile " .. text))
	end
end

local watcher
local function press()
	before, grabbed, home, pushed = {}, nil, nil, 0
	for _, w in ipairs(hl.get_windows()) do
		if w.floating and on_desktop(w) then
			before[w.address] = { x = w.at.x, y = w.at.y, w = w.size.x, h = w.size.y, ws = w.workspace.name }
		end
	end
	if watcher then watcher:set_enabled(false) end
	watcher = hl.timer(function()
		if not before then return end
		local w, o, resized = grab()
		if resized then follow_resize(w, o) end
		preview(w and not resized and zone(hold(hl.get_cursor_pos())))
	end, { timeout = 10, type = "repeat" }) -- más lento, el puntero asomaría a la otra pantalla antes de retenerlo
end

-- Al separar una ventana encajada recupera su tamaño, con el puntero en el mismo punto relativo.
local function restore(w, p)
	local t = tiled[w.address]
	tiled[w.address] = nil
	if not t or not p then return end
	local f = math.max(0, math.min(1, (p.x - w.at.x) / w.size.x))
	place(w, { x = math.floor(p.x - f * t.w), y = w.at.y, w = t.w, h = t.h })
end

-- Hyprland no avisa del fin de un arrastre: se compara cada ventana con cómo estaba al pulsar.
local function drop()
	local old, p = before, hl.get_cursor_pos()
	if watcher then watcher:set_enabled(false); watcher = nil end
	if home then p = hold(p) end
	preview(nil)
	if not old then return end
	hl.timer(function()
		before = old
		local w, o, resized = grab()
		if resized then
			if not follow_resize(w, o, true) then fit(w, true) end
		elseif w then
			local z = zone(p)
			if z then
				tiled[w.address] = tiled[w.address] or { w = o.w, h = o.h }
				-- Agarrada por un lado, su centro puede estar ya en la otra pantalla y Hyprland la daría por suya.
				if w.monitor and w.monitor.name ~= z.m.name then
					run(hl.dsp.window.move({ monitor = z.m.name, window = sel(w) }))
				end
				place(w, zone_box(z))
			else
				restore(w, p)
				fit(w)
			end
		end
		before = nil
		-- La app puede imponer su tamaño mínimo y volver a salirse; tarda en contestar.
		hl.timer(sync, { timeout = 400, type = "oneshot" })
	end, { timeout = 20, type = "oneshot" })
end

hl.layout.register("okaru-desktop", {
	recalculate = function(ctx)
		for _, t in ipairs(ctx.targets) do
			local w = t.window
			t:place(w and w.monitor and box(w, area(w.monitor)) or ctx.area)
		end
	end,
})
for _, button in ipairs({ "mouse:272", "mouse:273" }) do
	hl.bind(button, press, { non_consuming = true, ignore_mods = true })
	hl.bind(button, drop, { non_consuming = true, ignore_mods = true, release = true })
end
mark_ruled()
hl.on("window.open", opened)
hl.on("window.move_to_workspace", later)
hl.on("window.fullscreen", later)
hl.on("window.close", function(w) if w then tiled[w.address] = nil end end)
hl.on("window.active", function(w)
	if w and w.floating and on_desktop(w) then run(hl.dsp.window.alter_zorder({ mode = "top", window = sel(w) })) end
end)
hl.on("workspace.active", later)
hl.on("monitor.focused", later)
hl.on("monitor.layout_changed", later)
hl.on("layer.opened", later)
hl.on("layer.closed", later)
okaru_desktop = later
)lua";

  } // namespace

  DesktopMode desktopMode(const DockConfig& dock) {
    // Cuenta cualquier override activado, no solo el del monitor conectado: la experiencia es la misma en todos.
    const bool available = dock.enabled || std::ranges::any_of(dock.monitorOverrides, [](const auto& monitor) {
                             return monitor.enabled.value_or(false);
                           });
    return {.available = available, .byDefault = available && dock.desktopLayout};
  }

  std::string
  desktopLua(const DesktopMode& mode, const std::map<std::string, std::string>& layouts, std::string_view general) {
    std::string rules;
    if (mode.byDefault) {
      rules +=
          "hl.workspace_rule({ workspace = \"r[1-2147483647]\", layout = \"" + std::string(kDesktopLayout) + "\" })\n";
    }
    for (const auto& [workspace, layout] : layouts) {
      // Sin dock el layout no existe y Hyprland caería en dwindle: ese workspace sigue al general.
      const bool missing = !mode.available && layout == kDesktopLayout;
      if (mode.available || missing) {
        rules += liveLayoutRule(workspace, missing ? general : std::string_view(layout)) + "\n";
      }
    }
    if (!mode.available) {
      // Si quedó instalado por una shell anterior, la recarga lo quita y vuelve a pasar por aquí.
      return "if okaru_desktop then return hl.dispatch(hl.dsp.reload_config()) end\n"
          + rules
          + std::string(kCommon)
          + "release(windows())";
    }
    // Las reglas van después de registrar el layout.
    return "(function()" + std::string(kCommon) + std::string(kInstall) + "end)()\n" + rules + "okaru_desktop()";
  }

  void DesktopLayout::setMode(const DesktopMode& mode) {
    if (mode == m_mode) {
      return;
    }
    const bool installed = m_mode && m_mode->available;
    m_mode = mode;
    if (installed) {
      (void)m_runtime.request("reload"); // quita lo registrado; configreloaded aplica el modo nuevo
    } else {
      apply();
    }
  }

  void DesktopLayout::handleEvent(std::string_view event, std::string_view data) {
    constexpr std::string_view kPreview = "okaru-tile ";
    if (event == "configreloaded" && m_mode) {
      if (m_onPreview) {
        m_onPreview({}); // la recarga corta el arrastre que la mostraba
      }
      apply();
    } else if (event == "custom" && data.starts_with(kPreview) && m_onPreview) {
      m_onPreview(data.substr(kPreview.size()));
    }
  }

  void DesktopLayout::apply() {
    if (!m_runtime.configIsLua()) {
      return;
    }
    const auto layouts = parseLayoutsBlock(readOkaFile(okaFilePath("layout")));
    const auto response = m_runtime.request("eval " + desktopLua(*m_mode, layouts, generalLayout(m_runtime)));
    if (response.has_value() && !response->empty() && !response->starts_with("ok")) {
      kLog.warn("desktop layout: {}", *response);
    }
  }

} // namespace okaru::hypr
