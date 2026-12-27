#!/bin/bash
# khdays (port nativo KH 358/2 Days) - entrada do menu Ports do R36S.
# Backend GLES (KHDAYS_GPU_GLES): SDL "opengles2" sobre KMSDRM/EGL (Mali-G31) + os compute shaders do port
# em GLSL ES 3.20 (host/render/gles/gles_gpu.c). Log em /roms/ports/khdays-run.log.
cd /roms/khdays || exit 1
LOG=/roms/ports/khdays-run.log
{
  echo "== $(date)"
  echo "sessao: XDG_SESSION_TYPE=${XDG_SESSION_TYPE:-<vazio>} WAYLAND_DISPLAY=${WAYLAND_DISPLAY:-<vazio>} DISPLAY=${DISPLAY:-<vazio>}"
  SDL_VIDEODRIVER=kmsdrm ./khdays-native
  echo "rc=$?"
  sync
} > "$LOG" 2>&1
