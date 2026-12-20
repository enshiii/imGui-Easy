#include <atomic>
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
#include "Includes/Utils.h"
#include "And64InlineHook/And64InlineHook.hpp"
#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_android.h"
#include "IrunaHooks.h"
#include "DrawMenu.h"

namespace {
int glWidth = 0;
int glHeight = 0;
bool g_showMenu = true;
bool g_imguiReady = false;

std::atomic<int> g_swapFrames{0};
std::atomic<bool> g_hooksInstalled{false};
std::atomic<bool> g_hooksThreadSpawned{false};

EGLBoolean (*old_eglSwapBuffers)(EGLDisplay dpy, EGLSurface surface) = nullptr;
void (*orig_Input)(void *thiz, void *ex_ab, void *ex_ac) = nullptr;

const char *GetTargetLibName() {
    return "libil2cpp.so";
}

void *install_il2cpp_hooks_delayed(void *) {
    sleep(1);
    init_il2cpp_hooks();
    pthread_exit(nullptr);
    return nullptr;
}

void hook_Input(void *thiz, void *ex_ab, void *ex_ac) {
    if (orig_Input != nullptr) {
        orig_Input(thiz, ex_ab, ex_ac);
    }
    if (g_showMenu && thiz != nullptr) {
        ImGui_ImplAndroid_HandleInputEvent(reinterpret_cast<AInputEvent *>(thiz));
    }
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
        if (frames >= 180 && !g_hooksInstalled.exchange(true, std::memory_order_acq_rel)) {
            if (!g_hooksThreadSpawned.exchange(true, std::memory_order_acq_rel)) {
                pthread_t hookThread;
                pthread_create(&hookThread, nullptr, install_il2cpp_hooks_delayed, nullptr);
                pthread_detach(hookThread);
            }
        }
    }

    return (old_eglSwapBuffers != nullptr) ? old_eglSwapBuffers(dpy, surface) : EGL_FALSE;
}

void *imgui_go(void *) {
    const char *targetLib = GetTargetLibName();
    while (!isLibraryLoaded(targetLib)) {
        sleep(1);
    }

#if defined(__aarch64__)
    void *eglAddr = dlsym(RTLD_NEXT, "eglSwapBuffers");
    if (eglAddr != nullptr) {
        A64HookFunction(eglAddr, reinterpret_cast<void *>(hook_eglSwapBuffers),
                        reinterpret_cast<void **>(&old_eglSwapBuffers));
    }
#endif

    pthread_exit(nullptr);
    return nullptr;
}
}

__attribute__((constructor))
void lib_main() {
    pthread_t ptid;
    pthread_create(&ptid, nullptr, imgui_go, nullptr);
}

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *reserved) {
    (void)reserved;
    JNIEnv *env = nullptr;
    if (vm != nullptr && vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) == JNI_OK) {
#if defined(__aarch64__)
        const char *sym = "_ZN7android13InputConsumer21initializeMotionEventEPNS_11MotionEventEPKNS_12InputMessageE";
        void *handle = dlopen("/system/lib64/libinput.so", RTLD_LAZY);
        if (handle == nullptr) {
            handle = dlopen("/system/lib/libinput.so", RTLD_LAZY);
        }
        void *sym_input = (handle != nullptr) ? dlsym(handle, sym) : nullptr;
        if (sym_input != nullptr) {
            A64HookFunction(sym_input, reinterpret_cast<void *>(hook_Input),
                            reinterpret_cast<void **>(&orig_Input));
        }
#endif
    }
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_Main_CheckOverlayPermission(JNIEnv *env, jobject thiz, jobject ctx) {
    (void)env;
    (void)thiz;
    (void)ctx;
}
