#pragma once

#include "mew/core/Types.h"

#include <vulkan/vulkan.hpp>
#include <vector>

class Swapchain {
public:
    Swapchain();
    ~Swapchain();

    Swapchain(const Swapchain&) = delete;
    Swapchain& operator=(const Swapchain&) = delete;

    void init(vk::Device device, vk::PhysicalDevice physicalDevice, VkSurfaceKHR surface, i32 width, i32 height, vk::SwapchainKHR oldSwapchain = nullptr);
    void cleanup();

    vk::SwapchainKHR handle() const;
    vk::Extent2D extent() const;
    vk::Format format() const;
    const std::vector<vk::Image>& images() const;
    const std::vector<vk::ImageView>& imageViews() const;

private:
    vk::Device _device;
    vk::SwapchainKHR _swapchain;
    vk::Format _format;
    vk::Extent2D _extent;
    std::vector<vk::Image> _images;
    std::vector<vk::ImageView> _imageViews;
};
