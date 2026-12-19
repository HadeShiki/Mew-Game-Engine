#pragma once

#include "mew/core/Types.h"

#include <vulkan/vulkan.hpp>

class VkContext {
public:
    VkContext();
    ~VkContext();

    VkContext(const VkContext&) = delete;
    VkContext& operator=(const VkContext&) = delete;

    void init(vk::PhysicalDevice physicalDevice, vk::Device device, vk::Queue graphicsQueue, u32 graphicsQueueFamily);
    void cleanup();

    vk::PhysicalDevice physicalDevice() const;
    vk::Device device() const;
    vk::Queue graphicsQueue() const;
    u32 graphicsQueueFamily() const;

private:
    vk::PhysicalDevice _physicalDevice;
    vk::Device _device;
    vk::Queue _graphicsQueue;
    u32 _graphicsQueueFamily;
};
