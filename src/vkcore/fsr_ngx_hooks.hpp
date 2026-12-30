#pragma once

// Installs the DLSS availability gate unlock and NGX export hooks for native FSR upscaling.

#include "vkcore/game_code.hpp"

namespace evr::vkcore::fsr_ngx_hooks {

struct Handlers {
    void* init = nullptr;
    void* shutdown = nullptr;
    void* getCapParams = nullptr;
    void* allocParams = nullptr;
    void* destroyParams = nullptr;
    void* scratchSize = nullptr;
    void* reqExts = nullptr;
    void* create = nullptr;
    void* create1 = nullptr;
    void* evaluate = nullptr;
    void* release = nullptr;
};

bool installAll(const GameImage& image, const Handlers& handlers);

} // namespace evr::vkcore::fsr_ngx_hooks
