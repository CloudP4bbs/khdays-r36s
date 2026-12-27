#!/bin/bash
# khdays: teste de Vulkan no R36S (roda do menu Ports ou por SSH). Grava o log ao lado.
# O log tem de caber numa leitura: cada secao comeca com "-- <titulo>".
cd "$(dirname "$0")" || exit 1
LOG="$(pwd)/vulkan-info.log"

{
  echo "== $(date)"
  echo "-- sessao"
  echo "whoami=$(whoami) host=$(hostname 2>/dev/null)"
  echo "XDG_SESSION_TYPE=${XDG_SESSION_TYPE:-<vazio>} WAYLAND_DISPLAY=${WAYLAND_DISPLAY:-<vazio>} DISPLAY=${DISPLAY:-<vazio>}"
  echo "XDG_RUNTIME_DIR=${XDG_RUNTIME_DIR:-<vazio>} SDL_VIDEODRIVER=${SDL_VIDEODRIVER:-<vazio>}"
  ps -eo comm 2>/dev/null | grep -Ei 'sway|weston|emulationstation|Xorg|Xwayland' | sort -u | tr '\n' ' '
  echo
  echo "-- sistema"
  uname -a
  grep PRETTY_NAME /etc/os-release
  cat /etc/os-release | grep -Ei '^(VERSION_ID|ID|BUILD|IMAGE|CFW)' 
  echo "-- icd.d"
  ls -l /usr/share/vulkan/icd.d/ 2>&1
  for f in /usr/share/vulkan/icd.d/*.json; do [ -r "$f" ] && { echo "  $f:"; grep -E 'library_path|api_version' "$f"; }; done 2>/dev/null
  echo "-- vulkaninfo --summary"
  if command -v vulkaninfo >/dev/null 2>&1; then
    vulkaninfo --summary 2>&1 | head -80
    echo "rc=$?"
    echo "-- extensoes de instancia (WSI do loader)"
    vulkaninfo 2>&1 | awk '/^Instance Extensions: count/{f=1} f && /VK_KHR_(wayland|display|xcb|xlib)_surface|VK_EXT_headless_surface/{print} /^Instance Layers/{f=0}' | sort -u
    echo "-- extensoes de dispositivo por GPU (swapchain?)"
    vulkaninfo 2>&1 | awk '
      /deviceName *=/ { name=$0; sub(/.*= */,"",name); sub(/[ \t]+$/,"",name) }
      /^Device Extensions: count =/ { inblk=1; cnt=$NF; sw=0; next }
      inblk && /VK_KHR_swapchain[ \t]/ { sw=1 }
      inblk && /^[ \t]*$/ { printf "  %s: %s extensoes | VK_KHR_swapchain=%s\n", name, cnt, (sw ? "SIM" : "NAO"); inblk=0 }
    '
    echo "-- apiVersion/driver por GPU"
    vulkaninfo --summary 2>&1 | grep -E 'apiVersion|driverVersion|driverName|deviceName|present support' | sed 's/^[ \t]*//' | sort -u
  else
    echo "vulkaninfo NAO encontrado"
    ldconfig -p 2>/dev/null | grep -i vulkan
  fi
} > "$LOG" 2>&1

# resumo curto na tela (o menu Ports costuma nao mostrar stdout, mas o SSH mostra)
echo "===== resumo ====="
grep -E '^(PRETTY_NAME|XDG_SESSION_TYPE|-- |apiVersion|deviceName|driverName|vulkaninfo NAO)' "$LOG" | head -40
echo "log em $LOG"
