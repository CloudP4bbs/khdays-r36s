/* SDL3 GPU (Vulkan) probe for the R36S: can this system create a GPU device, claim
 * the window, present a cleared frame and dispatch a compute shader? The khdays port's
 * renderer is SDL_GPU + compute shaders (Vulkan), so this is its minimum requirement. */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include "spv_min.h"

static const char *ps(SDL_PropertiesID p, const char *k) {
    const char *v = SDL_GetStringProperty(p, k, NULL);
    return v ? v : "(none)";
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("khdays R36S probe, SDL %d.%d.%d\n", SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION);
    if (!SDL_Init(SDL_INIT_VIDEO)) { printf("FAIL: SDL_Init(VIDEO): %s\n", SDL_GetError()); return 1; }
    printf("video driver: %s\n", SDL_GetCurrentVideoDriver());
    SDL_DisplayID d = SDL_GetPrimaryDisplay();
    const SDL_DisplayMode *dm = SDL_GetDesktopDisplayMode(d);
    if (dm) printf("desktop: %dx%d %.1f Hz\n", dm->w, dm->h, (double)dm->refresh_rate);

    SDL_Window *w = SDL_CreateWindow("khdays probe", 640, 480, 0);
    if (!w) { printf("FAIL: SDL_CreateWindow: %s\n", SDL_GetError()); return 1; }

    SDL_GPUDevice *dev = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, "vulkan");
    if (!dev) { printf("FAIL: SDL_CreateGPUDevice(vulkan): %s\n", SDL_GetError()); return 2; }
    SDL_PropertiesID p = SDL_GetGPUDeviceProperties(dev);
    printf("GPU driver: %s\n", SDL_GetGPUDeviceDriver(dev));
    printf("GPU: %s | %s | drv %s\n",
           ps(p, SDL_PROP_GPU_DEVICE_NAME_STRING), ps(p, SDL_PROP_GPU_DEVICE_DRIVER_INFO_STRING),
           ps(p, SDL_PROP_GPU_DEVICE_DRIVER_VERSION_STRING));

    if (!SDL_ClaimWindowForGPUDevice(dev, w)) { printf("FAIL: ClaimWindowForGPUDevice: %s\n", SDL_GetError()); return 3; }
    printf("swapchain format: %d\n", (int)SDL_GetGPUSwapchainTextureFormat(dev, w));

    SDL_GPUComputePipelineCreateInfo cpi = {0};
    cpi.code = (const Uint8 *)spv_min;
    cpi.code_size = sizeof(spv_min);
    cpi.entrypoint = "main";
    cpi.format = SDL_GPU_SHADERFORMAT_SPIRV;
    cpi.threadcount_x = 1; cpi.threadcount_y = 1; cpi.threadcount_z = 1;
    SDL_GPUComputePipeline *cp = SDL_CreateGPUComputePipeline(dev, &cpi);
    if (!cp) { printf("FAIL: CreateGPUComputePipeline: %s\n", SDL_GetError()); return 4; }
    printf("compute pipeline: ok\n");

    int frames = 0;
    for (int i = 0; i < 10; i++) {
        SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(dev);
        if (!cmd) { printf("FAIL: AcquireGPUCommandBuffer: %s\n", SDL_GetError()); return 5; }
        SDL_GPUTexture *tex = NULL; Uint32 tw = 0, th = 0;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd, w, &tex, &tw, &th)) {
            printf("FAIL: WaitAndAcquireGPUSwapchainTexture: %s\n", SDL_GetError()); return 6;
        }
        if (tex) {
            SDL_GPUColorTargetInfo ct = {0};
            ct.texture = tex;
            ct.load_op = SDL_GPU_LOADOP_CLEAR;
            ct.store_op = SDL_GPU_STOREOP_STORE;
            ct.clear_color.r = (i % 2) ? 0.0f : 0.1f; ct.clear_color.b = 0.5f; ct.clear_color.a = 1.0f;
            SDL_GPURenderPass *rp = SDL_BeginGPURenderPass(cmd, &ct, 1, NULL);
            SDL_EndGPURenderPass(rp);
            frames++;
        }
        SDL_GPUComputePass *cpass = SDL_BeginGPUComputePass(cmd, NULL, 0, NULL, 0);
        SDL_BindGPUComputePipeline(cpass, cp);
        SDL_DispatchGPUCompute(cpass, 1, 1, 1);
        SDL_EndGPUComputePass(cpass);
        if (!SDL_SubmitGPUCommandBuffer(cmd)) { printf("FAIL: SubmitGPUCommandBuffer: %s\n", SDL_GetError()); return 7; }
    }
    SDL_WaitForGPUIdle(dev);
    SDL_ReleaseGPUComputePipeline(dev, cp);
    SDL_ReleaseWindowFromGPUDevice(dev, w);
    SDL_DestroyGPUDevice(dev);
    SDL_DestroyWindow(w);
    SDL_Quit();
    printf("PROBE OK: %d frames presented + %d compute dispatches\n", frames, 10);
    return 0;
}
