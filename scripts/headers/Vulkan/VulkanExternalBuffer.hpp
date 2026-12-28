#pragma once

#include <vulkan/vulkan.h>

#include "VulkanContext.hpp"

class VulkanExternalBuffer{
    public:
        explicit VulkanExternalBuffer(VulkanContext& context);
        ~VulkanExternalBuffer();

        VulkanExternalBuffer(const VulkanExternalBuffer&) = delete;
        VulkanExternalBuffer& operator=(const VulkanExternalBuffer&) = delete;

        VkBuffer buffer() const { return mBuffer; }
        VkDeviceMemory memory() const { return mMemory; }
        int exportedMemoryFd() const { return mExportedMemoryFd; }
        VkDeviceSize size() const { return mSize; }

    private:
        VulkanContext& ctx;
        VkBuffer mBuffer = VK_NULL_HANDLE;
        VkDeviceMemory mMemory = VK_NULL_HANDLE;
        VkDeviceSize mSize = 0;
        int mExportedMemoryFd = -1;

        void createBuffer();
        void destroyResources();
};
