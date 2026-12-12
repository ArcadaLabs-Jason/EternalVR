# AMD FidelityFX SDK 2.4.0 public C/C++ headers for native FSR 3.1 / FSR 4 upscaling.
# Only the MIT-licensed headers under api/include and upscalers/include are extracted at configure
# time; signed AMD DLLs are never committed to the repository and are loaded optionally at run time.

if(NOT TARGET evr_fidelityfx_headers)
    set(EVR_FIDELITYFX_VERSION "2.4.0")
    set(EVR_FIDELITYFX_SHA256 "111f9b19c0c9b8a1f24d2a5104095b8e626f12deb4eca53cd0c29921aa1fd43a")
    set(evr_ffx_local "${PROJECT_SOURCE_DIR}/FidelityFX-SDK-${EVR_FIDELITYFX_VERSION}/Kits/FidelityFX")
    if(EXISTS "${evr_ffx_local}/api/include/ffx_api.h")
        set(evr_ffx_include_root "${evr_ffx_local}")
    else()
        set(evr_ffx_root "${CMAKE_BINARY_DIR}/_deps/fidelityfx-${EVR_FIDELITYFX_VERSION}")
        set(evr_ffx_archive "${CMAKE_BINARY_DIR}/_deps/FidelityFX-SDK-${EVR_FIDELITYFX_VERSION}.tar.gz")
        set(evr_ffx_include_root "${evr_ffx_root}/FidelityFX-SDK-${EVR_FIDELITYFX_VERSION}/Kits/FidelityFX")
        if(NOT EXISTS "${evr_ffx_include_root}/api/include/ffx_api.h")
            file(DOWNLOAD
                "https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/archive/refs/tags/v${EVR_FIDELITYFX_VERSION}.tar.gz"
                "${evr_ffx_archive}"
                EXPECTED_HASH SHA256=${EVR_FIDELITYFX_SHA256}
                TLS_VERIFY ON)
            file(ARCHIVE_EXTRACT INPUT "${evr_ffx_archive}" DESTINATION "${evr_ffx_root}"
                PATTERNS
                    "FidelityFX-SDK-${EVR_FIDELITYFX_VERSION}/Kits/FidelityFX/api/include/*"
                    "FidelityFX-SDK-${EVR_FIDELITYFX_VERSION}/Kits/FidelityFX/upscalers/include/*")
        endif()
    endif()
    add_library(evr_fidelityfx_headers INTERFACE)
    target_include_directories(evr_fidelityfx_headers SYSTEM INTERFACE "${evr_ffx_include_root}")
    message(STATUS "Using FidelityFX SDK headers ${EVR_FIDELITYFX_VERSION} (${evr_ffx_include_root})")
endif()
