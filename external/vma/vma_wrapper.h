#pragma once

#include <vk_mem_alloc.h>
#include <vulkan/vulkan.hpp>
#include <stdexcept>

class VmaManager {
public:
    VmaManager() = default;
    ~VmaManager();

    VmaManager(const VmaManager&) = delete;
    VmaManager& operator=(const VmaManager&) = delete;
    VmaManager(VmaManager&&) = delete;
    VmaManager& operator=(VmaManager&&) = delete;

    void init(VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device);
    void shutdown();

    VmaAllocator handle() const { return _allocator; }
    bool initialized() const { return _initialized; }

    struct BufferAlloc {
        VkBuffer buffer = VK_NULL_HANDLE;
        VmaAllocation allocation = VK_NULL_HANDLE;
        VmaAllocationInfo info{};
    };

    BufferAlloc createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage);
    void destroyBuffer(VkBuffer buffer, VmaAllocation allocation);

    struct ImageAlloc {
        VkImage image = VK_NULL_HANDLE;
        VmaAllocation allocation = VK_NULL_HANDLE;
        VmaAllocationInfo info{};
    };

    ImageAlloc createImage(const VkImageCreateInfo& imageInfo, VmaMemoryUsage memoryUsage);
    void destroyImage(VkImage image, VmaAllocation allocation);

    void* mapMemory(VmaAllocation allocation);
    void unmapMemory(VmaAllocation allocation);
    void flushAllocation(VmaAllocation allocation, VkDeviceSize offset = 0, VkDeviceSize size = VK_WHOLE_SIZE);

private:
    VmaAllocator _allocator = VK_NULL_HANDLE;
    bool _initialized = false;
};
