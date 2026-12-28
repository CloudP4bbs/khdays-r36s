# Instruções para o Gemini — khdays no R36S (Linux aarch64): EXIBIR IMAGEM

Atualizado em 27/12/2026 (v2), depois do primeiro boot completo no aparelho. Quem escreveu: Hermes.
Leia antes de agir: `docs/progresso-build.md` (secoes 1-6, no repo `C:\Users\Admin\khdays-r36s`)
e `docs/investigacao.md`. **Regra do usuario: documente TUDO em `.md`** — cada passo novo entra em
`docs/progresso-build.md` (secao nova) e este arquivo e atualizado quando o estado/plano mudar.
Commit + push para os dois remotos (ver "Git" no fim).

## Onde estamos

**Ja funciona** (tudo validado no aparelho, cartao dArkOSen, via menu Ports):
- Fork `sonofskywalker3/khdays-358-android` em `C:\Users\Admin\khdays-358-android`, branch
  `r36s-linux` (commits 945cd53, 9fa1b08, f0d7832): lock do CMake destravado, toolchain
  `port/tools/tc-aarch64-linux.cmake`, pkg-config mingw64 (`PKG_CONFIG_ARGN=--dont-define-prefix`),
  `wayland-scanner.exe` do host em `C:\Users\Admin\tools\wayland-scanner\`,
  `_GNU_SOURCE` para Linux, `gltf.cpp` sem `pair` com tipo incompleto, testes character-shadow
  guardados por `if(WIN32)`.
- `build/port/gen-arm64` (prepare.py, 24.411 fontes) e `build/port/obj-r36s/khdays-native`:
  ELF64 aarch64 PIE, 42.103.600 bytes; NEEDED = libm, libstdc++, libgcc_s, libc (SDL3 estatico,
  wayland/ALSA/Vulkan via dlopen). Build completo em 7m02s com
  `C:\Users\Admin\tools\cmake-3.31.6-windows-x86_64\bin\cmake.exe` + `C:\Users\Admin\tools\ninja-win\ninja.exe`.
- Sysroot em `C:\Users\Admin\r36s-sysroot\rootfs` (Debian 13 trixie arm64 + debs dev; symlinks
  materializados; `lib` e juncao para `usr/lib`).
- Dados: ROM Europe extraida (`data/extracted/1ecf5e7a41a2ae48`, 310 MB, 3020 arquivos com
  `decompressed/`) copiada para o cartao em `/roms/khdays/` junto com o binario e
  `/roms/ports/khdays.sh` (entrada do menu Ports; `/roms` = particao EASYROMS, visivel como `E:` no PC).
- **O jogo roda no R36S**: com `SDL_VIDEODRIVER=offscreen VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json`
  (Vulkan llvmpipe, CPU) ele inicializa GPU, compila shaders, toca a musica do menu, le o
  gamepad ("GO-Super Gamepad") e desenha quadros corretos — `frame_00180.bmp` (256x384) e a tela
  Disney Interactive Studios / Square Enix (copias em `docs/frames-darkosen/`). ~60 fps na
  abertura a 2x interno, 409 MB de 895 MB de RAM. `screens = one` ja e o padrao (one-screen).

**O que falta: a imagem na tela.** No dArkOSen o plano de video atual nao tem como apresentar:
- O renderer do port e **SDL3 GPU, so Vulkan** (`port/host/render/gpu_present.c`).
- `SDL_vulkan.c` do SDL3 3.4.12 nao tem suporte a superficie no KMSDRM (so win32/x11/wayland/
  android/macOS) — nao existe VK_KHR_display/acquire_drm nele.
- O blob Mali do dArkOSen e **Vulkan 1.0.108 sem VK_KHR_swapchain** (medido em
  `docs/vulkan-info-darkosen.log`), `present support = false`.
- O SDL3 do build saiu sem KMSDRM: `CMakeCache.txt` tem `SDL_KMSDRM=ON` e `libdrm` achado
  (`PC_LIBDRM_FOUND=1`) e `gbm.pc` existe no sysroot, mas `CheckKMSDRM` exige `HAVE_OPENGL_EGL`
  e nos passamos `-DSDL_OPENGL=OFF -DSDL_OPENGLES=OFF`. Ligar KMSDRM (com `SDL_OPENGL=ON` ou
  `SDL_OPENGLES=ON` + rebuild do SDL3) daria janela KMSDRM, mas o SDL3 GPU continua sem como
  criar superficie Vulkan nela.
- A EmulationStation (dArkOSen) usa KMSDRM e segura o DRM master; o SDL3 sozinho por SSH deu
  "kmsdrm not available".

## Caminhos possiveis (em ordem de valor)

### A. Cartao Arch R 3.3.x (caminho planejado no docs/plano-port.md)

Arch R = Wayland (sway) + libmali Vulkan 1.3 com WSI (o resto do plano assume isso; ainda NAO
medido no aparelho). Se o usuario tiver um 2o microSD:
1. Baixar a imagem do Arch R (ArcherOS) 3.3.x para R36S e gravar no cartao reserva (no PC
   Windows: rufus/balenaEtcher ou `dd` no MSYS; ou copiar os arquivos para o cartao se a
   imagem for so de roms).
2. Primeiro rodar o diagnostico oficial do projeto: copiar `C:\Users\Admin\khdays-r36s\scripts\vulkan-r36s.sh`
   para `/roms/ports/` do cartao Arch R e rodar no menu Ports; ler `vulkan-info.log`:
   o esperado e `Mali-G31 apiVersion 1.3.x`, `VK_KHR_swapchain=SIM`, WSI de Wayland.
   (No cartao dArkOSen esse script ja rodou: ver docs/vulkan-info-darkosen.log.)
3. Copiar `/roms/khdays/` (binario + `data/extracted/1ecf5e7a41a2ae48`) e `/roms/ports/khdays.sh`
   para o cartao Arch R. O `khdays.sh` ja roda `./khdays-native` normal quando `WAYLAND_DISPLAY`
   existe (sob sway, sessao Wayland).
   Atencao ao glibc: o binario foi linkado contra glibc 2.41 (trixie); o Arch R precisa de glibc
   >= 2.41. Se o Arch R for mais antigo, refazer o build com um sysroot Arch (ou Debian bookworm)
   — o processo e o mesmo (`tc-aarch64-linux.cmake`, `-DKHDAYS_SYSROOT=<rootfs>`).
4. Rodar sob sway e medir: `saves/logs/session-*.log` (`log = on` no settings) mostra frames e
   tempos; `KHDAYS_PROFILE=1` e `KHDAYS_GPU_TIME` existem (docs/RENDERING.md). Ajustar
   `[video] internal_resolution` (1..N), `antialiasing`, `hud_size`, `aspect = 4:3` (tela 640x480).

### B. Exibir imagem no cartao dArkOSen (sem Wayland) — via CPU/KMSDRM

Se nao houver cartao Arch R, o caminho e apresentar o quadro por CPU no DRM/KMS (como a
EmulationStation faz), aproveitando que o llvmpipe rende a ~60 fps na abertura:
1. Reconfigurar o SDL3 com KMSDRM: `-DSDL_OPENGL=ON -DSDL_OPENGLES=ON` (precisa EGL/GLES do
   sysroot, ja instalados: `libegl-dev`, `libgles-dev`, `egl.pc`, `glesv2.pc`) e
   `-DSDL_KMSDRM=ON`; conferir no `SDL_build_config.h` que `SDL_VIDEO_DRIVER_KMSDRM` saiu
   definido. (O SDL3 ainda vai usar llvmpipe para o GPU; o KMSDRM e so o video.)
2. Adicionar no port um caminho de apresentacao por CPU, so quando o device Vulkan nao tiver
   swapchain/WSI (ou por env, ex. `KHDAYS_PRESENT=cpu`): o renderer ja sabe ler o quadro de volta
   (e o que o `KHDAYS_SHOTS_HD` usa — `port/host/render/gpu_present.c`, ver `docs/RENDERING.md`,
   secao de SHOTS_HD); pegar os pixels RGBA do buffer apresentado e joga-los num dumb buffer DRM
   (`libdrm`: `drmModeAddFB2` + `drmModePageFlip`, com `drmSetMaster`, como ES/fbdev fazem) ou no
   framebuffer fbdev; o resto (timing, 30/60 Hz) fica igual. Alternativa dentro do proprio SDL3:
   janela KMSDRM + `SDL_UpdateWindowSurface` com surface software, se o SDL3 3.4.12 suportar em
   kmsdrm (conferir `SDL_kmsdrmvideo.c`).
3. Cuidado com o DRM master: rodando pelo menu Ports a ES sai e libera o DRM; por SSH com a ES
   viva, o KMSDRM falha ("kmsdrm not available") — pedir para rodar pelo menu Ports.
4. Meta de aceite no dArkOSen: imagem na tela (640x480, aspect 4:3, `screens = one`) com fps
   medido (esperado: jogavel em cenas leves, provavelmente lento em batalha — o llvmpipe e CPU
   Cortex-A35 @1.3 GHz).
5. No fim, dizer claramente no docs se isso ficou jogavel ou nao.

### C. Coisas que nao valem gastar tempo

- Tentar Vulkan na Mali do dArkOSen: o blob e 1.0.108 sem swapchain (medido).
- Rodar o SDL3 como esta com `SDL_VIDEODRIVER=kmsdrm`: o driver nem esta no build e o SDL3 nao
  cria superficie Vulkan no KMSDRM.
- Mexer no `prepare.py` de novo sem motivo (15 min, MSVC, resultado ja em `build/port/gen-arm64`).

## Ferramentas e caminhos (nao troque os caminhos)

- CMake: `C:\Users\Admin\tools\cmake-3.31.6-windows-x86_64\bin\cmake.exe`
- Ninja: `C:\Users\Admin\tools\ninja-win\ninja.exe` (o ninja do MSYS2 roda por /bin/sh e quebra caminhos do Windows)
- Clang/lld: `C:\msys64\clang64\bin\`
- pkg-config: `C:\msys64\mingw64\bin\pkg-config.exe` (o de `/usr/bin` ignora PKG_CONFIG_*)
- wayland-scanner (host): `C:\Users\Admin\tools\wayland-scanner\wayland-scanner.exe`
- sysroot: `C:\Users\Admin\r36s-sysroot\rootfs`
- R36S (dArkOSen): `ssh ark@10.44.44.1` (senha `ark`; chave do laptop cadastrada) com
  **USB Network Mode universal** ligado no aparelho (10.44.44.1; o PC pega 10.44.44.66 por DHCP).
  `/roms` = cartao. Rodar o port por SSH com a ES viva so funciona com offscreen+llvmpipe.
- Shell neste host: exporte sempre antes:
  `export USERPROFILE='C:\Users\Admin' HOMEDRIVE=C: HOMEPATH='\Users\Admin' USERNAME=Admin`
  (cmake/ninja nativos, python e git precisam).

## Git (repo `C:\Users\Admin\khdays-r36s`)

```
export USERPROFILE='C:\Users\Admin' HOMEDRIVE=C: HOMEPATH='\Users\Admin' USERNAME=Admin GIT_TERMINAL_PROMPT=0
git add -A && git commit -m "docs: ..." && git push origin main
```
`origin` empurra para GitHub (CloudP4bbs/khdays-r36s) e Gitea local
(http://100.115.3.49:3000/paulor/khdays-r36s). O git do MSYS2 le `/c/msys64/home/Admin/.gitconfig`
e `/c/msys64/home/Admin/.git-credentials` (nao `C:\Users\Admin\...`): se pedir usuario, copie
`C:\Users\Admin\.git-credentials` para `C:\msys64\home\Admin\.git-credentials` e confira que a linha
do Gitea tem host `100.115.3.49:3000` (sem `%3a`).
No fork (`khdays-358-android`, branch `r36s-linux`) os commits sao locais (o fork e de terceiro).

## Registro obrigatorio (pedido do usuario)

Cada avanco: secao nova em `docs/progresso-build.md` com o que foi tentado, comandos, resultado
medido (numeros, nao adjetivos), o que falhou e o proximo passo. Anexe artefatos uteis em
`docs/` (logs, frames PNG). Atualize este `INSTRUCOES-GEMINI.md` quando o plano mudar.

## Revisao do presenter DRM (Hermes, 27/12/2026) — leia a secao 9 do docs/progresso-build.md

Antes de continuar, conserte o que a revisao apontou (detalhes na secao 9):
1. **3D fica de fora**: em `KHDAYS_PRESENT=drm` o `draw_3d_for_next` (display.c) deixa
   `software_3d_off = 1`, entao `layer3d` vai zerado e a tela mostrada (`p->screens`, referencia
   2D) nao tem o 3D. Para o 3D aparecer, incluir `khdays_drm_present_enabled()` na condicao que
   liga o 3D software (`khdays_gpu3d_draw`), aceitando o custo no A35, ou confirmar que o foco e
   validar o 2D e seguir para o Arch R.
2. (corrigido na revisao 2, secao 10 do progresso) `KHDAYS_GFX=reference` EXISTE (`gpu_present.c:191`, `port2d_mode = 0`); a linha no `khdays.sh` esta certa.
3. Limpar o codigo morto do presenter (`khdays_drm_present_frame`, `blit_surface_to_dumb`,
   traces `enter frame #N`) e atualizar a secao 8 do doc (esta descreve o caminho antigo).
4. Opcional: nao pedir 2D/3D a GPU em modo `KHDAYS_PRESENT=drm` (evita gastar llvmpipe a toa) e
   considerar compor a one-screen em CPU em vez de empilhar as duas telas DS.
5. Teste pendente no aparelho: Ports > khdays com o binario novo (13:57) e ler o log
   (`drm_present: first DS frame presented ...` + `drm_present: N fps`).

## Revisao 2 (Hermes, 27/12) — leia a secao 10 do docs/progresso-build.md

- Commit fedcaa0 (`redraw()` pula o llvmpipe em modo drm; `KHDAYS_DRM_LAYOUT` = `upper` por padrao)
  revisado; binario 14:03 no cartao ainda NAO foi testado. A execucao das 12:00 (793e81a) deu
  imagem (`first DS frame presented (256x384 both -> 640x480)`, 18.7 -> 14.9 fps) mas morreu por
  OOM (`Killed`, rc=137; memoria livre 289 -> 5 MB em 5 s).
- **Continua faltando o 3D**: depois do fedcaa0 o `wants` (setado uma vez em `tell_game()`,
  window.c:1163) fica `WANT_2D | WANT_3D`, entao `draw_3d_for_next()` (display.c:1355) mantem
  `software_3d_off = 1` e `layer3d` fica zerado. Para ter 3D na apresentacao por CPU: forcar o 3D
  software nesse modo (ex. `khdays_drm_present_enabled()` no `else` de `draw_3d_for_next` ou nao
  pedir `WANT_3D` quando drm liga) e medir o custo no A35.
- Default so a tela de cima: a de baixo do DS (mapa/comandos) nao aparece; one-screen do port
  (`screens = one`) continua sem uso.
- Faltam secoes no doc para o resultado das 12:00 e para o fedcaa0; secao 8 desatualizada;
  codigo morto do presenter ainda la; com `redraw()` pulado some o menu de ajustes/overlay do port.
- Proximo teste: Ports > khdays com o binario 14:03; ler `khdays-run.log` (sobrevive? fps? 3D?).

## Revisao 3 (Hermes, 27/12) — leia a secao 11 do docs/progresso-build.md

O fedcaa0 NAO resolveu o OOM: o binario 14:03 rodado no aparelho morreu igual (rc=137) em ~10 s;
fps 17.5/14.8 (igual a antes), memoria disponivel 465 MB -> 4 MB em ~2,4 s de jogo
(session-20261227-120642.log). Pular o redraw nao mudou nada -> o vazamento (~2-3 MB/quadro) esta
no que sobrou: a referencia 2D por quadro (draw_reference_2d/gpu2d forcada pelo reference_draws do
modo drm), o blit DRM, ou algo no capture/ui_frame. Bisseccao sugerida na secao 11 (rodar sem
KHDAYS_GFX=reference; com reference sem drm; sem o blit; logar RSS/maps a cada 5 s; KHDAYS_PROFILE).

## Rumo novo (Hermes, 27/12) — leia a secao 12 do docs/progresso-build.md

O port tem de ser UNIVERSAL (dArkOSen, ArkOS, AmberELEC, Arch R). Software 3D ~4,5 fps e onescreen
em CPU ~34 fps no A35 nao resolvem: o render tem de usar a Mali-G31. Arch R = Vulkan 1.3 (roda o
port como e; validar fps com scripts/vulkan-r36s.sh). Nos demais: **EGL + GLES 3.0/3.2 sobre KMSDRM**
-> escrever backend GLES3 no lugar do SDL3 GPU (3D, 2D, onescreen). Antes: (1) probe GLES KMSDRM no
dArkOSen (pronto: probe/gles_kmsdrm_probe.c, E:\khdays\gles-probe + E:\ports\gles-probe.sh;
rodar pelo menu Ports e ler /roms/ports/gles-probe.log); (2) medir o port Vulkan atual no Arch R.

## Atualizacao 27/12/2026 (v3, 21:5x) - leia a secao 26 do docs/progresso-build.md

Estado real agora: backend GLES3 no ar (secoes 13-25). Pendencia de desempenho diagnosticada:
- **Campo/tutorial lento = `raster3d.hlsl` (compute)**: no GLES `native=0` (shim sem render passes:
  SDL_CreateGPUGraphicsPipeline -> NULL, BeginGPURenderPass "not implemented"), entao todo o 3D (mesmo a
  1x) e' desenhado pelo rasterizador compute. Medido no campo (repro em ~45 s com `docs/replay-tut.input`,
  `KHDAYS_TEST_DAY=1`): ~10-12 quadros/s, 13 dispatches/quadro, 74 ms por quadro dentro de
  `glDispatchCompute+glMemoryBarrier`; com `KHDAYS_GPU_TIME=10` o passo `3D polygons, some by
  raster3d.hlsl` custa 108-118 ms (ate 133) de ~150 ms/quadro (o modo GPU_TIME e' mais lento: 29
  dispatches/quadro, ~6 quadros/s; os passes 2D somam ~35 ms so nesse modo). O "GPU 1,1 ms/quadro" da
  secao 25 era medicao invalida dos fences.
- A cena `tutorial [hud]` ainda nao foi alcancada nesse repro (em 120 s o jogo fica em `field [hud
  mission-panel]`, sem ler `UI/tutorial/root_en.s.z`); o campo pesado ja reproduz.
- O R36S ficou inacessivel no fim da sessao (ping/ssh timeout em 10.44.44.1) - religar/verificar USB antes
  de testar.
- Proximo passo: (1) com o aparelho de volta, confirmar no tutorial e instrumentar por dispatch; (2)
  atacar o 3D: implementar render passes/graphics pipelines no shim GLES para ligar `gpu_native3d.c` (o
  GLSL ES dos `native3d_*_vs/_ps` ja esta em gles_shaders.h) ou otimizar `raster3d.hlsl` para Mali
  (indice por tile com setup compartilhado / tiles menores).
- Artefatos: `docs/tutprobe3.log`, `docs/tutgpu.log`, `docs/replay-tut.input`.

