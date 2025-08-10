#ifndef I2C_AMD_GPU_H
#define I2C_AMD_GPU_H

#include "i2c_smbus.h"

#include <cstring>

inline constexpr const char * RECOGNIZED_I2C_BUS_NAMES[] = {
    // Windows i2c bus
    "AMD ADL",
    // Linux i2c bus name since kernel 6.15
    "AMDGPU DM i2c OEM bus",
    // Linux i2c bus name since kernel 6.15 - older GPUs
    "AMDGPU i2c bit bus OEM 0x97",
    nullptr
};

inline bool is_amd_gpu_i2c_bus(const i2c_smbus_interface *bus)
{
    const char *name;
    size_t idx = 0;
    while ((name = RECOGNIZED_I2C_BUS_NAMES[idx++]) != nullptr) {
        if (std::strcmp(name, bus->device_name) == 0) return true;
    }

    return false;
}

#endif // I2C_AMD_GPU_H
