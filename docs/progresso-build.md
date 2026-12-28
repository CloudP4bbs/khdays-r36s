# Progresso do build Linux aarch64 (R36S) — 27/12/2026

Registro do que ja foi feito no PC Windows (laptop), do que trava e do proximo passo.
Base de codigo: fork `sonofskywalker3/khdays-358-android` (clone raso + submodulo
`external/khdays-decomp`), copia local em `C:\Users\Admin\khdays-358-android`, branch `r36s-linux`.

## 1. Feito

- **VS Build Tools 2022** (MSVC 14.44 + Windows SDK 10.0.26100) instalado no laptop: e o que
  `port/tools/prepare.py` exige (preprocessador `cl.exe /E`).
- **prepare.py rodou com sucesso**: `python port/tools/prepare.py --out build/port/gen-arm64
  --no-routes` -> 24.411 fontes (16.299 patched), 24.425 arquivos reescritos com referencias,
  `sources.cmake` gravado em `build/port/gen-arm64` (~16 min, 2,2 GB RAM). Precisa de
  `USERPROFILE`/`HOMEDRIVE`/`HOMEPATH`/`USERNAME` exportados (o shell do Hermes nao herda).
- **Sysroot arm64 montado** em `C:\Users\Admin\r36s-sysroot\rootfs`:
  - rootfs Debian 13 trixie arm64 (imagem docker `debian:trixie` arm64, 49,8 MB) extraido com
    Python (tar do MSYS quebrava nos symlinks);
  - + 37 .deb de `deb.debian.org` trixie/arm64 (indice `Packages.xz`): `libc6-dev`,
    `linux-libc-dev`, `libstdc++-14-dev`, `libgcc-14-dev`, `libdrm-dev`, `libgbm-dev`,
    `libvulkan-dev`, `libwayland-dev`, `wayland-protocols`, `libxkbcommon-dev`,
    `libasound2-dev`, `libegl-dev`, `libgles-dev`, `libglvnd-dev`, `libudev-dev`, `libdbus-1-dev`,
    X11 (`libx11-dev`, `libxext-dev`, `libxrandr-dev`, ...), `libfribidi-dev`, `libharfbuzz-dev`,
    `libfreetype-dev`, `libthai-dev`, `libsecret-1-dev`, `libibus-1.0-dev`, `libpulse-dev`,
    `libelf-dev`, `zlib1g-dev`, `libpng-dev`.
  - **Symlinks materializados** (arquivo -> copia; diretorio -> juncao `mklink /J`): o `ld.lld`
    nao abre symlink dentro do sysroot ("Invalid argument") e o script `libc.so` aponta para
    `/lib/...`, que na imagem e symlink para `usr/lib`.
- **Toolchain de cross** `port/tools/tc-aarch64-linux.cmake` (clang 23 MSYS2 `clang64` + ld.lld +
  `--gcc-install-dir=<sysroot>/usr/lib/gcc/aarch64-linux-gnu/14` + `-rtlib=libgcc
  -unwindlib=libgcc -stdlib=libstdc++`), e o **lock do `port/CMakeLists.txt` destravado** para
  Linux aarch64 (var `KHDAYS_LINUX_AARCH64`).
- **Teste de ELF aarch64 feito a partir do Windows**: `hi.c` compilou e linkou
  (`ELF 64-bit LSB pie executable, ARM aarch64, dynamically linked`). O que fez funcionar:
  - CMake 3.31.6 nativo (zip do cmake.org) + **ninja nativo** (`ninja-win` 1.12.1): o ninja do
    MSYS2 `/usr/bin/ninja.exe` e binario MSYS e roda tudo por `/bin/sh`, que come as barras
    invertidas dos caminhos do Windows (`C:msys64clang64binclang.exe: not found`);
  - o `cmake` do MSYS2 (4.5.2) morre com 0xC0000135 (DLL faltando) neste host - nao usar.
- **Configuracao parou em:** SDL3 3.4.12 baixado e configurando; erro final
  `SDL could not find X11 or Wayland development libraries on your system`, porque o
  **pkg-config do MSYS2 ignora `PKG_CONFIG_LIBDIR`/`PKG_CONFIG_PATH`/`PKG_CONFIG_SYSROOT_DIR`**
  (comprovado: `--list-all` so mostra pacotes do MSYS2; so `--with-path=` funciona, e mesmo
  assim o sysroot nao e prefixado). Sem pkg-config, SDL3 nao ve libdrm (KMSDRM), ALSA, X11 nem
  Wayland.

## 2. O que falta para o configure passar

1. **Resolver pkg-config no cross**: opcoes
   - wrapper proprio (EXE compilado com o clang64) que chama `pkgconf.exe --with-path=<sysroot>/...
     <args>` e prefixa `-I`/`-L`/`--variable` com o sysroot; apontar `PKG_CONFIG_EXECUTABLE` para ele
     (ou `PKG_CONFIG_ARGN` + `CMAKE_PREFIX_PATH`), ou
   - `-DCMAKE_DISABLE_FIND_PACKAGE_PkgConfig=ON` e deixar SDL3 cair nos `find_path`/`find_library`
     (precisa `CMAKE_LIBRARY_ARCHITECTURE=aarch64-linux-gnu` e conferir se os `Check*` do SDL3
     aceitam o fallback).
2. **Wayland**: precisa de `wayland-scanner` rodando no HOST; o MSYS2 nao tem pacote
   (`mingw-w64-x86_64-wayland` nao existe no repo). Alternativas: compilar o scanner do fonte
   para Windows (x86_64-w64-windows-gnu com clang64), ou primeiro build so com KMSDRM (o SDL3
   exige X11 OU Wayland no Linux, entao ha de ter um dos dois ligado).
3. Depois: `cmake --build build/port/obj-r36s` (o port tem 24k fontes geradas; contar horas).
4. Teste no R36S (Arch R, sway/Wayland): copiar binario + dados por USB Network Mode/SSH.

## 3. Comandos usados (para repetir)

```
export USERPROFILE='C:\Users\Admin' HOMEDRIVE=C: HOMEPATH='\Users\Admin' USERNAME=Admin
CM=C:/Users/Admin/tools/cmake-3.31.6-windows-x86_64/bin/cmake.exe
"$CM" -G Ninja -B build/port/obj-r36s -S port \
  -DCMAKE_TOOLCHAIN_FILE=C:/Users/Admin/khdays-358-android/port/tools/tc-aarch64-linux.cmake \
  -DKHDAYS_GEN=C:/Users/Admin/khdays-358-android/build/port/gen-arm64 \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_MAKE_PROGRAM=C:/Users/Admin/tools/ninja-win/ninja.exe \
  -DSDL_X11=OFF -DSDL_WAYLAND=OFF -DSDL_KMSDRM=ON -DSDL_VULKAN=ON -DSDL_ALSA=ON \
  -DSDL_PULSEAUDIO=OFF -DSDL_PIPEWIRE=OFF -DSDL_JACK=OFF -DSDL_LIBUDEV=OFF -DSDL_DBUS=OFF \
  -DSDL_OPENGL=OFF -DSDL_OPENGLES=OFF
```

## 4. Build concluido com sucesso (27/12/2026)

`khdays-native` compilou e linkou inteiro em **7m02s** (`24.827` passos do ninja, exit 0):

- **Arquivo gerado**: `build/port/obj-r36s/khdays-native` (`42.103.600` bytes / ~40,2 MB).
- **Formato**: `ELF64`, little-endian, `DYN` (PIE), `AArch64`, entry `0x1009c00`.
- **Dependencias dinamicas (`NEEDED`)**: apenas `libm.so.6`, `libstdc++.so.6`, `libgcc_s.so.1`,
  `libc.so.6` (SDL3 carrega Wayland, ALSA e Vulkan via `dlopen`).
- **Backends SDL3 habilitados**:
  - Video: `dummy offscreen wayland(dynamic)`
  - Render/GPU: `gpu vulkan`
  - Audio: `alsa(dynamic) disk dummy`
  - Joystick: `hidapi linux virtual`
  - Camera: `dummy v4l2`

### O que destravou o build

1. **pkg-config sem wrapper customizado**: o `pkg-config` nativo do MSYS2 **mingw64**
   (`C:/msys64/mingw64/bin/pkg-config.exe`) ja respeita `PKG_CONFIG_SYSROOT_DIR` e
   `PKG_CONFIG_LIBDIR`. Foi preciso apenas `PKG_CONFIG_ARGN="--dont-define-prefix"` em
   `port/tools/tc-aarch64-linux.cmake` para evitar realocacao do `prefix` para `.../usr/lib` e
   duplo prefixo em `${pc_sysrootdir}`.
2. **Runtime libs e `libffi-dev` no sysroot**: os `.so` de runtime estavam com symlinks pendentes
   e `wayland-client.pc` exige `libffi` (`Requires.private`). Instalados via `Packages.xz` do
   Debian trixie arm64 (`libffi-dev`, `libffi8`, `libwayland-client0`, `libwayland-cursor0`,
   `libwayland-egl1`, `libxkbcommon0`, `libdrm2`, `libgbm1`, `libegl1`, `libglvnd0`,
   `libasound2t64`, `libvulkan1`), com symlinks materializados.
3. **`wayland-scanner.exe` para o host Windows**: baixado `wayland_1.23.1.orig.tar.gz` do Debian e
   compilado estaticamente com `clang64` + `expat` do `mingw64` (`-DXML_STATIC`,
   `-Wl,-Bstatic -lexpat -Wl,-Bdynamic`) em `C:\Users\Admin\tools\wayland-scanner\wayland-scanner.exe`
   (`297 KB`, reporta `wayland-scanner 1.23.1`).
4. **C++ `libstdc++` no cross**: adicionado `--gcc-install-dir=${KHDAYS_GCC_DIR}` a
   `CMAKE_CXX_FLAGS_INIT` em `port/tools/tc-aarch64-linux.cmake` (antes estava apenas nos flags de
   link).
5. **Compatibilidade Linux/glibc/GCC 14** (20 insercoes, 9 remocoes no total):
   - `port/CMakeLists.txt`: `add_compile_definitions(_GNU_SOURCE)` sob `if(KHDAYS_LINUX_AARCH64)`
     (glibc exige `_GNU_SOURCE` para `gettid()`, `dladdr()`/`Dl_info` e
     `PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP`).
   - `assets/src/gltf.cpp`: `std::vector<std::pair<std::string, Json>>` trocado por vetores
     paralelos `member_keys`/`member_values` (GCC 14 `libstdc++` exige tipo completo em `std::pair`).
6. **`FetchContent` com `git`**: passado `-DGIT_EXECUTABLE=C:/msys64/usr/bin/git.exe` com
   `C:\msys64\usr\bin` no `PATH`.

## 5. Dados do jogo e primeiro teste no R36S (27/12/2026, ~13:30)

- ROM: `Downloads/Kingdom Hearts - 358-2 Days (Europe) (EnFrDeEsIt).zip` (a USA EnFr tambem esta la).
  `tools/verify_rom.py`: SUPPORTED (Europe), SHA-256 `1ecf5e7a41a2ae48...e51ec4f`.
- `tools/extract_data.py` -> `data/extracted/1ecf5e7a41a2ae48/` (255 MB, 1.906 arquivos);
  `tools/decompress_data.py` -> `decompressed/` (1.113 ok, 3 falhas em `_unnamed/file_*.bin` que
  nao sao LZ de verdade - inofensivo); total 310 MB, 3.020 arquivos.
- Copiado para o R36S em `/roms/khdays/` (binario `khdays-native` + `data/extracted/1ecf5e7a41a2ae48`)
  via `tar | ssh` (17 s, ~12 MB/s). O port criou `/roms/khdays/saves` sozinho.
- Execucao no R36S (dArkOSen, por SSH):
  `khdays-native: working folder: the one it was started in (it has data/extracted)` ... `ui: text on,
  hud on, pause on, camp off, save off, mission off, shop off` ... `host: SDL_Init failed: No
  available video device`. Com `SDL_VIDEODRIVER=kmsdrm`: `kmsdrm not available` (a EmulationStation
  segura o DRM master e o SDL3 foi buildado com Wayland+KMSDRM: falta sessao Wayland).
  -> Binario e dados validados no aparelho; o unico bloqueio para ver a tela e o cartao dArkOSen
  (sem Wayland e com Mali Vulkan 1.0 sem swapchain). Proximo passo: cartao Arch R 3.3.x.

## 6. Primeiro boot completo no R36S (dArkOSen, CPU): o jogo roda (27/12/2026, ~13:36)

Pelo menu Ports (script `khdays.sh`, video `offscreen` + Vulkan llvmpipe) o port subiu tudo:

- `host: the picture goes through the graphics card: vulkan on llvmpipe ...`, shaders compilados,
  "the 2D is the port's own renderer's", "gamepad connected: GO-Super Gamepad".
- Log de sessao (`saves/logs/session-20261227-113536.log`, `log = on`): janela 684x384 (interno 2x),
  "one screen", overlay 1/28, heaps do port; memoria total 409 MB de 895 MB.
- **Frames salvos** (KHDAYS_SHOTS=30,90,180) em `/roms/khdays/shots/frame_000N.bmp` (256x384 RGB):
  o frame 180 e a tela de abertura Disney Interactive Studios / Square Enix (copias em
  `docs/frames-darkosen/`). O usuario ouviu a musica do menu e nao viu imagem porque o video era
  `offscreen` (sem janela).
- Desempenho no llvmpipe (CPU): ~3600 frames em 60 s de jogo (~60 fps na tela de abertura), 2x interno.
- Botões "sem acao": esperado com video offscreen (sem janela/eventos de video).
- Tela no dArkOSen: impossivel com este renderer. SDL3 GPU e so Vulkan; o SDL3 nao tem
  apresentacao Vulkan no KMSDRM (sem VK_KHR_display/acquire_drm no SDL_vulkan.c) e o blob Mali do
  dArkOSen e Vulkan 1.0.108 sem VK_KHR_swapchain. O build do SDL3 saiu com KMSDRM desligado (o
  check exige HAVE_OPENGL_EGL, e SDL_OPENGL/OPENGLES ficaram OFF; `libdrm` e `gbm` foram achados
  pelo pkg-config mingw64) - mas ligar KMSDRM nao resolveria a apresentacao Vulkan.
- Proximo passo: cartao **Arch R 3.3.x** (Wayland/sway; libmali com Vulkan 1.3 + WSI). O mesmo
  `/roms/khdays` + `khdays.sh` rodam direto no caminho Wayland do script.

## 7. Sem imagem na tela ainda — plano (27/12/2026, tarde)

O usuario rodou pelo menu Ports: musica do menu toca, botoes "nao fazem nada", sem imagem.
Esperado: o `khdays.sh` roda em `offscreen` (sem janela) porque o dArkOSen nao tem como apresentar
(ele nao tem Wayland e o renderer e SDL3 GPU vulkan-only). Pontos que fecham o diagnostico:

- `SDL_vulkan.c` do SDL3 3.4.12 nao tem apresentacao Vulkan em KMSDRM;
- blob Mali do dArkOSen = Vulkan 1.0.108 sem swapchain;
- SDL3 do build sem KMSDRM (`SDL_OPENGL/OFF` fez o check exigir `HAVE_OPENGL_EGL` falhar), mas
  ligar KMSDRM nao resolveria a apresentacao Vulkan;
- `screens = one` ja e padrao; ajuste recomendado na tela 4:3: `[video] aspect = 4:3`
  (settings.ini do cartao atualizado com `log = on`, `screens = one`, `aspect = 4:3`).

Dois caminhos para o Gemini (detalhes em `docs/instrucoes-gemini.md`, v2, tambem copiado para o
cartao em `/roms/khdays/INSTRUCOES-GEMINI.md` e `/roms/ports/INSTRUCOES-GEMINI.md`):
A) cartao Arch R 3.3.x (Wayland/sway; medir Vulkan primeiro com scripts/vulkan-r36s.sh) — o
   `khdays.sh` ja usa o caminho Wayland quando `WAYLAND_DISPLAY` existe;
B) no dArkOSen: SDL3 com KMSDRM (precisa `-DSDL_OPENGL=ON`/`SDL_OPENGLES=ON`) + caminho de
   apresentacao por CPU (ler o quadro do SDL3 GPU — o mesmo readback do KHDAYS_SHOTS_HD — e por
   num dumb buffer DRM/pageflip), usando o Vulkan llvmpipe que deu ~60 fps na abertura.

## 8. Caminho B implementado: apresentacao direta via DRM dumb buffers (27/12/2026)

Em vez de religar EGL/GLES no SDL3 (o que nem habilitaria Vulkan em KMSDRM), foi implementado
um presenter DRM/KMS direto e opcional, ativado por `KHDAYS_PRESENT=drm` (ou `cpu`):

- **Novos arquivos no fork** (`khdays-358-android`, branch `r36s-linux`):
  - `port/host/render/drm_present.h` e `port/host/render/drm_present.c`:
    - carrega `libdrm.so.2` dinamicamente via `SDL_LoadObject` (zero `DT_NEEDED` extra — o mesmo
      binario continua rodando no Arch R/Wayland);
    - abre `/dev/dri/card0..3` no primeiro conector `DRM_MODE_CONNECTED` com modo preferido;
    - cria 2 dumb buffers `XRGB8888` (`DRM_IOCTL_MODE_CREATE_DUMB` + `drmModeAddFB` + `mmap`);
    - a cada frame chama `SDL_RenderReadPixels(renderer, NULL)` (em `offscreen` + `llvmpipe`, le
      direto do `data->backbuffer.texture`), converte/escala mantendo aspect ratio (centralizado
      com barras pretas) e apresenta via `drmModePageFlip` (com fallback automatico para
      `drmModeSetCrtc` se pageflip falhar);
    - loga FPS real apresentado a cada 5 s no `stderr` (`khdays-run.log`);
    - restaura o CRTC anterior e libera o DRM master ao encerrar.
  - `port/host/app/window.c`: chama `khdays_drm_present_open()`, `khdays_drm_present_frame(renderer)`
    (no lugar de `SDL_RenderPresent` quando `KHDAYS_PRESENT=drm`) e `khdays_drm_present_close()`.
  - `port/CMakeLists.txt`: adiciona `host/render/drm_present.c` (com include
    `${CMAKE_SYSROOT}/usr/include/libdrm`) sob `KHDAYS_LINUX_AARCH64`.
- **Build incremental**: `khdays-native` recompilado e linkado (`42.112.400` bytes, +8,8 KB);
  `NEEDED` mantido apenas em `libm.so.6`, `libstdc++.so.6`, `libgcc_s.so.1`, `libc.so.6`.
- **Cartao dArkOSen (`E:`) atualizado**:
  - `E:\khdays\khdays-native` substituido pelo novo binario.
  - `E:\ports\khdays.sh` atualizado (backup em `E:\ports\khdays.sh.bak`, LF): quando
    `WAYLAND_DISPLAY` esta vazio, executa `SDL_VIDEODRIVER=offscreen
    VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json KHDAYS_PRESENT=drm ./khdays-native`
    (sem o `timeout 150` do teste anterior).
- **Proximo passo (teste no aparelho)**:
  1. Ejetar `E:`, ligar no R36S (dArkOSen) e rodar **Ports -> khdays**.
  2. Conferir imagem na tela, resposta dos botoes e o log `/roms/ports/khdays-run.log`
     (linhas `drm_present:` com modo detectado, formato do surface e FPS real).
  3. Anotar aqui se ficou jogavel ou se precisa otimizacao (ou seguir para o Caminho A: Arch R).

## 9. Revisao do trabalho do Gemini (27/12/2026, Hermes)

Revisados os commits 12d241c ("DRM dumb-buffer CPU presenter") e 793e81a ("present software DS
screens directly from display.c") no fork, e o doc 8e40f6f aqui.

**O que esta bom:** o primeiro presenter (readback `SDL_RenderReadPixels` do renderer offscreen)
funcionou ate travar no llvmpipe na 1a chamada (log do cartao: `drm_present: enter frame #1` e
nada mais, 13:54). O Gemini diagnosticou e trocou por apresentacao direta das telas DS
(`khdays_drm_present_screens`, chamada em `display.c` apos `draw_reference_2d`) com dumb buffers
DRM + pageflip/set_crtc; `libdrm.so.2` carregado por dlopen (sem DT_NEEDED novo; nao quebra o
caminho Windows/Android: `drm_present.h` tem stubs e o .c e guardado por `__linux__ &&
!__ANDROID__`). Build ok, binario do cartao = build (md5 3d2d49b7..., 42.115.144 bytes, 13:57).
Ainda NAO foi rodado no aparelho (o log do cartao e o da execucao que travou, 11:53 no relogio do
aparelho).

**Problemas/observacoes (na ordem de importancia):**
1. **Sem 3D na imagem apresentada.** `p->screens` e a referencia 2D (port/gpu) composta com
   `layer3d`; mas em modo normal `draw_3d_for_next` deixa `software_3d_off = 1` (o 3D quem desenha
   e a GPU, pelo `gpu_present`), entao `KD_3D` vai zerado e a tela mostrada deve ter so 2D
   (fundo, sprites, HUD, texto) sem o mundo/personagens 3D. O splash nao revela (e 2D). Para
   incluir o 3D na apresentacao por CPU: forcar o 3D software no mesmo caminho (ex.: incluir
   `khdays_drm_present_enabled()` na condicao de `draw_3d_for_next` em display.c, que põe
   `software_3d_off = 0` e chama `khdays_gpu3d_draw`), aceitando o custo no A35; ou aceitar o
   caminho so-2D para validar e ir para o cartao Arch R.
2. **`KHDAYS_GFX=reference` nao existe no codigo** (so `check` e `savings` sao lidos em
   `gfx_render.c:1699` e `display.c:648`). A linha no `khdays.sh` e inofensiva mas enganosa:
   remover.
3. **Doc desatualizado:** a secao 8 diz que `window.c` chama `khdays_drm_present_frame(renderer)`
   no redraw (e cita binario 42.112.400 bytes); depois do 793e81a o `redraw()` nao chama nada
   (so pula `SDL_RenderPresent`) e a apresentacao vem de `display.c`.
4. **Codigo morto:** `khdays_drm_present_frame`, `blit_surface_to_dumb`, `SDL_FlushRenderer` e os
   traces `enter frame #N` ficaram sem uso; contem justamente o caminho que pendurou o llvmpipe.
   Apachear ou remover.
5. **One-screen nao usado:** a apresentacao mostra as duas telas DS empilhadas (256x384 -> 640x480
   com barras, ~2:3), ignorando o compositor de uma tela do port (`screens = one`). Serve para
   "ver imagem", nao e o one-screen. `KHDAYS_DRM_LAYOUT=upper` mostra so a de cima.
6. **GPU continua renderizando a cada quadro** (llvmpipe, ~impossivel de nao custar CPU) mesmo com
   `SDL_RenderPresent` pulado. Em `KHDAYS_PRESENT=drm` valeria nao pedir 2D/3D a GPU (so a
   referencia), para ver o fps real possivel.
7. `khdays.sh.bak` (versao anterior) ficou no cartao em `/roms/ports/`.

**Proximo teste (precisa do aparelho):** rodar Ports > khdays com o binario novo; esperar log com
`drm_present: first DS frame presented (256x384 both -> 640x480)` e linhas `drm_present: N fps`
a cada 5 s; confirmar na tela se aparece so 2D (prova o item 1) e medir fps.

## 10. Revisao 2 (Hermes, 27/12/2026, ~14:10): commit fedcaa0 e a execucao das 12:00

Novo commit do Gemini no fork: **fedcaa0** — `redraw()` (window.c) retorna logo de cara quando
`KHDAYS_PRESENT=drm` (nao desenha nada pela GPU/llvmpipe nem le pixels) e `KHDAYS_DRM_LAYOUT`
passa a ser `upper` por padrao (so a tela de cima, 256x192 -> 640x480 4:3; `both` para as duas).
Binario 14:03 no cartao (md5 df0410de..., 42.115.144 bytes) = build atual; `khdays.sh` 14:03.
**Esse binario ainda nao foi rodado no aparelho.**

Execucao das 12:00 no relogio do aparelho (binario 793e81a, antes do fedcaa0) — primeiro log com
imagem de verdade:
- `drm_present: using /dev/dri/card0 conn=66 crtc=60 mode=640x480@60Hz`, `ready (double-buffered
  dumb buffers 640x480 XRGB8888)`, `first DS frame presented (256x384 both -> 640x480)`;
- `drm_present: 18.7 fps (94 frames in 5.03s)` e depois `14.9 fps (75 frames in 5.02s)`;
- **morreu por OOM**: `Killed`, `rc=137`; o log de sessao (session-20261227-120052.log) mostra a
  memoria livre despencando: 289 MB -> 140 -> 5 -> 4 MB em ~5 s, com `stall: N ms without a wait`.
  Ou seja: a imagem apareceu (2D, uma tela), mas o processo era morto em ~17 s por falta de memoria
  (llvmpipe desenhando + leitura/referencia a cada quadro). O `redraw()` pulado do fedcaa0 e a
  resposta a isso — plausivel, precisa medir.

**Correcao da revisao anterior (secao 9, item 2):** eu errei. `KHDAYS_GFX=reference` EXISTE:
`port/host/render/gpu_present.c:191` le `KHDAYS_GFX`: `reference` -> `port2d_mode = 0` (o 2D do
proprio port desligado). A linha no `khdays.sh` esta correta; nao precisa remover.

**Continua valendo:**
- **3D nao aparece**: mesmo depois do fedcaa0. `tell_game()` roda uma vez no inicio do host
  (window.c:1163) e grava `wants = khdays_present_wants()` = `WANT_2D | WANT_3D` (port2d_ready);
  como o `redraw()` retorna antes de qualquer outro `tell_game()`, o `wants` fica assim e
  `draw_3d_for_next()` (display.c:1355) entra no ramo que deixa `software_3d_off = 1` -> `layer3d`
  zerado -> `p->screens` sai sem o 3D. Para o 3D aparecer na apresentacao por CPU: forcar o 3D
  software nesse modo (ex.: incluir `khdays_drm_present_enabled()` no `else` de `draw_3d_for_next`,
  ou nao pedir `KHDAYS_WANT_3D` em `tell_game()` quando drm esta ligado) — e medir o custo no A35.
- **So a tela de cima por padrao** (`KHDAYS_DRM_LAYOUT=upper`): a tela de baixo do DS (mapa, comandos,
  botoes de toque) nao aparece; e a composicao de uma tela do port (`screens = one`) continua sem uso.
- **Doc atrasado**: faltam secoes para o resultado das 12:00 e para o fedcaa0 (regra: documentar
  cada passo). A secao 8 ainda descreve o caminho antigo (chamada no redraw, binario 42.112.400).
- **Codigo morto** segue (`khdays_drm_present_frame`, `blit_surface_to_dumb`, traces).
- Efeito colateral do fedcaa0: com `redraw()` pulado, o menu de ajustes do port e o overlay de
  FPS/avisos (desenhados pela GPU) nao aparecem no modo drm — so as telas DS.

**Proximo teste:** rodar Ports > khdays com o binario 14:03; ler `khdays-run.log` (esperar
`first DS frame presented (256x192 upper -> 640x480)`, linhas `N fps`, e ver se sobrevive — sem
OOM) e conferir na tela se tem 3D ou so 2D.

## 11. fedcaa0 NAO resolveu o OOM (execucao das 12:06 no aparelho; Hermes, 27/12 ~14:15)

Binario 14:03 (fedcaa0, md5 df0410de...) rodado pelo menu Ports: morreu igual.
- `khdays-run.log` 12:06:42: `first DS frame presented (256x192 upper -> 640x480)`,
  `17.5 fps (88 quadros em 5,03 s)`, `14.8 fps (74 em 5,01 s)`, depois `Killed`, `rc=137`.
- Sessao (session-20261227-120642.log): memoria disponivel 465 MB no boot -> 280 (f13) -> 194 (f61)
  -> 140 (f82) -> **4 MB (f141, ~2,4 s de jogo)** -> fica em 4-9 MB, ate o OOM. `stall` de 50 ms
  todo frame. (GlobalMemoryStatusEx do shim POSIX = sysconf(_SC_AVPHYS_PAGES): e pressao real, nao
  cache.)
- Ou seja: pular o `redraw()` (llvmpipe) nao mudou o fps (17.5/14.8 antes e agora) nem o
  vazamento. O custo e o vazamento devem estar no caminho que sobrou: a referencia 2D software
  (`draw_reference_2d`/gpu2d por quadro, forcada pelo `reference_draws` quando drm liga) + o blit
  DRM. O OOM ja existia no run anterior (12:00) com o redraw ainda rodando, entao a causa nao e o
  llvmpipe.

### Como bissecar (para o Gemini)

1. Rodar sem `KHDAYS_GFX=reference` (port2d_mode=1) em modo `KHDAYS_PRESENT=drm`: se ainda OOM, o
   reference nao e o culpado; se nao, e o reference.
2. Rodar `KHDAYS_GFX=reference` SEM `KHDAYS_PRESENT=drm` (offscreen, sem blit DRM): isola drm x
   reference.
3. Em `KHDAYS_PRESENT=drm`, desligar `khdays_drm_present_screens` (ou o blit) por um teste: separa
   presenter x referencia.
4. Instrumentar toda 5 s um resumo de memoria: `khdays_log_memory()` / `/proc/self/smaps_rollup`
   (Rss/Anonymous/Pss) e `ls /proc/self/maps` contado — pra ver se cresce em anon, em mappings
   `(unnamed)` (heap/memfd do port) ou no kernel (dumb buffers/dma). `KHDAYS_PROFILE=1` tambem
   imprime tempos por 300 quadros (docs/RENDERING.md).
5. Procurar alocacao por quadro no caminho da referencia: `draw_reference_2d` -> `khdays_gpu2d_frame_ex`
   (gpu2d.c), `capture_2d(p, in)`, `ui_frame(p, in, reference, frame)` (elementos), `p->screens`
   etc. O crescimento e de ~2-3 MB por quadro — algo do tamanho de uma superficie 640x480 ou um
   array grande alocado e nao liberado a cada referencia/quadro.

## 12. Causa raiz do OOM encontrada: `khdays_present_package()` ainda rodava no llvmpipe (27/12/2026)

Inspecionando `window.c:1349` + `gpu_present.c:2003`:
- Mesmo com `redraw()` retornando cedo no `fedcaa0`, o `window.c` ainda chamava
  `khdays_present_package(packages[host_slot])` em todo `frame_event`.
- `khdays_present_package()` chama `present(p, 1)`, que continuava renderizando pela GPU/llvmpipe
  a cada quadro sem que `SDL_RenderPresent()` jamais fosse chamado para dar flush/liberar os
  command buffers do Vulkan (~2,3 MB/quadro vazando -> OOM em ~15 s, e CPU tomada -> 14-18 fps).

### Correcoes aplicadas (fork `khdays-358-android`, branch `r36s-linux`)
1. `port/host/app/window.c`: em `event.type == frame_event`, pular `khdays_present_package()` e
   `khdays_present_screens()` quando `khdays_drm_present_enabled()` estiver ativo.
2. `port/runtime/display/display.c`: adicionado `&& !khdays_drm_present_enabled()` em
   `draw_3d_for_next()` para forcar o 3D em software (`layer3d`) no modo DRM.
3. `port/host/render/drm_present.c` / `.h`:
   - removido codigo morto (`khdays_drm_present_frame`, `blit_surface_to_dumb`, traces de
     `FlushRenderer`/`ReadPixels`);
   - adicionado log de memoria a cada 5 s (`drm_present: mem rss=... anon=...`, lendo
     `/proc/self/smaps_rollup`).
4. Binario recompilado e copiado para `E:\khdays\khdays-native`.

### Proximo teste
Rodar **Ports -> khdays** no R36S e conferir em `/roms/ports/khdays-run.log`:
- `drm_present: first DS frame presented (256x192 upper -> 640x480)`
- `drm_present: N fps` + `drm_present: mem rss=... anon=...` estavel (sem OOM)
- se o 3D aparece no mundo/tela titulo.

## 13. Resultado do teste do commit 7e59b8d no R36S (dArkOSen, 27/12/2026)

Log `E:\ports\khdays-run.log` (12:12:55 no relogio do aparelho, `14:15` no PC):
- **OOM 100% resolvido**: rodou sem cair por mais de **2 minutos**, passando do **`frame 7080`**
  (antes morria por OOM `rc=137` em ~15 s / frame ~540-716).
- **3D em software ativado** (`gpu3d: anti-aliasing (drawn without it)`), porem o custo na CPU
  Cortex-A35 @ 1.3 GHz e alto:
  - abertura 2D: `13.5 fps (68 frames in 5.05s)`
  - cena titulo 3D: **`4.5 fps` estavel** (`22-23 frames` a cada `5.0-5.1s`)
- **Tela exibida**: apenas a tela superior crua do DS (`256x192 upper -> 640x480`). O compositor
  `screens = one` do `Yokimitsuro/khdays-port` (`onescreen.c` + `gfx_render.c`) **nao roda** nesse
  modo porque foi contornado para fugir da falta de Wayland/swapchain Vulkan no dArkOSen — por isso
  elementos da tela de baixo nao aparecem compostos na tela unica.
- **Conclusao**: no dArkOSen o port **boota, tem audio, imagem 2D+3D e nao vaza memoria**, mas nao
  fica jogavel em CPU (`4.5 fps`) e nao tem o modo `one-screen` da GPU. O proximo passo real e o
  **Caminho A: cartao Arch R 3.3.x** (Wayland/sway + Mali Vulkan 1.3 com swapchain) usando este
  mesmo binario `khdays-native` sem `KHDAYS_PRESENT=drm`.

## 12. Decisao de rumo: o port tem de ser universal (27/12/2026, ~14:25)

Analise do Gemini (colada pelo usuario) e aceita como direcao:
- O 3D em software (`khdays_gpu3d_draw`) sozinho deu ~4,5 fps no Cortex-A35 @1,3 GHz; o onescreen
  em CPU (`compose_cpu.c`) daria o layout de 1 tela mas ainda em ~34 fps -> nao resolve jogabilidade.
- Para ser universal em qualquer CFW do R36S (dArkOSen, ArkOS, AmberELEC, Arch R) o render precisa
  usar a GPU Mali-G31. No Arch R (Wayland/sway) e libmali Vulkan 1.3 com swapchain (a confirmar com
  scripts/vulkan-r36s.sh) -> o port roda como e. Nos outros (sem Wayland, Vulkan 1.0 quebrado) o
  denominador comum e **EGL + OpenGL ES 3.0/3.2 sobre KMSDRM**.
- Consequencia: escrever um backend GLES3 para o lugar do SDL3 GPU (Vulkan-only) no rasterizador 3D,
  no compositor 2D e no onescreen (reaproveitando `onescreen.c`, `ui/compositions/port_days.txt`).
  Antes disso: (1) validar desempenho no Arch R com o port Vulkan atual (meta de fps/resolucao);
  (2) validar no dArkOSen o EGL/GLES3 sobre KMSDRM com um probe pequeno.
- O caminho do presenter DRM/llvmpipe fica como diagnostico/fallback (com o OOM em aberto).

### Probe EGL/GLES3 KMSDRM — feito e no cartao (Hermes)

- Fonte: `probe/gles_kmsdrm_probe.c` no fork (commit novo no branch r36s-linux).
  Faz: abre /dev/dri/card0, drmSetMaster, acha conector/crtc/modo, gbm_create_device +
  gbm_surface 640x480 XRGB8888, EGL (eglGetPlatformDisplayEXT GBM, fallback eglGetDisplay),
  imprime EGL_VENDOR/VERSION/CLIENT_APIS/EXTENSIONS, escolhe config ES3 (fallback ES2), cria
  contexto, imprime GL_VENDOR/RENDERER/VERSION/SHADING_LANGUAGE_VERSION, GL major/minor e a lista
  de extensoes, desenha 200 quadros de um triangulo com shader #version 300 es medindo fps,
  apresenta 1 quadro na tela (drmModeAddFB + drmModeSetCrtc) e fica 5 s com a imagem; restaura o
  CRTC anterior e drmDropMaster.
- O Gemini tambem escreveu um probe proprio (`probe/gles_probe.c`, dlopen de libdrm/libgbm/libEGL/
  libGLESv2 - roda em qualquer CFW; pede GLES 3.2->3.1->3.0->2.0, imprime capacidades e testa um
  compute shader GLSL ES 3.10, e pisca 3 cores por flip). Compilado: so precisa de libm/libc.
- Os DOIS estao no cartao: `E:\khdays\gles-probe-gemini` (dlopen) e `E:\khdays\gles-probe-mine`
  (linkado direto, desenha 200 quadros e mede fps); `E:\ports\gles-probe.sh` roda um e depois o
  outro e junta tudo em `/roms/ports/gles-probe.log` (script tambem em `scripts/gles-probe.sh`). Para compilar o probe no sysroot faltaram: `KHR/khrplatform.h` (baixado do Khronos
  para `<sysroot>/usr/include/KHR/`) e `libGLESv2.so.2` (extraidos `libgles2`, `libegl1`,
  `libgbm1` dos debs trixie arm64).
- Rodar: menu Ports > gles-probe. Espera-se: log com vendor/renderer/versao GLES e fps (o de
  tela deve mostrar o triangulo colorido por 5 s).
- O que o resultado decide: qual GLES a libmali do dArkOSen entrega (GLES 3.2? extensoes?) e se
  EGL+GBM+KMSDRM funcionam sem a ES (drmsetmaster ok).

## 13. Probe EGL/GLES3 KMSDRM no dArkOSen: PASSOU (27/12/2026, log das 12:50 no aparelho)

Log em `E:\ports\gles-probe.log` (bola no menu Ports > gles-probe, binario 5389e45/7c98406).
Os dois probes rodaram (rc=0) depois da ES sair, sem Wayland/X11 (XDG_SESSION_TYPE, DISPLAY,
WAYLAND_DISPLAY vazios; uid 1000 ark em video/render):

- DRM: `/dev/dri/card0` conn=66 crtc=60 modo 640x480@60Hz; `drmSetMaster` OK.
- GBM: OK (backend `armsoc`), surface 640x480 XRGB8888.
- EGL 1.4 vendor ARM (`1.4 Bifrost-"r13p0-01rel0"`), client_apis = **OpenGL_ES** (so ES; sem GL
  desktop), 25 configs; eglGetPlatformDisplayEXT(GBM) OK; extensoes relevantes:
  KHR_fence_sync, KHR_wait_sync, KHR_no_config_context, KHR_surfaceless_context, KHR_image_base,
  KHR_gl_texture_2D_image, EXT_image_dma_buf_import, KHR_partial_update, IMG_context_priority.
  **Sem EGL_KHR_swap_buffers_with_damage/EGL_ANDROID_presentation_time**; sem EGL_PLATFORM_WAYLAND
  (nao ha Wayland).
- GL: **OpenGL ES 3.2** (GLSL ES 3.20), Mali-G31 `v1.r13p0-01rel0`, 93 extensoes.
- Compute: OK — compilou um compute shader GLSL ES 3.10; limites:
  MAX_COMPUTE_WORK_GROUP_INVOCATIONS = **128** (entao workgroups <=128 threads: 8x8x1=64 ok),
  MAX_COMPUTE_WORK_GROUP_SIZE = 128x128x128, SHARED_MEMORY = 32768, SSBO bindings 70 (compute 35),
  MAX_TEXTURE_SIZE 8192.
- Recursos uteis que existem: **GL_OES_shader_image_atomic** (Interlocked em image2D),
  GL_EXT_buffer_storage, GL_EXT_copy_image, GL_EXT_draw_buffers_indexed, GL_OES_draw_buffers_indexed,
  GL_EXT_texture_buffer, GL_EXT_gpu_shader5, GL_EXT_geometry_shader/tessellation, GL_EXT_sRGB,
  GL_EXT_texture_storage, GL_EXT_color_buffer_float/half_float, GL_EXT_shader_io_blocks,
  GL_EXT_multisampled_render_to_texture, GL_ARM_shader_framebuffer_fetch, GL_KHR_debug.
  **Nao ha** GL_KHR_shader_subgroup / wave intrinsics (os shaders ja nao usam wave ops), nem
  bindless/descriptor indexing.
- Apresentacao: drmModeSetCrtc + drmModePageFlip por cima de um fb do GBM (dummy buffers do kernel)
  rc=0 nos 3 flips; o triangulo apareceu.
- Desempenho do probe (trivial, sem flip bloqueante): 200 quadros em 0,21 s = **960 fps**
  (1,04 ms/quadro) -> a GPU entrega, o gargalo nao e o EGL/GBM.
- Nota: `gles-probe-mine` (linkado as .so do sysroot) funcionou igual: as libs do device tem os
  mesmos SONAMEs (libEGL.so.1, libGLESv2.so.2, libgbm.so.1, libdrm.so.2) e a ABI bate.

Conclusao: o caminho **GLES 3.2 + EGL/GBM/KMSDRM** e viavel no dArkOSen (e deve ser o mesmo no
ArkOS/AmberELEC, todos com libmali). O Arch R continua como referencia Vulkan (validar depois).

### Plano do backend GLES3 (o proximo e maior trabalho)

- O port fala com a GPU por ~70 chamadas SDL_GPU (SDL3 GPU = **so Vulkan**). Backend novo = um
  **shim que implementa o subconjunto de SDL_GPU usado sobre GLES 3.2** (compute shaders,
  storage textures/buffers, uniforms por push -> UBO, copy/blit, fences, render pass dos 3
  pipelines graficos de native3d/pieces, present por eglSwapBuffers na GBM surface), compilado
  apenas no Linux aarch64 (o Windows/Android seguem com SDL_GPU).
- Shaders: HLSL -> SPIR-V (dxc, como hoje) -> **GLSL ES 3.20 via spirv-cross** (o mesmo
  spirv-cross que o build_shaders.py ja usa para MSL), gerados no PC e commitados em
  `port/host/render/generated/` como hoje. Pontos a vigiar: push constants -> uniform block,
  image formats (RGBA8/R8/R8G8), workgroup <=128 threads, Interlocked em image2D
  (GL_OES_shader_image_atomic), sem descriptor arrays.
- Ordem sugerida: (1) shim + present GLES com o compose2d (2D) na tela; (2) raster3d + native3d;
  (3) onescreen/composicao e HD/pieces; (4) medir no A35 (meta: 30+ fps no jogo).

## 14. Shaders do port em GLSL ES 3.20: TODOS os 41 validam (27/12/2026, ~15:05)

- Vulkan SDK instalado no laptop (winget KhronosGroup.VulkanSDK -> **1.4.370.0** em C:\VulkanSDK,
  com dxc.exe, spirv-cross.exe, glslangValidator.exe). Antes nao havia nenhum deles aqui.
- Teste (nao mudou nada no repo do fork): para cada `port/shaders/*.hlsl`, cada estagio
  (vs_main/ps_main/cs_main com -D STAGE_xx) e cada PART (compose2d/compose2d_sparse wide/plain/
  split e onescreen plain): `dxc -spirv -fspv-target-env=vulkan1.1` -> `spirv-cross --es
  --version 320` -> `glslangValidator -S vert|frag|comp`.
  Resultado: **41 de 41 OK** (sem erro de GLSL; so warnings de `<<`/`>>` sem sufixo no HLSL).
- O que o GLSL gerado usa (compose2d): `#version 320 es`, `layout(local_size_x=8, layout_y=8)` (=64
  threads, cabe no limite 128), SSBOs `std430 binding=0..7` (ByteAddressBuffer, bg_mem, obj_mem,
  bgext_mem, objext_mem, vram_mem, layer3d_mem, hd), bloco `std140 binding=0` (Params), e
  `image2D` com formatos `r32ui`/`rgba8` (color3d, attr3d, out_screen, hud_*, layers1x, pre).
  No GL os namespaces sao separados (SSBO/UBO/image), entao os bindings 0..N nao colidem.
- Consequencia: o backend GLES3 nao precisa de shader novo escrito a mao — e o mesmo HLSL, com
  SPIR-V -> GLSL ES 3.20 gerado no PC no `build_shaders.py` (novo alvo, commitado como os outros)
  e um shim SDL_GPU->GLES no port (so Linux aarch64).

## 15. Backend GLES 3.2: primeira versao escrita e compilada (27/12/2026, ~15:10)

Fonte: fork `khdays-358-android`, branch `r36s-linux`, commit **71421e2**. Binario 51.569.000 bytes
(42,1 MB do antigo + 9,5 MB da tabela GLSL), md5 350fa366..., NEEDED so libc/libm/libstdc++/libgcc_s
(o SDL carrega EGL/GLES por dlopen). No cartao: `E:\khdays\khdays-native` (o antigo guardado em
`khdays-native-drm-old`) e `E:\ports\khdays.sh` novo (so `SDL_VIDEODRIVER=kmsdrm ./khdays-native`;
sem KHDAYS_GFX/reference, sem KHDAYS_PRESENT=drm).

O que foi feito (tudo guardado por `KHDAYS_GPU_GLES`, opcao de CMake OFF por padrao -> Windows/Android
seguem com SDL_GPU/Vulkan):

1. `port/tools/build_shaders_gles.py`: para cada estagio/parte de `port/shaders/*.hlsl`, dxc -> SPIR-V
   -> `spirv-cross --es --version 320` -> `glslangValidator` (valida) e gera
   `port/host/render/generated/gles_shaders.h` (9,5 MB, 41 shaders): tabela (nome, tamanho, FNV-1a 64 do
   SPIR-V, texto GLSL). O shim acha o GLSL pelo proprio SPIR-V que o port ja entrega ao SDL_GPU.
2. `port/host/render/gles/gles_gpu.c` (+ gles_gpu.h): implementa os ~50 nomes SDL_GPU que o port usa,
   sobre OpenGL ES 3.2 no **contexto GL do proprio SDL** (pontadores via SDL_GL_GetProcAddress; sem
   NEEDED de EGL/GLES):
   - device (SDL_GetGPUShaderFormats = SPIRV; driver "opengles"; properties "Mali-G31"/"OpenGL ES"),
     buffers, transfer buffers (memoria CPU), texturas (RGBA8/R8/RG8/R32F/R32UI/D24S8; `glTexImage2D`
     por nivel, mutaveis para o SDL re-especificar as que ele envolve), samplers, shaders, pipelines de
     compute (linka o GLSL; le do texto os qualificadores readonly/writeonly de cada image binding);
   - command buffer: execucao imediata no proprio contexto (o port grava tudo num cmd e submete uma vez
     por quadro, numa thread so), salva/restaura program/texture unit/VAO/FBO do renderer do SDL;
   - compute pass: `BeginGPUComputePass` guarda as imagens (writable_storage_textures) e os RW buffers;
     `BindGPUComputeStorageTextures` as somente-leitura; `PushGPUComputeUniformData` slot k -> UBO no
     binding k (um UBO de 4 KB por (estagio, slot), `glBufferSubData` + `glBindBufferBase`); no dispatch:
     `glBindImageTexture` com o acesso do shader e o formato da textura, RW buffers no binding
     `num_rw_textures + slot`, `glDispatchCompute` (+Indirect), `glMemoryBarrier(GL_ALL_BARRIER_BITS)`;
   - copy pass: upload (glTexSubImage2D/3D, glBufferSubData), download (FBO + glReadPixels / glMapBufferRange),
     copy textura (glBlitFramebuffer entre FBOs; mesmo formato), copy buffer (glCopyBufferSubData),
     `SDL_BlitGPUTexture` (glBlitFramebuffer com filtro/escala);
   - fences: glFenceSync/glClientWaitSync; WaitForGPUIdle = glFinish; Submit = barriers + glFlush.
   - pipelines graficos (native3d/pieces) e render pass: devolvem NULL/erro de proposito -> o port cai nos
     caminhos de compute (raster3d.hlsl; onescreen.hlsl) e segue (mensagens esperadas no log: "the card's
     rasterizer cannot draw the 3D ... raster3d.hlsl draws it").
3. Port (guardado por `KHDAYS_GPU_GLES`):
   - `host/app/window.c`: janela com SDL_WINDOW_OPENGL e contexto ES 3.2 (SDL_GL_CONTEXT_PROFILE_ES 3.2);
   - `host/render/gpu_present.c`: `gpu_renderer()` cria `SDL_CreateRenderer(window, "opengles2")` primeiro,
     depois `device = make_device(...)` (o shim) e `SDL_ClaimWindowForGPUDevice`; fecha o device no destroy;
   - `host/render/gfx_render.c` e `gpu_raster3d.c`: `wrap()` usa `SDL_PROP_TEXTURE_CREATE_OPENGLES2_TEXTURE_NUMBER`
     com `khdays_gles_texture_name(texture)` em vez de `..._GPU_TEXTURE_POINTER`;
   - `port/CMakeLists.txt`: opcao `KHDAYS_GPU_GLES` (liga SDL_OPENGLES, adiciona gles_gpu.c e o define).
4. Build: `cmake -S port -B build/port/obj-r36s -DKHDAYS_GPU_GLES=ON` no build tree do R36S (SDL3
   reconfigurado: "Render drivers: gpu ogl_es2 vulkan", "Video drivers: dummy kmsdrm(dynamic) offscreen
   wayland(dynamic)"). Um erro no caminho: `SDL_GL_CONTEXT_EGL` nao existe no SDL3 (removido); tipos de
   SDL_WaitForGPUIdle/SDL_CancelGPUCommandBuffer sao bool; SDL_BindGPUComputeStorageBuffers recebe
   SDL_GPUBuffer *const*, nao SDL_GPUBufferBinding.

Nao testado no aparelho ainda — proximo passo: rodar Ports > khdays e ler `E:\ports\khdays-run.log`
(esperado: "gles: Mali-G31, OpenGL ES 3.2 ...", "host: the 2D is the port's own renderer's", linhas de
fps; problemas provaveis: shader grande (compose2d inteiro, 1,5 MB de GLSL) recusado/lento no compilador
Mali -> habilitar as partes (compose2d_wide/plain/split ja estao na tabela; `make_compose_parts` hoje so
no __ANDROID__); pipeline grafico ausente; estado GL do renderer do SDL sujo).

## 16. Primeira execucao do backend GLES no aparelho (27/12/2026, 13:14 no relogio do R36S)

Logs: `E:\ports\khdays-run.log` e `saves/logs/session-20261227-131422.log`.
- **GLES funcionou**: `gles: Mali-G31, OpenGL ES 3.2 v1.r13p0-01rel0...`, `host: the picture goes through the
  graphics card: opengles on Mali-G31 (driver OpenGL ES)`, janela 640x480, jogo rodou ~4369 quadros
  (ate scene 11) sem crash e **sem OOM**: 320-346 MB livres o tempo todo (o vazamento do caminho
  llvmpipe/DRM nao existe aqui). `speed: 30 pictures a second, the game's VBlanks 59-61`.
- **O que falhou**: o compose2d inteiro e outros 2 shaders nao foram achados na tabela:
  `shader not in the GLSL table (spirv 500848 B, hash 470c22ea84499a25)` (compose2d_cs),
  `(6268 B, 5d8c83b90ad37240)` (native3d_pack_image_cs) e `(7764 B, 004e1d80f51921dc)` (native3d_rear_ps).
  Causa: a tabela foi gerada com o dxc do SDK 1.4.370.0 (mais novo) e o port carrega o SPIR-V commitado,
  compilado com dxc 1.9.0.5512 — bytes diferentes, hash diferente. Os que bateram (onescreen, layers...)
  foram feitos com o mesmo compilador. Resultado: "the port's 2D: compose refused, onescreen made, layers
  made" -> `port2d_ready = 0` -> a 2D caiu no caminho de referencia em CPU (por isso os stalls de 80-170 ms
  e "the card's 2D composed 0 pictures").
- Shaders graficos (native3d/pieces) recusados pela Mali: `GL_NV_shader_noperspective_interpolation` nao
  suportada (noperspective), `location = 4` acima do maximo de 4 draw buffers (o ps de 5 alvos do native3d),
  e o shim recusa pipelines graficos (esperado; o 3D cai no raster3d.hlsl de compute).

### Correcao (feita, binario 15:21 no cartao, md5 74120655..., 53.212.072 bytes)

- `build_shaders_gles.py` agora LE o SPIR-V dos `port/host/render/generated/*.h` commitados (em vez de rodar
  dxc de novo), converte cada um com `spirv-cross --es --version 320` e indexa pelo tamanho + FNV-1a desses
  bytes exatos. Tira tambem o `noperspective`/extensao NV dos shaders graficos (GLSL ES nao tem).
  41 shaders, hashes conferem com os do port (compose2d_cs = 470c22ea84499a25 ...).
- `gfx_render.c`: as tres partes do compose2d (`make_compose_parts`, `compose_too_big_here`) e os includes
  `compose2d_{wide,plain,split}_cs.h` passam a valer tambem com `KHDAYS_GPU_GLES`; o device se chama "Mali-G31",
  entao `compose_too_big_here()`=1 e o port vai direto para as partes (como no Android/Mali: o shader inteiro
  leva o compilador da Mali a >3 GB de RAM).
- Aguardando teste: rodar Ports > khdays e ver o log (esperar `host: the 2D's shader, part ... made` x3,
  `host: the 2D is the port's own renderer's`, "the card's 2D composed N pictures", fps).

## 17. SSH no aparelho (Modo USB Network) e o backend GLES rodando de verdade (27/12/2026, 13:40-14:15 no aparelho)

**Fluxo novo, sem tirar o cartao**: R36S em Modo USB Network -> 10.44.44.1, ssh `ark@` por chave. Parar a ES
(`kill` no emulationstation.sh e no emulationstation, pid por /proc/*/cmdline), copiar o binario
(`ssh ark@10.44.44.1 "cat > /roms/khdays/khdays-native.new && mv ..."`), rodar
`SDL_VIDEODRIVER=kmsdrm timeout N ./khdays-native > /roms/ports/khdays-run.log 2>&1` e ler os logs. No fim,
religar a ES: `sudo -n sh -c 'nohup /usr/bin/emulationstation/emulationstation.sh >/dev/null 2>&1 &'`.
O aparelho tem sudo sem senha.

**O OOM do split (medido)**: o compilador GLES da Mali consome ~680x-950x o tamanho do GLSL:
- wide (694 KB de GLSL): 4,3 s, pico 787 MB? nao: pico 582 MB (rss 495 MB), disponivel 691->321 MB
- plain (579 KB): 2,6 s
- split (857 KB): > 800 MB -> OOM killer (rss 776 MB, total-vm 3,98 GB), rc=137
- as pequenas (3D 252 KB etc.) < 1 s, e `malloc_trim(0)` depois de cada compile devolve a memoria (rss volta
  a ~55 MB): sem trim ela ficava retida (rss 495 MB apos o wide).
- Tentei swap de 1,5 GB em arquivo no SD via loop+exFAT: o aparelho travou (kernel 4.4, nao repetir). Swap
  existente e zram0 512 MB.

**Correcoes que fizeram o split caber**:
- Nova variante `COMPOSE2D_PART_SPLIT_ON` (define novo em compose2d.hlsl com KD_SPLIT_ON(flags) = true): o
  compilador descarta o outro ramo -> SPIR-V 259.152 B, GLSL ES 711.323 B (era 857 KB). Header proprio
  `generated/compose2d_spliton_cs.h` (feito a mao com dxc -D COMPOSE2D_PART_SPLIT -D COMPOSE2D_PART_SPLIT_ON),
  usado so no GLES; a tabela GLSL agora tem 42 shaders.
- No GLES: sem parte wide (4:3 nao usa; compose_for cai em split/plain se vier wide), split+plain em sequencia,
  `malloc_trim(0)` na shim apos cada compile/link, `SDL_CreateGPUShader` (shaders graficos: native3d/pieces)
  recusa na hora sem compilar.
- Resultado no aparelho: split compila em 5,8 s (pico 787 MB, rss 555 -> 53 MB depois do trim), plain 2,8 s,
  onescreen 0,8 s, spread2d 0,75 s; "host: the 2D is the port's own renderer's"; "one screen: frame 0, intro
  []", "one screen: frame 601, title []"; "the 2D a DS dot at a time (KHDAYS_2D_SPARSE): on". Sem OOM: 650-676
  MB livres durante o jogo.

**Desempenho (medido com KHDAYS_GPU_TIME=1, que serializa e infla os tempos; sem ele +25%)**:
- 2x/2x: 2D A ~31 ms, 2D B ~44 ms, 3D ~16 ms -> ~9-13 pictures/s. `internal_resolution = 1` (so a A) -> 2D A
  10 ms, 3D 5.4 ms, B continua 2x (lower_resolution minimo era 2).
- `lower_resolution = 1` liberado no GLES (profile.c valid_screen_resolution e parser): "the 2D at 1x (the
  lower screen's at 1x), the 3D at 1x" -> **27 pictures/s** no titulo (era 9-13), com
  `internal_resolution = 1` e `lower_resolution = 1` no settings.ini. KHDAYS_2D_SPARSE=0 nao mudou nada.
- A shim custa pouco: 1,7 dispatches/quadro, 0,5-0,7 ms de dispatch+barrier por quadro, copy 0,01 ms
  (contadores `gles: 60 frames: ...` no log).
- Com o KHDAYS_GPU_TIME o top mostra 100% de um nucleo: o gargalo e CPU (jogo + port) e o compose no A35, nao
  a shim. Sem ele: 27 fps a 1x/1x.
- Travadas restantes: ~250 ms na troca de cena/titulo (f573) e "longest wait 57 ms"; boot ate o 1o quadro ~59 s
  (dos quais ~13 s de compilacao de shader: cache de programas GL_OES_get_program_binary e o proximo passo).

Estado no cartao: /roms/khdays/khdays-native = 53.613.920 B, md5 d7202a35...; settings.ini com
internal_resolution = 1 e lower_resolution = 1; ES religado. Fork commit 5984f36.

## 18. O compose 2D estava preto: glBindImageTexture exige textura imutavel na Mali; cache de programas (27/12/2026, 14:17-14:45)

- **Bug**: KHDAYS_GFX=check dizia "engine A differs in 49152 pixels" (a tela toda) e os PNGs de
  khdays_gfx_render_read saiam pretos. Diagnostico com KHDAYS_GLES_DEBUG=1: glGetError dava 0x502
  (GL_INVALID_OPERATION) em glBindImageTexture. Selftest (KHDAYS_GLES_SELFTEST=1): textura criada com
  glTexImage2D -> bindImage erro 0x502; com **glTexStorage2D** -> erros 0x0 (MAX_IMAGE_UNITS=8).
  A Mali GLES so aceita imagem em textura de formato imutavel.
- **Correcao**: SDL_CreateGPUTexture usa glTexStorage2D/glTexStorage3D. Como o renderer GLES2 do SDL
  chamava glTexImage2D na textura que envolve (o que daria erro em textura imutavel), patch novo
  `port/third_party/sdl/gles-external-texture.patch` (pula o glTexImage2D quando a textura e externa:
  `!data->texture_external`) aplicado pelo apply-patches.cmake (hash incluido no KHDAYS_SDL_PATCH_HASH).
  Resultado: **"host: the port's 2D against the 2D engines: 0 pixels differed in 300 frames"** e os PNGs
  das telas compostas pelo GPU saem certos (vistos com visao: titulo + tela de baixo com Roxas/Xion/
  STORY MODE; o "placar verde" e arte do jogo, igual ao BMP de referencia do DS).
- **Cache de programas** (GL_OES_get_program_binary; formato 0x8f61 GL_PROGRAM_BINARY_ARM): cada
  pipeline salva o binario em `saves/gles-cache/<tamanho-spirv>-<fnv>.bin` (6-66 KB) com hash do
  GL_VERSION no cabecalho; ao abrir, glProgramBinary carrega em ms. 21 programas carregados do cache,
  **0 compilacoes**; o boot caiu de ~60 s para ~0,2 s ate o f0 (o antigo atraso de 60 s era tambem o
  check de updates esperando rede; agora falha em 0,18 s).
- Com o cache, 27 pictures/s estaveis ("longest wait 57-60 ms"); a unica travada grande (504 ms em f568)
  e o carregamento do stream de musica do titulo (music: Title_BGM_PCM8 prepared after 498.8 ms), nao GPU.
- Binario no cartao: md5 445cc17e... (53 MB). Fork commit 4cbac91. settings.ini: screens = one,
  internal_resolution = 1, lower_resolution = 1.

## 19. Sessao de jogo do usuario (16:06-18:31): o que os logs mostram (27/12/2026)

Logs lidos do cartao: `saves/logs/session-20261227-160623.log` (1047 linhas), `.input` (117 mudancas) e
`ports/khdays-run.log`. Nenhum erro do backend GLES na sessao inteira (so o aviso esperado do rasterizer
SDL_GPU recusado: "the card's rasterizer cannot draw the 3D (): raster3d.hlsl draws it").

Roteiro (tempo real, `f` = quadros de 60 Hz do jogo):
- 0-10 s boot logos -> 10 s titulo (cache de programas: 21 bins em ms, 0 compilacoes)
- 13-21 s usuario escolhe NEW GAME (se_sys_kettei), STRM_GAME_START_ADPCM
- 21,6-320 s cena 11 (filme /mv/...) a 28-30 quadros/s, "both side by side", 3D via raster3d
- 320,98 s cena 5 (day-counter), 324,7 s cena 2 (field), 325,0 s filme 818 (ate ~432 s)
- **433,3 s cena 10 "thoughts": 58 quadros/s ate 1297,5 s (14,4 min)** - tela preta (composicao
  `[thoughts]`: screens upper, shape upper at centre) e 0,06 s de dispatch/quadro; o usuario apertou A 5x,
  B, Y, X entre 950-960 s (registrado no .input) e o jogo so seguiu aos 1297,5 s (cena 10 -> 5)
- 1309 s field [hud] (17 quadros/s, espera max 389 ms), 1323-1341 s dialog (5-7 quadros/s)
- 1341 s "field [hud lower-3d]" e 1343 s tutorial [hud]: **6 quadros/s ate o fim (1523 s)**, stalls de
  50-300 ms cada quadro, 327 MB livres; o "gles: 60 frames ... dispatch+barrier 1,07 ms" continua igual ->
  o tempo **nao** esta na GPU: e CPU (laco do jogo ou descricao do quadro), e a imagem (one/3D) ainda nao foi
  confirmada como preta (o unico sinal e o relato do usuario e o `thoughts` preto).

Entrada (.input): em 2h25 de sessao **nenhum START (bit 8) nem SELECT (bit 4)** chegou ao jogo - so A (1),
B (2), Y (0x800), X (0x400), direcionais (0x40/0x80/0x20) e um 0xff3 isolado em f23001. Confirma o relato
"Start nao funciona": o mapeamento SDL do "GO-Super Gamepad" nao entrega START/BACK (ou o SDL3 nao tem
mapeamento embutido para ele - o nome nao existe em SDL_gamepad_db.h).

Feito nesta rodada:
- fork `3f796de`: Select+Start segurado -> `SDL_EVENT_QUIT` (mesmo caminho do fechamento da janela, sai
  limpo); `KHDAYS_INPUT_LOG=1` imprime `SDL_GetGamepadMapping` do controle e cada botao apertado/solto
  ("input: down 22 (START)"). Binario 53.620.680 B md5 8606f13c1d276481a053556859278f27 copiado para o
  cartao (`E:\khdays\khdays-native`); `E:\ports\khdays.sh` com KHDAYS_INPUT_LOG=1 (temporario).
- `E:\ports\khdays-diag.sh`: repete a sessao do usuario por replay (`KHDAYS_REPLAY=replay-user.input`),
  com KHDAYS_PROFILE=1, KHDAYS_GPU_TIME=1 e prints "one" nos quadros 57000..91000 em `/roms/khdays/shots-diag`
  e log em `/roms/ports/khdays-diag.log`.
- Proximo: leitura do mapeamento SDL (log com INPUT_LOG) para dar START ao controle; replay da sessao pelo
  SSH para ver a imagem (`one`) do thoughts/tutorial e profiler os 6 quadros/s.

## 20. Start/Select resolvidos (mapeamento SDL); tela preta depois das cutscenes em investigacao (27/12/2026, 17:45-18:30)

- **Controle**: `pad_probe` (probe/pad_probe.c, compilado aarch64 com o libSDL3.a do port) no R36S via SSH:
  SDL 3.4.12, joystick "GO-Super Gamepad" GUID 1900bb3e4b4800000011000000010000, 17 botoes brutos,
  mapeamento embutido do SDL: a:b0,b:b1,x:b2,y:b3,ombros b4/b5,gatilhos b6/b7,dpad b8..b11,analog a0..a3
  **sem start:, sem back:, sem guide, sem sticks**. (No tools/PortMaster/gamecontrollerdb.txt do cartao o
  mesmo aparelho tem start:b13,back:b12,guide:b16,leftstick:b14,rightstick:b15.)
- **Correcao no port** (devices.c `pad_fix_mapping`): antes de SDL_OpenGamepad, se o mapeamento do GUID nao
  tem start:/back:/guide:/sticks, chama SDL_AddGamepadMapping com os campos que faltam (b13/b12/b16/b14/b15);
  respeita SDL_GAMECONTROLLERCONFIG se o jogador definiu o seu. Log: "input: the pad's mapping had no
  Start/Select; fields added:,start:b13,back:b12,guide:b16,leftstick:b14,rightstick:b15".
  Testado no aparelho: "input: down 15 (SELECT)", "input: down 14 (START)", "host: Select + Start: leaving
  the game" -> sai limpo (SDL_EVENT_QUIT, o mesmo caminho do fechamento da janela). Diagnostico extra:
  `KHDAYS_INPUT_LOG=1` (devices.c) imprime o mapping e cada botao; `E:\ports\khdays-pad.sh` roda o probe.
- **ES que reinicia**: no dArkOSen o menu e `emulationstation.service` (systemd) e reinicia sozinho; para
  rodar o port por SSH: `sudo -n systemctl stop emulationstation` (e `start`/`restart` no fim). Se so matar
  o processo, o menu sobe por cima do jogo ("jogo e menu ao mesmo tempo").
- **Tela preta**: com replay da sessao do usuario (`KHDAYS_REPLAY=replay-now.input`, 60-80 s ate o campo) e
  `KHDAYS_PRESENT_SHOTS` (novo: salva o backbuffer do window, o que SDL_RenderPresent mostra) comparado com
  `KHDAYS_SHOTS_HD` "one" (a imagem composta lida do texture):
  - frames 14/303/804 (logos/titulo, port2d_drawn, one_kind 3): presente OK;
  - 1402-1500 (filme 802 e day-counter, one_drawn, one_kind 0): presente OK (mean 50 e depois day-counter);
  - 1701-2000 (filme 818 no campo, one_drawn): "one" tem conteudo (ex.: 64 KB no 2000) e o presente e
    **preto puro** (2424 B = uniforme). Estado GL no momento: scissor off, viewport 640x480, color mask on,
    glGetError 0; wrap: SDL_Texture criada para GL texture 17 (256x192) e sempre a mesma (rec yes same). O
    wrap_recs (refaz a SDL_Texture quando o nome GL muda) foi adicionado mas o preto continua.
  - Em KHDAYS_GFX=reference (2D do CPU) no mesmo replay: frame 1703 upper 6689 B, 2000 upper 40434 B/lower
    91369 B -> o 2D de referencia TEM conteudo.
  - Conclusao parcial: o problema esta na apresentacao por SDL_RenderTexture da textura do GLES (ou em como
    o 2D compose2d/onescreen preenche a textura nesses quadros) - o backbuffer fica preto com a textura lida
    tendo conteudo. Hooks de debug deixados no codigo (KHDAYS_PRESENT_SHOTS, KHDAYS_GLES_DEBUG com
    "gles: texture %u made/released", "gles: wrap: ...").

## 21. Tela preta: a apresentacao e fiel; a imagem composta (2D do GPU) e que sai preta (27/12/2026, 18:35)

- `KHDAYS_PRESENT_TEST=1` (gpu_present.c, dentro de debug_present_shot): no frame 1701 desenha a textura do
  picture quatro vezes com S/NULL/LINEAR/NEAREST apos cada readback -> os quatro backbuffers saem preto
  puro (2424 B). Ou seja: o SDL_RenderTexture desenha o que a textura tem; nao ha perda na apresentacao.
- Conferindo os PNGs "one" da mesma epoca (replay): frame 1650 mean 1.48 (day-counter: texto no preto),
  frame 1700 mean 1.7 max 12 (quase preto; NAO e a cena), frame 2000 = 64 KB (sala clara do filme 818).
  O "present" acompanha o "one" (preto quando o one e preto; conteudo quando o one tem conteudo, como no
  2001 da ultima rodada: present 98 KB). Logo: **o bug esta no 2D do GPU (compose2d/onescreen) para a
  tela do filme no campo** (DISPCNT A 00211733: BG mode 3, BG0/BG1/BG2 + OBJ; BG2 bitmap 8 bits com
  paleta estendida, onde o blit do video escreve), enquanto o 2D de referencia (KHDAYS_GFX=reference)
  tem conteudo nos mesmos quadros (1703 upper 6,7 KB; 2000 upper 40 KB / lower 91 KB).
- Proximo passo: comparar `KHDAYS_GFX=check` (referencia x GPU) NOS FRAMES DO FILME (replay + KHDAYS_GFX=check
  com KHDAYS_SHOTS nos frames 1680..2190) para ver a contagem de pixels diferentes e o porque; olhar em
  gpu2d/gfx_render o caso BG mode 3 com BG2 bitmap 8-bit de paleta estendida (BGEXTCPAL) e o bitmap grande
  (BG2 8-bit 256x192 = 48 KB em VRAM); possivel causa: o descritor do compose2d para BG2 bitmap nao cobre
  o banco/offset em que o video e blitado (ou o gate de paginas de VRAM que decide recompor nao ve o blit
  do video, que escreve direto na VRAM sem avisar o gpu2d).

## 22. A tela preta no replay sao os quadros de fade; o filme 818 e o campo aparecem (27/12/2026, 18:45)

- Replay da sessao do usuario com "one" a cada ~40 quadros de 1460 a 2400 (binario 840942b5c, com
  KHDAYS_SHOTS_SCREENS=1: salva tambem as telas engine A/B; at 1700 "one" == one_upper byte a byte):
  - 1464..1633 (day-counter) 4 KB (texto no preto); 1673 e 1700: 2134/2145 B = **preto** (fade to black
    do jogo antes do campo/filme); 1740..2180 (filme 818 no campo): 42-72 KB = **conteudo** (aparece!);
    2220: 2134 B = preto (fade antes de thoughts); 2260..2380 (thoughts): 15 KB (o monologo escuro com
    rosto do Roxas + texto, ja visto com visao).
  - Em check mode (KHDAYS_GFX=check) o "0 pixels differed in 300 frames" reproduz nos primeiros 600 quadros;
    depois o compare nao e chamado (o one-screen nao passa por port2d_compare) - saber disso evita
    interpretar os 2 relatorios como cobrindo o filme.
  - Logo: nao ha perda entre compose e apresentacao nem preto no filme; os quadros pretos coincidem com
    os fades do jogo. O "tudo preto" do usuario depois de pular e a sequencia de cenas escuras (day-counter
    em fundo preto, dialogo no campo escuro, thoughts) - e, na sessao 16:06, os 14 min em thoughts a 58 fps
    continuam estranhos (o jogo parece esperar algo; o log nao mostra leitura de input diferente).
- Investigacao seguinte: (1) por que thoughts demorou 14 min na sessao 16:06 (falar com o jogo: RTC? audio?
  comparar com a cena ao vivo); (2) tutorial a 6 fps e a parte realmente preta/lenta - capturar "one" nos
  quadros 80000+ (replay longo) e ver a secao [tutorial] (shape upper ... cover 3d dim 0.35 + hide3d hud).

## 23. "Depois do cartao do dia tudo preto com som": e a cena de dialogo escura; e o check acusa divergencia do 2D do GPU em 2 quadros (27/12/2026, 19:0x)

- Sessao ao vivo do usuario (session-20261227-183631): timeline: titulo -> pulou filme 802 -> day-counter #1 (24 s)
  -> campo (27,6) -> filme 818 (27,8-66,9 s = 39 s, inteiro) -> campo -> thoughts (67,4-70,2, curto porque ele
  apertou A) -> **day-counter #2 (70,2-82,2 = 12 s, o "DAY 1")** -> campo 82,2 -> "[dialog scene]" 82,5 em diante
  (sons EV_E001), onde ele viu "tudo preto com som".
- Replay dessa sessao (replay-live.input, .input da propria sessao; basta ate a leitura 3934) com "one":
  4030 (thoughts, inicio) preto; 4200 day-counter: upper 15 KB mas "one" preto (fade do cartao); 4950 preto
  (inicio do dialogo); **5053: "one" = cena escura (mean 14, max 247): castelo gotico lilas sobre nuvens,
  blocos ciano, SEM caixa de dialogo/texto; upper (engine A 2D) preto; lower = preto com um bloco cinza em L
  no canto superior direito**; 5157/5255: 54-56 KB (mean ~4-14, escurecendo); 5344: mean 4 (fade out).
  Visao do one 5053: "castelo/catedral gotica lilas, nuvens escuras, blocos ciano; nenhum texto/retrato".
- OU SEJA: nesse trecho o jogo desenha a cena de sonho do Roxas (World That Never Was) quase toda preta, com
  a voz (EV_E001) e sem texto na tela. Nao ha erro do GLES no log. A duvida aberta: o DS deveria mostrar o
  texto do dialogo no rodape da tela de cima (a composicao [field if dialog] pega "shape upper at bottom")?
  A engine A 2D composta pelo GPU esta preta nesses quadros; falta confirmar contra a referencia verdadeira.
- **KHDAYS_GFX=check com screens=stacked** (settings.ini temporariamente) + replay-live + `KHDAYS_CHECK_SHOTS=1`
  (novo: salva mineA/refA/mineB/refB quando difere):
  - "0 pixels differed in 300 frames" x2 no inicio (ate ~500 quadros);
  - **frame 5216, engine B: 40960 pixels diferem** (faixa rows 16..175, 256x160): mine mean 1.91 max 4 vs ref
    preto puro (0.0) -> o GPU desenha um ruido de 1-4 niveis onde a referencia da zero;
  - **frame 6417, engine A: 40812 pixels diferem** (mesma faixa 16..175): mine mean 55.15 (8244 cores) vs ref
    mean 54.29 (570 cores) -> diferenca de precisao/quantizacao (o GPU com mais niveis que a referencia 5-bit
    do DS?) na mesma faixa de 160 linhas;
  - a faixa 256x160 (linhas 16..175 = a tela menos 16 linhas em cima e embaixo) e o mesmo recorte nos dois.
  Numeracao de quadros no check nao e a mesma do modo normal (o relogio do replay anda mais devagar), entao
  ainda falta casar esses dois quadros com o momento do jogo (o log da sessao do check).
- Binario com KHDAYS_CHECK_SHOTS (08f88cb7), fork commitado; settings.ini restaurado (screens = one).

## 24. Os dois avisos do check sao durante a reproducao dos filmes DS (27/12/2026, 19:1x)

Casando os quadros do check (session-20261227-185852.log) com a linha do tempo:
- check f5199 "scene 1 -> 11" -> f5202 "one screen: frame 5202, movie []" (filme 802 abre) -> **f5216, engine B
  difere em 40960 px (rows 16..175)**: mine mean 1.91 max 4 vs ref preto puro. Ou seja, 14 quadros dentro do
  filme 802.
- check f6337 "scene 5 -> 2" -> f6355 "one screen: frame 6355, movie []" (filme 818 abre) -> **f6417, engine A
  difere em 40812 px (rows 16..175)**: mine mean 55.15 (8244 cores) vs ref mean 54.29 (570 cores). ~60 quadros
  dentro do filme 818.
- Logo os dois sao o 2D composto pelo GPU durante o blit do video DS na VRAM, na mesma faixa 256x160 (linhas
  16..175): engine B com ruido de 1-4 niveis onde a referencia da 0 (pixels equivalentes a ~1/16) e engine A com
  precisao de cor diferente (8 bits contra os 5 bits que a referencia mantem). Nao ha ocorrencia fora dos filmes;
  ate ~500 quadros do inicio "0 pixels differed in 300 frames".
- Hipotese para o 1-4: o compose do GPU aplica a luminosidade (MASTER_BRIGHT) em precisao cheia ao passo que a
  referencia quantiza em 5 bits; values 1..4 = quadro/16 (fade to black factor alto) de um filme claro. O da
  engine A e' a mesma questao de quantizacao (o "fine 8 bits" do compose so deveria valer com mods HD).
- Isso nao explica por si o "tudo preto" (o one em 5053 e' a cena de sonho escura do jogo), mas aponta onde
  olhar se o filme/dialogo sai errado: compose2d com fine/precisao e brightness.

## 25. FECHADO: os dois avisos do check sao o filme composto de proposito em 8 bits; o "tudo preto" e a cena de sonho do jogo (27/12/2026, 19:2x)

- Em host/render/gfx_render.c (linha ~3337):
  `if ((khdays_raster3d_fine() || (p->wants & KHDAYS_WANT_MOVIE)) && (e == 1 || raster || !(flags & KDF_BG0_IS_3D)))`
  `flags |= KDF_FINE;`
  comentario: "compose in 8 bits per channel (HD graphics, a movie's picture)". Ou seja, durante um filme DS o
  port compoe o 2D em 8 bits por canal DE PROPOSITO (gradiente do video mais liso); a referencia
  (khdays_gpu2d_frame_ex) usa os 6 bits do DS expandidos para 8 (gpu2d.c:945 `(r<<2)|(r>>4)`).
- Os dois unicos avisos do KHDAYS_GFX=check (f5216 engine B, f6417 engine A, ambos durante os filmes 802/818,
  faixa 256x160 linhas 16..175) sao exatamente esse caso: mine 8244 cores x ref 570 (precisao) e o ruido
  1-4 do fade em 8 bits x 0 na referencia. NAO sao bug: o check compara estrito e nao sabe do KDF_FINE de
  proposito.
- Conclusao da "tela preta": o trecho apos o cartao do dia (campo em "field [dialog scene]", 82,5 s) e a cena
  de sonho do Day 1 (castelo do World That Never Was sobre nuvens, blocos ciano, voz EV_E001): o 2D do jogo
  esta preto (engine A/B pretos; o "one" mostra o 3D escuro, mean 14, max 247) e o GPU compoe IGUAL a
  referencia em tudo fora dos filmes (0 pixels em 300 quadros). Nao ha perda de imagem do port ali.
- Pendencia real de desempenho: o tutorial (sessao 16:06, f80350+, 6 quadros/s com stalls de 50-300 ms de CPU
  e GPU 1,1 ms/quadro) - nao reproduzido ainda (precisa de ~22 min de replay ate la).

## 26. ABERTO: campo/tutorial lento = raster3d.hlsl (compute) no GLES; repro em ~45 s, ~11 quadros/s no campo (27/12/2026, 21:5x)

- **Replay sintetico `docs/replay-tut.input`** (3227 linhas): `replay-live.input` linhas 1..42 (indices 0..41,
  SEM o `k 3750 8` que pausa) + pulsos de A (`i R 1 1 ...`, solta em R+4) a cada 12 reads, R=860..19988
  (~2,5 A/s), sem START. No cartao: `/roms/khdays/replay-tut.input`.
  `KHDAYS_REPLAY=/roms/khdays/replay-tut.input KHDAYS_TEST_DAY=1 KHDAYS_PROFILE=1 timeout 120` -> log
  `docs/tutprobe3.log` (521 linhas):
  - f1650 (~27 s) `field [hud]`; f1682..2447 dialogos `field [dialog scene]`/`[dialog]` avancando com A;
    f2462 `field [hud lower-3d]`; f2572 `field [hud mission-panel]` e fica no campo ate os 120 s.
    A cena `tutorial [hud]` (que na sessao 16:06 abre em f80350) NAO apareceu em 120 s: nenhuma leitura de
    `UI/tutorial/root_en.s.z` no log. Falta tempo/entrada ou o script do tutorial so abre no fluxo normal do
    dia 1 (o `KHDAYS_TEST_DAY=1` foi setado num save que ja passou do tutorial). O campo pesado ja reproduz.
  - No campo: 60 quadros de GPU a cada 5-6 linhas `wait:` (na abertura 60 quadros = 1 linha/s) -> **~10-12
    quadros/s**; `wait: 11-15 waits, 785-913 ms running, 174-235 ms waiting`. `gles: 60 frames: 13.0
    dispatches/frame, 1.3 copies/frame; per frame: dispatch+barrier 74-76 ms, copy 0.01 ms, submit 0.01 ms`
    (uma linha com `307445734330.03 ms` = wrap de contador unsigned de ns no stats, inofensivo).
- **Onde vai o tempo** - `KHDAYS_GPU_TIME=10 KHDAYS_PROFILE=1 timeout 90` -> `docs/tutgpu.log` (1280 linhas):
  - No modo GPU_TIME cada passo e' gravado, esperado com `SDL_WaitForGPUIdle` (glFinish) e submetido num command
    buffer novo; no shim GLES os comandos ja rodam como sao gravados (gles_gpu.c: "Commands run as they are
    recorded"). Por isso o `total` do fence da ~0,05-0,25 ms (sobra so submit) e o tempo real sai no
    `after X ms of what was sent before` do proprio passo; e o modo fica mais lento (campo a ~5,5-6
    quadros/s, 29 dispatches/quadro em vez de 13 - o split muda o caminho de composicao - ~170-180 ms/quadro).
  - Campo, ultimos ciclos (media de 10 quadros):
    `layers A` 4,1-4,2 ms; `2d A` 14,3-15,9; `layers B` 4,7-4,9; `2d B` 11,6-12,0; `2d` 0,00;
    `3D upload` 0,01; `3D shadows` 0,00; `3D the card's rasterizer` 0,00;
    **`3D polygons, some by raster3d.hlsl` 107-118 ms (ate 133 ms em ciclos anteriores)**;
    `3D antialiasing` 0,00; `one` 1,6-1,9. Os passos 3D `upload/shadows/card's rasterizer` sao 0 porque
    `native=0` (log: `host: the card's rasterizer cannot draw the 3D (): raster3d.hlsl draws it`). O
    `2D`/`2d A`/`2d B`/`layers` somam ~35 ms **inflados** pelo glFinish/novo command buffer por passo (no
    menu, com os mesmos valores, o modo GPU_TIME cai para ~20 quadros/s enquanto sem ele fica a 60).
  - Comparando com o modo normal (sem GPU_TIME): 77 ms/quadro, 13 dispatches/quadro, e 74 ms desses 77
    medidos em `dispatch+barrier` (glDispatchCompute + glMemoryBarrier) - o driver bloqueia ali esperando o
    trabalho anterior. O raster3d (um compute por quadro) e' o maior passo de longe; os passes 2D sao baratos
    nesse modo (menu a 60 fps com dispatch+barrier de 1-2 ms).
- **Causa**: no shim GLES `SDL_CreateGPUGraphicsPipeline` devolve NULL
  (`gles: the GLES backend draws no graphics pipelines (the compute paths are used)`) e
  `SDL_BeginGPURenderPass` responde "render passes are not implemented in the GLES backend". Logo
  `native=0` em gpu_raster3d.c e **todo** o 3D - mesmo a 1x (`internal_resolution=1`,
  `lower_resolution=1` no settings.ini do cartao) - vai para `raster3d.hlsl`: workgroup 8x8, cada pixel do
  tile testa todos os poligonos da lista do tile em `cover()`, sem setup compartilhado (`raster3d_cs` no
  gles_shaders.h nao tem `shared` nem `barrier`). O `docs/RENDERING.md` (~438-447) descreve uma otimizacao
  "8x8, poligonos do tile 8 de cada vez com memoria compartilhada" que NAO esta neste raster3d.hlsl
  (544 linhas, sem groupshared).
- **Correcao da secao 25**: o "GPU 1,1 ms/quadro" do tutorial (do `KHDAYS_PROFILE_GPU`, fences) e' medicao
  invalida; o custo real do quadro e' ~75-180 ms conforme o modo, dominado pelo raster3d. O
  `KHDAYS_PROFILE_GPU` tambem imprime `frame N: WxH ... polygons, tile entries, at most N` (gpu_raster3d.c
  ~1708) - rodar no campo para ver quantos poligonos/entradas por tile (nao rodado ainda).
- **Bloqueio no fim da sessao**: o R36S ficou inacessivel (ping 10.44.44.1 100% perda, ssh timeout; PC em
  10.44.44.66 sem ARP para o aparelho, scan 10.44.44.1-10 sem resposta) - provavel descarga/bateria ou USB.
  Testes no aparelho parados ate ele voltar.
- **Proximo passo**:
  1. com o aparelho de volta: rodar `replay-tut.input` por 240 s (ou achar a entrada que abre o tutorial) para
     confirmar os numeros na cena `tutorial [hud]`; opcional `KHDAYS_PROFILE_GPU=1` no campo; instrumentar
     gles_gpu.c para separar `glDispatchCompute` de `glMemoryBarrier` e por programa (confirmar a atribuicao
     dos 74 ms no modo normal);
  2. atacar o 3D: (a) implementar render passes/graphics pipelines no shim GLES para ligar o `gpu_native3d.c`
     (o GLSL ES de `native3d_*_vs/_ps` ja esta em gles_shaders.h; faltam SDL_CreateGPUShader vs/ps,
     SDL_CreateGPUGraphicsPipeline, Begin/EndGPURenderPass com FBO (color3d/attr3d R32UI + depth/stencil),
     Bind*, Push*UniformData, DrawGPUPrimitives, SetGPUStencilReference); ou (b) otimizar raster3d.hlsl para
     Mali (indice por tile com setup compartilhado / tiles menores / menos poligonos por pixel) e regerar o
     GLSL (build_shaders_gles.py precisa spirv-cross + glslangValidator; o SPIR-V vem de build_shaders.py
     com dxc); (c) ver as estatisticas de poligonos/tile do KHDAYS_PROFILE_GPU.
- Artefatos no repo: `docs/tutprobe3.log`, `docs/tutgpu.log`, `docs/replay-tut.input`.
