# Builds the asn1c-generated UPER codec plus the JNI shim as
# `libuicasn1.so` for each Android ABI. Wired into the Android module
# via `externalNativeBuild` in `android/build.gradle.kts`.

cmake_minimum_required(VERSION 3.22.1)
project(uicasn1 C)

set(CMAKE_C_STANDARD 99)

set(CODEC_DIR  ${CMAKE_CURRENT_LIST_DIR}/../generated)
set(BRIDGE_DIR ${CMAKE_CURRENT_LIST_DIR}/../bridge)
set(JNI_DIR    ${CMAKE_CURRENT_LIST_DIR}/src/main/cpp)

file(GLOB CODEC_SOURCES  CONFIGURE_DEPENDS "${CODEC_DIR}/*.c")
file(GLOB BRIDGE_SOURCES CONFIGURE_DEPENDS "${BRIDGE_DIR}/*.c")
file(GLOB JNI_SOURCES    CONFIGURE_DEPENDS "${JNI_DIR}/uic-jni.c")

# asn1c emits a sample wrapper with its own `main()` — drop it; mobile
# never executes a CLI, just links the codec into the host process.
list(FILTER CODEC_SOURCES EXCLUDE REGEX ".*/converter-sample\\.c$")

add_library(uicasn1 SHARED
    ${CODEC_SOURCES}
    ${BRIDGE_SOURCES}
    ${JNI_SOURCES}
)

target_include_directories(uicasn1 PUBLIC
    ${CODEC_DIR}
    ${BRIDGE_DIR}
)

target_compile_options(uicasn1 PRIVATE
    -Wall
    -Wno-uninitialized-const-pointer
    -fvisibility=hidden
)

# Keep only JNI exports visible from the loaded .so. Bridge + codec
# functions are private to the JNI shim.
set_target_properties(uicasn1 PROPERTIES
    C_VISIBILITY_PRESET hidden
)

# JNI exports use JNIEXPORT macro which sets default visibility — the
# `Java_*` symbols stay exported by virtue of that macro. No external
# libraries needed; the codec is pure C with no NDK runtime deps.
