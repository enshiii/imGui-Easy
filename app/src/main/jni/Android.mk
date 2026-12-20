LOCAL_PATH := $(call my-dir)

IMGUI_DIR := $(LOCAL_PATH)/ImGui

include $(CLEAR_VARS)
LOCAL_MODULE := modmenu
LOCAL_C_INCLUDES := \
    $(LOCAL_PATH) \
    $(LOCAL_PATH)/Includes \
    $(LOCAL_PATH)/Includes/Dobby \
    $(LOCAL_PATH)/And64InlineHook \
    $(IMGUI_DIR) \
    $(IMGUI_DIR)/backends

LOCAL_SRC_FILES := \
    Main.cpp \
    IrunaHooks.cpp \
    And64InlineHook/And64InlineHook.cpp \
    ImGui/imgui.cpp \
    ImGui/imgui_draw.cpp \
    ImGui/imgui_tables.cpp \
    ImGui/imgui_widgets.cpp \
    ImGui/backends/imgui_impl_opengl3.cpp \
    ImGui/backends/imgui_impl_android.cpp

LOCAL_CPPFLAGS += -fvisibility=hidden -fno-rtti -fno-exceptions -include cstdint -Wno-non-c-typedef-for-linkage
LOCAL_LDLIBS := -llog -lEGL -lGLESv2 -landroid -ldl

include $(BUILD_SHARED_LIBRARY)
