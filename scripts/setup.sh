#!/usr/bin/env bash
# Instala as dependências de sistema no Ubuntu/Zorin (apt) ou no Arch (pacman).
set -euo pipefail

if command -v apt-get >/dev/null; then
    sudo apt-get update
    sudo apt-get install -y build-essential gdb git pkg-config zip libncurses-dev \
        libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev \
        libglu1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev
elif command -v pacman >/dev/null; then
    sudo pacman -S --needed base-devel gdb git pkgconf zip ncurses \
        alsa-lib libx11 libxrandr libxi mesa glu libxcursor libxinerama wayland libxkbcommon
else
    echo "Gerenciador de pacotes não reconhecido (esperado apt ou pacman)." >&2
    exit 1
fi

echo "Pronto. Para a interface gráfica opcional rode: make deps"
