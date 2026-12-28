#pragma once

#include <vulkan/vulkan.h>

#include "VulkanContext.hpp"

class VulkanExternalSemaphore{
    public:
        explicit VulkanExternalSemaphore(VulkanContext& context);
        ~VulkanExternalSemaphore();

        VulkanExternalSemaphore(const VulkanExternalSemaphore&) = delete;
        VulkanExternalSemaphore& operator=(const VulkanExternalSemaphore&) = delete;

        VkSemaphore semaphore() const { return mSemaphore; }
        int exportedSemaphoreFd() const { return mExportedSemaphoreFd; }

    private:
        VulkanContext& ctx;
        VkSemaphore mSemaphore = VK_NULL_HANDLE;
        int mExportedSemaphoreFd = -1;

        void createSemaphore();
        void destroyResources();
};
