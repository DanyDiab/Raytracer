#pragma once

#include <cstdint>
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
        std::intptr_t exportedMemoryHandle() const { return mExportedMemoryHandle; }
        VkDeviceSize size() const { return mSize; }

    private:
        VulkanContext& ctx;
        VkBuffer mBuffer = VK_NULL_HANDLE;
        VkDeviceMemory mMemory = VK_NULL_HANDLE;
        VkDeviceSize mSize = 0;
#if defined(_WIN32)
        std::intptr_t mExportedMemoryHandle = 0;
#else
        std::intptr_t mExportedMemoryHandle = -1;
#endif

        void createBuffer();
        void destroyResources();
};
