LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := modmenu
LOCAL_C_INCLUDES := \
    $(LOCAL_PATH) \
    $(LOCAL_PATH)/src \
    $(LOCAL_PATH)/Includes \
    $(LOCAL_PATH)/And64InlineHook \
    $(LOCAL_PATH)/third_party/imgui \
    $(LOCAL_PATH)/third_party/imgui/backends

LOCAL_SRC_FILES := \
    src/Main.cpp \
    src/IrunaHooks.cpp \
    And64InlineHook/And64InlineHook.cpp \
    third_party/imgui/imgui.cpp \
    third_party/imgui/imgui_draw.cpp \
    third_party/imgui/imgui_tables.cpp \
    third_party/imgui/imgui_widgets.cpp \
    third_party/imgui/backends/imgui_impl_opengl3.cpp \
    third_party/imgui/backends/imgui_impl_android.cpp

LOCAL_CPPFLAGS += -fvisibility=hidden -fno-rtti -fno-exceptions
LOCAL_LDLIBS := -llog -lEGL -lGLESv2 -landroid -ldl

include $(BUILD_SHARED_LIBRARY)
