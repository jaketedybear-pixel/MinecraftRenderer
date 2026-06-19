cmake_minimum_required(VERSION 3.18)
project(minecraft_renderer)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Strict Mali optimizations
if(ANDROID_ABI STREQUAL "armeabi-v7a")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -mfpu=neon -mfloat-abi=softfp -O3 -DNDEBUG -funroll-loops")
elseif(ANDROID_ABI STREQUAL "arm64-v8a")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -DNDEBUG -funroll-loops -march=armv8-a+simd")
else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -DNDEBUG")
endif()

find_library(EGL_LIBRARY EGL)
find_library(GLESv3_LIBRARY GLESv3)
find_library(android_LIBRARY android)
find_library(log_LIBRARY log)

add_library(minecraft_renderer SHARED
    src/gl_translator.cpp
    src/shader_generator.cpp
    src/buffer_manager.cpp
    src/texture_manager.cpp
    src/matrix_stack.cpp
    src/utils.cpp
    src/jni_bridge.cpp
)

target_include_directories(minecraft_renderer PRIVATE include)
target_link_libraries(minecraft_renderer
    ${EGL_LIBRARY}
    ${GLESv3_LIBRARY}
    ${android_LIBRARY}
    ${log_LIBRARY}
)

# Strip debug symbols to keep size under 5MB
set_target_properties(minecraft_renderer PROPERTIES
    COMPILE_FLAGS "-fvisibility=hidden"
    LINK_FLAGS "-Wl,--strip-all"
)