#!/bin/bash
# khdays: teste de Vulkan no R36S (roda do menu Ports ou por SSH). Grava o log ao lado.
cd "$(dirname "$0")" || exit 1
LOG="$(pwd)/vulkan-info.log"
{
  echo "== $(date)"
  uname -a
  grep PRETTY_NAME /etc/os-release
  echo "-- icd.d:"; ls -l /usr/share/vulkan/icd.d/ 2>&1
  echo "-- vulkaninfo --summary:"
  vulkaninfo --summary 2>&1 | head -80
  echo "-- rc=$?"
} > "$LOG" 2>&1
echo "log em $LOG"
