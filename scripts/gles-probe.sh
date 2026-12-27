#!/bin/bash
# gles-probe: valida EGL + OpenGL ES 3 sobre KMSDRM/GBM no R36S (roda do menu Ports).
cd /roms/khdays || exit 1
LOG=/roms/ports/gles-probe.log
{
  echo "== $(date)"
  echo "sessao: XDG_SESSION_TYPE=${XDG_SESSION_TYPE:-<vazio>} WAYLAND_DISPLAY=${WAYLAND_DISPLAY:-<vazio>} DISPLAY=${DISPLAY:-<vazio>} uid=$(id -u) groups=$(id -Gn)"
  ./gles-probe
  echo "rc=$?"
} > "$LOG" 2>&1
