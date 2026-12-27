# khdays-r36s: Kingdom Hearts 358/2 Days no R36S

Port do **khdays** (recompilação nativa do Kingdom Hearts 358/2 Days do Nintendo DS) para o
**R36S** (handheld Linux aarch64 com Mali-G31). A base é o [khdays-port](https://github.com/Yokimitsuro/khdays-port)
(renderer SDL3 GPU + Vulkan, câmera analógica, resolução interna maior, widescreen, texturas HD) e o
decomp [khdays-decomp](https://github.com/Yokimitsuro/khdays-decomp).

**Estado:** investigação feita, cadeia de build validada e diagnóstico de Vulkan **medido no
cartão dArkOSen** (27/12/2026): o blob da Mali é Vulkan 1.0.108 sem `VK_KHR_swapchain`, então o
dArkOSen não serve de base; o port em si ainda **não** foi construído. Próximo passo: repetir o
diagnóstico no cartão Arch R 3.3.x (o mesmo `scripts/vulkan-r36s.sh`) e seguir o `docs/plano-port.md`.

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
