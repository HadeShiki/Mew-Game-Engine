#include "mew/vulkan/CommandPool.h"

CommandPool::CommandPool() {}

CommandPool::~CommandPool() {
    cleanup();
}

void CommandPool::init(vk::Device device, u32 queueFamilyIndex) {
    _device = std::move(device);
    vk::CommandPoolCreateInfo createInfo;
    createInfo.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
    createInfo.queueFamilyIndex = queueFamilyIndex;
    _pool = _device.createCommandPool(createInfo);
}

void CommandPool::cleanup() {
    if (_pool) {
        _device.destroyCommandPool(_pool);
        _pool = nullptr;
    }
    _device = nullptr;
}

vk::CommandPool CommandPool::handle() const {
    return _pool;
}
