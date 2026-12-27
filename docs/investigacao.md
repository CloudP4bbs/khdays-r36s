# Investigação (dez/2026)

## Repositórios

- **Yokimitsuro/khdays-port**: port nativo de PC, hoje Windows x64 (MSVC). Renderer em
  `port/host/render/gpu_present.c` usa **SDL3 GPU** (backends Direct3D 12 e Vulkan; shaders em
  compute: `compose2d_cs`, `raster3d_cs`, `onescreen_cs`). `port/host/app/window.c` já é SDL3.
  Host Windows-only: `context_win.c`, `files_win.c`, `instance_win.c`, `update_install_win.c`,
  `movie_hd_win.c`, `https_win.c`, `net_win.c`; existe `net_posix.c`. Issue #45 (09/11/2026):
  "A native Linux build is planned, but not ready yet". README: "Planned: Linux first, then, from
  one ARM64 build, macOS, Windows on ARM and the Nintendo Switch".
- **Yokimitsuro/khdays-decomp**: decompilação completa (CC0), base do port.
- **sonofskywalker3/khdays-358-android**: fork que segue `development`; acrescenta Android arm64
  (NDK/Gradle/Kotlin, SDLActivity, duas telas do AYN Thor, toque). Já tem o layer POSIX:
  `port/host/posix/{shim.c, android_log.c, include/windows.h, include/msvc_crt.h, include/intrin.h,
  include/dwmapi.h}`, `host/app/{context_posix.c, context_arm64.S, files_posix.c, instance_posix.c}`,
  `runtime/core/memory_posix.c`, `net_posix.c`, `movie_hd_none.c`, `https_none.c`,
  `update_install_none.c`; e no `port/CMakeLists.txt` o ramo `else()` (POSIX, não-Windows) com esses
  arquivos já listados. A única trava é o check:
  `if(NOT WIN32 AND NOT ANDROID) message(FATAL_ERROR "The native build is for x64 Windows (port/build.py) or arm64 Android (android/)")`.
- `zefie/khdays-ps5` e `cybervisi0n/khdays-libntr`: embrionários (sem release/README útil).

## Build e prepare.py

- `port/build.py` compila Windows (vcvarsall, Ninja). `port/tools/prepare.py` roda no host e usa o
  **preprocessador do MSVC** (`KHDAYS_VCVARSALL`, `cl.exe /E`) para gerar as fontes da árvore do
  decomp (`gen-x64` no PC; no Android o `build_android.py` usa `gen-arm64`).
- Logo, para compilar no Linux: destravar o CMake e dar toolchain aarch64; rodar `prepare.py` num
  Windows (Build Tools) ou adaptar o preprocessamento para clang-cl (`clang-cl /E` tem a mesma linha
  de comando em grande parte); os demais arquivos de host já existem no fork.
- `port/third_party/sdl/` fixa SDL3 3.4.12 com patch de pipeline cache Vulkan; SDL3 é compilado pelo
  CMake do port (FetchContent).

## R36S: CFW e Vulkan

Imagem do cartão analisada: dArkOSen 11112026 (Debian 13 trixie, glibc 2.41, kernel 4.4.189).

- Tem `libvulkan1 1.4.309`, `vulkaninfo`, ICDs: `mali_icd.json` -> `libmali.so` (blob g29p1 com
  `vulkan=1`, gpu=g31, winsys=gbm) e ICDs do Mesa (`panfrost`, `lvp`, ...).
- **Mas a sessão do CFW é KMSDRM** (EmulationStation em SDL2, scripts do `/opt/system` fazem
  `SDL_VIDEODRIVER=kmsdrm`; não há Xorg/Wayland no rootfs). Os logs de update do CFW mostram o ICD
  mali instalado em 08/15/2026 e libvulkan1 reinstalado em 11/11/2026, mas o changelog admite
  "end of the road for Vulkan integration, the vendor blobs are lacking support".
- Panfrost/PanVK (Vulkan 1.0 do Mesa no G31) é instável para renderer deste porte.
- **Arch R (ArcherOS 3.3.x)**: Wayland (sway) + libmali g29p1 com Vulkan 1.3 e WSI layer (doc de
  porting oficial, `vulkaninfo`/`vkcube` testados; "ports can use Vulkan too"). É o alvo garantido.
- ROCKNIX/rk3326 tem Vulkan só em kernel mainline (mais arriscado).

## Cadeia de cross-compile validada (PC Linux x86_64)

- Sysroot: a própria imagem dArkOSen montada (`sudo losetup -fP --show <img>`;
  `sudo mount -o ro /dev/loopXp2 /mnt/r36s-rootfs`; btrfs; tem `crt1.o`, `libc.so`, headers de X11,
  Wayland, EGL, libdrm). Desmontar e `losetup -d` no fim.
- libgcc: extrair os .deb arm64 de `libgcc-14-dev`/`libstdc++-14-dev` (ler o arquivo `ar` com Python;
  no Nobara não há `dpkg-deb`) e usar `clang --gcc-install-dir=<...>/lib/gcc/aarch64-linux-gnu/14
  -fuse-ld=lld`.
- SDL3 3.4.12 arm64 (estático) compilou com:
  `-DCMAKE_TOOLCHAIN_FILE=tc-arm64.cmake -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_VULKAN=ON
   -DSDL_X11=ON -DSDL_WAYLAND=OFF -DSDL_X11_XTEST=OFF -DSDL_LIBTHAI=OFF` (com o sysroot do dArkOSen:
  xkbcommon de lá não tem `XKB_VMOD_NAME_*`, então Wayland fica OFF; KMSDRM fica OFF por falta de
  `libdrm.pc`; não usar `CMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY` porque o teste de
  `-Wl,--version-script` do SDL3 falha).
- Link do probe: `b-arm64/libSDL3.a -lm -lpthread -ldl -lfribidi` (criar symlink local
  `libfribidi.so -> libfribidi.so.0` do sysroot).
- Probe SDL3 GPU (`probe/probe.c` + `probe/spv_min.h`, SPIR-V compute mínimo de 35 palavras):
  - x86_64 (X11 + RADV, RX 5700): `GPU: AMD Radeon RX 5700 (RADV NAVI10) | Mesa 26.2.6`,
    `compute pipeline: ok`, `PROBE OK: 10 frames presented + 10 compute dispatches`.
  - aarch64: `probe-arm64` ELF aarch64, 3,0 MB, glibc <= 2.38 (roda no glibc 2.41 do CFW).
    O build do SDL3 do dArkOSen é **X11-only**; no R36S (KMSDRM) não abre janela — para Arch R é
    preciso recompilar SDL3 com Wayland (xkbcommon novo do Arch R) e rodar sob sway.

## Requisitos de hardware

R36S: Cortex-A35 4x 1,3 GHz, 1 GB RAM, Mali-G31 MP2 (GLES 3.2 / Vulkan 1.3 no Arch R), tela 640x480.
Defaults pensados para o R36S: resolução interna 1x (ou 2x), antialiasing off, `picture_pace=ds`
(30 fps), `screens=one` (HUD de tela única, 4:3), sem HD pack no começo; analógico esquerdo =
movimento, direito = câmera analógica (o port já tem "analog camera" e câmera KH2 nos dois sticks).

## Teste rápido no cartão

`scripts/vulkan-r36s.sh`: rodar pelo menu Ports (ou SSH) grava `vulkan-info.log` com uname,
os-release, lista de ICDs e `vulkaninfo --summary`.
