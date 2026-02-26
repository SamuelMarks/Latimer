/*
 * vk.c — the transcribed Vulkan types against the Khronos ones.
 *
 * Built twice, once over lt_vk.h and once over vulkan_core.h, and the two
 * outputs are diffed.
 *
 * (c) 2026 Zane Hambly.
 */

#ifdef LT_VKREF
#include <vulkan/vulkan_core.h>
#define BDAOFF offsetof(VkPhysicalDeviceVulkan12Features, bufferDeviceAddress)
#else
#include "lt_vk.h"
#define BDAOFF (offsetof(VkPhysicalDeviceVulkan12Features, feat) \
                + 4u * LT_V12_BDA)
#endif

#include <stdio.h>
#include <stddef.h>

#define SZ(t)    printf("size %-34s %u\n", #t, (unsigned)sizeof(t))
#define OF(t, f) printf("off  %-34s %-22s %u\n", #t, #f, \
                        (unsigned)offsetof(t, f))

int main(void);

int main(void)
{
    SZ(VkApplicationInfo);
    SZ(VkInstanceCreateInfo);
    SZ(VkPhysicalDeviceProperties);
    OF(VkPhysicalDeviceProperties, deviceName);
    OF(VkPhysicalDeviceProperties, pipelineCacheUUID);
    OF(VkPhysicalDeviceProperties, limits);
    SZ(VkQueueFamilyProperties);
    SZ(VkPhysicalDeviceProperties2);
    OF(VkPhysicalDeviceProperties2, properties);
    SZ(VkPhysicalDeviceSubgroupProperties);
    OF(VkPhysicalDeviceSubgroupProperties, subgroupSize);
    OF(VkPhysicalDeviceSubgroupProperties, supportedOperations);
    SZ(VkPhysicalDeviceFeatures2);
    SZ(VkPhysicalDeviceVulkan12Features);
    printf("off  %-34s %-22s %u\n", "VkPhysicalDeviceVulkan12Features",
           "bufferDeviceAddress", (unsigned)BDAOFF);
    SZ(VkPhysicalDeviceMemoryProperties);
    OF(VkPhysicalDeviceMemoryProperties, memoryHeapCount);
    SZ(VkDeviceQueueCreateInfo);
    SZ(VkDeviceCreateInfo);
    OF(VkDeviceCreateInfo, pEnabledFeatures);
    SZ(VkBufferCreateInfo);
    OF(VkBufferCreateInfo, usage);
    SZ(VkMemoryRequirements);
    SZ(VkMemoryAllocateInfo);
    SZ(VkMemoryAllocateFlagsInfo);
    SZ(VkBufferDeviceAddressInfo);
    SZ(VkDescriptorSetLayoutBinding);
    SZ(VkDescriptorSetLayoutCreateInfo);
    SZ(VkDescriptorPoolSize);
    SZ(VkDescriptorPoolCreateInfo);
    SZ(VkDescriptorSetAllocateInfo);
    SZ(VkDescriptorBufferInfo);
    SZ(VkWriteDescriptorSet);
    OF(VkWriteDescriptorSet, pBufferInfo);
    SZ(VkShaderModuleCreateInfo);
    OF(VkShaderModuleCreateInfo, pCode);
    SZ(VkPipelineLayoutCreateInfo);
    SZ(VkPipelineShaderStageCreateInfo);
    SZ(VkComputePipelineCreateInfo);
    OF(VkComputePipelineCreateInfo, layout);
    SZ(VkCommandPoolCreateInfo);
    SZ(VkCommandBufferAllocateInfo);
    SZ(VkCommandBufferBeginInfo);
    SZ(VkSubmitInfo);
    OF(VkSubmitInfo, pCommandBuffers);
    SZ(VkFenceCreateInfo);
    return 0;
}
