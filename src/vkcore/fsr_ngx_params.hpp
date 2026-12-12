#pragma once

// Thread-safe parameter map and NGX parameter export hooks for the NGX-to-FSR4 shim.

#include "features/fsr/fsr_config.hpp"

#include <vulkan/vulkan.h>

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <variant>

namespace evr::vkcore {

struct DeviceData;
struct GameImage;

// Matches NVSDK_NGX_Parameter's MSVC x64 vtable layout (+0x00..+0x80) verified in DOOMEternalx64vk.exe.
// Non-virtual destructor keeps slot 0 at +0x00 (SetVoidPointer); instances are owned as ShimNgxParameters.
struct NgxParameterVtableBase {
    virtual void vSetVoidPtr(const char* name, void* value) = 0;
    virtual void vSetD3d12(const char* name, void* value) = 0;
    virtual void vSetD3d11(const char* name, void* value) = 0;
    virtual void vSetI(const char* name, int value) = 0;
    virtual void vSetUI(const char* name, unsigned int value) = 0;
    virtual void vSetD(const char* name, double value) = 0;
    virtual void vSetF(const char* name, float value) = 0;
    virtual void vSetULL(const char* name, unsigned long long value) = 0;
    virtual int vGetVoidPtr(const char* name, void** out) const = 0;
    virtual int vGetD3d12(const char* name, void** out) const = 0;
    virtual int vGetD3d11(const char* name, void** out) const = 0;
    virtual int vGetI(const char* name, int* out) const = 0;
    virtual int vGetUI(const char* name, unsigned int* out) const = 0;
    virtual int vGetD(const char* name, double* out) const = 0;
    virtual int vGetF(const char* name, float* out) const = 0;
    virtual int vGetULL(const char* name, unsigned long long* out) const = 0;
    virtual void vReset() = 0;

protected:
    ~NgxParameterVtableBase() = default;
};

class ShimNgxParameters final : public NgxParameterVtableBase {
public:
    using Value = std::variant<std::int32_t, std::uint32_t, std::uint64_t, float, double, void*>;

    void vSetVoidPtr(const char* name, void* value) override;
    void vSetD3d12(const char* name, void* value) override;
    void vSetD3d11(const char* name, void* value) override;
    void vSetI(const char* name, int value) override;
    void vSetUI(const char* name, unsigned int value) override;
    void vSetD(const char* name, double value) override;
    void vSetF(const char* name, float value) override;
    void vSetULL(const char* name, unsigned long long value) override;
    int vGetVoidPtr(const char* name, void** out) const override;
    int vGetD3d12(const char* name, void** out) const override;
    int vGetD3d11(const char* name, void** out) const override;
    int vGetI(const char* name, int* out) const override;
    int vGetUI(const char* name, unsigned int* out) const override;
    int vGetD(const char* name, double* out) const override;
    int vGetF(const char* name, float* out) const override;
    int vGetULL(const char* name, unsigned long long* out) const override;
    void vReset() override;

    void setInt(const char* name, int value);
    void setUInt(const char* name, unsigned int value);
    void setULL(const char* name, unsigned long long value);
    void setFloat(const char* name, float value);
    void setDouble(const char* name, double value);
    void setPtr(const char* name, void* value);

    bool getInt(const char* name, int& out) const;
    bool getUInt(const char* name, unsigned int& out) const;
    bool getULL(const char* name, unsigned long long& out) const;
    bool getFloat(const char* name, float& out) const;
    bool getDouble(const char* name, double& out) const;
    bool getPtr(const char* name, void*& out) const;

    void reset();

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, Value> values_;
};

ShimNgxParameters& ngxParamsFor(void* key);
void* getCapabilityNgxParams(void* optimalSettingsCallback);
void* allocateNgxParams(void* optimalSettingsCallback);
void destroyNgxParams(void* key);
void setNgxDlaaForced(bool enabled);

struct NgxImageViewInfoVk {
    VkImageView imageView;
    VkImage image;
    VkImageSubresourceRange subresourceRange;
    VkFormat format;
    unsigned int width;
    unsigned int height;
};

struct NgxResourceVk {
    NgxImageViewInfoVk imageViewInfo;
    int type;
    bool readWrite;
};

bool readNgxResource(const void* ptr, NgxResourceVk& out);
fsr::FsrOptions readFsrEnvOptions(std::wstring& searchDirOut);
// Queries VK_EXT_shader_float8 support using the layer's unwrapped physical device handle.
bool queryVkShaderFloat8(const DeviceData& dev);

// Hooks all NVSDK_NGX_Parameter_* exports in the game executable.
bool installNgxParameterHooks(const GameImage& image, std::unordered_set<void*>& hooked);

} // namespace evr::vkcore
