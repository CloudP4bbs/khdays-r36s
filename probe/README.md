# probe: teste SDL3 GPU (Vulkan) para o R36S

`probe.c` cria uma janela SDL3 (640x480), um device SDL3 GPU com driver `vulkan`, reivindica a
swapchain, apresenta 10 frames (clear azul/roxo alternado) e despacha 10 vezes um compute pipeline
com um shader SPIR-V mínimo (`spv_min.h`, 35 palavras, `void main() {}`). É o mínimo que o renderer
do khdays-port usa (SDL3 GPU + compute shaders).

## Compilar (PC Linux x86_64)

```
# 1) sysroot: montar a imagem do CFW (ou usar um rootfs aarch64)
sudo losetup -fP --show dArkOSen_R36_xxxx.img
sudo mount -o ro /dev/loopXp2 /mnt/r36s-rootfs
export R36S_SYSROOT=/mnt/r36s-rootfs

# 2) libgcc arm64: extrair de debs libgcc-14-dev / libstdc++-14-dev (arm64)
export R36S_GCCLIB=/caminho/gccroot/usr/lib/gcc/aarch64-linux-gnu/14

# 3) SDL3 + Vulkan-Headers + probe (baixa, compila arm64 e host, valida o host)
bash build-probe.sh

# 4) validar o probe no PC (precisa X11 + Vulkan do PC)
./probe-host
# esperado: GPU: <placa> | ... ; compute pipeline: ok ; PROBE OK: 10 frames presented + 10 compute dispatches

# 5) probe-arm64 e probe-host em build/ (ou na pasta atual)
```

O probe-arm64 gerado assim usa o sysroot do dArkOSen (X11-only, glibc 2.41). Para o Arch R: montar
o rootfs do Arch R como sysroot e compilar SDL3 com `-DSDL_WAYLAND=ON` (xkbcommon novo) e rodar sob
sway (`WAYLAND_DISPLAY` setado pelo sistema).
