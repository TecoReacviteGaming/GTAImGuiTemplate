LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_CPP_EXTENSION := .cpp .cc
ifeq ($(TARGET_ARCH_ABI), armeabi-v7a)
    LOCAL_MODULE := VCImGuiTemplate
else
    LOCAL_MODULE := VCImGuiTemplate64
endif
LOCAL_SRC_FILES := main.cpp mod/flogger.cpp
LOCAL_SRC_FILES += imgui/backend/imgui_impl_renderware.cpp $(wildcard $(LOCAL_PATH)/imgui/*.cpp)
LOCAL_CXXFLAGS += -O2 -DNDEBUG -std=c++17
LOCAL_LDLIBS += -llog
include $(BUILD_SHARED_LIBRARY)
