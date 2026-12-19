#include "mew/vulkan/Swapchain.h"

#include <algorithm>
#include <stdexcept>

Swapchain::Swapchain()
    : _surface(VK_NULL_HANDLE)
    , _format(vk::Format::eUndefined)
    , _extent{0, 0} {}

Swapchain::~Swapchain() {
    cleanup();
}

void Swapchain::init(vk::Device device, vk::PhysicalDevice physicalDevice, VkSurfaceKHR surface, i32 width, i32 height) {
    _device = device;
    _physicalDevice = physicalDevice;
    _surface = surface;
    create(width, height, nullptr);
}

void Swapchain::recreate(i32 width, i32 height) {
    destroyImageViews();
    _images.clear();

    vk::SwapchainKHR oldSwapchain = _swapchain;
    create(width, height, oldSwapchain);

    if (oldSwapchain) {
        _device.destroySwapchainKHR(oldSwapchain);
    }
}

void Swapchain::create(i32 width, i32 height, vk::SwapchainKHR oldSwapchain) {
    auto capabilities = _physicalDevice.getSurfaceCapabilitiesKHR(_surface);
    auto formats = _physicalDevice.getSurfaceFormatsKHR(_surface);
    auto presentModes = _physicalDevice.getSurfacePresentModesKHR(_surface);

    if (formats.empty() || presentModes.empty()) {
        throw std::runtime_error("no suitable surface formats or present modes");
    }

    vk::SurfaceFormatKHR surfaceFormat = formats[0];
    for (const auto& availableFormat : formats) {
        if (availableFormat.format == vk::Format::eB8G8R8A8Unorm && availableFormat.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear) {
            surfaceFormat = availableFormat;
            break;
        }
    }

    vk::PresentModeKHR presentMode = vk::PresentModeKHR::eFifo;

    vk::Extent2D extent;
    if (capabilities.currentExtent.width != UINT32_MAX) {
        extent = capabilities.currentExtent;
    } else {
        extent = vk::Extent2D{static_cast<u32>(width), static_cast<u32>(height)};
        extent.width = std::clamp(extent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        extent.height = std::clamp(extent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    }

    u32 imageCount = capabilities.minImageCount;
    if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount) {
        imageCount = capabilities.maxImageCount;
    }

    vk::SwapchainCreateInfoKHR createInfo;
    createInfo.surface = _surface;
    createInfo.minImageCount = imageCount;
    createInfo.imageFormat = surfaceFormat.format;
    createInfo.imageColorSpace = surfaceFormat.colorSpace;
    createInfo.imageExtent = extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage = vk::ImageUsageFlagBits::eColorAttachment;
    createInfo.imageSharingMode = vk::SharingMode::eExclusive;
    createInfo.preTransform = capabilities.currentTransform;
    createInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
    createInfo.presentMode = presentMode;
    createInfo.clipped = VK_TRUE;
    createInfo.oldSwapchain = oldSwapchain;

    _swapchain = _device.createSwapchainKHR(createInfo);
    _format = surfaceFormat.format;
    _extent = extent;

    _images = _device.getSwapchainImagesKHR(_swapchain);
    _imageViews.resize(_images.size());
    for (size_t i = 0; i < _images.size(); ++i) {
        vk::ImageViewCreateInfo viewCreateInfo;
        viewCreateInfo.image = _images[i];
        viewCreateInfo.viewType = vk::ImageViewType::e2D;
        viewCreateInfo.format = _format;
        viewCreateInfo.components = vk::ComponentMapping{
            vk::ComponentSwizzle::eR,
            vk::ComponentSwizzle::eG,
            vk::ComponentSwizzle::eB,
            vk::ComponentSwizzle::eA,
        };
        viewCreateInfo.subresourceRange = vk::ImageSubresourceRange{
            vk::ImageAspectFlagBits::eColor,
            0,
            1,
            0,
            1,
        };
        _imageViews[i] = _device.createImageView(viewCreateInfo);
    }
}

void Swapchain::cleanup() {
    destroyImageViews();
    _images.clear();

    if (_swapchain) {
        _device.destroySwapchainKHR(_swapchain);
        _swapchain = nullptr;
    }

    _device = nullptr;
    _physicalDevice = nullptr;
    _surface = VK_NULL_HANDLE;
    _format = vk::Format::eUndefined;
    _extent = vk::Extent2D{0, 0};
}

void Swapchain::destroyImageViews() {
    for (auto& imageView : _imageViews) {
        if (imageView) {
            _device.destroyImageView(imageView);
        }
    }
    _imageViews.clear();
}

vk::SwapchainKHR Swapchain::handle() const {
    return _swapchain;
}

vk::Extent2D Swapchain::extent() const {
    return _extent;
}

vk::Format Swapchain::format() const {
    return _format;
}

const std::vector<vk::Image>& Swapchain::images() const {
    return _images;
}

const std::vector<vk::ImageView>& Swapchain::imageViews() const {
    return _imageViews;
}
