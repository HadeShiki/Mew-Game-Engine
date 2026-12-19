#pragma once

#include "mew/core/Types.h"

#include <vulkan/vulkan.hpp>

class CommandPool {
public:
    CommandPool();
    ~CommandPool();

    CommandPool(const CommandPool&) = delete;
    CommandPool& operator=(const CommandPool&) = delete;

    void init(vk::Device device, u32 queueFamilyIndex);
    void cleanup();

    vk::CommandPool handle() const;

private:
    vk::Device _device;
    vk::CommandPool _pool;
};
