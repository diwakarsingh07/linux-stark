hl.monitor({output="", mode="preferred", position="auto", scale="auto"})
hl.config({
  general={gaps_in=4, gaps_out=8, border_size=7, resize_on_border=true,
    col={active_border={colors={"rgba(41e9ffff)","rgba(139cddff)","rgba(123552ff)","rgba(155884ff)","rgba(55ecffff)","rgba(0f639bff)"},angle=45},inactive_border="rgba(235477dd)"}},
  decoration={rounding=11, rounding_power=1.0, active_opacity=0.40, inactive_opacity=0.40,
    blur={enabled=false}, shadow={enabled=false}},
  animations={enabled=false}
})
hl.on("hyprland.start", function()
  for _,command in ipairs({
    "dbus-update-activation-environment --systemd WAYLAND_DISPLAY XDG_CURRENT_DESKTOP",
    "systemctl --user start hyprpolkitagent.service", "waybar",
    "swaybg -i /usr/share/backgrounds/staxr/bmw.jpg -m fit",
    "staxr-reactor", "staxr-lab-tools session"
  }) do hl.exec_cmd(command) end
end)
for key,command in pairs({Return="foot", D="fuzzel", E="thunar", B="staxr-browser direct",
  H="staxr-hud", G="staxr-earth", U="staxr-update-center"}) do
  hl.bind("SUPER + "..key,hl.dsp.exec_cmd(command))
end
hl.bind("SUPER + SHIFT + Q",hl.dsp.window.close())
hl.bind("SUPER + V",hl.dsp.window.float({action="toggle"}))
hl.bind("SUPER + M",hl.dsp.window.move({workspace="special:minimized"}))
hl.bind("SUPER + SHIFT + M",hl.dsp.workspace.toggle_special("minimized"))

-- Keep the instrument panel, general work and cartography on independent desks.
hl.window_rule({ match={class="StaxrLab"}, workspace="2" })
hl.window_rule({ match={class="(org.kde.marble|marble)"}, workspace="3" })
hl.window_rule({ match={class="(firefox|foot|thunar|Thunar)"}, workspace="1" })
for i=1,3 do
  hl.bind("SUPER + "..i, hl.dsp.focus({workspace=tostring(i)}))
end
