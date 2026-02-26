/*
 * lt_vk.h — Vulkan compute runtime for the SPIR-V back end.
 *
 * Types and constants follow vulkan_core.h from Khronos Vulkan-Headers,
 * cut down to what a compute dispatch needs. The loader is opened by name
 * at run time, so there is no import library and no SDK to build against.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_VK_H
#define LT_VK_H

#include "lt.h"
#include "lt_lnch.h"
#include "lt_spv.h"

/* ---- Ceilings ---- */

#define LT_MAX_VBUF   8u
#define LT_MAX_VPHYS  8u
#define LT_MAX_VQF    16u
#define LT_MAX_VMEM   (32u * 1024u * 1024u)
#define LT_VALIGN     256u
#define LT_VWAIT      5000000000ull

/* ---- Runtime types ---- */

#if defined(_WIN32) && !defined(_WIN64)
#define LT_VKC __stdcall
#else
#define LT_VKC
#endif

typedef uint32_t VkResult;
typedef uint32_t VkStructureType;
typedef uint32_t VkBool32;
typedef uint32_t VkFlags;
typedef uint64_t VkDeviceSize;
typedef uint64_t VkDeviceAddress;

typedef void *VkInstance;
typedef void *VkPhysicalDevice;
typedef void *VkDevice;
typedef void *VkQueue;
typedef void *VkCommandBuffer;

typedef uint64_t VkDeviceMemory;
typedef uint64_t VkBuffer;
typedef uint64_t VkFence;
typedef uint64_t VkSemaphore;
typedef uint64_t VkShaderModule;
typedef uint64_t VkPipeline;
typedef uint64_t VkPipelineCache;
typedef uint64_t VkPipelineLayout;
typedef uint64_t VkDescriptorSetLayout;
typedef uint64_t VkDescriptorPool;
typedef uint64_t VkDescriptorSet;
typedef uint64_t VkCommandPool;

#define VK_SUCCESS                       0u
#define VK_MAX_PDNAME                    256u
#define VK_UUID_SIZE                     16u
#define VK_MAX_MEMORY_TYPES              32u
#define VK_MAX_MEMORY_HEAPS              16u
#define VK_API_VERSION_1_2               0x00402000u
#define VK_API_VERSION_1_3               0x00403000u
#define VK_WHOLE_SIZE                    (~0ull)

#define VK_ST_APPLICATION_INFO           0u
#define VK_ST_INSTANCE_CREATE_INFO       1u
#define VK_ST_DEVICE_QUEUE_CREATE_INFO   2u
#define VK_ST_DEVICE_CREATE_INFO         3u
#define VK_ST_SUBMIT_INFO                4u
#define VK_ST_MEMORY_ALLOCATE_INFO       5u
#define VK_ST_FENCE_CREATE_INFO          8u
#define VK_ST_BUFFER_CREATE_INFO         12u
#define VK_ST_SHADER_MODULE_CREATE_INFO  16u
#define VK_ST_PIPELINE_SHADER_STAGE      18u
#define VK_ST_COMPUTE_PIPELINE           29u
#define VK_ST_PIPELINE_LAYOUT            30u
#define VK_ST_DESCRIPTOR_SET_LAYOUT      32u
#define VK_ST_DESCRIPTOR_POOL            33u
#define VK_ST_DESCRIPTOR_SET_ALLOCATE    34u
#define VK_ST_WRITE_DESCRIPTOR_SET       35u
#define VK_ST_COMMAND_POOL_CREATE_INFO   39u
#define VK_ST_COMMAND_BUFFER_ALLOCATE    40u
#define VK_ST_COMMAND_BUFFER_BEGIN_INFO  42u
#define VK_ST_PD_VULKAN_1_2_FEATURES     51u
#define VK_ST_PD_FEATURES_2              1000059000u
#define VK_ST_PD_PROPERTIES_2            1000059001u
#define VK_ST_PD_SUBGROUP_PROPS          1000094000u
#define VK_ST_PD_SGSZ_PROPS              1000225000u  /* per vulkan VkStructureType */
#define VK_ST_PIPE_SGSZ_REQ              1000225001u  /* per vulkan VkStructureType */
#define VK_ST_PD_SGSZ_FEATURES           1000225002u  /* per vulkan VkStructureType */
#define VK_ST_MEMORY_ALLOCATE_FLAGS      1000060000u
#define VK_ST_BUFFER_DEVICE_ADDRESS      1000244001u

#define VK_QUEUE_COMPUTE_BIT             0x00000002u
#define VK_BUFFER_USAGE_STORAGE_BUFFER   0x00000020u
#define VK_BUFFER_USAGE_DEVICE_ADDRESS   0x00020000u
#define VK_MEMORY_PROPERTY_DEVICE_LOCAL  0x00000001u
#define VK_MEMORY_PROPERTY_HOST_VISIBLE  0x00000002u
#define VK_MEMORY_PROPERTY_HOST_COHERENT 0x00000004u
#define VK_MEMORY_ALLOCATE_DEVICE_ADDR   0x00000002u
#define VK_DESCRIPTOR_TYPE_STORAGE_BUF   7u
#define VK_SHADER_STAGE_COMPUTE_BIT      0x00000020u
#define VK_SHARING_MODE_EXCLUSIVE        0u
#define VK_COMMAND_BUFFER_LEVEL_PRIMARY  0u
#define VK_CMD_POOL_RESET_BUFFER_BIT     0x00000002u
#define VK_CMD_BUFFER_ONE_TIME_SUBMIT    0x00000001u
#define VK_PIPELINE_BIND_POINT_COMPUTE   1u
#define VK_PD_TYPE_DISCRETE              2u
#define VK_SUBGROUP_FEATURE_BASIC        0x00000001u  /* per vulkan VkSubgroupFeatureFlagBits */
#define VK_SUBGROUP_FEATURE_VOTE         0x00000002u  /* per vulkan VkSubgroupFeatureFlagBits */
#define VK_SUBGROUP_FEATURE_ARITH        0x00000004u  /* per vulkan VkSubgroupFeatureFlagBits */
#define VK_SUBGROUP_FEATURE_BALLOT       0x00000008u  /* per vulkan VkSubgroupFeatureFlagBits */
#define VK_SUBGROUP_FEATURE_SHUFFLE      0x00000010u  /* per vulkan VkSubgroupFeatureFlagBits */

#define LT_V12_BDA                       38u
#define LT_V12_NFEAT                     47u
#define LT_V10_NFEAT                     55u

typedef struct VkApplicationInfo {
    VkStructureType sType;
    const void     *pNext;
    const char     *pApplicationName;
    uint32_t        applicationVersion;
    const char     *pEngineName;
    uint32_t        engineVersion;
    uint32_t        apiVersion;
} VkApplicationInfo;

typedef struct VkInstanceCreateInfo {
    VkStructureType          sType;
    const void              *pNext;
    VkFlags                  flags;
    const VkApplicationInfo *pApplicationInfo;
    uint32_t                 enabledLayerCount;
    const char *const       *ppEnabledLayerNames;
    uint32_t                 enabledExtensionCount;
    const char *const       *ppEnabledExtensionNames;
} VkInstanceCreateInfo;

typedef struct VkPhysicalDeviceProperties {
    uint32_t apiVersion;
    uint32_t driverVersion;
    uint32_t vendorID;
    uint32_t deviceID;
    uint32_t deviceType;
    char     deviceName[VK_MAX_PDNAME];
    uint8_t  pipelineCacheUUID[VK_UUID_SIZE];
    uint64_t limits[66];
} VkPhysicalDeviceProperties;

typedef struct VkExtent3D {
    uint32_t width;
    uint32_t height;
    uint32_t depth;
} VkExtent3D;

typedef struct VkQueueFamilyProperties {
    VkFlags    queueFlags;
    uint32_t   queueCount;
    uint32_t   timestampValidBits;
    VkExtent3D minImageTransferGranularity;
} VkQueueFamilyProperties;

typedef struct VkPhysicalDeviceProperties2 {
    VkStructureType            sType;
    void                      *pNext;
    VkPhysicalDeviceProperties properties;
} VkPhysicalDeviceProperties2;

typedef struct VkPhysicalDeviceSubgroupProperties {
    VkStructureType sType;
    void           *pNext;
    uint32_t        subgroupSize;
    VkFlags         supportedStages;
    VkFlags         supportedOperations;
    VkBool32        quadOperationsInAllStages;
} VkPhysicalDeviceSubgroupProperties;

typedef struct VkPhysicalDeviceSubgroupSizeControlProperties {
    VkStructureType sType;
    void           *pNext;
    uint32_t        minSubgroupSize;
    uint32_t        maxSubgroupSize;
    uint32_t        maxComputeWorkgroupSubgroups;
    VkFlags         requiredSubgroupSizeStages;
} VkPhysicalDeviceSubgroupSizeControlProperties;

typedef struct VkPhysicalDeviceSubgroupSizeControlFeatures {
    VkStructureType sType;
    void           *pNext;
    VkBool32        subgroupSizeControl;
    VkBool32        computeFullSubgroups;
} VkPhysicalDeviceSubgroupSizeControlFeatures;

typedef struct VkPipelineShaderStageRequiredSubgroupSizeCreateInfo {
    VkStructureType sType;
    const void     *pNext;
    uint32_t        requiredSubgroupSize;
} VkPipelineShaderStageRequiredSubgroupSizeCreateInfo;

typedef struct VkPhysicalDeviceFeatures2 {
    VkStructureType sType;
    void           *pNext;
    VkBool32        features[LT_V10_NFEAT];
} VkPhysicalDeviceFeatures2;

typedef struct VkPhysicalDeviceVulkan12Features {
    VkStructureType sType;
    void           *pNext;
    VkBool32        feat[LT_V12_NFEAT];
} VkPhysicalDeviceVulkan12Features;

typedef struct VkMemoryType {
    VkFlags  propertyFlags;
    uint32_t heapIndex;
} VkMemoryType;

typedef struct VkMemoryHeap {
    VkDeviceSize size;
    VkFlags      flags;
} VkMemoryHeap;

typedef struct VkPhysicalDeviceMemoryProperties {
    uint32_t     memoryTypeCount;
    VkMemoryType memoryTypes[VK_MAX_MEMORY_TYPES];
    uint32_t     memoryHeapCount;
    VkMemoryHeap memoryHeaps[VK_MAX_MEMORY_HEAPS];
} VkPhysicalDeviceMemoryProperties;

typedef struct VkDeviceQueueCreateInfo {
    VkStructureType sType;
    const void     *pNext;
    VkFlags         flags;
    uint32_t        queueFamilyIndex;
    uint32_t        queueCount;
    const float    *pQueuePriorities;
} VkDeviceQueueCreateInfo;

typedef struct VkDeviceCreateInfo {
    VkStructureType                sType;
    const void                    *pNext;
    VkFlags                        flags;
    uint32_t                       queueCreateInfoCount;
    const VkDeviceQueueCreateInfo *pQueueCreateInfos;
    uint32_t                       enabledLayerCount;
    const char *const             *ppEnabledLayerNames;
    uint32_t                       enabledExtensionCount;
    const char *const             *ppEnabledExtensionNames;
    const void                    *pEnabledFeatures;
} VkDeviceCreateInfo;

typedef struct VkBufferCreateInfo {
    VkStructureType sType;
    const void     *pNext;
    VkFlags         flags;
    VkDeviceSize    size;
    VkFlags         usage;
    uint32_t        sharingMode;
    uint32_t        queueFamilyIndexCount;
    const uint32_t *pQueueFamilyIndices;
} VkBufferCreateInfo;

typedef struct VkMemoryRequirements {
    VkDeviceSize size;
    VkDeviceSize alignment;
    uint32_t     memoryTypeBits;
} VkMemoryRequirements;

typedef struct VkMemoryAllocateInfo {
    VkStructureType sType;
    const void     *pNext;
    VkDeviceSize    allocationSize;
    uint32_t        memoryTypeIndex;
} VkMemoryAllocateInfo;

typedef struct VkMemoryAllocateFlagsInfo {
    VkStructureType sType;
    const void     *pNext;
    VkFlags         flags;
    uint32_t        deviceMask;
} VkMemoryAllocateFlagsInfo;

typedef struct VkBufferDeviceAddressInfo {
    VkStructureType sType;
    const void     *pNext;
    VkBuffer        buffer;
} VkBufferDeviceAddressInfo;

typedef struct VkDescriptorSetLayoutBinding {
    uint32_t        binding;
    uint32_t        descriptorType;
    uint32_t        descriptorCount;
    VkFlags         stageFlags;
    const uint64_t *pImmutableSamplers;
} VkDescriptorSetLayoutBinding;

typedef struct VkDescriptorSetLayoutCreateInfo {
    VkStructureType                     sType;
    const void                         *pNext;
    VkFlags                             flags;
    uint32_t                            bindingCount;
    const VkDescriptorSetLayoutBinding *pBindings;
} VkDescriptorSetLayoutCreateInfo;

typedef struct VkDescriptorPoolSize {
    uint32_t type;
    uint32_t descriptorCount;
} VkDescriptorPoolSize;

typedef struct VkDescriptorPoolCreateInfo {
    VkStructureType             sType;
    const void                 *pNext;
    VkFlags                     flags;
    uint32_t                    maxSets;
    uint32_t                    poolSizeCount;
    const VkDescriptorPoolSize *pPoolSizes;
} VkDescriptorPoolCreateInfo;

typedef struct VkDescriptorSetAllocateInfo {
    VkStructureType              sType;
    const void                  *pNext;
    VkDescriptorPool             descriptorPool;
    uint32_t                     descriptorSetCount;
    const VkDescriptorSetLayout *pSetLayouts;
} VkDescriptorSetAllocateInfo;

typedef struct VkDescriptorBufferInfo {
    VkBuffer     buffer;
    VkDeviceSize offset;
    VkDeviceSize range;
} VkDescriptorBufferInfo;

typedef struct VkWriteDescriptorSet {
    VkStructureType               sType;
    const void                   *pNext;
    VkDescriptorSet               dstSet;
    uint32_t                      dstBinding;
    uint32_t                      dstArrayElement;
    uint32_t                      descriptorCount;
    uint32_t                      descriptorType;
    const void                   *pImageInfo;
    const VkDescriptorBufferInfo *pBufferInfo;
    const void                   *pTexelBufferView;
} VkWriteDescriptorSet;

typedef struct VkShaderModuleCreateInfo {
    VkStructureType sType;
    const void     *pNext;
    VkFlags         flags;
    size_t          codeSize;
    const uint32_t *pCode;
} VkShaderModuleCreateInfo;

typedef struct VkPipelineLayoutCreateInfo {
    VkStructureType              sType;
    const void                  *pNext;
    VkFlags                      flags;
    uint32_t                     setLayoutCount;
    const VkDescriptorSetLayout *pSetLayouts;
    uint32_t                     pushConstantRangeCount;
    const void                  *pPushConstantRanges;
} VkPipelineLayoutCreateInfo;

typedef struct VkPipelineShaderStageCreateInfo {
    VkStructureType sType;
    const void     *pNext;
    VkFlags         flags;
    VkFlags         stage;
    VkShaderModule  module;
    const char     *pName;
    const void     *pSpecializationInfo;
} VkPipelineShaderStageCreateInfo;

typedef struct VkComputePipelineCreateInfo {
    VkStructureType                 sType;
    const void                     *pNext;
    VkFlags                         flags;
    VkPipelineShaderStageCreateInfo stage;
    VkPipelineLayout                layout;
    VkPipeline                      basePipelineHandle;
    int32_t                         basePipelineIndex;
} VkComputePipelineCreateInfo;

typedef struct VkCommandPoolCreateInfo {
    VkStructureType sType;
    const void     *pNext;
    VkFlags         flags;
    uint32_t        queueFamilyIndex;
} VkCommandPoolCreateInfo;

typedef struct VkCommandBufferAllocateInfo {
    VkStructureType sType;
    const void     *pNext;
    VkCommandPool   commandPool;
    uint32_t        level;
    uint32_t        commandBufferCount;
} VkCommandBufferAllocateInfo;

typedef struct VkCommandBufferBeginInfo {
    VkStructureType sType;
    const void     *pNext;
    VkFlags         flags;
    const void     *pInheritanceInfo;
} VkCommandBufferBeginInfo;

typedef struct VkSubmitInfo {
    VkStructureType        sType;
    const void            *pNext;
    uint32_t               waitSemaphoreCount;
    const VkSemaphore     *pWaitSemaphores;
    const VkFlags         *pWaitDstStageMask;
    uint32_t               commandBufferCount;
    const VkCommandBuffer *pCommandBuffers;
    uint32_t               signalSemaphoreCount;
    const VkSemaphore     *pSignalSemaphores;
} VkSubmitInfo;

typedef struct VkFenceCreateInfo {
    VkStructureType sType;
    const void     *pNext;
    VkFlags         flags;
} VkFenceCreateInfo;

/* ---- Rule 9 departures ---- */

typedef void (LT_VKC *lt_vkvoid_t)(void);

typedef lt_vkvoid_t (LT_VKC *lt_vkgipa_t)(VkInstance, const char *);
typedef VkResult (LT_VKC *lt_vkeniv_t)(uint32_t *);
typedef lt_vkvoid_t (LT_VKC *lt_vkgdpa_t)(VkDevice, const char *);
typedef VkResult (LT_VKC *lt_vkcrins_t)(const VkInstanceCreateInfo *,
                                        const void *, VkInstance *);
typedef VkResult (LT_VKC *lt_vkenumpd_t)(VkInstance, uint32_t *,
                                         VkPhysicalDevice *);
typedef void (LT_VKC *lt_vkpdprop_t)(VkPhysicalDevice,
                                     VkPhysicalDeviceProperties *);
typedef void (LT_VKC *lt_vkpdprp2_t)(VkPhysicalDevice,
                                     VkPhysicalDeviceProperties2 *);
typedef void (LT_VKC *lt_vkpdqfp_t)(VkPhysicalDevice, uint32_t *,
                                    VkQueueFamilyProperties *);
typedef void (LT_VKC *lt_vkpdfeat_t)(VkPhysicalDevice,
                                     VkPhysicalDeviceFeatures2 *);
typedef void (LT_VKC *lt_vkpdmem_t)(VkPhysicalDevice,
                                    VkPhysicalDeviceMemoryProperties *);
typedef VkResult (LT_VKC *lt_vkcrdev_t)(VkPhysicalDevice,
                                        const VkDeviceCreateInfo *,
                                        const void *, VkDevice *);
typedef void (LT_VKC *lt_vkgetq_t)(VkDevice, uint32_t, uint32_t, VkQueue *);
typedef VkResult (LT_VKC *lt_vkcrbuf_t)(VkDevice, const VkBufferCreateInfo *,
                                        const void *, VkBuffer *);
typedef void (LT_VKC *lt_vkbufreq_t)(VkDevice, VkBuffer,
                                     VkMemoryRequirements *);
typedef VkResult (LT_VKC *lt_vkalloc_t)(VkDevice, const VkMemoryAllocateInfo *,
                                        const void *, VkDeviceMemory *);
typedef VkResult (LT_VKC *lt_vkbindbm_t)(VkDevice, VkBuffer, VkDeviceMemory,
                                         VkDeviceSize);
typedef VkResult (LT_VKC *lt_vkmap_t)(VkDevice, VkDeviceMemory, VkDeviceSize,
                                      VkDeviceSize, VkFlags, void **);
typedef VkDeviceAddress (LT_VKC *lt_vkbufadr_t)(VkDevice,
                                                const VkBufferDeviceAddressInfo *);
typedef VkResult (LT_VKC *lt_vkcrdsl_t)(VkDevice,
                                        const VkDescriptorSetLayoutCreateInfo *,
                                        const void *, VkDescriptorSetLayout *);
typedef VkResult (LT_VKC *lt_vkcrdp_t)(VkDevice,
                                       const VkDescriptorPoolCreateInfo *,
                                       const void *, VkDescriptorPool *);
typedef VkResult (LT_VKC *lt_vkalocds_t)(VkDevice,
                                         const VkDescriptorSetAllocateInfo *,
                                         VkDescriptorSet *);
typedef void (LT_VKC *lt_vkupdds_t)(VkDevice, uint32_t,
                                    const VkWriteDescriptorSet *, uint32_t,
                                    const void *);
typedef VkResult (LT_VKC *lt_vkcrshad_t)(VkDevice,
                                         const VkShaderModuleCreateInfo *,
                                         const void *, VkShaderModule *);
typedef void (LT_VKC *lt_vkdeshad_t)(VkDevice, VkShaderModule, const void *);
typedef VkResult (LT_VKC *lt_vkcrpl_t)(VkDevice,
                                       const VkPipelineLayoutCreateInfo *,
                                       const void *, VkPipelineLayout *);
typedef VkResult (LT_VKC *lt_vkcrcp_t)(VkDevice, VkPipelineCache, uint32_t,
                                       const VkComputePipelineCreateInfo *,
                                       const void *, VkPipeline *);
typedef void (LT_VKC *lt_vkdepipe_t)(VkDevice, VkPipeline, const void *);
typedef VkResult (LT_VKC *lt_vkcrcmdp_t)(VkDevice,
                                         const VkCommandPoolCreateInfo *,
                                         const void *, VkCommandPool *);
typedef VkResult (LT_VKC *lt_vkaloccb_t)(VkDevice,
                                         const VkCommandBufferAllocateInfo *,
                                         VkCommandBuffer *);
typedef VkResult (LT_VKC *lt_vkbegcb_t)(VkCommandBuffer,
                                        const VkCommandBufferBeginInfo *);
typedef VkResult (LT_VKC *lt_vkendcb_t)(VkCommandBuffer);
typedef void (LT_VKC *lt_vkcbindp_t)(VkCommandBuffer, uint32_t, VkPipeline);
typedef void (LT_VKC *lt_vkcbindd_t)(VkCommandBuffer, uint32_t,
                                     VkPipelineLayout, uint32_t, uint32_t,
                                     const VkDescriptorSet *, uint32_t,
                                     const uint32_t *);
typedef void (LT_VKC *lt_vkcdisp_t)(VkCommandBuffer, uint32_t, uint32_t,
                                    uint32_t);
typedef VkResult (LT_VKC *lt_vkcrfen_t)(VkDevice, const VkFenceCreateInfo *,
                                        const void *, VkFence *);
typedef VkResult (LT_VKC *lt_vkrstfen_t)(VkDevice, uint32_t, const VkFence *);
typedef VkResult (LT_VKC *lt_vkwaitf_t)(VkDevice, uint32_t, const VkFence *,
                                        VkBool32, uint64_t);
typedef VkResult (LT_VKC *lt_vksubmit_t)(VkQueue, uint32_t,
                                         const VkSubmitInfo *, VkFence);

/* ---- Runtime ---- */

typedef struct {
    void    *host;
    uint32_t size;
    int32_t  arg;
    int32_t  into;
    uint32_t off;
} lt_vbuf_t;

typedef struct {
    void            *lib;
    VkInstance       inst;
    VkPhysicalDevice phys;
    VkDevice         dev;
    VkQueue          queue;
    VkCommandBuffer  cmd;
    VkDeviceMemory   dmem;
    VkBuffer         buf;
    VkDescriptorSetLayout dsl;
    VkDescriptorPool dpool;
    VkDescriptorSet  dset;
    VkPipelineLayout play;
    VkCommandPool    cpool;
    VkFence          fence;
    VkShaderModule   shad;
    VkPipeline       pipe;
    uint8_t         *map;
    VkDeviceAddress  base;
    uint32_t         used;
    uint32_t         qfam;
    uint32_t         api;
    uint32_t         kind;
    uint32_t         gen;
    uint32_t         ready;
    uint32_t         last;
    uint32_t         boff[LT_MAX_VBUF];
    const lt_kmod_t *warm;
    char             name[VK_MAX_PDNAME];
    uint32_t         sgsz;
    uint32_t         sgop;
    uint32_t         sgmn;
    uint32_t         sgmx;
    uint32_t         sgstg;
    uint32_t         sgctl;

    lt_vkgipa_t   gipa;
    lt_vkeniv_t   eniv;
    lt_vkgdpa_t   gdpa;
    lt_vkcrins_t  crins;
    lt_vkenumpd_t enumpd;
    lt_vkpdprop_t pdprop;
    lt_vkpdprp2_t pdprp2;
    lt_vkpdqfp_t  pdqfp;
    lt_vkpdfeat_t pdfeat;
    lt_vkpdmem_t  pdmem;
    lt_vkcrdev_t  crdev;
    lt_vkgetq_t   getq;
    lt_vkcrbuf_t  crbuf;
    lt_vkbufreq_t bufreq;
    lt_vkalloc_t  alloc;
    lt_vkbindbm_t bindbm;
    lt_vkmap_t    map1;
    lt_vkbufadr_t bufadr;
    lt_vkcrdsl_t  crdsl;
    lt_vkcrdp_t   crdp;
    lt_vkalocds_t alocds;
    lt_vkupdds_t  updds;
    lt_vkcrshad_t crshad;
    lt_vkdeshad_t deshad;
    lt_vkcrpl_t   crpl;
    lt_vkcrcp_t   crcp;
    lt_vkdepipe_t depipe;
    lt_vkcrcmdp_t crcmdp;
    lt_vkaloccb_t aloccb;
    lt_vkbegcb_t  begcb;
    lt_vkendcb_t  endcb;
    lt_vkcbindp_t cbindp;
    lt_vkcbindd_t cbindd;
    lt_vkcdisp_t  cdisp;
    lt_vkcrfen_t  crfen;
    lt_vkrstfen_t rstfen;
    lt_vkwaitf_t  waitf;
    lt_vksubmit_t submit;
} lt_vk_t;

/* ---- src/be/spv ---- */

lt_res_t lt_vkini(lt_vk_t *v);
lt_res_t lt_vkrun(lt_vk_t *v, const lt_kmod_t *m, lt_lnch_t *l,
                  lt_vbuf_t *b, uint32_t nb);

#endif /* LT_VK_H */
