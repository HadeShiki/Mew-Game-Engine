#include "vma_wrapper.h"

#pragma warning(push)
#pragma warning(disable: 4100 4189 4324)
#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>
#pragma warning(pop)

VmaManager::~VmaManager() {
    shutdown();
}

void VmaManager::init(VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device) {
    if (_initialized) {
        return;
    }

    VmaAllocatorCreateInfo createInfo{};
    createInfo.physicalDevice = physicalDevice;
    createInfo.device = device;
    createInfo.instance = instance;

    if (vmaCreateAllocator(&createInfo, &_allocator) != VK_SUCCESS) {
        throw std::runtime_error("failed to create VMA allocator");
    }

    _initialized = true;
}

void VmaManager::shutdown() {
    if (!_initialized) {
        return;
    }
    vmaDestroyAllocator(_allocator);
    _allocator = VK_NULL_HANDLE;
    _initialized = false;
}

VmaManager::BufferAlloc VmaManager::createBuffer(
    VkDeviceSize size,
    VkBufferUsageFlags usage,
    VmaMemoryUsage memoryUsage
) {
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = memoryUsage;

    BufferAlloc alloc;
    if (vmaCreateBuffer(_allocator, &bufferInfo, &allocInfo,
                        &alloc.buffer, &alloc.allocation, &alloc.info) != VK_SUCCESS) {
        throw std::runtime_error("failed to create VMA buffer");
    }
    return alloc;
}

void VmaManager::destroyBuffer(VkBuffer buffer, VmaAllocation allocation) {
    if (buffer != VK_NULL_HANDLE) {
        vmaDestroyBuffer(_allocator, buffer, allocation);
    }
}

VmaManager::ImageAlloc VmaManager::createImage(
    const VkImageCreateInfo& imageInfo,
    VmaMemoryUsage memoryUsage
) {
    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = memoryUsage;

    ImageAlloc alloc;
    if (vmaCreateImage(_allocator, &imageInfo, &allocInfo,
                       &alloc.image, &alloc.allocation, &alloc.info) != VK_SUCCESS) {
        throw std::runtime_error("failed to create VMA image");
    }
    return alloc;
}

void VmaManager::destroyImage(VkImage image, VmaAllocation allocation) {
    if (image != VK_NULL_HANDLE) {
        vmaDestroyImage(_allocator, image, allocation);
    }
}

void* VmaManager::mapMemory(VmaAllocation allocation) {
    void* data = nullptr;
    if (vmaMapMemory(_allocator, allocation, &data) != VK_SUCCESS) {
        throw std::runtime_error("failed to map VMA memory");
    }
    return data;
}

void VmaManager::unmapMemory(VmaAllocation allocation) {
    vmaUnmapMemory(_allocator, allocation);
}

void VmaManager::flushAllocation(VmaAllocation allocation, VkDeviceSize offset, VkDeviceSize size) {
    vmaFlushAllocation(_allocator, allocation, offset, size);
}
