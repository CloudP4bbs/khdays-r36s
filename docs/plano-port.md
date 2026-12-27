# Plano do port para Linux aarch64 (R36S)

Base: fork `sonofskywalker3/khdays-358-android` (branch `master`), que segue o `development` do
khdays-port. Nada aqui usa arquivo do jogo: a ROM DS (EU/NA) é do usuário.

## 0. Diagnóstico no cartão (antes de tudo)

1. Copiar `scripts/vulkan-r36s.sh` para `/roms/ports/` no R36S e rodar pelo menu Ports (ou SSH).
2. Ler `vulkan-info.log`. Precisa de device Vulkan 1.3 com extensão de surface (no Arch R: Wayland).
   Sem isso, nada de SDL3 GPU — usar Arch R 3.3.x (Wayland) em vez do dArkOSen (kmsdrm).

## 1. Clonar e destravar o build Linux

```
git clone --recurse-submodules https://github.com/sonofskywalker3/khdays-358-android
```

Em `port/CMakeLists.txt`, trocar a trava (perto da linha 37):

```
if(NOT WIN32 AND NOT ANDROID)
  message(FATAL_ERROR "The native build is for x64 Windows ...")
endif()
```

por uma plataforma Linux (ex.: aceitar `UNIX AND NOT ANDROID`), e conferir que o ramo `else()`
(arquivos `*_posix.c`, `context_posix.c` + `context_arm64.S`, `movie_hd_none.c`, `https_none.c`,
`update_install_none.c`) é o usado em Linux aarch64. Os fontes gerados vêm do `prepare.py` (seção 3).

## 2. Toolchain e SDL3

- Toolchain CMake: `CMAKE_SYSTEM_NAME=Linux`, `CMAKE_SYSTEM_PROCESSOR=aarch64`, `clang
  --target=aarch64-linux-gnu --sysroot=<rootfs do cartão> --gcc-install-dir=<libgcc 14 arm64>
  -fuse-ld=lld` (igual ao `probe/build-probe.sh`).
- SDL3 3.4.12: o CMake do port já o compila (FetchContent + `third_party/sdl/vulkan-pipeline-cache.patch`).
  No Arch R o sysroot tem xkbcommon novo, então Wayland fica ON (necessário para a sessão sway);
  X11 pode ficar ON (fallback). Flags de contorno achadas no sysroot do dArkOSen: `X11_XTEST=OFF`,
  `LIBTHAI=OFF` (faltavam headers).
- Vulkan headers: Vulkan-Headers (o probe baixa em `probe/build-probe.sh`).

## 3. prepare.py (única parte Windows do build)

- O `prepare.py` usa `cl.exe /E` (MSVC) via `KHDAYS_VCVARSALL`. Rodar num Windows com VS Build Tools
  (máquina Windows do usuário, via Tailscale/RDP) para gerar `gen-arm64`, ou adaptar a chamada do
  preprocessador para `clang-cl /E` (linha de comando é compatível na maior parte; testar).
- Conferir se `prepare.py` gera código para arm64 (o Android usa `gen-arm64`; parâmetros
  `--out`/`--arch` no script).

## 4. Primeiro build e teste

- `cmake --build` com Ninja, usando o toolchain; gerar `libmain.so`/binário do fork Linux (no
  Android vira `libmain.so`; no Linux desktop será um executável com `main` SDL3).
- Rodar primeiro o `probe/probe.c` (SDL3 GPU) sob sway no R36S: ele valida device Vulkan, swapchain
  e compute pipeline, que é o mínimo do renderer.
- Depois rodar o jogo com a ROM (dados extraídos), tela unica `screens=one`, `internal_resolution=1`
  (subir para 2 se os fps deixarem), `picture_pace=ds`, `antialiasing=off`.

## 5. Medição e ajustes

- Medir fps e RAM (free -m / /proc/<pid>/status) nas primeiras cenas; A35 @1.3GHz é o gargalo.
- Mapear controles do R36S (2 sticks): esquerdo = movimento; direito = câmera analógica do port.
- Só depois: testar HD pack e widescreen.

## Riscos conhecidos

- Vulkan no Mali-G31 do R36S só no Arch R (Wayland + WSI layer); dArkOSen kmsdrm não garante.
- `prepare.py` dependente de MSVC.
- 1 GB de RAM / A35 lento: pode exigir resolução interna 1x e sem AA.
