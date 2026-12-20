#include <atomic>
#include <cstdint>
#include <cstring>
#include <dlfcn.h>
#include <jni.h>
#include <pthread.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.h"
#include "Includes/Macros.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_android.h"
#include "dobby.h"
#include "IrunaHooks.h"
#include "DrawMenu.h"

#define targetLibName OBFUSCATE("libil2cpp.so")

namespace {
int glWidth = 0;
int glHeight = 0;
bool g_showMenu = true;
bool g_imguiReady = false;

EGLBoolean (*old_eglSwapBuffers)(EGLDisplay dpy, EGLSurface surface) = nullptr;
void (*orig_Input)(void *thiz, void *ex_ab, void *ex_ac) = nullptr;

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
        }

        ImGui::EndFrame();
        ImGui::Render();
        glViewport(0, 0, glWidth, glHeight);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    return (old_eglSwapBuffers != nullptr) ? old_eglSwapBuffers(dpy, surface) : EGL_FALSE;
}

void *imgui_go(void *) {
    while (!isLibraryLoaded(targetLibName)) {
        sleep(1);
    }

    void *eglAddr = dlsym(RTLD_NEXT, "eglSwapBuffers");
    if (eglAddr != nullptr) {
        DobbyHook(eglAddr, reinterpret_cast<void *>(hook_eglSwapBuffers),
                  reinterpret_cast<void **>(&old_eglSwapBuffers));
    }

    init_il2cpp_hooks();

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
        const char *sym = "_ZN7android13InputConsumer21initializeMotionEventEPNS_11MotionEventEPKNS_12InputMessageE";
        void *sym_input = DobbySymbolResolver("/system/lib64/libinput.so", sym);
        if (sym_input == nullptr) {
            sym_input = DobbySymbolResolver("/system/lib/libinput.so", sym);
        }
        if (sym_input != nullptr) {
            DobbyHook(sym_input, reinterpret_cast<void *>(hook_Input),
                      reinterpret_cast<void **>(&orig_Input));
        }
    }
    return JNI_VERSION_1_6;
}
