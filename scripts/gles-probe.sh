#!/bin/bash
# gles-probe: valida EGL + OpenGL ES 3 (e compute shaders) sobre KMSDRM/GBM no R36S.
# Roda do menu Ports. Deixa o log em /roms/ports/gles-probe.log
cd /roms/khdays || exit 1
LOG=/roms/ports/gles-probe.log
{
  echo "== $(date)"
  echo "sessao: XDG_SESSION_TYPE=${XDG_SESSION_TYPE:-<vazio>} WAYLAND_DISPLAY=${WAYLAND_DISPLAY:-<vazio>} DISPLAY=${DISPLAY:-<vazio>} uid=$(id -u) groups=$(id -Gn)"
  echo "---- gles-probe-gemini (dlopen de libdrm/libgbm/libEGL/libGLESv2; testa GLES 3.2/3.1/3.0/2.0 e compute) ----"
  ./gles-probe-gemini
  echo "rc=$?"
  echo "---- gles-probe-mine (linkado -lEGL -lGLESv2 -lgbm -ldrm; desenha 200 quadros e mede fps) ----"
  ./gles-probe-mine
  echo "rc=$?"
} > "$LOG" 2>&1
