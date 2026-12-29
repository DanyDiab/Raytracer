#include <limits>
#include <stdexcept>
#include <string>
#include <glm/ext/vector_uint4_sized.hpp>
#include <vulkan/vulkan.h>
#if !defined(__linux__)
    #error "CUDA/Vulkan external interop is supported on Linux only"
#endif
#include <unistd.h>

#include "../headers/Vulkan/VulkanExternalBuffer.hpp"

namespace {

static_assert(sizeof(glm::u8vec4) == 4);

constexpr VkBufferUsageFlags sharedBufferUsage =
    VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;

constexpr VkExternalMemoryHandleTypeFlagBits externalMemoryHandleType =
    VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;

uint32_t findMemoryType(
    VkPhysicalDevice physicalDevice,
    uint32_t typeFilter,
    VkMemoryPropertyFlags requiredProperties
){
    VkPhysicalDeviceMemoryProperties memoryProperties{};
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);

    for(uint32_t i = 0; i < memoryProperties.memoryTypeCount; ++i){
        if((typeFilter & (1u << i)) != 0 &&
           (memoryProperties.memoryTypes[i].propertyFlags & requiredProperties) == requiredProperties){
            return i;
        }
    }

    throw std::runtime_error("no compatible device-local memory type for the external buffer");
}

}

VulkanExternalBuffer::VulkanExternalBuffer(VulkanContext& context) : ctx(context){
    try{
        createBuffer();
    }
    catch(...){
        destroyResources();
        throw;
    }
}

VulkanExternalBuffer::~VulkanExternalBuffer(){
    destroyResources();
}

void VulkanExternalBuffer::createBuffer(){
    const VkDeviceSize pixelCount =
        static_cast<VkDeviceSize>(ctx.renderExtent.width) * ctx.renderExtent.height;
    if(pixelCount == 0 || pixelCount > std::numeric_limits<VkDeviceSize>::max() / sizeof(glm::u8vec4)){
        throw std::runtime_error("invalid render extent for the external pixel buffer");
    }
    mSize = pixelCount * sizeof(glm::u8vec4);

    VkPhysicalDeviceExternalBufferInfoKHR externalBufferInfo{};
    externalBufferInfo.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_BUFFER_INFO_KHR;
    externalBufferInfo.usage = sharedBufferUsage;
    externalBufferInfo.handleType = externalMemoryHandleType;

    VkExternalBufferPropertiesKHR externalBufferProperties{};
    externalBufferProperties.sType = VK_STRUCTURE_TYPE_EXTERNAL_BUFFER_PROPERTIES_KHR;
    auto getExternalBufferProperties = reinterpret_cast<PFN_vkGetPhysicalDeviceExternalBufferPropertiesKHR>(
        vkGetInstanceProcAddr(ctx.instance, "vkGetPhysicalDeviceExternalBufferPropertiesKHR")
    );
    if(getExternalBufferProperties == nullptr){
        throw std::runtime_error("vkGetPhysicalDeviceExternalBufferPropertiesKHR is unavailable");
    }
    getExternalBufferProperties(ctx.Pdevice, &externalBufferInfo, &externalBufferProperties);
    if((externalBufferProperties.externalMemoryProperties.externalMemoryFeatures &
        VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT) == 0){
        throw std::runtime_error("the selected GPU cannot export memory for the shared buffer");
    }

    VkExternalMemoryBufferCreateInfoKHR externalCreateInfo{};
    externalCreateInfo.sType = VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO_KHR;
    externalCreateInfo.handleTypes = externalMemoryHandleType;

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.pNext = &externalCreateInfo;
    bufferInfo.size = mSize;
    bufferInfo.usage = sharedBufferUsage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkResult result = vkCreateBuffer(ctx.Ldevice, &bufferInfo, nullptr, &mBuffer);
    if(result != VK_SUCCESS){
        throw std::runtime_error("failed to create external pixel buffer: " + std::to_string(result));
    }

    VkMemoryRequirements memoryRequirements{};
    vkGetBufferMemoryRequirements(ctx.Ldevice, mBuffer, &memoryRequirements);

    VkMemoryDedicatedAllocateInfoKHR dedicatedInfo{};
    dedicatedInfo.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO_KHR;
    dedicatedInfo.buffer = mBuffer;

    VkExportMemoryAllocateInfoKHR exportInfo{};
    exportInfo.sType = VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO_KHR;
    exportInfo.pNext = &dedicatedInfo;
    exportInfo.handleTypes = externalMemoryHandleType;

    VkMemoryAllocateInfo allocationInfo{};
    allocationInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocationInfo.pNext = &exportInfo;
    allocationInfo.allocationSize = memoryRequirements.size;
    mAllocationSize = memoryRequirements.size;
    allocationInfo.memoryTypeIndex = findMemoryType(
        ctx.Pdevice,
        memoryRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );

    result = vkAllocateMemory(ctx.Ldevice, &allocationInfo, nullptr, &mMemory);
    if(result != VK_SUCCESS){
        throw std::runtime_error("failed to allocate external pixel buffer memory: " + std::to_string(result));
    }

    result = vkBindBufferMemory(ctx.Ldevice, mBuffer, mMemory, 0);
    if(result != VK_SUCCESS){
        throw std::runtime_error("failed to bind external pixel buffer memory: " + std::to_string(result));
    }

    VkMemoryGetFdInfoKHR handleInfo{};
    handleInfo.sType = VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR;
    handleInfo.memory = mMemory;
    handleInfo.handleType = externalMemoryHandleType;

    auto getMemoryHandle = reinterpret_cast<PFN_vkGetMemoryFdKHR>(
        vkGetDeviceProcAddr(ctx.Ldevice, "vkGetMemoryFdKHR")
    );
    if(getMemoryHandle == nullptr){
        throw std::runtime_error("vkGetMemoryFdKHR is unavailable");
    }
    int fd = -1;
    result = getMemoryHandle(ctx.Ldevice, &handleInfo, &fd);
    if(result != VK_SUCCESS){
        throw std::runtime_error("failed to export external pixel buffer memory: " + std::to_string(result));
    }
    mExportedMemoryFd = fd;
}

int VulkanExternalBuffer::releaseExportedMemoryFd(){
    const int fd = mExportedMemoryFd;
    mExportedMemoryFd = -1;
    return fd;
}

void VulkanExternalBuffer::destroyResources(){
    if(mExportedMemoryFd >= 0){
        close(mExportedMemoryFd);
        mExportedMemoryFd = -1;
    }

    if(mBuffer != VK_NULL_HANDLE){
        vkDestroyBuffer(ctx.Ldevice, mBuffer, nullptr);
        mBuffer = VK_NULL_HANDLE;
    }
    if(mMemory != VK_NULL_HANDLE){
        vkFreeMemory(ctx.Ldevice, mMemory, nullptr);
        mMemory = VK_NULL_HANDLE;
    }
}
