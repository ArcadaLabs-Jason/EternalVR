#include "vkcore/fsr_ngx_params.hpp"

#include "features/dlss_dll/dlss_dll.hpp"
#include "vkcore/dispatch.hpp"
#include "vkcore/game_code.hpp"
#include "vkcore/log.hpp"
#include "vkcore/mid_hook.hpp"
#include "vkcore/mp_guard.hpp"
#include "vkcore/seh_filter.hpp"

#include <windows.h>

#include <atomic>
#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace evr::vkcore {

namespace {

constexpr const char* kTag = "fsr-ngx";
constexpr int kNgxSuccess = 0x1;
constexpr int kNgxNotFound = static_cast<int>(0xBAD00004u);

std::mutex g_paramsMutex;
std::unordered_map<void*, std::unique_ptr<ShimNgxParameters>> g_paramsMap;
void* g_capParamsKey = nullptr;
std::atomic<bool> g_dlaaForced{false};

void populateCapabilities(ShimNgxParameters& params, void* optimalSettingsCallback) {
    params.setInt("SuperSampling.Available", 1);
    params.setInt("SuperSampling.NeedsUpdatedDriver", 0);
    params.setInt("SuperSampling.MinDriverVersionMajor", 0);
    params.setInt("SuperSampling.MinDriverVersionMinor", 0);
    params.setInt("SuperSampling.FeatureInitResult", 1);
    params.setPtr("DLSSOptimalSettingsCallback", optimalSettingsCallback);
}

int normalizedIntValue(const char* name, int value) {
    if (g_dlaaForced.load(std::memory_order_acquire) && name && value != dlss_dll::kPerfQualityDlaa &&
        std::strcmp(name, "PerfQualityValue") == 0 && mp_guard::allowsGameTouch()) {
        return dlss_dll::kPerfQualityDlaa;
    }
    return value;
}

void setIntHook(void* parameters, const char* name, int value) {
    ngxParamsFor(parameters).setInt(name, normalizedIntValue(name, value));
}

void setUIntHook(void* parameters, const char* name, unsigned int value) {
    ngxParamsFor(parameters).setUInt(name, value);
}

void setUllHook(void* parameters, const char* name, unsigned long long value) {
    ngxParamsFor(parameters).setULL(name, value);
}

void setFloatHook(void* parameters, const char* name, float value) {
    ngxParamsFor(parameters).setFloat(name, value);
}

void setDoubleHook(void* parameters, const char* name, double value) {
    ngxParamsFor(parameters).setDouble(name, value);
}

void setVoidPtrHook(void* parameters, const char* name, void* value) {
    ngxParamsFor(parameters).setPtr(name, value);
}

int getIntHook(void* parameters, const char* name, int* out) {
    return out && ngxParamsFor(parameters).getInt(name, *out) ? kNgxSuccess : kNgxNotFound;
}

int getUIntHook(void* parameters, const char* name, unsigned int* out) {
    return out && ngxParamsFor(parameters).getUInt(name, *out) ? kNgxSuccess : kNgxNotFound;
}

int getUllHook(void* parameters, const char* name, unsigned long long* out) {
    return out && ngxParamsFor(parameters).getULL(name, *out) ? kNgxSuccess : kNgxNotFound;
}

int getFloatHook(void* parameters, const char* name, float* out) {
    return out && ngxParamsFor(parameters).getFloat(name, *out) ? kNgxSuccess : kNgxNotFound;
}

int getDoubleHook(void* parameters, const char* name, double* out) {
    return out && ngxParamsFor(parameters).getDouble(name, *out) ? kNgxSuccess : kNgxNotFound;
}

int getVoidPtrHook(void* parameters, const char* name, void** out) {
    return out && ngxParamsFor(parameters).getPtr(name, *out) ? kNgxSuccess : kNgxNotFound;
}

void resetParamsHook(void* parameters) {
    ngxParamsFor(parameters).reset();
}

} // namespace

void ShimNgxParameters::setInt(const char* name, int value) {
    if (!name) {
        return;
    }
    std::lock_guard lock(mutex_);
    values_[name] = static_cast<std::int32_t>(value);
}

void ShimNgxParameters::setUInt(const char* name, unsigned int value) {
    if (!name) {
        return;
    }
    std::lock_guard lock(mutex_);
    values_[name] = static_cast<std::uint32_t>(value);
}

void ShimNgxParameters::setULL(const char* name, unsigned long long value) {
    if (!name) {
        return;
    }
    std::lock_guard lock(mutex_);
    values_[name] = static_cast<std::uint64_t>(value);
}

void ShimNgxParameters::setFloat(const char* name, float value) {
    if (!name) {
        return;
    }
    std::lock_guard lock(mutex_);
    values_[name] = value;
}

void ShimNgxParameters::setDouble(const char* name, double value) {
    if (!name) {
        return;
    }
    std::lock_guard lock(mutex_);
    values_[name] = value;
}

void ShimNgxParameters::setPtr(const char* name, void* value) {
    if (!name) {
        return;
    }
    std::lock_guard lock(mutex_);
    values_[name] = value;
}

bool ShimNgxParameters::getInt(const char* name, int& out) const {
    if (!name) {
        return false;
    }
    std::lock_guard lock(mutex_);
    const auto it = values_.find(name);
    if (it == values_.end()) {
        return false;
    }
    if (const auto* p = std::get_if<std::int32_t>(&it->second)) {
        out = *p;
        return true;
    }
    if (const auto* p = std::get_if<std::uint32_t>(&it->second)) {
        out = static_cast<int>(*p);
        return true;
    }
    if (const auto* p = std::get_if<std::uint64_t>(&it->second)) {
        out = static_cast<int>(*p);
        return true;
    }
    return false;
}

bool ShimNgxParameters::getUInt(const char* name, unsigned int& out) const {
    if (!name) {
        return false;
    }
    std::lock_guard lock(mutex_);
    const auto it = values_.find(name);
    if (it == values_.end()) {
        return false;
    }
    if (const auto* p = std::get_if<std::uint32_t>(&it->second)) {
        out = *p;
        return true;
    }
    if (const auto* p = std::get_if<std::int32_t>(&it->second)) {
        out = static_cast<unsigned int>(*p);
        return true;
    }
    if (const auto* p = std::get_if<std::uint64_t>(&it->second)) {
        out = static_cast<unsigned int>(*p);
        return true;
    }
    return false;
}

bool ShimNgxParameters::getULL(const char* name, unsigned long long& out) const {
    if (!name) {
        return false;
    }
    std::lock_guard lock(mutex_);
    const auto it = values_.find(name);
    if (it == values_.end()) {
        return false;
    }
    if (const auto* p = std::get_if<std::uint64_t>(&it->second)) {
        out = *p;
        return true;
    }
    if (const auto* p = std::get_if<std::uint32_t>(&it->second)) {
        out = *p;
        return true;
    }
    if (const auto* p = std::get_if<std::int32_t>(&it->second)) {
        out = static_cast<unsigned long long>(*p);
        return true;
    }
    return false;
}

bool ShimNgxParameters::getFloat(const char* name, float& out) const {
    if (!name) {
        return false;
    }
    std::lock_guard lock(mutex_);
    const auto it = values_.find(name);
    if (it == values_.end()) {
        return false;
    }
    if (const auto* p = std::get_if<float>(&it->second)) {
        out = *p;
        return true;
    }
    if (const auto* p = std::get_if<double>(&it->second)) {
        out = static_cast<float>(*p);
        return true;
    }
    if (const auto* p = std::get_if<std::int32_t>(&it->second)) {
        out = static_cast<float>(*p);
        return true;
    }
    if (const auto* p = std::get_if<std::uint32_t>(&it->second)) {
        out = static_cast<float>(*p);
        return true;
    }
    return false;
}

bool ShimNgxParameters::getDouble(const char* name, double& out) const {
    if (!name) {
        return false;
    }
    std::lock_guard lock(mutex_);
    const auto it = values_.find(name);
    if (it == values_.end()) {
        return false;
    }
    if (const auto* p = std::get_if<double>(&it->second)) {
        out = *p;
        return true;
    }
    if (const auto* p = std::get_if<float>(&it->second)) {
        out = static_cast<double>(*p);
        return true;
    }
    return false;
}

bool ShimNgxParameters::getPtr(const char* name, void*& out) const {
    if (!name) {
        return false;
    }
    std::lock_guard lock(mutex_);
    const auto it = values_.find(name);
    if (it == values_.end()) {
        return false;
    }
    if (const auto* p = std::get_if<void*>(&it->second)) {
        out = *p;
        return true;
    }
    return false;
}

void ShimNgxParameters::reset() {
    std::lock_guard lock(mutex_);
    values_.clear();
}

void ShimNgxParameters::vSetVoidPtr(const char* name, void* value) {
    setPtr(name, value);
}
void ShimNgxParameters::vSetD3d12(const char* name, void* value) {
    setPtr(name, value);
}
void ShimNgxParameters::vSetD3d11(const char* name, void* value) {
    setPtr(name, value);
}
void ShimNgxParameters::vSetI(const char* name, int value) {
    setInt(name, normalizedIntValue(name, value));
}
void ShimNgxParameters::vSetUI(const char* name, unsigned int value) {
    setUInt(name, value);
}
void ShimNgxParameters::vSetD(const char* name, double value) {
    setDouble(name, value);
}
void ShimNgxParameters::vSetF(const char* name, float value) {
    setFloat(name, value);
}
void ShimNgxParameters::vSetULL(const char* name, unsigned long long value) {
    setULL(name, value);
}
int ShimNgxParameters::vGetVoidPtr(const char* name, void** out) const {
    return out && getPtr(name, *out) ? kNgxSuccess : kNgxNotFound;
}
int ShimNgxParameters::vGetD3d12(const char* name, void** out) const {
    return out && getPtr(name, *out) ? kNgxSuccess : kNgxNotFound;
}
int ShimNgxParameters::vGetD3d11(const char* name, void** out) const {
    return out && getPtr(name, *out) ? kNgxSuccess : kNgxNotFound;
}
int ShimNgxParameters::vGetI(const char* name, int* out) const {
    return out && getInt(name, *out) ? kNgxSuccess : kNgxNotFound;
}
int ShimNgxParameters::vGetUI(const char* name, unsigned int* out) const {
    return out && getUInt(name, *out) ? kNgxSuccess : kNgxNotFound;
}
int ShimNgxParameters::vGetD(const char* name, double* out) const {
    return out && getDouble(name, *out) ? kNgxSuccess : kNgxNotFound;
}
int ShimNgxParameters::vGetF(const char* name, float* out) const {
    return out && getFloat(name, *out) ? kNgxSuccess : kNgxNotFound;
}
int ShimNgxParameters::vGetULL(const char* name, unsigned long long* out) const {
    return out && getULL(name, *out) ? kNgxSuccess : kNgxNotFound;
}
void ShimNgxParameters::vReset() {
    reset();
}

ShimNgxParameters& ngxParamsFor(void* key) {
    std::lock_guard lock(g_paramsMutex);
    auto& slot = g_paramsMap[key];
    if (!slot) {
        slot = std::make_unique<ShimNgxParameters>();
    }
    return *slot;
}

void* getCapabilityNgxParams(void* optimalSettingsCallback) {
    std::lock_guard lock(g_paramsMutex);
    if (!g_capParamsKey) {
        auto owned = std::make_unique<ShimNgxParameters>();
        g_capParamsKey = owned.get();
        populateCapabilities(*owned, optimalSettingsCallback);
        g_paramsMap.emplace(g_capParamsKey, std::move(owned));
    } else {
        populateCapabilities(*g_paramsMap[g_capParamsKey], optimalSettingsCallback);
    }
    return g_capParamsKey;
}

void* allocateNgxParams(void* optimalSettingsCallback) {
    std::lock_guard lock(g_paramsMutex);
    auto owned = std::make_unique<ShimNgxParameters>();
    void* key = owned.get();
    populateCapabilities(*owned, optimalSettingsCallback);
    g_paramsMap.emplace(key, std::move(owned));
    return key;
}

void destroyNgxParams(void* key) {
    if (!key) {
        return;
    }
    std::lock_guard lock(g_paramsMutex);
    if (key != g_capParamsKey) {
        g_paramsMap.erase(key);
    }
}

void setNgxDlaaForced(bool enabled) {
    g_dlaaForced.store(enabled, std::memory_order_release);
}

bool readNgxResource(const void* ptr, NgxResourceVk& out) {
    if (!ptr) {
        return false;
    }
    __try {
        std::memcpy(&out, ptr, sizeof(out));
        return out.imageViewInfo.image != VK_NULL_HANDLE;
    } __except (accessViolationOnly(GetExceptionCode())) {
        return false;
    }
}

fsr::FsrOptions readFsrEnvOptions(std::wstring& searchDirOut) {
    auto narrow = [](const std::wstring& text) {
        std::string out;
        out.reserve(text.size());
        for (const wchar_t c : text) {
            out.push_back(c < 0x80 ? static_cast<char>(c) : '?');
        }
        return out;
    };
    fsr::FsrOptions opt;
    std::wstring val;
    if (readEnv(L"ETERNALVR_FSR", val)) {
        opt.enabled = fsr::parseSwitch(narrow(val), false);
    }
    if (readEnv(L"ETERNALVR_FSR_MODEL", val)) {
        opt.model = fsr::parseModel(narrow(val)).value_or(fsr::FsrModel::Auto);
    }
    if (readEnv(L"ETERNALVR_FSR_DX12", val)) {
        opt.bridge = fsr::parseBridgeMode(narrow(val));
    }
    if (readEnv(L"ETERNALVR_FSR_SHARPNESS", val)) {
        if (const auto s = fsr::parseSharpness(narrow(val))) {
            opt.sharpening = true;
            opt.sharpness = *s;
        }
    }
    readEnv(L"ETERNALVR_FSR_DIR", searchDirOut);
    return opt;
}

bool queryVkShaderFloat8(const DeviceData& dev) {
    if (!dev.physicalDevice || !dev.instance) {
        return false;
    }
    const auto& ivk = dev.instance->vk;
    if (!ivk.EnumerateDeviceExtensionProperties || !ivk.GetPhysicalDeviceFeatures2) {
        return false;
    }
    std::uint32_t extCount = 0;
    if (ivk.EnumerateDeviceExtensionProperties(dev.physicalDevice, nullptr, &extCount, nullptr) !=
            VK_SUCCESS ||
        extCount == 0) {
        return false;
    }
    std::vector<VkExtensionProperties> exts(extCount);
    if (ivk.EnumerateDeviceExtensionProperties(dev.physicalDevice, nullptr, &extCount, exts.data()) !=
        VK_SUCCESS) {
        return false;
    }
    bool hasExt = false;
    for (std::uint32_t i = 0; i < extCount; ++i) {
        if (std::strcmp(exts[i].extensionName, VK_EXT_SHADER_FLOAT8_EXTENSION_NAME) == 0) {
            hasExt = true;
            break;
        }
    }
    if (!hasExt) {
        return false;
    }
    VkPhysicalDeviceShaderFloat8FeaturesEXT float8{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT8_FEATURES_EXT};
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &float8};
    ivk.GetPhysicalDeviceFeatures2(dev.physicalDevice, &f2);
    return float8.shaderFloat8 != VK_FALSE;
}

bool installNgxParameterHooks(const GameImage& image, std::unordered_set<void*>& hooked) {
    HMODULE exe = GetModuleHandleW(nullptr);
    auto hookExport = [&](const char* name, void* dest, bool required) -> bool {
        auto* target = reinterpret_cast<std::byte*>(GetProcAddress(exe, name));
        if (!target || !image.inText(target)) {
            if (required) {
                EVR_LOG("%s: missing game NGX export %s", kTag, name);
                return false;
            }
            return true;
        }
        if (!hooked.insert(target).second) {
            return true;
        }
        void* ignoredOrig = nullptr;
        std::string error;
        if (!installInlineHook(target, dest, &ignoredOrig, error)) {
            EVR_LOG("%s: hook on %s failed: %s", kTag, name, error.c_str());
            return !required;
        }
        return true;
    };

    return hookExport("NVSDK_NGX_Parameter_SetI", reinterpret_cast<void*>(&setIntHook), true) &&
           hookExport("NVSDK_NGX_Parameter_SetUI", reinterpret_cast<void*>(&setUIntHook), true) &&
           hookExport("NVSDK_NGX_Parameter_SetULL", reinterpret_cast<void*>(&setUllHook), false) &&
           hookExport("NVSDK_NGX_Parameter_SetF", reinterpret_cast<void*>(&setFloatHook), false) &&
           hookExport("NVSDK_NGX_Parameter_SetD", reinterpret_cast<void*>(&setDoubleHook), false) &&
           hookExport("NVSDK_NGX_Parameter_SetVoidPointer", reinterpret_cast<void*>(&setVoidPtrHook), true) &&
           hookExport("NVSDK_NGX_Parameter_GetI", reinterpret_cast<void*>(&getIntHook), true) &&
           hookExport("NVSDK_NGX_Parameter_GetUI", reinterpret_cast<void*>(&getUIntHook), true) &&
           hookExport("NVSDK_NGX_Parameter_GetULL", reinterpret_cast<void*>(&getUllHook), false) &&
           hookExport("NVSDK_NGX_Parameter_GetF", reinterpret_cast<void*>(&getFloatHook), false) &&
           hookExport("NVSDK_NGX_Parameter_GetD", reinterpret_cast<void*>(&getDoubleHook), false) &&
           hookExport("NVSDK_NGX_Parameter_GetVoidPointer", reinterpret_cast<void*>(&getVoidPtrHook), true) &&
           hookExport("NVSDK_NGX_Parameter_Reset", reinterpret_cast<void*>(&resetParamsHook), false);
}

} // namespace evr::vkcore
