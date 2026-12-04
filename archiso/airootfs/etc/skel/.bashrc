# STAXR OS · JARVIS shell

[[ $- != *i* ]] && return

PS1='\[\e[38;5;51m\]┌─[\[\e[38;5;117m\]\u@\h\[\e[38;5;51m\]]─[\[\e[38;5;45m\]\w\[\e[38;5;51m\]]\n\[\e[38;5;51m\]└─╼\[\e[38;5;51m\] \$ \[\e[0m\]'

alias ls='ls --color=auto --group-directories-first'
alias ll='ls -lAh'
alias lab='staxr-hud'
alias orbit='staxr-orbit'
alias jarvis='staxr-assistant'
alias earth='staxr-earth'
alias update-hud='hyprctl reload'

if [ -t 1 ] && [ -z "${_staxr_greeted-}" ]; then
    _staxr_greeted=1
    printf '\n\e[38;5;51m'
    if command -v figlet >/dev/null 2>&1 && [ "${COLUMNS:-80}" -ge 60 ]; then
        figlet -w "${COLUMNS:-80}" -f small 'J.A.R.V.I.S.'
    else
        printf '  *** J.A.R.V.I.S. ONLINE ***'
    fi
    printf '\e[0m\n\e[38;5;45m  STAXR OS 2.0  ·  Hyprland Stark HUD\e[0m\n'
    printf '  Owner: %s\n' "$(cat /etc/staxr/owner 2>/dev/null || echo Diwakar)"
    printf '  All systems nominal. Type "lab" to open Working Lab.\n\n'
fi
