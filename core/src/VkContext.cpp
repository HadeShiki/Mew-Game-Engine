#include "mew/vulkan/VkContext.h"

#include <utility>

VkContext::VkContext()
    : _graphicsQueueFamily(~0u) {}

VkContext::~VkContext() {
    // RAII handles destruction automatically.
}

void VkContext::init(vk::PhysicalDevice physicalDevice, vk::Device device, vk::Queue graphicsQueue, u32 graphicsQueueFamily) {
    _physicalDevice = std::move(physicalDevice);
    _device = std::move(device);
    _graphicsQueue = std::move(graphicsQueue);
    _graphicsQueueFamily = graphicsQueueFamily;
}

void VkContext::cleanup() {
    _device = nullptr;
    _physicalDevice = nullptr;
    _graphicsQueue = nullptr;
    _graphicsQueueFamily = ~0u;
}

vk::PhysicalDevice VkContext::physicalDevice() const {
    return _physicalDevice;
}

vk::Device VkContext::device() const {
    return _device;
}

vk::Queue VkContext::graphicsQueue() const {
    return _graphicsQueue;
}

u32 VkContext::graphicsQueueFamily() const {
    return _graphicsQueueFamily;
}
