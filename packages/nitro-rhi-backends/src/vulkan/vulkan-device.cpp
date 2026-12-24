#include <nitro-rhi-backends/vulkan/vulkan-device.h>
#include <nitro-rhi-backends/vulkan/vulkan-buffer.h>
#include <nitro-rhi-backends/vulkan/vulkan-texture.h>
#include <nitro-rhi-backends/vulkan/vulkan-pipeline.h>
#include <nitro-rhi-backends/vulkan/vulkan-utils.h>
#include <nitro-rhi-backends/vulkan/vulkan-swapchain.h>
#include <nitro-rhi-backends/vulkan/vulkan-command-buffer.h>
#include <nitro-rhi-backends/vulkan/vulkan-descriptor-layout.h>
#include <nitro-rhi-backends/vulkan/vulkan-descriptor-set.h>
#include <nitro-rhi-backends/vulkan/vulkan-render-pass.h>
#include <nitro-rhi-backends/vulkan/vulkan-timer.h>
#include <nitro-rhi-backends/vulkan/vulkan-compute-pipeline.h>
#include <nitro-rhi-backends/vulkan/vulkan-heap.h>
#include <vk_mem_alloc.h>
#include <imgui.h>
#include <imgui_impl_vulkan.h>
#include <imnodes.h>
#include <vector>
#include <set>
#include <ImGuizmo.h>
#include "nitro-rhi/rhi-constants.h"
#include "nitro-rhi-backends/vulkan/vulkan-descriptor-allocator.h"
#include "nitro-core/timers/scoped-timer.h"
#include "nitro-core/logs/logs.h"
#include "nitro-rhi-backends/vulkan/vulkan-constants.h"

namespace nitro::rhi::vulkan
{

    struct ExtensionList
    {
        std::vector<VkExtensionProperties> available;
        std::vector<const char *> enabled;

        bool has(std::string_view name) const
        {
            return std::ranges::any_of(available, [&](const auto &e)
                                       { return name == e.extensionName; });
        };
        bool isEnabled(std::string_view name) const
        {
            return std::ranges::any_of(enabled, [&](const auto &e)
                                       { return name == e; });
        };
        bool addIfAvailable(const char *name)
        {
            if (!has(name))
                return false;
            enabled.push_back(name);
            return true;
        };
    };

    ExtensionList instanceExtensions()
    {

        ExtensionList list;

        uint32_t count = 0;

        vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
        std::vector<VkExtensionProperties> available(count);
        vkEnumerateInstanceExtensionProperties(nullptr, &count, available.data());

        list.available = available;

        list.addIfAvailable("VK_KHR_surface");

        // TODO: per platform
        list.addIfAvailable("VK_EXT_metal_surface");
        list.addIfAvailable(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
        list.addIfAvailable(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

        return list;
    }
    ExtensionList deviceExtensions(VkPhysicalDevice device, bool canPresent)
    {
        ExtensionList list;
        uint32_t count = 0;

        vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr);
        std::vector<VkExtensionProperties> available(count);
        vkEnumerateDeviceExtensionProperties(device, nullptr, &count, available.data());

        list.available = available;

        if (canPresent)
        {
            list.addIfAvailable(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
        }
        list.addIfAvailable("VK_KHR_portability_subset");

        return list;
    };
    VkInstance create_instance(const ExtensionList &extensions)
    {

        VkApplicationInfo appInfo{};
        const std::vector<const char *> validationLayers{
            "VK_LAYER_KHRONOS_validation"};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.apiVersion = VK_API_VERSION_1_3;
        appInfo.pEngineName = "Nitro Helios";
        appInfo.pApplicationName = "Nitro Studio";
        appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
        appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);

        VkInstanceCreateInfo createInfo{};

        createInfo.pApplicationInfo = &appInfo;
        createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        createInfo.flags = extensions.isEnabled(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME) ? VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR : 0;
        createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.enabled.size());
        createInfo.ppEnabledExtensionNames = extensions.enabled.data();

#ifndef NDEBUG
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();
        VkValidationFeatureEnableEXT enables[] = {
            VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT};

        VkValidationFeaturesEXT validationFeatures{};
        validationFeatures.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
        validationFeatures.enabledValidationFeatureCount = 1;
        validationFeatures.pEnabledValidationFeatures = enables;

        createInfo.pNext = &validationFeatures;
#endif
        VkInstance instance;

        VkResult result = vkCreateInstance(&createInfo, nullptr, &instance);

        checkVkResult(result, "Failed to create instance:");

        return instance;
    }

    constexpr LogLevel toLogLevel(VkDebugUtilsMessageSeverityFlagBitsEXT severity)
    {
        switch (severity)
        {
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
            return LogLevel::Error;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
            return LogLevel::Warn;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
            return LogLevel::Debug;
        default:
            return LogLevel::Trace;
        }
    }
    static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
        VkDebugUtilsMessageSeverityFlagBitsEXT severity,
        VkDebugUtilsMessageTypeFlagsEXT type,
        const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
        void *pUserData)
    {
        logger().log(toLogLevel(severity), kLogCategory, "{}", pCallbackData->pMessage);
        return VK_FALSE;
    }

    VkDebugUtilsMessengerEXT inline attach_debugger(const VkInstance &instance)
    {

        VkDebugUtilsMessageSeverityFlagsEXT severityFlags =
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;

        VkDebugUtilsMessageTypeFlagsEXT messageTypeFlags =
            VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;

        VkDebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{
            .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
            .messageSeverity = severityFlags,
            .messageType = messageTypeFlags,
            .pfnUserCallback = &debugCallback,

        };

        VkDebugUtilsMessengerEXT debugMessenger;
        auto func = (PFN_vkCreateDebugUtilsMessengerEXT)
            vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");

        if (func)
        {

            checkVkResult(func(instance, &debugUtilsMessengerCreateInfoEXT, nullptr, &debugMessenger), "Failed to create instance:");
        }
        else
        {
            throw std::runtime_error("Failed to load vkCreateDebugUtilsMessengerEXT");
        }

        return debugMessenger;
    }

    VkPhysicalDevice inline select_physical_device(const VkInstance &instance)
    {

        uint32_t deviceCount;
        checkVkResult(vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr), "Error fetching physical devices:");

        std::vector<VkPhysicalDevice> devices(deviceCount);

        vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

        if (devices.empty())
        {
            throw std::runtime_error("No Physical Device Found");
        }

        VkPhysicalDevice best = VK_NULL_HANDLE;
        int bestScore = -1;
        for (auto device : devices)
        {
            VkPhysicalDeviceProperties props;
            vkGetPhysicalDeviceProperties(device, &props);

            uint32_t extensionCount;
            vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

            std::vector<VkExtensionProperties> allExtensions(extensionCount);
            vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, allExtensions.data());

            ExtensionList list;
            list.available = allExtensions;
            list.addIfAvailable(VK_KHR_SWAPCHAIN_EXTENSION_NAME);

            int score = 0;
            if (list.has(VK_KHR_SWAPCHAIN_EXTENSION_NAME))
                score += 100;
            if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
                score += 10;

            if (bestScore < score)
            {
                best = device;
                bestScore = score;
            }
        }

        if (best == VK_NULL_HANDLE)
        {
            throw std::runtime_error("No gpu meets the minimum requirement");
        }

        return best;
    }

    QueueFamilyIndices find_queue_families(const VkPhysicalDevice &device)
    {
        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

        QueueFamilyIndices indices;
        for (int i = 0; i < queueFamilies.size(); i++)
        {

            if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT && queueFamilies[i].queueFlags & VK_QUEUE_COMPUTE_BIT)
            {
                indices.graphicsFamily = i;
                break;
            }
        }

        if (!indices.graphicsFamily)
        {
            throw std::runtime_error("No Queue Family present that satisfies graphic");
        }

        return indices;
    }

    bool presentSupportedInQueue(const VkPhysicalDevice &device, uint32_t queueFamilyIndex, const VkSurfaceKHR &surface)
    {

        VkBool32 presentSupported = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, queueFamilyIndex, surface, &presentSupported);
        return presentSupported;
    }

    VkDevice create_logical_device(const VkPhysicalDevice &physicalDevice, const uint32_t queueFamilyIndex, VkPhysicalDevicePortabilitySubsetFeaturesKHR &portability, const ExtensionList &extensions)
    {
        float queuePriorities = 1.0f;

        VkDeviceQueueCreateInfo queueInfo{};

        queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfo.queueFamilyIndex = queueFamilyIndex;
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &queuePriorities;

        VkPhysicalDeviceVulkan12Features vulkan12Features{};
        vulkan12Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
        vulkan12Features.hostQueryReset = VK_TRUE;
        vulkan12Features.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
        vulkan12Features.runtimeDescriptorArray = VK_TRUE;
        vulkan12Features.descriptorBindingPartiallyBound = VK_TRUE;
        vulkan12Features.descriptorBindingVariableDescriptorCount = VK_TRUE;
        vulkan12Features.descriptorBindingSampledImageUpdateAfterBind = VK_TRUE;
        vulkan12Features.pNext = &portability;

        VkPhysicalDeviceVulkan13Features vulkan13Features{};
        vulkan13Features.sType =
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
        vulkan13Features.synchronization2 = VK_TRUE;
        vulkan13Features.dynamicRendering = VK_TRUE;
        vulkan13Features.descriptorBindingInlineUniformBlockUpdateAfterBind = VK_TRUE;

        vulkan13Features.pNext = &vulkan12Features;

        VkDeviceCreateInfo deviceInfo{};

        deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        deviceInfo.queueCreateInfoCount = 1;
        deviceInfo.pQueueCreateInfos = &queueInfo;
        deviceInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.enabled.size());
        deviceInfo.ppEnabledExtensionNames = extensions.enabled.data();
        VkPhysicalDeviceFeatures deviceFeatures{};
        deviceFeatures.multiDrawIndirect = VK_TRUE;
        deviceFeatures.samplerAnisotropy = VK_TRUE;

        deviceInfo.pEnabledFeatures = &deviceFeatures;
        deviceInfo.pNext = &vulkan13Features;

        VkDevice logicalDevice;
        checkVkResult(vkCreateDevice(physicalDevice, &deviceInfo, nullptr, &logicalDevice), "Logical Device not created");

        return logicalDevice;
    }

    VmaAllocator create_allocator(const VkInstance &instance, const VkPhysicalDevice &physicalDevice, const VkDevice &device)
    {
        VmaAllocatorCreateInfo allocatorCreateInfo{};
        allocatorCreateInfo.instance = instance;
        allocatorCreateInfo.physicalDevice = physicalDevice;
        allocatorCreateInfo.device = device;

        VmaAllocator allocator;
        checkVkResult(vmaCreateAllocator(&allocatorCreateInfo, &allocator), "Allocator not created");

        return allocator;
    }

    VkCommandPool create_command_pool(const VkDevice &device, const QueueFamilyIndices &queueIndices)
    {
        VkCommandPoolCreateInfo commandPoolInfo{};
        commandPoolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        commandPoolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        commandPoolInfo.queueFamilyIndex = queueIndices.graphicsFamily.value();

        VkCommandPool commandPool;
        checkVkResult(vkCreateCommandPool(device, &commandPoolInfo, nullptr, &commandPool), "Command Pool not created");

        return commandPool;
    }

    VulkanDevice::VulkanDevice() : m_setAllocator(*this)
    {

        auto instanceExtentionList = instanceExtensions();
        bool surfaceExtensionsEnabled = instanceExtentionList.isEnabled("VK_KHR_surface") && instanceExtentionList.isEnabled("VK_EXT_metal_surface");
        m_instance = create_instance(instanceExtentionList);

        if (instanceExtentionList.isEnabled(VK_EXT_DEBUG_UTILS_EXTENSION_NAME))
        {
            m_messageCallback = attach_debugger(m_instance);
        }

        physicalDevice = select_physical_device(m_instance);

        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(physicalDevice, &props);
        const auto &l = props.limits;

        m_deviceLimits.minUniformBufferOffsetAlignment = uint32_t(l.minUniformBufferOffsetAlignment);
        m_deviceLimits.minStorageBufferOffsetAlignment = uint32_t(l.minStorageBufferOffsetAlignment);
        m_deviceLimits.maxPushConstantSize = l.maxPushConstantsSize;
        m_deviceLimits.maxUniformBufferRange = l.maxUniformBufferRange;
        m_deviceLimits.maxStorageBufferRange = l.maxStorageBufferRange;
        m_uploadAllocator = std::make_unique<FrameUploadAllocator>(*this);
        m_queueFamilyIndices = find_queue_families(physicalDevice);

        VkPhysicalDevicePortabilitySubsetFeaturesKHR portability{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PORTABILITY_SUBSET_FEATURES_KHR};
        VkPhysicalDeviceFeatures2 query{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &portability};
        vkGetPhysicalDeviceFeatures2(physicalDevice, &query);
        m_mutableComparisonSamplers = portability.mutableComparisonSamplers == VK_TRUE;
        auto deviceExtensionList = deviceExtensions(physicalDevice, surfaceExtensionsEnabled);
        device = create_logical_device(physicalDevice, m_queueFamilyIndices.graphicsFamily.value(), portability, deviceExtensionList);

        vkGetDeviceQueue(device, m_queueFamilyIndices.graphicsFamily.value(), 0, &graphicsQueue);

        m_canPresent = deviceExtensionList.has(VK_KHR_SWAPCHAIN_EXTENSION_NAME);

        allocator = create_allocator(m_instance, physicalDevice, device);
        commandPool = create_command_pool(device, m_queueFamilyIndices);

        timestampPeriod = l.timestampPeriod;

        m_defaultSamplers.anisotropicRepeat = create(RHISamplerDesc::AnisotropicRepeat());
        m_defaultSamplers.linearClamp = create(RHISamplerDesc::LinearClamp());
        m_defaultSamplers.linearRepeat = create(RHISamplerDesc::LinearRepeat());
        m_defaultSamplers.nearestClamp = create(RHISamplerDesc::NearestClamp());
        m_defaultSamplers.nearestRepeat = create(RHISamplerDesc::NearestRepeat());
        m_defaultSamplers.shadow = create(RHISamplerDesc::Shadow());

        m_frameDescriptors = std::make_unique<VulkanFrameDescriptorAllocator>(*this);

        createFrames();
    }

    void VulkanDevice::imguiInit(RHISurface &surface)
    {

        assert(!m_initializeImGui && "Already initialized Vulkan ImGui");
        auto &vkSurface = static_cast<VulkanSurface &>(surface);
        ImGui_ImplVulkan_InitInfo init_info = {};
        init_info.Instance = m_instance;
        init_info.Device = device;
        init_info.PhysicalDevice = physicalDevice;
        init_info.QueueFamily = m_queueFamilyIndices.graphicsFamily.value();
        init_info.Queue = graphicsQueue;
        init_info.MinImageCount = kMaxFramesInFlight;
        init_info.ImageCount = kMaxFramesInFlight;
        init_info.DescriptorPoolSize = 512;
        init_info.MinAllocationSize = 0;

        VkPipelineRenderingCreateInfo pipelineInfo{};
        pipelineInfo.sType =
            VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;

        pipelineInfo.colorAttachmentCount = 1;
        pipelineInfo.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT;

        VkFormat colorFormat = vkSurface.format;

        pipelineInfo.pColorAttachmentFormats =
            &colorFormat;
        init_info.UseDynamicRendering = true;
        init_info.PipelineInfoMain.PipelineRenderingCreateInfo = pipelineInfo;

        ImGui_ImplVulkan_Init(&init_info);
        m_initializeImGui = true;
    }
    void VulkanDevice::createFrames()
    {

        VkCommandBufferAllocateInfo allocateInfo{};

        allocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocateInfo.commandPool = commandPool;
        allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocateInfo.commandBufferCount = kMaxFramesInFlight;

        std::vector<VkCommandBuffer> cmdBuffers(kMaxFramesInFlight);

        checkVkResult(vkAllocateCommandBuffers(device, &allocateInfo, cmdBuffers.data()), "Frame Command buffer not created");
        for (int i = 0; i < kMaxFramesInFlight; i++)
        {
            m_frames.push_back(std::make_unique<VulkanCommandBuffer>(this, nullptr, cmdBuffers[i], i));
        }
    }

    VulkanDevice::~VulkanDevice()
    {

        {
            NITRO_SCOPED_TIMER("shutdown: queue wait");
            vkQueueWaitIdle(graphicsQueue);
        }

        {
            NITRO_SCOPED_TIMER("shutdown: frame descriptors");

            m_frameDescriptors.reset();
        }

        {
            NITRO_SCOPED_TIMER("shutdown: ImGui Texture and Descriptor set");
            for (auto &[h, ds] : m_imguiTextureCache)
                ImGui_ImplVulkan_RemoveTexture(ds);
            m_imguiTextureCache.clear();

            for (auto &[ds, frame] : m_imguiSetGraveyard)
                ImGui_ImplVulkan_RemoveTexture(ds);
            m_imguiSetGraveyard.clear();
        }

        if (m_swapchain)
        {
            delete m_swapchain;
        }

        if (surface)
        {
            delete surface;
        }

        {
            NITRO_SCOPED_TIMER("shutdown: textures");
            m_textures.clear();
        }
        {
            NITRO_SCOPED_TIMER("shutdown: frame buffers");
            m_uploadAllocator.reset();
        }
        {
            NITRO_SCOPED_TIMER("shutdown: buffers");
            m_buffers.clear();
        }

        {
            NITRO_SCOPED_TIMER("shutdown: heaps");
            m_heaps.clear();
        }
        {
            NITRO_SCOPED_TIMER("shutdown: graphics pipeline");
            m_pipelines.clear();
        }
        {
            NITRO_SCOPED_TIMER("shutdown: compute pipeline");
            m_computePipelines.clear();
        }
        m_frames.clear();
        {
            NITRO_SCOPED_TIMER("shutdown: descriptor sets");
            m_descriptorSets.clear();
        }
        {
            NITRO_SCOPED_TIMER("shutdown: descriptor set allocator");
            m_setAllocator.clear();
        }
        {
            NITRO_SCOPED_TIMER("shutdown: descriptor layouts");
            m_descriptorLayouts.clear();
        }

        {
            NITRO_SCOPED_TIMER("shutdown: samplers");
            destroy(m_defaultSamplers.anisotropicRepeat);
            destroy(m_defaultSamplers.linearClamp);
            destroy(m_defaultSamplers.linearRepeat);
            destroy(m_defaultSamplers.nearestClamp);
            destroy(m_defaultSamplers.nearestRepeat);
            destroy(m_defaultSamplers.shadow);
        }

        vkDestroyCommandPool(device, commandPool, nullptr);
        if (m_initializeImGui)
        {
            ImGui_ImplVulkan_Shutdown();
        }

        {

            NITRO_SCOPED_TIMER("shutdown: vma + device");
            vmaDestroyAllocator(allocator);
            vkDestroyDevice(device, nullptr);
        }

        {
            NITRO_SCOPED_TIMER("shutdown: instance");
            auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(m_instance, "vkDestroyDebugUtilsMessengerEXT");

            if (func)
            {
                func(m_instance, m_messageCallback, nullptr);
            }

            vkDestroyInstance(m_instance, nullptr);
        }
    }
    VkCommandBuffer VulkanDevice::beginOneTimeCommands()
    {
        VkCommandBufferAllocateInfo commanBufferAllocateInfo{};
        commanBufferAllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        commanBufferAllocateInfo.commandBufferCount = 1;
        commanBufferAllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        commanBufferAllocateInfo.commandPool = commandPool;

        VkCommandBuffer commandBuffer;

        checkVkResult(vkAllocateCommandBuffers(device, &commanBufferAllocateInfo, &commandBuffer),
                      "Can't create one-time command buffer");
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

        vkBeginCommandBuffer(commandBuffer, &beginInfo);
        return commandBuffer;
    }
    void VulkanDevice::endOneTimeCommands(VkCommandBuffer &cmd)
    {
        vkEndCommandBuffer(cmd);

        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &cmd;

        checkVkResult(vkQueueSubmit(graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE),
                      "Failed to submit one-time command");
        vkQueueWaitIdle(graphicsQueue);
        vkFreeCommandBuffers(device, commandPool, 1, &cmd);
    }
    void VulkanDevice::copyBuffer(VkBuffer src, VkBuffer dst, VkDeviceSize size)
    {

        VkCommandBuffer commandBuffer = beginOneTimeCommands();

        VkBufferCopy bufferCopy{};
        bufferCopy.srcOffset = 0;
        bufferCopy.dstOffset = 0;
        bufferCopy.size = size;
        vkCmdCopyBuffer(commandBuffer, src, dst, 1, &bufferCopy);

        endOneTimeCommands(commandBuffer);
    }

    RHIBufferHandle VulkanDevice::create(const BufferDesc &desc)
    {

        assert(desc.size > 0 && "BufferDesc::size must be set (graph buffers get it from ResourceSize)");
        auto handle = m_buffers.add(std::make_unique<VulkanBuffer>(this, desc));
        auto buffer = m_buffers.get(handle);
        assignHandle(*buffer, handle);

        return handle;
    }

    RHIBuffer *VulkanDevice::resolve(const RHIBufferHandle &handle)
    {
        return m_buffers.get(handle);
    }

    void VulkanDevice::destroy(const RHIBufferHandle &handle)
    {
        m_buffers.retire(handle, m_frameNumber);
    }

    RHITextureHandle VulkanDevice::create(const TextureDesc &desc)
    {
        assert(desc.size.width > 0 && desc.size.height > 0);
        auto handle = m_textures.add(std::make_unique<VulkanTexture>(this, desc));
        auto texture = m_textures.get(handle);

        assignHandle(*texture, handle);

        return handle;
    }

    RHITexture *VulkanDevice::resolve(const RHITextureHandle &handle)
    {
        return m_textures.get(handle);
    }

    void VulkanDevice::destroy(const RHITextureHandle &handle)
    {
        auto vkTex = m_textures.get(handle);

        if (!vkTex)
        {
            return;
        }
        if (auto it = m_imguiTextureCache.find(handle); it != m_imguiTextureCache.end())
        {
            m_imguiSetGraveyard.push_back({it->second, m_frameNumber});
            m_imguiTextureCache.erase(it);
        }

        m_textures.retire(handle, m_frameNumber);
    }

    RHIDescriptorLayoutHandle VulkanDevice::create(std::span<const RHIDescriptorBinding> bindings)
    {

        auto handle = m_descriptorLayouts.add(std::make_unique<VulkanDescriptorLayout>(this, bindings));
        auto layout = m_descriptorLayouts.get(handle);

        assignHandle(*layout, handle);
        return handle;
    };

    RHIDescriptorLayout *VulkanDevice::resolve(const RHIDescriptorLayoutHandle &handle)
    {
        return m_descriptorLayouts.get(handle);
    }

    void VulkanDevice::destroy(const RHIDescriptorLayoutHandle &handle)
    {
        m_descriptorLayouts.retire(handle, m_frameNumber);
    }

    PipelineHandle VulkanDevice::create(const PipelineDesc &desc)
    {
        auto handle = m_pipelines.add(std::make_unique<VulkanPipeline>(this, desc));
        assignHandle(*resolve(handle), handle);
        return handle;
    }

    RHIPipeline *VulkanDevice::resolve(const PipelineHandle &handle)
    {
        return m_pipelines.get(handle);
    }

    void VulkanDevice::destroy(const PipelineHandle &handle)
    {
        m_pipelines.retire(handle, m_frameNumber);
    }

    DescriptorSetHandle VulkanDevice::create(const RHIDescriptorLayoutHandle &layoutHandle)
    {
        auto layout = m_descriptorLayouts.get(layoutHandle);

        assert(layout && "Stale or invalid handle");

        DescriptorAllocation alloc = !layout->hasBindless() ? m_setAllocator.allocate(layout->descriptorSetLayout) : DescriptorAllocation{.set = layout->allocateDescriptorSet(), .pool = layout->descriptorPool};
        auto handle = m_descriptorSets.add(std::make_unique<VulkanDescriptorSet>(this, layout, alloc.set, alloc.pool, true));
        assignHandle(*resolve(handle), handle);

        return handle;
    }
    RHIDescriptorSet *VulkanDevice::resolve(const DescriptorSetHandle &handle)
    {
        return m_descriptorSets.get(handle);
    }

    void VulkanDevice::destroy(const DescriptorSetHandle &handle)
    {
        m_descriptorSets.retire(handle, m_frameNumber);
    }

    RHITimer *VulkanDevice::createTimer()
    {
        return new VulkanTimer(this, 64);
    }
    void VulkanDevice::destroyTimer(RHITimer *timer)
    {
        if (!timer)
            return;
        delete timer;
    }

    void VulkanDevice::waitIdle()
    {
        vkDeviceWaitIdle(device);
    }
    VkFormat VulkanDevice::getSurfaceFormat() const
    {
        assert(surface && "This device has no surface yet");
        return surface->format;
    }

    RHISwapchain *VulkanDevice::createSwapchain(RHISurface &surface)
    {

        m_swapchain = new VulkanSwapchain(this, static_cast<VulkanSurface &>(surface));

        for (auto &frame : m_frames)
            frame->swapchain = m_swapchain;

        return m_swapchain;
    }

    RHIRenderPass *VulkanDevice::createRenderPass(const RenderPassDesc &desc)
    {

        return new VulkanRenderPass(this, desc);
    }
    void VulkanDevice::destroyRenderPass(RHIRenderPass *renderPass)
    {
        delete renderPass;
    }

    ComputePipelineHandle VulkanDevice::create(const ComputePipelineDesc &desc)
    {
        auto handle = m_computePipelines.add(std::make_unique<VulkanComputePipeline>(this, desc));
        assignHandle(*resolve(handle), handle);
        return handle;
    }

    RHIComputePipeline *VulkanDevice::resolve(const ComputePipelineHandle &handle)
    {
        return m_computePipelines.get(handle);
    }

    void VulkanDevice::destroy(const ComputePipelineHandle &handle)
    {
        return m_computePipelines.retire(handle, m_frameNumber);
    }

    RHICommandBuffer *VulkanDevice::createCommandBuffer()
    {

        VkCommandBufferAllocateInfo commanBufferAllocateInfo{};
        commanBufferAllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        commanBufferAllocateInfo.commandBufferCount = 1;
        commanBufferAllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        commanBufferAllocateInfo.commandPool = commandPool;

        VkCommandBuffer commandBuffer;

        checkVkResult(vkAllocateCommandBuffers(device, &commanBufferAllocateInfo, &commandBuffer),
                      "Can't create one-time command buffer");
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

        vkBeginCommandBuffer(commandBuffer, &beginInfo);

        VulkanCommandBuffer *vulkanCommandBuffer = new VulkanCommandBuffer(this, m_swapchain, commandBuffer, 0, true);

        return vulkanCommandBuffer;
    }
    RHICommandBuffer *VulkanDevice::beginFrame()
    {

        VulkanCommandBuffer *vulkanCommandBuffer = m_frames[m_currentFrame].get();

        vulkanCommandBuffer->reset();
        vkWaitForFences(device, 1, &vulkanCommandBuffer->inFlight, VK_TRUE, UINT64_MAX);

        collectGarbage();

        m_frameDescriptors.get()->reset(m_currentFrame);

        m_uploadAllocator->reset(m_currentFrame);

        if (m_swapchain && !acquireImage(*vulkanCommandBuffer))
            return nullptr;

        checkVkResult(vkResetFences(device, 1, &vulkanCommandBuffer->inFlight), "Unable to reset fence");

        vkResetCommandBuffer(vulkanCommandBuffer->cmd, VK_COMMAND_BUFFER_RESET_RELEASE_RESOURCES_BIT);
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        checkVkResult(vkBeginCommandBuffer(vulkanCommandBuffer->cmd, &beginInfo), "Command buffer not started");
        bindAllocator(*vulkanCommandBuffer);
        return vulkanCommandBuffer;
    }

    bool VulkanDevice::acquireImage(VulkanCommandBuffer &cmd)
    {
        uint32_t imageIdx;
        while (true)
        {
            bool recreated = m_swapchain->recreate();

            if (!recreated)
                return false;
            VkResult r = vkAcquireNextImageKHR(device, cmd.swapchain->swapchain, UINT64_MAX,
                                               cmd.imageAvailable, VK_NULL_HANDLE, &imageIdx);
            if (r == VK_ERROR_OUT_OF_DATE_KHR)
            {
                m_swapchain->requestResize(surface->getWidth(), surface->getHeight());
                continue;
            }
            if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR)
                checkVkResult(r, "Can't acquire next image");
            break;
        }

        cmd.setImageIndex(imageIdx);
        auto last = m_swapchain->imageLastFrame[imageIdx];
        if (last != UINT64_MAX && last + kMaxFramesInFlight > m_frameNumber)
        {
            VkFence f = m_frames[last % kMaxFramesInFlight]->inFlight;
            checkVkResult(vkWaitForFences(device, 1, &f, VK_TRUE, UINT64_MAX), "Can't wait for image in flight fence");
        }

        m_swapchain->imageLastFrame[imageIdx] = m_frameNumber;
        m_swapchain->currentImageIdx = imageIdx;

        return true;
    }
    void VulkanDevice::endFrame(RHICommandBuffer *cmd)
    {
        VulkanCommandBuffer *vulkanCmd = static_cast<VulkanCommandBuffer *>(cmd);
        if (!vulkanCmd->submitted())
        {
            assert(!m_swapchain && "windowed frames must call present()");
            vulkanCmd->submitFrame(nullptr);
        }
        m_currentFrame = (m_currentFrame + 1) % kMaxFramesInFlight;
        m_frameNumber++;
    }
    void VulkanDevice::endCommandBuffer(RHICommandBuffer *cmd)
    {
        VulkanCommandBuffer *vulkanCmd = reinterpret_cast<VulkanCommandBuffer *>(cmd);

        vkEndCommandBuffer(vulkanCmd->cmd);

        VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        VkFence fence;
        checkVkResult(vkCreateFence(device, &fi, nullptr, &fence), "one-time fence");

        VkSubmitInfo submitInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &vulkanCmd->cmd;
        checkVkResult(vkQueueSubmit(graphicsQueue, 1, &submitInfo, fence), "one-time submit");

        VkResult r = vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX);
        if (r != VK_SUCCESS)
            log::error(kLogCategory, "one-time command buffer wait: {}", std::to_string(r));

        vkDestroyFence(device, fence, nullptr);

        delete cmd;
    }
    RHISamplerHandle VulkanDevice::create(const RHISamplerDesc &desc)
    {

        auto cachedHandle = m_samplerCache.lookup(desc);

        if (cachedHandle.isValid())
        {
            return cachedHandle;
        }

        VulkanSampler sampler{*this, desc};

        auto id = m_samplers.allocate(std::move(sampler));

        RHISamplerHandle handle{id};

        m_samplerCache.add(handle, desc);
        return handle;
    };

    void VulkanDevice::destroy(const RHISamplerHandle &handle)
    {
        if (!handle.isValid())
            return;
        auto &vulkanSampler = m_samplers.get(handle.id);
        vkDestroySampler(device, vulkanSampler.sampler, nullptr);
        m_samplers.free(handle.id);
    }
    uint32_t VulkanDevice::getCurrentFrameIndex() const
    {
        return m_currentFrame;
    }

    void VulkanDevice::beginImGuiFrame()
    {
        ImGui_ImplVulkan_NewFrame();
    }

    void VulkanDevice::drawImGui(RHICommandBuffer *cmd)
    {
        VulkanCommandBuffer *vulkanCmd = reinterpret_cast<VulkanCommandBuffer *>(cmd);
        ImDrawData *draw_data = ImGui::GetDrawData();
        const bool is_minimized = (draw_data->DisplaySize.x <= 0.0f || draw_data->DisplaySize.y <= 0.0f);
        if (is_minimized)
            return;
        ImGui_ImplVulkan_RenderDrawData(draw_data, vulkanCmd->cmd);
    }
    void *VulkanDevice::getImGuiTextureRef(RHITextureHandle handle)
    {
        auto vkTex = m_textures.get(handle);
        if (!vkTex)
        {
            return nullptr;
        }

        if (m_imguiTextureCache.count(handle))
            return (void *)m_imguiTextureCache[handle];

        VkDescriptorSet ds = ImGui_ImplVulkan_AddTexture(
            vkTex->imageView,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        m_imguiTextureCache[handle] = ds;
        return (void *)ds;
    }
    MemoryRequirements VulkanDevice::textureMemoryRequirements(const TextureDesc &desc)
    {
        VkImageCreateInfo imageInfo = makeVkImageInfo(desc);

        VkImage image;
        checkVkResult(vkCreateImage(device, &imageInfo, nullptr, &image), "Failed to create virtual image");

        VkMemoryRequirements requirements;

        vkGetImageMemoryRequirements(device, image, &requirements);

        vkDestroyImage(device, image, nullptr);

        return MemoryRequirements{
            (uint64_t)requirements.size,
            (uint64_t)requirements.alignment,
            (uint32_t)requirements.memoryTypeBits};
    };
    RHISurface *VulkanDevice::createSurface(const NativeSurfaceDesc &desc)
    {

        if (!m_canPresent)
        {
            throw std::runtime_error("This device can not create a surface");
        }

        surface = new VulkanSurface(m_instance, desc, physicalDevice);

        if (!presentSupportedInQueue(physicalDevice, m_queueFamilyIndices.graphicsFamily.value(), surface->surface))
        {
            throw std::runtime_error("This device does not have support for a preset queue");
        }

        return surface;
    }

    RHIHeapHandle VulkanDevice::create(const HeapDesc &desc)
    {
        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = desc.sizeBytes;
        allocInfo.memoryTypeIndex = findVulkanMemoryType(physicalDevice, desc.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

        auto handle = m_heaps.add(std::make_unique<VulkanHeap>(this));
        auto heap = m_heaps.get(handle);

        assignHandle(*heap, handle);
        checkVkResult(vkAllocateMemory(device, &allocInfo, nullptr, &heap->memory), "Heap allocation failed");

        return handle;
    }

    RHIHeap *VulkanDevice::resolve(const RHIHeapHandle &handle)
    {
        return m_heaps.get(handle);
    }

    RHITextureHandle VulkanDevice::createTextureFromHeap(const RHIHeapHandle &heapHandle, const TextureDesc &desc, size_t offset)
    {
        auto vkHeap = m_heaps.get(heapHandle);

        assert(vkHeap != nullptr && "Heap not found");

        VkImageCreateInfo imageInfo = makeVkImageInfo(desc);
        VkImage image;
        checkVkResult(vkCreateImage(device, &imageInfo, nullptr, &image), "Failed to create aliased image");
        checkVkResult(vkBindImageMemory(device, image, vkHeap->memory, offset), "Failed to bind aliased image");
        auto handle = m_textures.add(std::make_unique<VulkanTexture>(this, image, desc));
        auto texture = m_textures.get(handle);

        assignHandle(*texture, handle);
        return handle;
    }

    void VulkanDevice::destroy(const RHIHeapHandle &handle)
    {
        m_heaps.retire(handle, m_frameNumber);
    }

    void VulkanDevice::collectGarbage()
    {
        if (m_frameNumber < kMaxFramesInFlight)
            return;
        auto completed = m_frameNumber - kMaxFramesInFlight;
        std::erase_if(m_imguiSetGraveyard, [&](const auto &entry)
                      {
    if (entry.second > completed) return false;
    ImGui_ImplVulkan_RemoveTexture(entry.first);
    return true; });
        m_textures.collect(completed);
        m_buffers.collect(completed);
        m_heaps.collect(completed);
        m_descriptorSets.collect(completed);
        m_descriptorLayouts.collect(completed);
        m_pipelines.collect(completed);
        m_computePipelines.collect(completed);
    }
}