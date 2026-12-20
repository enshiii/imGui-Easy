#include <atomic>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <dlfcn.h>
#include <jni.h>
#include <pthread.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>

#define OBFUSCATE(data) (data)
#define OBFUSCATE_KEY(data, key) (data)
#define AY_OBFUSCATE_DEFAULT_KEY 0

#include "Includes/Logger.h"
#include "And64InlineHook/And64InlineHook.hpp"
#include "ImGui/imgui.h"
#include "ImGui/imgui_internal.h"
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_android.h"
#include "IrunaHooks.h"
#include "DrawMenu.h"

#define MOD_TAG "IRUNA_MOD"

namespace {
int glWidth = 0;
int glHeight = 0;
bool g_showMenu = true;
bool g_imguiReady = false;

std::atomic<int> g_swapFrames{0};
std::atomic<bool> g_hooksInstalled{false};
std::atomic<bool> g_hooksThreadSpawned{false};
std::atomic<bool> g_imguiGoStarted{false};

EGLBoolean (*old_eglSwapBuffers)(EGLDisplay dpy, EGLSurface surface) = nullptr;

bool isLibraryLoaded(const char *libraryName) {
    if (libraryName == nullptr || libraryName[0] == '\0') {
        return false;
    }
    FILE *fp = std::fopen("/proc/self/maps", "r");
    if (fp == nullptr) {
        return false;
    }
    char line[512];
    bool found = false;
    while (std::fgets(line, sizeof(line), fp) != nullptr) {
        if (std::strstr(line, libraryName) != nullptr) {
            found = true;
            break;
        }
    }
    std::fclose(fp);
    return found;
}

const char *GetTargetLibName() {
    return "libil2cpp.so";
}

void *install_il2cpp_hooks_delayed(void *) {
    LOGI("%s: delayed hook thread started, sleeping 1s", MOD_TAG);
    sleep(1);
    LOGI("%s: calling init_il2cpp_hooks()", MOD_TAG);
    init_il2cpp_hooks();
    LOGI("%s: init_il2cpp_hooks() finished", MOD_TAG);
    pthread_exit(nullptr);
    return nullptr;
}

void SetupImgui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(static_cast<float>(glWidth), static_cast<float>(glHeight));

    ImGui::StyleColorsDark();
    ImGui_ImplOpenGL3_Init("#version 100");

    float scale = (glHeight > 0) ? (static_cast<float>(glHeight) / 540.0f) : 1.0f;
    if (scale < 1.0f) scale = 1.0f;
    if (scale > 2.2f) scale = 2.2f;

    ImFontConfig font_cfg;
    font_cfg.SizePixels = 15.0f * scale;
    io.Fonts->AddFontDefault(&font_cfg);
    ImGui::GetStyle().ScaleAllSizes(scale);

    g_imguiReady = true;
    LOGI("%s: SetupImgui ready (%dx%d)", MOD_TAG, glWidth, glHeight);
}

void DrawReopenPill() {
    float pad = (glHeight > 0) ? (static_cast<float>(glHeight) * 0.025f) : 14.0f;
    if (pad < 10.0f) pad = 10.0f;

    float btnW = (glWidth > 0) ? (static_cast<float>(glWidth) * 0.13f) : 120.0f;
    float btnH = (glHeight > 0) ? (static_cast<float>(glHeight) * 0.075f) : 44.0f;
    if (btnW < 96.0f) btnW = 96.0f;
    if (btnH < 40.0f) btnH = 40.0f;

    ImGui::SetNextWindowPos(ImVec2(pad, pad), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(btnW, btnH), ImGuiCond_Always);
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground;

    if (ImGui::Begin("##ReopenPill", nullptr, flags)) {
        if (ImGui::Button("MENU", ImVec2(-1.0f, -1.0f))) {
            g_showMenu = true;
        }
    }
    ImGui::End();
}

EGLBoolean hook_eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    eglQuerySurface(dpy, surface, EGL_WIDTH, &glWidth);
    eglQuerySurface(dpy, surface, EGL_HEIGHT, &glHeight);

    if (!g_imguiReady && glWidth > 0 && glHeight > 0) {
        SetupImgui();
    }

    if (g_imguiReady && glWidth > 0 && glHeight > 0) {
        ImGuiIO &io = ImGui::GetIO();
        io.DisplaySize = ImVec2(static_cast<float>(glWidth), static_cast<float>(glHeight));

        ImGui_ImplOpenGL3_NewFrame();
        ImGui::NewFrame();

        if (g_showMenu) {
            IrunaUI::Render(&g_showMenu);
        } else {
            DrawReopenPill();
        }

        ImGui::EndFrame();
        ImGui::Render();
        glViewport(0, 0, glWidth, glHeight);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        int frames = g_swapFrames.fetch_add(1, std::memory_order_acq_rel) + 1;
        if (frames == 180 && !g_hooksInstalled.exchange(true, std::memory_order_acq_rel)) {
            if (!g_hooksThreadSpawned.exchange(true, std::memory_order_acq_rel)) {
                pthread_t hookThread;
                pthread_create(&hookThread, nullptr, install_il2cpp_hooks_delayed, nullptr);
                pthread_detach(hookThread);
                LOGI("%s: spawned delayed hook thread at frame %d", MOD_TAG, frames);
            }
        }
    }

    return (old_eglSwapBuffers != nullptr) ? old_eglSwapBuffers(dpy, surface) : EGL_FALSE;
}

void *imgui_go(void *) {
    const char *targetLib = GetTargetLibName();
    LOGI("%s: waiting for %s", MOD_TAG, targetLib);
    while (!isLibraryLoaded(targetLib)) {
        sleep(1);
    }
    LOGI("%s: %s loaded", MOD_TAG, targetLib);

#if defined(__aarch64__)
    void *eglAddr = dlsym(RTLD_NEXT, "eglSwapBuffers");
    LOGI("%s: eglSwapBuffers addr=%p", MOD_TAG, eglAddr);
    if (eglAddr != nullptr) {
        A64HookFunction(eglAddr, reinterpret_cast<void *>(hook_eglSwapBuffers),
                        reinterpret_cast<void **>(&old_eglSwapBuffers));
        LOGI("%s: hooked eglSwapBuffers, old=%p", MOD_TAG, old_eglSwapBuffers);
    }
#endif

    pthread_exit(nullptr);
    return nullptr;
}
} // namespace

__attribute__((constructor))
void lib_main() {
    // Dikosongkan untuk isolasi: hindari spawn thread saat dlopen
}

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *reserved) {
    (void)vm;
    (void)reserved;
    LOGI("%s: JNI_OnLoad (input hook disabled for isolation)", MOD_TAG);
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_Main_CheckOverlayPermission(JNIEnv *env, jobject thiz, jobject ctx) {
    (void)env;
    (void)thiz;
    (void)ctx;

    if (!g_imguiGoStarted.exchange(true, std::memory_order_acq_rel)) {
        pthread_t ptid;
        pthread_create(&ptid, nullptr, imgui_go, nullptr);
        pthread_detach(ptid);
        LOGI("%s: imgui_go started via CheckOverlayPermission", MOD_TAG);
    }
}
