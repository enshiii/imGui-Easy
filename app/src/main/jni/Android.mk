LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := modmenu
LOCAL_C_INCLUDES := \
    $(LOCAL_PATH) \
    $(LOCAL_PATH)/Includes \
    $(LOCAL_PATH)/And64InlineHook \
    $(LOCAL_PATH)/imgui \
    $(LOCAL_PATH)/imgui/backends

LOCAL_SRC_FILES := \
    Main.cpp \
    IrunaHooks.cpp \
    And64InlineHook/And64InlineHook.cpp \
    imgui/imgui.cpp \
    imgui/imgui_draw.cpp \
    imgui/imgui_tables.cpp \
    imgui/imgui_widgets.cpp \
    imgui/backends/imgui_impl_opengl3.cpp \
    imgui/backends/imgui_impl_android.cpp

LOCAL_CPPFLAGS += -fvisibility=hidden -fno-rtti -fno-exceptions
LOCAL_LDLIBS := -llog -lEGL -lGLESv2 -landroid -ldl

include $(BUILD_SHARED_LIBRARY)
