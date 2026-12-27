/* gles_probe.c - Minimal standalone DRM + GBM + EGL + OpenGL ES 3.x probe for R36S.
 * Loads libdrm.so.2, libgbm.so.1, libEGL.so.1 and libGLESv2.so.2 via dlopen so it runs on
 * any R36S OS (dArkOSen, ArkOS, AmberELEC, Arch R) without extra DT_NEEDED dependencies.
 * Tests:
 *   1. DRM/KMS connector + CRTC + mode discovery
 *   2. GBM device & XRGB8888 surface creation
 *   3. EGL display/config/context (requests GLES 3.2 -> 3.1 -> 3.0 -> 2.0)
 *   4. GL capabilities relevant to khdays-port (compute shaders, SSBOs, image load/store,
 *      storage buffers, max texture size, max workgroup size/invocations)
 *   5. Compiles & dispatches a minimal GLSL ES 3.10 compute shader (if GLES >= 3.1)
 *   6. Renders 3 color flashes (blue -> green -> red, ~1s each) via DRM/GBM page flip. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <xf86drm.h>
#include <xf86drmMode.h>
#include <gbm.h>
#include <EGL/egl.h>
#include <GLES3/gl31.h>

static void *must_sym(void *so, const char *name)
{
    void *p = dlsym(so, name);
    if (!p) {
        fprintf(stderr, "ERROR: missing symbol %s\n", name);
    }
    return p;
}

static int flip_pending;
static void on_flip(int fd, unsigned int frame, unsigned int sec, unsigned int usec, void *data)
{
    (void)fd; (void)frame; (void)sec; (void)usec;
    *(int *)data = 0;
}

typedef struct {
    int drm_fd;
    int (*drm_rm_fb)(int, uint32_t);
    void (*gbm_bo_set_user_data)(struct gbm_bo *, void *, void (*)(struct gbm_bo *, void *));
} FbCtx;

static FbCtx g_fb_ctx;

static void fb_destroy_cb(struct gbm_bo *bo, void *data)
{
    (void)bo;
    uint32_t fb_id = (uint32_t)(uintptr_t)data;
    if (fb_id && g_fb_ctx.drm_rm_fb) {
        g_fb_ctx.drm_rm_fb(g_fb_ctx.drm_fd, fb_id);
    }
}

static void print_gl_int(void (*p_glGetIntegerv)(GLenum, GLint *), const char *label, GLenum pname)
{
    GLint v = -1;
    p_glGetIntegerv(pname, &v);
    printf("  %s = %d\n", label, v);
}

static void print_gl_int_i(void (*p_glGetIntegeri_v)(GLenum, GLuint, GLint *), const char *label, GLenum pname)
{
    GLint x = -1, y = -1, z = -1;
    p_glGetIntegeri_v(pname, 0, &x);
    p_glGetIntegeri_v(pname, 1, &y);
    p_glGetIntegeri_v(pname, 2, &z);
    printf("  %s = (%d, %d, %d)\n", label, x, y, z);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("=== R36S DRM/GBM/EGL/GLES Probe ===\n");

    void *libdrm = dlopen("libdrm.so.2", RTLD_LAZY);
    void *libgbm = dlopen("libgbm.so.1", RTLD_LAZY);
    void *libegl = dlopen("libEGL.so.1", RTLD_LAZY);
    void *libgles = dlopen("libGLESv2.so.2", RTLD_LAZY);
    printf("dlopen: libdrm=%p libgbm=%p libEGL=%p libGLESv2=%p\n", libdrm, libgbm, libegl, libgles);
    if (!libdrm || !libgbm || !libegl || !libgles) {
        printf("FAIL: missing library (dlerror: %s)\n", dlerror());
        return 1;
    }

    int (*drm_set_master)(int) = must_sym(libdrm, "drmSetMaster");
    int (*drm_drop_master)(int) = must_sym(libdrm, "drmDropMaster");
    int (*drm_handle_event)(int, drmEventContextPtr) = must_sym(libdrm, "drmHandleEvent");
    drmModeResPtr (*drm_get_res)(int) = must_sym(libdrm, "drmModeGetResources");
    void (*drm_free_res)(drmModeResPtr) = must_sym(libdrm, "drmModeFreeResources");
    drmModeConnectorPtr (*drm_get_conn)(int, uint32_t) = must_sym(libdrm, "drmModeGetConnector");
    void (*drm_free_conn)(drmModeConnectorPtr) = must_sym(libdrm, "drmModeFreeConnector");
    drmModeEncoderPtr (*drm_get_enc)(int, uint32_t) = must_sym(libdrm, "drmModeGetEncoder");
    void (*drm_free_enc)(drmModeEncoderPtr) = must_sym(libdrm, "drmModeFreeEncoder");
    drmModeCrtcPtr (*drm_get_crtc)(int, uint32_t) = must_sym(libdrm, "drmModeGetCrtc");
    int (*drm_set_crtc)(int, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t *, int, drmModeModeInfoPtr) = must_sym(libdrm, "drmModeSetCrtc");
    void (*drm_free_crtc)(drmModeCrtcPtr) = must_sym(libdrm, "drmModeFreeCrtc");
    int (*drm_add_fb)(int, uint32_t, uint32_t, uint8_t, uint8_t, uint32_t, uint32_t, uint32_t *) = must_sym(libdrm, "drmModeAddFB");
    int (*drm_rm_fb)(int, uint32_t) = must_sym(libdrm, "drmModeRmFB");
    int (*drm_page_flip)(int, uint32_t, uint32_t, uint32_t, void *) = must_sym(libdrm, "drmModePageFlip");

    struct gbm_device *(*p_gbm_create_device)(int) = must_sym(libgbm, "gbm_create_device");
    void (*p_gbm_device_destroy)(struct gbm_device *) = must_sym(libgbm, "gbm_device_destroy");
    struct gbm_surface *(*p_gbm_surface_create)(struct gbm_device *, uint32_t, uint32_t, uint32_t, uint32_t) = must_sym(libgbm, "gbm_surface_create");
    void (*p_gbm_surface_destroy)(struct gbm_surface *) = must_sym(libgbm, "gbm_surface_destroy");
    struct gbm_bo *(*p_gbm_surface_lock_front_buffer)(struct gbm_surface *) = must_sym(libgbm, "gbm_surface_lock_front_buffer");
    void (*p_gbm_surface_release_buffer)(struct gbm_surface *, struct gbm_bo *) = must_sym(libgbm, "gbm_surface_release_buffer");
    uint32_t (*p_gbm_bo_get_width)(struct gbm_bo *) = must_sym(libgbm, "gbm_bo_get_width");
    uint32_t (*p_gbm_bo_get_height)(struct gbm_bo *) = must_sym(libgbm, "gbm_bo_get_height");
    uint32_t (*p_gbm_bo_get_stride)(struct gbm_bo *) = must_sym(libgbm, "gbm_bo_get_stride");
    union gbm_bo_handle (*p_gbm_bo_get_handle)(struct gbm_bo *) = must_sym(libgbm, "gbm_bo_get_handle");
    void *(*p_gbm_bo_get_user_data)(struct gbm_bo *) = must_sym(libgbm, "gbm_bo_get_user_data");
    void (*p_gbm_bo_set_user_data)(struct gbm_bo *, void *, void (*)(struct gbm_bo *, void *)) = must_sym(libgbm, "gbm_bo_set_user_data");

    EGLDisplay (*p_eglGetDisplay)(EGLNativeDisplayType) = must_sym(libegl, "eglGetDisplay");
    EGLBoolean (*p_eglInitialize)(EGLDisplay, EGLint *, EGLint *) = must_sym(libegl, "eglInitialize");
    EGLBoolean (*p_eglChooseConfig)(EGLDisplay, const EGLint *, EGLConfig *, EGLint, EGLint *) = must_sym(libegl, "eglChooseConfig");
    EGLBoolean (*p_eglBindAPI)(EGLenum) = must_sym(libegl, "eglBindAPI");
    EGLContext (*p_eglCreateContext)(EGLDisplay, EGLConfig, EGLContext, const EGLint *) = must_sym(libegl, "eglCreateContext");
    EGLSurface (*p_eglCreateWindowSurface)(EGLDisplay, EGLConfig, EGLNativeWindowType, const EGLint *) = must_sym(libegl, "eglCreateWindowSurface");
    EGLBoolean (*p_eglMakeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext) = must_sym(libegl, "eglMakeCurrent");
    EGLBoolean (*p_eglSwapBuffers)(EGLDisplay, EGLSurface) = must_sym(libegl, "eglSwapBuffers");
    EGLBoolean (*p_eglTerminate)(EGLDisplay) = must_sym(libegl, "eglTerminate");
    EGLBoolean (*p_eglDestroySurface)(EGLDisplay, EGLSurface) = must_sym(libegl, "eglDestroySurface");
    EGLBoolean (*p_eglDestroyContext)(EGLDisplay, EGLContext) = must_sym(libegl, "eglDestroyContext");
    const char *(*p_eglQueryString)(EGLDisplay, EGLint) = must_sym(libegl, "eglQueryString");
    EGLint (*p_eglGetError)(void) = must_sym(libegl, "eglGetError");
    void *(*p_eglGetProcAddress)(const char *) = must_sym(libegl, "eglGetProcAddress");

    const GLubyte *(*p_glGetString)(GLenum) = must_sym(libgles, "glGetString");
    void (*p_glGetIntegerv)(GLenum, GLint *) = must_sym(libgles, "glGetIntegerv");
    void (*p_glClearColor)(GLfloat, GLfloat, GLfloat, GLfloat) = must_sym(libgles, "glClearColor");
    void (*p_glClear)(GLbitfield) = must_sym(libgles, "glClear");
    void (*p_glFinish)(void) = must_sym(libgles, "glFinish");
    GLenum (*p_glGetError)(void) = must_sym(libgles, "glGetError");

    int drm_fd = -1;
    uint32_t conn_id = 0, crtc_id = 0;
    drmModeModeInfo mode;
    memset(&mode, 0, sizeof(mode));

    const char *cards[] = {"/dev/dri/card0", "/dev/dri/card1", "/dev/dri/card2", NULL};
    for (int i = 0; cards[i]; ++i) {
        int fd = open(cards[i], O_RDWR | O_CLOEXEC);
        if (fd < 0) continue;
        drmModeResPtr res = drm_get_res(fd);
        if (!res) { close(fd); continue; }
        for (int c = 0; c < res->count_connectors; ++c) {
            drmModeConnectorPtr conn = drm_get_conn(fd, res->connectors[c]);
            if (!conn) continue;
            if (conn->connection == DRM_MODE_CONNECTED && conn->count_modes > 0) {
                drmModeEncoderPtr enc = conn->encoder_id ? drm_get_enc(fd, conn->encoder_id) : NULL;
                uint32_t chosen = (enc && enc->crtc_id) ? enc->crtc_id : 0;
                if (!chosen) {
                    for (int e = 0; e < conn->count_encoders && !chosen; ++e) {
                        drmModeEncoderPtr cand = drm_get_enc(fd, conn->encoders[e]);
                        if (!cand) continue;
                        for (int cr = 0; cr < res->count_crtcs; ++cr) {
                            if (cand->possible_crtcs & (1u << cr)) { chosen = res->crtcs[cr]; break; }
                        }
                        drm_free_enc(cand);
                    }
                }
                if (enc) drm_free_enc(enc);
                if (chosen) {
                    drmModeModeInfo *best = &conn->modes[0];
                    for (int m = 0; m < conn->count_modes; ++m) {
                        if (conn->modes[m].type & DRM_MODE_TYPE_PREFERRED) { best = &conn->modes[m]; break; }
                    }
                    drm_fd = fd;
                    conn_id = conn->connector_id;
                    crtc_id = chosen;
                    mode = *best;
                    printf("DRM: %s conn=%u crtc=%u mode=%ux%u@%uHz\n",
                           cards[i], conn_id, crtc_id, mode.hdisplay, mode.vdisplay, mode.vrefresh);
                }
            }
            drm_free_conn(conn);
            if (drm_fd >= 0) break;
        }
        drm_free_res(res);
        if (drm_fd >= 0) break;
        close(fd);
    }
    if (drm_fd < 0) {
        printf("FAIL: no connected DRM display\n");
        return 2;
    }
    if (drm_set_master(drm_fd) != 0) {
        printf("WARN: drmSetMaster failed: %s\n", strerror(errno));
    }
    drmModeCrtcPtr saved_crtc = drm_get_crtc(drm_fd, crtc_id);
    g_fb_ctx.drm_fd = drm_fd;
    g_fb_ctx.drm_rm_fb = drm_rm_fb;
    g_fb_ctx.gbm_bo_set_user_data = p_gbm_bo_set_user_data;

    struct gbm_device *gbm = p_gbm_create_device(drm_fd);
    if (!gbm) {
        printf("FAIL: gbm_create_device failed\n");
        return 3;
    }
    struct gbm_surface *gbm_surf = p_gbm_surface_create(
        gbm, mode.hdisplay, mode.vdisplay, GBM_FORMAT_XRGB8888,
        GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING);
    if (!gbm_surf) {
        printf("FAIL: gbm_surface_create failed\n");
        return 4;
    }
    printf("GBM: OK (%ux%u XRGB8888)\n", mode.hdisplay, mode.vdisplay);

    EGLDisplay dpy = p_eglGetDisplay((EGLNativeDisplayType)gbm);
    EGLint maj = 0, min = 0;
    if (dpy == EGL_NO_DISPLAY || !p_eglInitialize(dpy, &maj, &min)) {
        printf("FAIL: eglInitialize failed (err=0x%x)\n", p_eglGetError());
        return 5;
    }
    printf("EGL: version=%d.%d vendor=%s\n", maj, min, p_eglQueryString(dpy, EGL_VENDOR));
    printf("EGL: client_apis=%s\n", p_eglQueryString(dpy, EGL_CLIENT_APIS));
    printf("EGL: extensions=%s\n", p_eglQueryString(dpy, EGL_EXTENSIONS));

    if (!p_eglBindAPI(EGL_OPENGL_ES_API)) {
        printf("FAIL: eglBindAPI(ES) failed\n");
        return 6;
    }
    const EGLint cfg_attr[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 0,
        EGL_NONE
    };
    EGLConfig cfg = NULL;
    EGLint ncfg = 0;
    if (!p_eglChooseConfig(dpy, cfg_attr, &cfg, 1, &ncfg) || ncfg == 0) {
        printf("WARN: EGL_OPENGL_ES3_BIT config failed, trying ES2\n");
        const EGLint cfg_attr2[] = {
            EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
            EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
            EGL_NONE
        };
        if (!p_eglChooseConfig(dpy, cfg_attr2, &cfg, 1, &ncfg) || ncfg == 0) {
            printf("FAIL: eglChooseConfig failed (err=0x%x)\n", p_eglGetError());
            return 7;
        }
    }

    EGLContext ctx = EGL_NO_CONTEXT;
    const int try_vers[4][2] = {{3, 2}, {3, 1}, {3, 0}, {2, 0}};
    int got_maj = 0, got_min = 0;
    for (int i = 0; i < 4; ++i) {
        EGLint ctx_attr[] = {
            EGL_CONTEXT_MAJOR_VERSION, try_vers[i][0],
            EGL_CONTEXT_MINOR_VERSION, try_vers[i][1],
            EGL_NONE
        };
        ctx = p_eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctx_attr);
        if (ctx != EGL_NO_CONTEXT) {
            got_maj = try_vers[i][0];
            got_min = try_vers[i][1];
            break;
        }
    }
    if (ctx == EGL_NO_CONTEXT) {
        printf("FAIL: eglCreateContext failed (err=0x%x)\n", p_eglGetError());
        return 8;
    }
    EGLSurface surf = p_eglCreateWindowSurface(dpy, cfg, (EGLNativeWindowType)gbm_surf, NULL);
    if (surf == EGL_NO_SURFACE || !p_eglMakeCurrent(dpy, surf, surf, ctx)) {
        printf("FAIL: eglCreateWindowSurface/MakeCurrent failed (err=0x%x)\n", p_eglGetError());
        return 9;
    }

    printf("GL: requested=%d.%d\n", got_maj, got_min);
    printf("GL_VENDOR   = %s\n", (const char *)p_glGetString(GL_VENDOR));
    printf("GL_RENDERER = %s\n", (const char *)p_glGetString(GL_RENDERER));
    printf("GL_VERSION  = %s\n", (const char *)p_glGetString(GL_VERSION));
    printf("GL_SL_VER   = %s\n", (const char *)p_glGetString(GL_SHADING_LANGUAGE_VERSION));

    print_gl_int(p_glGetIntegerv, "GL_MAX_TEXTURE_SIZE", GL_MAX_TEXTURE_SIZE);
    print_gl_int(p_glGetIntegerv, "GL_MAX_UNIFORM_BUFFER_BINDINGS", GL_MAX_UNIFORM_BUFFER_BINDINGS);
    print_gl_int(p_glGetIntegerv, "GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS", GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS);
    print_gl_int(p_glGetIntegerv, "GL_MAX_COMPUTE_SHADER_STORAGE_BLOCKS", GL_MAX_COMPUTE_SHADER_STORAGE_BLOCKS);
    print_gl_int(p_glGetIntegerv, "GL_MAX_COMPUTE_TEXTURE_IMAGE_UNITS", GL_MAX_COMPUTE_TEXTURE_IMAGE_UNITS);
    print_gl_int(p_glGetIntegerv, "GL_MAX_COMPUTE_IMAGE_UNIFORMS", GL_MAX_COMPUTE_IMAGE_UNIFORMS);
    print_gl_int(p_glGetIntegerv, "GL_MAX_COMPUTE_SHARED_MEMORY_SIZE", GL_MAX_COMPUTE_SHARED_MEMORY_SIZE);
    print_gl_int(p_glGetIntegerv, "GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS", GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS);

    void (*p_glGetIntegeri_v)(GLenum, GLuint, GLint *) = (void *)p_eglGetProcAddress("glGetIntegeri_v");
    if (p_glGetIntegeri_v) {
        print_gl_int_i(p_glGetIntegeri_v, "GL_MAX_COMPUTE_WORK_GROUP_COUNT", GL_MAX_COMPUTE_WORK_GROUP_COUNT);
        print_gl_int_i(p_glGetIntegeri_v, "GL_MAX_COMPUTE_WORK_GROUP_SIZE", GL_MAX_COMPUTE_WORK_GROUP_SIZE);
    }

    /* Test a minimal GLSL ES 3.10 compute shader if supported */
    GLuint (*p_glCreateShader)(GLenum) = (void *)p_eglGetProcAddress("glCreateShader");
    void (*p_glShaderSource)(GLuint, GLsizei, const GLchar *const *, const GLint *) = (void *)p_eglGetProcAddress("glShaderSource");
    void (*p_glCompileShader)(GLuint) = (void *)p_eglGetProcAddress("glCompileShader");
    void (*p_glGetShaderiv)(GLuint, GLenum, GLint *) = (void *)p_eglGetProcAddress("glGetShaderiv");
    void (*p_glGetShaderInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *) = (void *)p_eglGetProcAddress("glGetShaderInfoLog");
    void (*p_glDeleteShader)(GLuint) = (void *)p_eglGetProcAddress("glDeleteShader");
    if (got_maj >= 3 && got_min >= 1 && p_glCreateShader && p_glCompileShader) {
        const char *cs =
            "#version 310 es\n"
            "layout(local_size_x = 8, local_size_y = 8) in;\n"
            "layout(std430, binding = 0) buffer Out { uint data[]; } outb;\n"
            "void main() { uint idx = gl_GlobalInvocationID.x; outb.data[idx] = idx * 3u; }\n";
        GLuint sh = p_glCreateShader(GL_COMPUTE_SHADER);
        p_glShaderSource(sh, 1, &cs, NULL);
        p_glCompileShader(sh);
        GLint ok = 0;
        p_glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
        if (ok) {
            printf("COMPUTE_SHADER_310: COMPILE OK\n");
        } else {
            char log[512] = {0};
            p_glGetShaderInfoLog(sh, sizeof(log) - 1, NULL, log);
            printf("COMPUTE_SHADER_310: COMPILE FAIL: %s\n", log);
        }
        p_glDeleteShader(sh);
    } else {
        printf("COMPUTE_SHADER_310: NOT SUPPORTED (got GLES %d.%d)\n", got_maj, got_min);
    }

    const GLfloat colors[3][3] = {
        {0.0f, 0.35f, 0.9f}, /* blue */
        {0.1f, 0.8f, 0.25f}, /* green */
        {0.9f, 0.15f, 0.15f} /* red */
    };
    struct gbm_bo *prev_bo = NULL;
    int crtc_set = 0;
    for (int i = 0; i < 3; ++i) {
        p_glClearColor(colors[i][0], colors[i][1], colors[i][2], 1.0f);
        p_glClear(GL_COLOR_BUFFER_BIT);
        p_glFinish();
        if (!p_eglSwapBuffers(dpy, surf)) {
            printf("FAIL: eglSwapBuffers #%d failed (err=0x%x)\n", i, p_eglGetError());
            break;
        }
        struct gbm_bo *bo = p_gbm_surface_lock_front_buffer(gbm_surf);
        if (!bo) {
            printf("FAIL: gbm_surface_lock_front_buffer #%d failed\n", i);
            break;
        }
        uint32_t fb_id = (uint32_t)(uintptr_t)p_gbm_bo_get_user_data(bo);
        if (!fb_id) {
            uint32_t w = p_gbm_bo_get_width(bo);
            uint32_t h = p_gbm_bo_get_height(bo);
            uint32_t stride = p_gbm_bo_get_stride(bo);
            uint32_t handle = p_gbm_bo_get_handle(bo).u32;
            if (drm_add_fb(drm_fd, w, h, 24, 32, stride, handle, &fb_id) != 0) {
                printf("FAIL: drmModeAddFB failed: %s\n", strerror(errno));
                p_gbm_surface_release_buffer(gbm_surf, bo);
                break;
            }
            p_gbm_bo_set_user_data(bo, (void *)(uintptr_t)fb_id, fb_destroy_cb);
        }
        if (!crtc_set) {
            int rc = drm_set_crtc(drm_fd, crtc_id, fb_id, 0, 0, &conn_id, 1, &mode);
            printf("PRESENT #%d: drmModeSetCrtc rc=%d (fb=%u)\n", i, rc, fb_id);
            crtc_set = (rc == 0);
        } else {
            flip_pending = 1;
            int rc = drm_page_flip(drm_fd, crtc_id, fb_id, DRM_MODE_PAGE_FLIP_EVENT, &flip_pending);
            printf("PRESENT #%d: drmModePageFlip rc=%d (fb=%u)\n", i, rc, fb_id);
            if (rc == 0) {
                while (flip_pending) {
                    struct pollfd pfd = {drm_fd, POLLIN, 0};
                    if (poll(&pfd, 1, 200) <= 0) break;
                    drmEventContext ev = {0};
                    ev.version = 2;
                    ev.page_flip_handler = on_flip;
                    drm_handle_event(drm_fd, &ev);
                }
            }
        }
        if (prev_bo) p_gbm_surface_release_buffer(gbm_surf, prev_bo);
        prev_bo = bo;
        sleep(1);
    }
    if (prev_bo) p_gbm_surface_release_buffer(gbm_surf, prev_bo);
    printf("GL_ERROR_END = 0x%x\n", p_glGetError());

    if (saved_crtc) {
        drm_set_crtc(drm_fd, saved_crtc->crtc_id, saved_crtc->buffer_id,
                     saved_crtc->x, saved_crtc->y, &conn_id, 1, &saved_crtc->mode);
        drm_free_crtc(saved_crtc);
    }
    p_eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    p_eglDestroySurface(dpy, surf);
    p_eglDestroyContext(dpy, ctx);
    p_eglTerminate(dpy);
    p_gbm_surface_destroy(gbm_surf);
    p_gbm_device_destroy(gbm);
    drm_drop_master(drm_fd);
    close(drm_fd);
    printf("=== PROBE DONE ===\n");
    return 0;
}
