#pragma once

#include <string>
#include <android/log.h>
#include <GLES3/gl3.h>

#define LOG_TAG "MCRenderer"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace minecraft_renderer {

std::string getGLString(GLenum name);
bool checkGLError(const char* file, int line);
uint32_t crc32(const void* data, size_t length);

} // namespace minecraft_renderer

#define CHECK_GL() minecraft_renderer::checkGLError(__FILE__, __LINE__)