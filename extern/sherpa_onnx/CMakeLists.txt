# Prebuilt sherpa-onnx (Apache-2.0): runs the speech models on the CPU of both a Mac and a Raspberry Pi 5.
include(FetchContent)

set(SHERPA_ONNX_VERSION 2.0.4)
set(SHERPA_ONNX_URL https://github.com/k2-fsa/sherpa-onnx/releases/download/v${SHERPA_ONNX_VERSION})
if (APPLE)
    set(SHERPA_ONNX_PACKAGE osx-arm64-shared)
    set(SHERPA_ONNX_SHA256 c90764fa60b1a9df34e67e2770a41d1f55e7e412c0f8a38cf43415b5ab8e028e)
elseif (CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
    set(SHERPA_ONNX_PACKAGE linux-aarch64-shared-cpu)
    set(SHERPA_ONNX_SHA256 e17a7c8a8871863f7d6ea5521d33b1ac9700dbf5ee131772834fbe17a1eced4e)
else ()
    message(FATAL_ERROR "Supported platforms: macOS arm64 and Linux aarch64 (Raspberry Pi 5)")
endif ()

FetchContent_Declare(sherpa_onnx
        URL ${SHERPA_ONNX_URL}/sherpa-onnx-v${SHERPA_ONNX_VERSION}-${SHERPA_ONNX_PACKAGE}.tar.bz2
        URL_HASH SHA256=${SHERPA_ONNX_SHA256}
)
FetchContent_MakeAvailable(sherpa_onnx)

add_library(SherpaOnnx INTERFACE)
target_include_directories(SherpaOnnx SYSTEM INTERFACE ${sherpa_onnx_SOURCE_DIR}/include)
foreach (library IN ITEMS sherpa-onnx-cxx-api sherpa-onnx-c-api onnxruntime)
    target_link_libraries(SherpaOnnx INTERFACE
            ${sherpa_onnx_SOURCE_DIR}/lib/${CMAKE_SHARED_LIBRARY_PREFIX}${library}${CMAKE_SHARED_LIBRARY_SUFFIX})
endforeach ()
