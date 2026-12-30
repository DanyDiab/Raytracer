#include <stdexcept>
#include <string>
#include <vulkan/vulkan.h>

#include "../headers/Vulkan/VulkanRenderer.hpp"

VulkanRenderer::VulkanRenderer(VulkanContext& context) : ctx(context){
    createCommandPool();
    createCommandBuffer();
    createSyncObjects();
}

VulkanRenderer::~VulkanRenderer(){
    vkDestroySemaphore(ctx.Ldevice, ctx.imageAvailableSemaphore, nullptr);
    vkDestroySemaphore(ctx.Ldevice, ctx.renderFinishedSemaphore, nullptr);
    vkDestroyFence(ctx.Ldevice, ctx.inFlightFence, nullptr);

    vkDestroyCommandPool(ctx.Ldevice, ctx.commandPool, nullptr);
}

void VulkanRenderer::createCommandPool(){
    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = ctx.queueFamilies.graphicsFamily.value();

    if(vkCreateCommandPool(ctx.Ldevice, &poolInfo, nullptr, &ctx.commandPool) != VK_SUCCESS){
        throw std::runtime_error("failed to create command pool");
    }
}

void VulkanRenderer::createCommandBuffer(){
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = ctx.commandPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;

    if(vkAllocateCommandBuffers(ctx.Ldevice, &allocInfo, &ctx.commandBuffer) != VK_SUCCESS){
        throw std::runtime_error("failed to allocate command buffers");
    }
}

void VulkanRenderer::createSyncObjects(){
    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    // start signaled to run the first frame
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    if(vkCreateSemaphore(ctx.Ldevice, &semaphoreInfo, nullptr, &ctx.imageAvailableSemaphore) != VK_SUCCESS ||
        vkCreateSemaphore(ctx.Ldevice, &semaphoreInfo, nullptr, &ctx.renderFinishedSemaphore) != VK_SUCCESS){
        throw std::runtime_error("failed to create semaphores!");
    }

    if(vkCreateFence(ctx.Ldevice, &fenceInfo, nullptr, &ctx.inFlightFence) != VK_SUCCESS){
        throw std::runtime_error("failed to create fence!");
    }
}

void VulkanRenderer::recordCommandBuffer(
    VkCommandBuffer commandBuffer,
    uint32_t imageIndex,
    VkBuffer pixelBuffer
){
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if(vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS){
        throw std::runtime_error("failed to begin recording command buffer");
    }

    const VkImage swapChainImage = ctx.swapChainInfo.images[imageIndex];
    VkImageMemoryBarrier toTransfer{};
    toTransfer.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    toTransfer.srcAccessMask = 0;
    toTransfer.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    toTransfer.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    toTransfer.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    toTransfer.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toTransfer.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toTransfer.image = swapChainImage;
    toTransfer.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    toTransfer.subresourceRange.baseMipLevel = 0;
    toTransfer.subresourceRange.levelCount = 1;
    toTransfer.subresourceRange.baseArrayLayer = 0;
    toTransfer.subresourceRange.layerCount = 1;

    vkCmdPipelineBarrier(
        commandBuffer,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        0,
        0,
        nullptr,
        0,
        nullptr,
        1,
        &toTransfer
    );

    VkBufferImageCopy copy{};
    copy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.mipLevel = 0;
    copy.imageSubresource.baseArrayLayer = 0;
    copy.imageSubresource.layerCount = 1;
    copy.imageExtent = {
        ctx.swapChainInfo.swapChainExtent.width,
        ctx.swapChainInfo.swapChainExtent.height,
        1
    };
    vkCmdCopyBufferToImage(
        commandBuffer,
        pixelBuffer,
        swapChainImage,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &copy
    );

    VkImageMemoryBarrier toPresent = toTransfer;
    toPresent.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    toPresent.dstAccessMask = 0;
    toPresent.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    toPresent.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    vkCmdPipelineBarrier(
        commandBuffer,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
        0,
        0,
        nullptr,
        0,
        nullptr,
        1,
        &toPresent
    );

    if(vkEndCommandBuffer(commandBuffer) != VK_SUCCESS){
        throw std::runtime_error("failed to record command buffer!");
    }
}

void VulkanRenderer::drawFrame(VkBuffer pixelBuffer, VkSemaphore cudaReadySemaphore){
    vkWaitForFences(ctx.Ldevice, 1, &ctx.inFlightFence, VK_TRUE, UINT64_MAX);
    vkResetFences(ctx.Ldevice, 1, &ctx.inFlightFence);

    uint32_t imageIndex = 0;
    VkResult acquireResult = vkAcquireNextImageKHR(
        ctx.Ldevice,
        ctx.swapChain,
        UINT64_MAX,
        ctx.imageAvailableSemaphore,
        VK_NULL_HANDLE,
        &imageIndex
    );
    if(acquireResult != VK_SUCCESS && acquireResult != VK_SUBOPTIMAL_KHR){
        throw std::runtime_error("failed to acquire swapchain image: " + std::to_string(acquireResult));
    }

    // no flags
    vkResetCommandBuffer(ctx.commandBuffer, 0);

    recordCommandBuffer(ctx.commandBuffer, imageIndex, pixelBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    VkSemaphore waitSemaphores[] = {ctx.imageAvailableSemaphore, cudaReadySemaphore};
    VkPipelineStageFlags waitStages[] = {
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT
    };

    submitInfo.waitSemaphoreCount = mCudaReadyWaited ? 1 : 2;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;

    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &ctx.commandBuffer;

    VkSemaphore signalSemaphores[] = {ctx.renderFinishedSemaphore};
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    if(vkQueueSubmit(ctx.graphicQueue, 1, &submitInfo, ctx.inFlightFence) != VK_SUCCESS){
        throw std::runtime_error("failed to submit draw command buffer!");
    }
    mCudaReadyWaited = true;

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;

    VkSwapchainKHR swapChains[] = {ctx.swapChain};
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapChains;
    presentInfo.pImageIndices = &imageIndex;

    vkQueuePresentKHR(ctx.presentQueue, &presentInfo);
}
