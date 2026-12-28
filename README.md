# khdays-r36s: Kingdom Hearts 358/2 Days no R36S

Port do **khdays** (recompilação nativa do Kingdom Hearts 358/2 Days do Nintendo DS) para o
**R36S** (handheld Linux aarch64 com Mali-G31). A base é o [khdays-port](https://github.com/Yokimitsuro/khdays-port)
(renderer SDL3 GPU + Vulkan, câmera analógica, resolução interna maior, widescreen, texturas HD) e o
decomp [khdays-decomp](https://github.com/Yokimitsuro/khdays-decomp).

**Estado (27/12/2026, fim do dia):** o port roda no R36S pelo backend **GLES3 (Mali-G31, KMSDRM)** feito
pelo Hermes sobre o fork `CloudP4bbs/khdays-358-android` (branch `r36s-linux`): 27-32 quadros/s em 1x/1x,
tela unica, boot em ~0,2 s (cache de programas GL em `saves/gles-cache`), ~300 MB livres de RAM. Resolvidos:
texturas imutaveis para `glBindImageTexture` (Mali) + patch do renderer GLES2 do SDL; compose 2D igual ao de
referencia (0 pixels em 300 quadros fora dos filmes; nos filmes o port compoe em 8 bits de proposito);
controle: o mapeamento SDL do "GO-Super Gamepad" nao tem start/back e o port completa (start:b13, back:b12,
guide:b16, sticks) -> Start pula cutscene e Select+Start sai do jogo; `KHDAYS_INPUT_LOG`, `KHDAYS_PRESENT_SHOTS`,
`KHDAYS_REF_SHOTS`, `KHDAYS_CHECK_SHOTS`, `KHDAYS_SHOTS_SCREENS` para diagnostico.
Em aberto: (1) o trecho "field [dialog scene]" depois do cartao "DAY 255" (prologo) e uma cena escura do jogo
(castelo, voz EV_E001) e o 2D do jogo esta preto nas duas telas — falta confirmar se nao falta texto do
dialogo (o usuario: "a cena nao e preta, deveria aparecer algo"; o decomp mostra o dialogo do evento
ov023/ov002 desenhado na tela de BAIXO, engine B com DISPCNT_SUB BG1..3, e a composicao de tela unica
`[field if dialog]` so mostra a tela de cima, `shape upper at bottom` — hipotese a confirmar com imagem);
(2) tutorial/campo lento: ~6-13 quadros/s
porque TODO o 3D vai para o compute `raster3d.hlsl` (~75-118 ms/quadro; o shim GLES nao tem render passes,
`native=0`) — reproduzido em ~45 s com `docs/replay-tut.input` (secao 26; o antigo "GPU 1,1 ms/quadro" era
medicao invalida); (3) FPS/resolucao (1x/1x; 2x/2x ~10 fps). Historia completa em
`docs/progresso-build.md` secoes 1-26 e `docs/instrucoes-gemini.md`.

Nenhum arquivo do jogo está aqui: é preciso a ROM do DS (EU ou NA) do próprio usuário.

## Rota escolhida (melhor e mais garantida)

1. **Base de código:** fork comunitário [sonofskywalker3/khdays-358-android](https://github.com/sonofskywalker3/khdays-358-android)
   que acompanha o `development` do khdays-port e já traz o layer POSIX/arm64 (arquivos `*_posix.c`,
   `context_arm64.S`, ramo `else()` do `port/CMakeLists.txt`). Falta pouco para Linux aarch64.
2. **Renderer:** o port usa SDL3 GPU (só D3D12/Vulkan, compute shaders; não existe backend GLES). Por
   isso **Vulkan funcional é obrigatório**.
3. **CFW:** **Arch R (ArcherOS) 3.3.x** no R36S, que é Wayland (sway) e traz libmali com Vulkan 1.3 +
   WSI layer (documentado em "Porting to Arch R"). O dArkOSen (imagem 11112026, kmsdrm sem X11/Wayland)
   tem ICD mali mas o próprio CFW diz que a integração Vulkan do blob "chegou ao fim" — testar antes
   com o script do cartão.

Detalhes e medições em [`docs/investigacao.md`](docs/investigacao.md); passos do port em
[`docs/plano-port.md`](docs/plano-port.md).

## Estrutura

```
probe/    probe.c + spv_min.h: teste SDL3 GPU (Vulkan) em C (cria device, swapchain,
          render pass com clear, compute pipeline + dispatch). build-probe.sh compila.
scripts/  vulkan-r36s.sh: roda no R36S (menu Ports ou SSH) e grava vulkan-info.log.
docs/     investigacao.md (o que foi verificado) e plano-port.md (passo a passo).
```

## Primeiro passo no cartão

Copie `scripts/vulkan-r36s.sh` para `/roms/ports/` (ou uma pasta dentro de ports), rode pelo menu
Ports e leia `vulkan-info.log`. O log mostra session/KMSDRM, ICDs, `vulkaninfo --summary`, as
extensões de instância e, por GPU, o número de extensões de device e se há `VK_KHR_swapchain`.

Alternativa sem tirar o cartão (USB Network Mode universal no aparelho, cabo de dados na porta
OTG): o Windows pega 10.44.44.x por DHCP e dá para rodar por SSH —

```
ssh ark@10.44.44.1                  # senha: ark
bash /roms/ports/vulkan-r36s.sh
cat /roms/ports/vulkan-info.log
```

Resultado esperado no Arch R: device Mali-G31 com `apiVersion 1.3.x`, `VK_KHR_swapchain` = SIM e
WSI de Wayland. No dArkOSen deu Mali-G31 **1.0.108 sem swapchain** (ver `docs/investigacao.md`).

## Requisitos para continuar o port

- R36S com Arch R 3.3.x (segundo cartão; o dArkOSen pode ficar no outro).
- PC de build: o `prepare.py` do khdays usa o preprocessador do MSVC (rodar num Windows com Visual
  Studio Build Tools) ou adaptar para clang-cl; o compilador C do projeto é clang cross
  (aarch64-linux-gnu) com lld, sysroot = rootfs do cartão.
- SDL3 3.4.12 + Vulkan-Headers (o `probe/build-probe.sh` baixa e compila).
