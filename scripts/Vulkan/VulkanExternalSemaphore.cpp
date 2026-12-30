#include <stdexcept>
#include <string>
#include <vulkan/vulkan.h>

#if !defined(__linux__)
    #error "CUDA/Vulkan external interop is supported on Linux only"
#endif
#include <unistd.h>

#include "../headers/Vulkan/VulkanExternalSemaphore.hpp"

namespace {

constexpr VkExternalSemaphoreHandleTypeFlagBits externalSemaphoreHandleType =
    VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_FD_BIT;

}

VulkanExternalSemaphore::VulkanExternalSemaphore(VulkanContext& context) : ctx(context){
    try{
        createSemaphore();
    }
    catch(...){
        destroyResources();
        throw;
    }
}

VulkanExternalSemaphore::~VulkanExternalSemaphore(){
    destroyResources();
}

void VulkanExternalSemaphore::createSemaphore(){
    VkPhysicalDeviceExternalSemaphoreInfoKHR externalSemaphoreInfo{};
    externalSemaphoreInfo.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_SEMAPHORE_INFO_KHR;
    externalSemaphoreInfo.handleType = externalSemaphoreHandleType;

    VkExternalSemaphorePropertiesKHR externalSemaphoreProperties{};
    externalSemaphoreProperties.sType = VK_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_PROPERTIES_KHR;
    auto getExternalSemaphoreProperties = reinterpret_cast<PFN_vkGetPhysicalDeviceExternalSemaphorePropertiesKHR>(
        vkGetInstanceProcAddr(ctx.instance, "vkGetPhysicalDeviceExternalSemaphorePropertiesKHR")
    );
    if(getExternalSemaphoreProperties == nullptr){
        throw std::runtime_error("vkGetPhysicalDeviceExternalSemaphorePropertiesKHR is unavailable");
    }
    getExternalSemaphoreProperties(ctx.Pdevice, &externalSemaphoreInfo, &externalSemaphoreProperties);

    const VkExternalSemaphoreFeatureFlags supportedFeatures =
        externalSemaphoreProperties.externalSemaphoreFeatures;
    if((supportedFeatures & VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT) == 0 ||
       (externalSemaphoreProperties.compatibleHandleTypes & externalSemaphoreHandleType) == 0){
        throw std::runtime_error("the selected GPU cannot export an OPAQUE_FD semaphore");
    }

    VkExportSemaphoreCreateInfoKHR exportInfo{};
    exportInfo.sType = VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO_KHR;
    exportInfo.handleTypes = externalSemaphoreHandleType;

    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    semaphoreInfo.pNext = &exportInfo;

    VkResult result = vkCreateSemaphore(ctx.Ldevice, &semaphoreInfo, nullptr, &mSemaphore);
    if(result != VK_SUCCESS){
        throw std::runtime_error("failed to create external CUDA-ready semaphore: " + std::to_string(result));
    }

    VkSemaphoreGetFdInfoKHR fdInfo{};
    fdInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_GET_FD_INFO_KHR;
    fdInfo.semaphore = mSemaphore;
    fdInfo.handleType = externalSemaphoreHandleType;

    auto getSemaphoreFd = reinterpret_cast<PFN_vkGetSemaphoreFdKHR>(
        vkGetDeviceProcAddr(ctx.Ldevice, "vkGetSemaphoreFdKHR")
    );
    if(getSemaphoreFd == nullptr){
        throw std::runtime_error("vkGetSemaphoreFdKHR is unavailable");
    }

    result = getSemaphoreFd(ctx.Ldevice, &fdInfo, &mExportedSemaphoreFd);
    if(result != VK_SUCCESS){
        mExportedSemaphoreFd = -1;
        throw std::runtime_error("failed to export external CUDA-ready semaphore: " + std::to_string(result));
    }
}

int VulkanExternalSemaphore::releaseExportedSemaphoreFd(){
    const int fd = mExportedSemaphoreFd;
    mExportedSemaphoreFd = -1;
    return fd;
}

void VulkanExternalSemaphore::destroyResources(){
    if(mExportedSemaphoreFd >= 0){
        close(mExportedSemaphoreFd);
        mExportedSemaphoreFd = -1;
    }
    if(mSemaphore != VK_NULL_HANDLE){
        vkDestroySemaphore(ctx.Ldevice, mSemaphore, nullptr);
        mSemaphore = VK_NULL_HANDLE;
    }
}
