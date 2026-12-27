# khdays-r36s: Kingdom Hearts 358/2 Days no R36S

Port do **khdays** (recompilação nativa do Kingdom Hearts 358/2 Days do Nintendo DS) para o
**R36S** (handheld Linux aarch64 com Mali-G31). A base é o [khdays-port](https://github.com/Yokimitsuro/khdays-port)
(renderer SDL3 GPU + Vulkan, câmera analógica, resolução interna maior, widescreen, texturas HD) e o
decomp [khdays-decomp](https://github.com/Yokimitsuro/khdays-decomp).

**Estado:** investigação feita e cadeia de build validada; o port em si ainda **não** foi construído.
O próximo passo prático é rodar o diagnóstico de Vulkan no cartão (`scripts/vulkan-r36s.sh`).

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
Ports e leia `vulkan-info.log` (ou rode por SSH). O log mostra se há device Vulkan utilizável
(mali/panfrost) e quais extensões de surface existem. Resultado esperado no Arch R: device Mali-G31
com `apiVersion 1.3.x` e extensão de surface do Wayland.

## Requisitos para continuar o port

- R36S com Arch R 3.3.x (segundo cartão; o dArkOSen pode ficar no outro).
- PC de build: o `prepare.py` do khdays usa o preprocessador do MSVC (rodar num Windows com Visual
  Studio Build Tools) ou adaptar para clang-cl; o compilador C do projeto é clang cross
  (aarch64-linux-gnu) com lld, sysroot = rootfs do cartão.
- SDL3 3.4.12 + Vulkan-Headers (o `probe/build-probe.sh` baixa e compila).
