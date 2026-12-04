--[[
  STAXR OS 2.0  ·  HYPRLAND "STARK HUD"
  ------------------------------------
  Hyprland 0.55+ configuration (Lua API, wiki.hypr.land/configuring).
  Palette: reactor cyan #00f0ff, hud teal #72e5f2, panel #050a0e.
  Edit and save: Hyprland reloads automatically.
]]

local terminal = "kitty"
local launcher = "staxr-menu"
local browser  = "staxr-browser direct"
local lab      = "staxr-hud"
local orbit    = "staxr-orbit"
local files    = "staxr-files"
local assistant = "staxr-assistant"
local mainMod  = "SUPER"

------------------
---  MONITORS  ---
------------------
hl.monitor({ output = "", mode = "preferred", position = "auto", scale = "auto" })

--------------------------------
---  ENVIRONMENT / SESSION   ---
--------------------------------
hl.env("XCURSOR_SIZE", "24")
hl.env("HYPRCURSOR_SIZE", "24")
hl.env("GDK_BACKEND", "wayland,x11")
hl.env("QT_QPA_PLATFORM", "wayland;xcb")
hl.env("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1")
hl.env("MOZ_ENABLE_WAYLAND", "1")
hl.env("ELECTRON_OZONE_PLATFORM_HINT", "auto")
hl.env("XDG_CURRENT_DESKTOP", "Hyprland")
hl.env("XDG_SESSION_TYPE", "wayland")
hl.env("XDG_SESSION_DESKTOP", "Hyprland")

hl.permission("/usr/(lib|libexec|lib64)/xdg-desktop-portal-hyprland", "screencopy", "allow")
hl.permission("/usr/(bin|local/bin)/grim", "screencopy", "allow")

-------------------------
---  LOOK AND FEEL    ---
-------------------------
hl.config({
  general = {
    gaps_in  = 6,
    gaps_out = 14,
    border_size = 2,
    col = {
      active_border   = { colors = { "rgba(00f0ffff)", "rgba(72e5f2cc)" }, angle = 45 },
      inactive_border = "rgba(1b4652aa)",
    },
    resize_on_border = true,
    allow_tearing = false,
    layout = "dwindle",
  },

  decoration = {
    rounding = 14,
    rounding_power = 3,
    active_opacity = 1.0,
    inactive_opacity = 0.94,
    fullscreen_opacity = 1.0,
    shadow = {
      enabled = true,
      range = 26,
      render_power = 3,
      color = 0x6600e5ff,
    },
    blur = {
      enabled = true,
      size = 7,
      passes = 3,
      vibrancy = 0.42,
      noise = 0.02,
      contrast = 0.95,
      brightness = 1.0,
      new_optimizations = true,
      xray = false,
    },
  },

  animations = { enabled = true },

  dwindle = {
    preserve_split = true,
    force_split = 2,
    smart_split = false,
  },

  master = { new_status = "master" },

  misc = {
    force_default_wallpaper = 0,
    disable_hyprland_logo = true,
    disable_splash_rendering = true,
    focus_on_activate = true,
    vfr = true,
    mouse_move_enables_dpms = true,
    key_press_enables_dpms = true,
  },

  input = {
    kb_layout = "us",
    follow_mouse = 1,
    sensitivity = 0,
    touchpad = {
      natural_scroll = true,
      ["tap-to-click"] = true,
      disable_while_typing = true,
      scroll_factor = 1.0,
    },
  },

  cursor = { inactive_timeout = 14 },
})

------------------
---  CURVES     ---
------------------
hl.curve("stark",    { type = "bezier", points = { {0.05, 0.9},  {0.10, 1.0} } })
hl.curve("starkOut", { type = "bezier", points = { {0.16, 1.0},  {0.30, 1.0} } })
hl.curve("starkIn",  { type = "bezier", points = { {0.70, 0.0},  {0.84, 0.0} } })
hl.curve("holo",     { type = "spring", mass = 1, stiffness = 260, damping = 26 })

--------------------
---  ANIMATIONS   ---
--------------------
hl.animation({ leaf = "global",        enabled = true, speed = 8,    bezier = "stark" })
hl.animation({ leaf = "border",        enabled = true, speed = 6,    bezier = "stark" })
hl.animation({ leaf = "windows",       enabled = true, speed = 5.2,  spring = "holo" })
hl.animation({ leaf = "windowsIn",     enabled = true, speed = 4.6,  spring = "holo", style = "popin 92%" })
hl.animation({ leaf = "windowsOut",    enabled = true, speed = 2.4,  bezier = "starkIn", style = "popin 94%" })
hl.animation({ leaf = "fadeIn",        enabled = true, speed = 2.6,  bezier = "starkOut" })
hl.animation({ leaf = "fadeOut",       enabled = true, speed = 2.0,  bezier = "starkIn" })
hl.animation({ leaf = "fade",          enabled = true, speed = 3.0,  bezier = "stark" })
hl.animation({ leaf = "layers",        enabled = true, speed = 3.4,  bezier = "stark" })
hl.animation({ leaf = "layersIn",      enabled = true, speed = 3.2,  bezier = "starkOut", style = "fade" })
hl.animation({ leaf = "layersOut",     enabled = true, speed = 1.6,  bezier = "starkIn",  style = "fade" })
hl.animation({ leaf = "fadeLayersIn",  enabled = true, speed = 2.0,  bezier = "starkOut" })
hl.animation({ leaf = "fadeLayersOut", enabled = true, speed = 1.6,  bezier = "starkIn" })
hl.animation({ leaf = "workspaces",    enabled = true, speed = 3.6,  bezier = "stark", style = "slidefade" })
hl.animation({ leaf = "workspacesIn",  enabled = true, speed = 3.4,  bezier = "starkOut", style = "slidefade" })
hl.animation({ leaf = "workspacesOut", enabled = true, speed = 3.2,  bezier = "starkIn",  style = "slidefade" })
hl.animation({ leaf = "zoomFactor",    enabled = true, speed = 6,    bezier = "stark" })

--------------------
---  LAYER RULES  ---
--------------------
-- Frosted HUD surfaces: bar, launcher, notifications.
hl.layer_rule({ match = { namespace = "^waybar$" }, blur = true })
hl.layer_rule({ match = { namespace = "^fuzzel$" }, blur = true, ignore_alpha = 0.45 })
hl.layer_rule({ match = { namespace = "^mako$" },  blur = true, ignore_alpha = 0.5 })
hl.layer_rule({ match = { namespace = "^(hyprlock|gtkgreet|selection)$" }, no_anim = true })

----------------------
---  WINDOW RULES   ---
----------------------
-- The Working Lab lives on workspace 1, right where the reactor belongs.
hl.window_rule({
  name  = "stark-lab",
  match = { title = "^Staxr Working Lab$" },
  workspace = "1 silent",
})

-- The floating reactor gauges are a pinned desktop widget.
hl.window_rule({
  name  = "reactor-gauges",
  match = { title = "^STAXR Reactor$" },
  float = true,
  pin = true,
  border_size = 0,
  rounding = 0,
  no_shadow = true,
  size = "250 136",
  move = "26 58",
})

-- JARVIS reactor overlay, pinned bottom-right above everything.
hl.window_rule({
  name  = "jarvis-hud",
  match = { title = "^JARVIS HUD$" },
  float = true,
  pin = true,
  border_size = 0,
  rounding = 0,
  no_shadow = true,
  size = "330 210",
  move = "monitor_w-360 monitor_h-250",
})

-- Atlas and file browser open as focused holo-panels.
hl.window_rule({ name = "orbit-panel", match = { title = "^Staxr Orbit$" }, float = true, size = "900 580", opacity = "0.98 0.9" })
hl.window_rule({ name = "files-panel", match = { title = "^STAXR Files$" }, float = true, size = "640 460", opacity = "0.98 0.9" })

-- Terminals and browsers get the HUD glass treatment.
hl.window_rule({ name = "terminal-glass", match = { class = "^kitty$" }, opacity = "0.95 0.88" })
hl.window_rule({ name = "browser", match = { class = "^(firefox|Navigator|firefoxdeveloperedition)$" }, workspace = "2" })
hl.window_rule({ name = "browser-opacity", match = { class = "^(firefox|Navigator)$" }, opacity = "1.0 0.95" })

-- Keep maximize requests from destroying the layout.
hl.window_rule({ name = "suppress-maximize", match = { class = ".*" }, suppress_event = "maximize" })

-- XWayland helper windows that never behave.
hl.window_rule({
  name = "fix-xwayland-drags",
  match = { class = "^$", title = "^$", xwayland = true, float = true, fullscreen = false, pin = false },
  no_focus = true,
})

--------------------
---  AUTOSTART     ---
--------------------
hl.on("hyprland.start", function()
  hl.exec_cmd("waybar")
  hl.exec_cmd("hyprpaper")
  hl.exec_cmd("hypridle")
  hl.exec_cmd("hyprpolkitagent")
  hl.exec_cmd("mako")
  hl.exec_cmd("staxr-hud")
  hl.exec_cmd("staxr-reactor")
  hl.exec_cmd("staxr-jarvis-hud")
end)

--------------------
---  KEYBINDINGS   ---
--------------------
hl.bind(mainMod .. " + Return", hl.dsp.exec_cmd(terminal))
hl.bind(mainMod .. " + Q",      hl.dsp.window.close())
hl.bind(mainMod .. " + D",      hl.dsp.exec_cmd(launcher))
hl.bind(mainMod .. " + H",      hl.dsp.exec_cmd(lab))
hl.bind(mainMod .. " + G",      hl.dsp.exec_cmd(orbit))
hl.bind(mainMod .. " + E",      hl.dsp.exec_cmd(files))
hl.bind(mainMod .. " + B",      hl.dsp.exec_cmd(browser))
hl.bind(mainMod .. " + J",      hl.dsp.exec_cmd(terminal .. " " .. assistant))
hl.bind(mainMod .. " + L",      hl.dsp.exec_cmd("hyprlock"))
hl.bind(mainMod .. " + V",      hl.dsp.window.float({ action = "toggle" }))
hl.bind(mainMod .. " + F",      hl.dsp.exec_cmd("hyprctl dispatch fullscreen 0"))
hl.bind(mainMod .. " + P",      hl.dsp.exec_cmd("hyprctl dispatch pseudo"))
hl.bind(mainMod .. " + S",      hl.dsp.workspace.toggle_special("magic"))
hl.bind(mainMod .. " + SHIFT + S", hl.dsp.window.move({ workspace = "special:magic" }))
hl.bind(mainMod .. " + SHIFT + Q", hl.dsp.exec_cmd("hyprctl dispatch exit"))
hl.bind(mainMod .. " + SHIFT + R", hl.dsp.exec_cmd("hyprctl reload"))

-- Focus
hl.bind(mainMod .. " + left",  hl.dsp.focus({ direction = "left" }))
hl.bind(mainMod .. " + right", hl.dsp.focus({ direction = "right" }))
hl.bind(mainMod .. " + up",    hl.dsp.focus({ direction = "up" }))
hl.bind(mainMod .. " + down",  hl.dsp.focus({ direction = "down" }))

-- Move the focused window
hl.bind(mainMod .. " + SHIFT + left",  hl.dsp.exec_cmd("hyprctl dispatch movewindow l"))
hl.bind(mainMod .. " + SHIFT + right", hl.dsp.exec_cmd("hyprctl dispatch movewindow r"))
hl.bind(mainMod .. " + SHIFT + up",    hl.dsp.exec_cmd("hyprctl dispatch movewindow u"))
hl.bind(mainMod .. " + SHIFT + down",  hl.dsp.exec_cmd("hyprctl dispatch movewindow d"))

-- Workspaces 1-10
for i = 1, 10 do
  local key = i % 10
  hl.bind(mainMod .. " + " .. key,         hl.dsp.focus({ workspace = i }))
  hl.bind(mainMod .. " + SHIFT + " .. key, hl.dsp.window.move({ workspace = i }))
end

-- Mouse: drag, resize, swap, scroll workspaces
hl.bind(mainMod .. " + mouse:272", hl.dsp.window.drag(),   { mouse = true })
hl.bind(mainMod .. " + mouse:273", hl.dsp.window.resize(), { mouse = true })
hl.bind(mainMod .. " + mouse_down", hl.dsp.focus({ workspace = "e+1" }))
hl.bind(mainMod .. " + mouse_up",   hl.dsp.focus({ workspace = "e-1" }))

-- HUD utilities
hl.bind("PRINT", hl.dsp.exec_cmd("grim - | wl-copy"))
hl.bind(mainMod .. " + PRINT", hl.dsp.exec_cmd("grim -g \"$(slurp)\" - | wl-copy"))

-- Laptop multimedia keys
hl.bind("XF86AudioRaiseVolume", hl.dsp.exec_cmd("wpctl set-volume -l 1 @DEFAULT_AUDIO_SINK@ 5%+"), { locked = true, repeating = true })
hl.bind("XF86AudioLowerVolume", hl.dsp.exec_cmd("wpctl set-volume @DEFAULT_AUDIO_SINK@ 5%-"),      { locked = true, repeating = true })
hl.bind("XF86AudioMute",        hl.dsp.exec_cmd("wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle"),     { locked = true, repeating = true })
hl.bind("XF86AudioMicMute",     hl.dsp.exec_cmd("wpctl set-mute @DEFAULT_AUDIO_SOURCE@ toggle"),   { locked = true, repeating = true })
hl.bind("XF86MonBrightnessUp",  hl.dsp.exec_cmd("brightnessctl -e4 -n2 set 5%+"),                  { locked = true, repeating = true })
hl.bind("XF86MonBrightnessDown", hl.dsp.exec_cmd("brightnessctl -e4 -n2 set 5%-"),                 { locked = true, repeating = true })
hl.bind("XF86AudioNext",  hl.dsp.exec_cmd("playerctl next"),       { locked = true })
hl.bind("XF86AudioPause", hl.dsp.exec_cmd("playerctl play-pause"), { locked = true })
hl.bind("XF86AudioPlay",  hl.dsp.exec_cmd("playerctl play-pause"), { locked = true })
hl.bind("XF86AudioPrev",  hl.dsp.exec_cmd("playerctl previous"),   { locked = true })

-- Touchpad gestures: three fingers swipe between workspaces.
hl.gesture({ fingers = 3, direction = "horizontal", action = "workspace" })
