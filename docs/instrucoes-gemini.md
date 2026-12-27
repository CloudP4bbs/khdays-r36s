# Instruções para o Gemini — build do khdays-port para Linux aarch64 (R36S)

Última atualização: 27/12/2026, por Hermes. Pasta do projeto: `C:\Users\Admin\khdays-358-android`
(fork `sonofskywalker3/khdays-358-android`, branch local `r36s-linux`, com 1 commit local `945cd53`).
Leia também `docs/investigacao.md` e `docs/plano-port.md` (no repo `C:\Users\Admin\khdays-r36s`) e
`docs/progresso-build.md` lá (estado detalhado das tentativas).

## Objetivo

Fazer o port do Kingdom Hearts 358/2 Days compilar e rodar no R36S (Mali-G31, aarch64, 1 GB RAM),
no cartão com **Arch R 3.3.x (Wayland/sway)**. O cartão atual do usuário é dArkOSen (KMSDRM): já foi
medido que o blob Vulkan da Mali do dArkOSen é **1.0.108 sem VK_KHR_swapchain**, então o renderer
SDL3 GPU do port **não roda** nele — o build é para o cartão Arch R (ainda a providenciar). Não é
preciso ter o cartão para compilar.

## Estado atual (onde parou)

1. `port/tools/prepare.py` já rodou com sucesso:
   `python port/tools/prepare.py --out build/port/gen-arm64 --no-routes` →
   `build/port/gen-arm64` (26 arquivos, 1,3 GB, 24.411 fontes geradas, `sources.cmake` presente).
   **Não rode de novo sem motivo** — leva ~15 min e exige MSVC (VCTools 2022 + Windows SDK já
   instalados neste PC). Se precisar, exporte antes:
   `USERPROFILE='C:\Users\Admin' HOMEDRIVE=C: HOMEPATH='\Users\Admin' USERNAME=Admin`
   (o shell deste host não herda essas variáveis).
2. Sysroot arm64 pronto em `C:\Users\Admin\r36s-sysroot\rootfs` (Debian 13 trixie arm64 da imagem
   docker + 37 .deb dev: libc6-dev, libstdc++-14-dev, libgcc-14-dev, libdrm-dev, libwayland-dev,
   wayland-protocols, libxkbcommon-dev, libasound2-dev, libvulkan-dev, libegl/libgles-dev,
   libgbm-dev, X11, freetype/harfbuzz/fribidi...). Os symlinks internos foram **materializados**
   (arquivo → cópia, diretório → junção): o `ld.lld` não abre symlink dentro do sysroot e o
   `libc.so` aponta para `/lib/...`.
3. `port/CMakeLists.txt` já destravado para Linux aarch64 (var `KHDAYS_LINUX_AARCH64`, o antigo
   `FATAL_ERROR "The native build is for x64 Windows ... or arm64 Android"` virou um lock que
   aceita `UNIX AND NOT ANDROID AND aarch64`).
4. `port/tools/tc-aarch64-linux.cmake` é o toolchain de cross (não mexa nos caminhos):
   clang/ld.lld do MSYS2 `clang64`, `--gcc-install-dir=<sysroot>/usr/lib/gcc/aarch64-linux-gnu/14`,
   `-rtlib=libgcc -unwindlib=libgcc -stdlib=libstdc++`.
5. `build/port/obj-r36s` tem o cache do CMake já com SDL3 3.4.12 baixado (`_deps/sdl3-src`), mas o
   `configure` **para no SDL3** com `SDL could not find X11 or Wayland development libraries`.
   Causa: o `pkg-config`/`pkgconf` do MSYS2 (`C:\msys64\usr\bin\pkgconf.exe`) **ignora as variáveis
   `PKG_CONFIG_LIBDIR` / `PKG_CONFIG_PATH` / `PKG_CONFIG_SYSROOT_DIR`** (comprovado: `--list-all` só
   mostra pacotes do MSYS2; só `--with-path=C:/...` funciona, e mesmo assim não prefixa o sysroot).
   Sem pkg-config o SDL3 não detecta libdrm (KMSDRM), ALSA, X11 nem Wayland.

## Ferramentas (use estes caminhos; não use os do MSYS2 para cmake/ninja)

- CMake 3.31.6 nativo: `C:\Users\Admin\tools\cmake-3.31.6-windows-x86_64\bin\cmake.exe`
  (o `cmake` do MSYS2 morre com 0xC0000135 neste host).
- Ninja nativo 1.12.1: `C:\Users\Admin\tools\ninja-win\ninja.exe`
  (o `/c/msys64/usr/bin/ninja.exe` é binário MSYS e roda tudo por `/bin/sh`, que come as barras
  invertidas dos caminhos do Windows).
- Clang 23 + lld + llvm-ar: `C:\msys64\clang64\bin\`.
- pkgconf: `C:\msys64\usr\bin\pkgconf.exe` (limitação acima).
- pkg-config do sysroot: os `.pc` estão em `<sysroot>/usr/lib/aarch64-linux-gnu/pkgconfig`
  (48 arquivos: libdrm, alsa, wayland-client, wayland-egl, xkbcommon, dbus-1, egl, glesv2,
  freetype2, fribidi, harfbuzz, x11, xext, xrandr, xcursor, xi, xfixes, xss, xtst, vulkan, gbm...).

## Sua tarefa, em ordem

### 1. Destravar o configure do SDL3 (bloqueio atual)

Escolha UM caminho e registre no fim o que fez:

- **A (recomendado): wrapper de pkg-config.** Compile um pequeno EXE com o clang64
  (`clang.exe x.c -o pkg-config-sysroot.exe`, alvo x86_64-w64-windows-gnu) que:
  chama `pkgconf.exe --with-path=<sysroot>/usr/lib/aarch64-linux-gnu/pkgconfig
  --with-path=<sysroot>/usr/lib/pkgconfig --with-path=<sysroot>/usr/share/pkgconfig <args>` e
  reescreve a saída prefixando com `<sysroot>` qualquer `-I/...`, `-L/...`, `-isystem /...` e
  `-l...` que não seja caminho absoluto do host; para `--variable=...` devolva o caminho com o
  prefixo do sysroot. Aponte `-DPKG_CONFIG_EXECUTABLE=<exe>` no configure (ou ponha no
  toolchain como `PKG_CONFIG_EXECUTABLE`).
  (Alternativa equivalente: `PKG_CONFIG_ARGN` com os `--with-path` + `CMAKE_PREFIX_PATH` com o
  sysroot, se o SDL3/FetchContent aceitar — mas o prefixo do sysroot continua sendo necessário.)
- **B: `-DCMAKE_DISABLE_FIND_PACKAGE_PkgConfig=ON`** e deixar o SDL3 cair em `find_path`/
  `find_library`. Para isso adicione ao toolchain `set(CMAKE_LIBRARY_ARCHITECTURE aarch64-linux-gnu)`
  e confira se o SDL3 realmente acha tudo (o SDL3 exige **X11 ou Wayland** ligado no Linux — não dá
  para compilar só com KMSDRM/offscreen).

### 2. Wayland (alvo real: Arch R usa sway)

`SDL_WAYLAND=ON` exige `wayland-scanner` **rodando no host** (Windows). O MSYS2 não tem o pacote
(`mingw-w64-x86_64-wayland` não existe; `pacman -Ss wayland` veio vazio). Opções:
- compilar `wayland-scanner` do fonte do wayland 1.23 para Windows x86_64 com o clang64 (precisa de
  expat para Windows — `pacman -S mingw-w64-clang-x86_64-expat`), e passar
  `-DWAYLAND_SCANNER=<caminho do exe>` + os caminhos dos XMLs de `wayland-protocols` do sysroot
  (`<sysroot>/usr/share/wayland-protocols`); ou
- primeiro fazer o configure/boot com X11 (só para validar o build; o Arch R usa Wayland).

### 3. Configure (comando base, ajuste com a solução do item 1/2)

```
export USERPROFILE='C:\Users\Admin' HOMEDRIVE=C: HOMEPATH='\Users\Admin' USERNAME=Admin
CM=C:/Users/Admin/tools/cmake-3.31.6-windows-x86_64/bin/cmake.exe
"$CM" -G Ninja -B build/port/obj-r36s -S port \
  -DCMAKE_TOOLCHAIN_FILE=C:/Users/Admin/khdays-358-android/port/tools/tc-aarch64-linux.cmake \
  -DKHDAYS_GEN=C:/Users/Admin/khdays-358-android/build/port/gen-arm64 \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_MAKE_PROGRAM=C:/Users/Admin/tools/ninja-win/ninja.exe \
  -DSDL_X11=OFF -DSDL_WAYLAND=ON -DSDL_KMSDRM=ON -DSDL_VULKAN=ON -DSDL_ALSA=ON \
  -DSDL_PULSEAUDIO=OFF -DSDL_PIPEWIRE=OFF -DSDL_JACK=OFF -DSDL_LIBUDEV=OFF -DSDL_DBUS=OFF \
  -DSDL_OPENGL=OFF -DSDL_OPENGLES=OFF
```
(Não use `CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY`: o teste `-Wl,--version-script` do SDL3
precisa linkar de verdade.)
Critério de sucesso: `Generating done` + `build.ninja` em `build/port/obj-r36s`.

### 4. Compilar

`"$CM" --build build/port/obj-r36s -j 4` — são ~24k fontes geradas; conte horas e rode em
background com log (não em foreground). Espere erros de compilação do código POSIX (o fork nunca
compilou para Linux aarch64): anote cada erro, corrija no mínimo (guarde o `git diff`), e rode de
novo. O alvo é `khdays-native` (executável Linux aarch64; no Android vira `libmain.so`).

### 5. Teste no R36S (quando houver cartão Arch R)

- O device hoje responde em `ssh ark@10.44.44.1` (senha `ark`; chave do laptop já cadastrada) com
  USB Network Mode universal ligado; os dados do jogo ficam em `/roms` (cartão). O port precisa da
  ROM do DS do usuário (pastas `data/`, etc. — ver README do khdays-port).
- No Arch R: copiar o binário para a pasta do port em `/roms/ports/` e rodar sob sway; primeiro o
  `probe/probe.c` (SDL3 GPU) se quiser validar device Vulkan; no dArkOSen já se sabe que não roda.
- Config de vídeo recomendada: `screens=one`, `internal_resolution=1` (ou 2), `antialiasing=off`,
  `picture_pace=ds` (30 fps), `hd_graphics` off.

## Armadilhas já pagas (não repita)

- Caminhos de ferramenta com barra normal em variables do CMake (`C:/...`) e **ninja nativo**.
- `ld.lld` não abre symlink do sysroot → materializar (já feito) e `lib` é junção para `usr/lib`.
- `clang` do MSYS2 usa compiler-rt/libc++ por padrão → precisa `-rtlib=libgcc -unwindlib=libgcc
  -stdlib=libstdc++` (já está no toolchain).
- `prepare.py` exige as variáveis de ambiente do perfil Windows (comando no item 1).
- Não rode `prepare.py` de novo "por garantia" (15 min, MSVC pesado).
- O device é dArkOSen (Mali Vulkan 1.0 sem swapchain): qualquer teste de Vulkan ali não valida o
  renderer — sirva-se do cartão Arch R.

## Registro do trabalho

- Commits no fork: `945cd53` (lock + toolchain) na branch `r36s-linux` (só local, o fork é de
  terceiro — não abra PR sem o usuário pedir).
- Projeto/relatório: repo `C:\Users\Admin\khdays-r36s` (remotes `origin` = GitHub
  CloudP4bbs/khdays-r36s, `local` = Gitea `http://100.115.3.49:3000/paulor/khdays-r36s`).
  Para commitar lá, precisa das variáveis de ambiente do perfil (acima) para o git achar
  `~/.git-credentials`. `git push origin main` empurra para os dois.
- Anote cada decisão nova em `docs/progresso-build.md` no repo khdays-r36s.
