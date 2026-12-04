# Loaded by interactive Bash shells from the STAXR account's bashrc.
case $- in *i*) ;; *) return ;; esac
if [[ -t 1 && ${TERM:-dumb} != dumb && -z ${NO_COLOR+x} ]]; then
    printf '\n\033[38;5;39m  ┌── STAXR OS ─────────────┐\n'
    printf '  │  \033[1;96mWelcome Mr. DSR\033[0;38;5;39m        │\n'
    printf '  └───────────────────────┘\033[0m\n\n'
else
    printf '\nWelcome Mr. DSR\n\n'
fi
