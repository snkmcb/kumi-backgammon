#pragma once

#include "surface.hpp"
#include "glyph_page.hpp"
#include <vulkan/vulkan_raii.hpp>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <atomic>

namespace host {

inline std::atomic_uint validationErrors{};

inline VKAPI_ATTR VkBool32 VKAPI_CALL report(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                             VkDebugUtilsMessageTypeFlagsEXT,
                                             const VkDebugUtilsMessengerCallbackDataEXT* data, void*) {
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) ++validationErrors;
    std::cerr << data->pMessage << '\n';
    return VK_FALSE;
}

inline void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

inline std::vector<uint32_t> shader(const char* name) {
    wchar_t path[32768];
    require(GetModuleFileNameW(nullptr, path, 32768) != 0, "executable path");
    std::ifstream file(std::filesystem::path(path).parent_path() / "shaders" / name, std::ios::binary | std::ios::ate);
    auto n = static_cast<std::streamoff>(file.tellg());
    require(n > 0 && n % 4 == 0, name);
    std::vector<uint32_t> data(n / 4);
    require(bool(file.seekg(0).read(reinterpret_cast<char*>(data.data()), n)), name);
    return data;
}

struct Gpu {
    ra::Context loader;
    ra::Instance instance{nullptr};
    ra::DebugUtilsMessengerEXT messenger{nullptr};
    ra::SurfaceKHR surface{nullptr};
    ra::PhysicalDevice physical{nullptr};
    ra::Device device{nullptr};
    ra::Queue queue{nullptr};
    ra::CommandPool pool{nullptr};
    ra::CommandBuffer cmd{nullptr};
    ra::Semaphore acquired{nullptr};
    ra::QueryPool timestamps{nullptr};
    uint32_t timestampBits = 0;
    ra::Fence fence{nullptr};
    ra::RenderPass pass{nullptr};
    std::vector<GlyphPage> glyphPages;
    std::unique_ptr<VulkanRenderer> renderer;
    ra::SwapchainKHR chain{nullptr};
    std::vector<ra::ImageView> views;
    std::vector<ra::Framebuffer> buffers;
    std::vector<ra::Semaphore> ready;
    vk::Extent2D extent;
    uint64_t frame = 0;
    bool dirty = true;
    bool pending = false;
    static constexpr auto format = vk::Format::eB8G8R8A8Srgb;

    Gpu(HWND window, bool validate) {
        const char* extensions[] = {"VK_KHR_surface", "VK_KHR_win32_surface", "VK_EXT_debug_utils",
                                    "VK_EXT_validation_features"};
        const char* layer = "VK_LAYER_KHRONOS_validation";
        vk::ApplicationInfo app("BG-004", 1, nullptr, 0, VK_API_VERSION_1_3);
        vk::InstanceCreateInfo info({}, &app, validate ? 1 : 0, &layer, validate ? 4 : 2, extensions);
        auto sync = vk::ValidationFeatureEnableEXT::eSynchronizationValidation;
        vk::ValidationFeaturesEXT features(1, &sync);
        if (validate) info.pNext = &features;
        instance = ra::Instance(loader, info);
        if (validate) {
            VkDebugUtilsMessengerCreateInfoEXT debug{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
            debug.messageSeverity =
                VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
            debug.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                                VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                                VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
            debug.pfnUserCallback = report;
            messenger = instance.createDebugUtilsMessengerEXT(vk::DebugUtilsMessengerCreateInfoEXT(debug));
        }
        surface = ra::SurfaceKHR(instance, vk::Win32SurfaceCreateInfoKHR({}, GetModuleHandleW(nullptr), window));
        uint32_t family = 0;
        for (auto& candidate : instance.enumeratePhysicalDevices()) {
            auto families = candidate.getQueueFamilyProperties();
            for (uint32_t i = 0; i < families.size(); ++i) {
                if ((families[i].queueFlags & vk::QueueFlagBits::eGraphics) &&
                    candidate.getSurfaceSupportKHR(i, *surface)) {
                    physical = std::move(candidate);
                    family = i;
                    timestampBits = families[i].timestampValidBits;
                    break;
                }
            }
            if (*physical) break;
        }
        require(bool(*physical), "no presentation queue");
        std::cout << physical.getProperties().deviceName.data() << std::endl;
        float priority = 1;
        vk::DeviceQueueCreateInfo qi({}, family, 1, &priority);
        const char* swap = "VK_KHR_swapchain";
        device = ra::Device(physical, vk::DeviceCreateInfo({}, 1, &qi, 0, nullptr, 1, &swap));
        queue = device.getQueue(family, 0);
        pool = ra::CommandPool(device, vk::CommandPoolCreateInfo({}, family));
        auto commands = device.allocateCommandBuffers({*pool, vk::CommandBufferLevel::ePrimary, 1});
        cmd = std::move(commands.front());
        acquired = ra::Semaphore(device, vk::SemaphoreCreateInfo{});
        fence = ra::Fence(device, vk::FenceCreateInfo{});

        using Layout = vk::ImageLayout;
        vk::AttachmentDescription color({}, format, vk::SampleCountFlagBits::e1, vk::AttachmentLoadOp::eClear,
                                        vk::AttachmentStoreOp::eStore, vk::AttachmentLoadOp::eDontCare,
                                        vk::AttachmentStoreOp::eDontCare, Layout::eUndefined, Layout::ePresentSrcKHR);
        vk::AttachmentReference ref(0, Layout::eColorAttachmentOptimal);
        vk::SubpassDescription sub({}, vk::PipelineBindPoint::eGraphics, 0, nullptr, 1, &ref);
        auto stage = vk::PipelineStageFlagBits::eColorAttachmentOutput;
        vk::SubpassDependency dependency(VK_SUBPASS_EXTERNAL, 0, stage, stage, {},
                                         vk::AccessFlagBits::eColorAttachmentWrite);
        pass = ra::RenderPass(device, vk::RenderPassCreateInfo({}, 1, &color, 1, &sub, 1, &dependency));
        auto vs = shader("primitive.vertex.spv"), fs = shader("primitive.fragment.spv"),
             image = shader("primitive.image.spv");
        renderer = std::make_unique<VulkanRenderer>(VulkanContext{.physical_device = *physical,
                                                                  .device = *device,
                                                                  .render_pass = *pass,
                                                                  .format = VK_FORMAT_B8G8R8A8_SRGB,
                                                                  .vertex_spirv = vs,
                                                                  .fragment_spirv = fs,
                                                                  .image_spirv = image,
                                                                  .placeholder_text = false});
    }

    ~Gpu() {
        vkDeviceWaitIdle(*device);
        if (pending) renderer->retire(frame);
    }

    void complete() {
        if (!pending) return;
        require(device.waitForFences(*fence, true, UINT64_MAX) == vk::Result::eSuccess, "fence");
        device.resetFences(*fence);
        renderer->retire(frame);
        pending = false;
    }

    bool resize() {
        auto caps = physical.getSurfaceCapabilitiesKHR(*surface);
        extent = caps.currentExtent;
        if (!extent.width || !extent.height) return false;
        auto formats = physical.getSurfaceFormatsKHR(*surface);
        vk::SurfaceFormatKHR srgb(format, vk::ColorSpaceKHR::eSrgbNonlinear);
        require(std::find(formats.begin(), formats.end(), srgb) != formats.end(), "sRGB swapchain required");
        device.waitIdle();
        buffers.clear();
        views.clear();
        ready.clear();
        auto count = caps.minImageCount + 1;
        if (caps.maxImageCount) count = std::min(count, caps.maxImageCount);
        vk::SwapchainCreateInfoKHR info({}, *surface, count, format, srgb.colorSpace, extent, 1,
                                        vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferSrc,
                                        vk::SharingMode::eExclusive, 0, nullptr, caps.currentTransform,
                                        vk::CompositeAlphaFlagBitsKHR::eOpaque, vk::PresentModeKHR::eFifo, true,
                                        *chain);
        chain = ra::SwapchainKHR(device, info);
        for (auto image : chain.getImages()) {
            views.emplace_back(device, vk::ImageViewCreateInfo({}, image, vk::ImageViewType::e2D, format, {},
                                                               {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1}));
            buffers.emplace_back(
                device, vk::FramebufferCreateInfo({}, *pass, 1, &*views.back(), extent.width, extent.height, 1));
            ready.emplace_back(device, vk::SemaphoreCreateInfo{});
        }
        dirty = false;
        return true;
    }

    void draw(auto& scene, float scale, bool capture = false) {
        complete();
        if (dirty) {
            if (!resize()) return;
            scale = scene.deviceScale(scale, extent.width, extent.height);
            scene.resize(extent.width, extent.height, scale);
        }
        uint32_t i;
        auto result = vkAcquireNextImageKHR(*device, *chain, UINT64_MAX, *acquired, VK_NULL_HANDLE, &i);
        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            dirty = true;
            return;
        }
        require(result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR, "acquire");
        dirty = result == VK_SUBOPTIMAL_KHR;
        pool.reset();
        cmd.begin(vk::CommandBufferBeginInfo{});
        if (*timestamps) {
            cmd.resetQueryPool(*timestamps, 0, 2);
            cmd.writeTimestamp(vk::PipelineStageFlagBits::eTopOfPipe, *timestamps, 0);
        }
        auto atlas = checked(prepare_glyph_atlas(scene.frame(), scene.glyphs, scene.scale, {1}, {512, 16}));
        for (size_t page = 0; page < atlas.pages.size(); ++page) {
            if (page == glyphPages.size()) glyphPages.emplace_back(physical, device, *renderer, atlas.pages[page]);
            glyphPages[page].upload(cmd, atlas.pages[page]);
        }
        vk::ClearValue clear(vk::ClearColorValue(std::array<float, 4>{.012f, .055f, .066f, 1}));
        cmd.beginRenderPass({*pass, *buffers[i], {{0, 0}, extent}, 1, &clear}, vk::SubpassContents::eInline);
        renderer->set_target({*cmd, extent});
        auto errors = renderer->submit({++frame, scene.size, scene.scale}, atlas.draw_list);
        if (!errors.empty()) throw std::runtime_error(errors.front().message);
        cmd.endRenderPass();
        if (*timestamps) cmd.writeTimestamp(vk::PipelineStageFlagBits::eBottomOfPipe, *timestamps, 1);
        ra::DeviceMemory memory{nullptr};
        ra::Buffer pixels{nullptr};
        const uint32_t bytes = extent.width * extent.height * 4;
        if (capture) {
            pixels = ra::Buffer(device, vk::BufferCreateInfo({}, bytes, vk::BufferUsageFlagBits::eTransferDst));
            auto req = pixels.getMemoryRequirements();
            auto flags = vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent;
            memory = device.allocateMemory({req.size, memoryType(physical, req.memoryTypeBits, flags)});
            pixels.bindMemory(*memory, 0);
            const auto image = chain.getImages()[i];
            using Stage = vk::PipelineStageFlagBits;
            using Layout = vk::ImageLayout;
            vk::ImageMemoryBarrier barrier(vk::AccessFlagBits::eColorAttachmentWrite, vk::AccessFlagBits::eTransferRead,
                                           Layout::ePresentSrcKHR, Layout::eTransferSrcOptimal, VK_QUEUE_FAMILY_IGNORED,
                                           VK_QUEUE_FAMILY_IGNORED, image,
                                           {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1});
            cmd.pipelineBarrier(Stage::eColorAttachmentOutput, Stage::eTransfer, {}, {}, {}, barrier);
            vk::BufferImageCopy copy(0, 0, 0, {vk::ImageAspectFlagBits::eColor, 0, 0, 1}, {},
                                     {extent.width, extent.height, 1});
            cmd.copyImageToBuffer(image, Layout::eTransferSrcOptimal, *pixels, copy);
            std::swap(barrier.oldLayout, barrier.newLayout);
            barrier.srcAccessMask = vk::AccessFlagBits::eTransferRead;
            barrier.dstAccessMask = {};
            cmd.pipelineBarrier(Stage::eTransfer, Stage::eBottomOfPipe, {}, {}, {}, barrier);
        }
        cmd.end();
        vk::PipelineStageFlags stage = vk::PipelineStageFlagBits::eColorAttachmentOutput;
        queue.submit(vk::SubmitInfo(1, &*acquired, &stage, 1, &*cmd, 1, &*ready[i]), *fence);
        pending = true;
        vk::PresentInfoKHR present(1, &*ready[i], 1, &*chain, &i);
        result = vkQueuePresentKHR(*queue, &static_cast<const VkPresentInfoKHR&>(present));
        if (capture) {
            complete();
            BITMAPINFOHEADER header{
                sizeof(BITMAPINFOHEADER), LONG(extent.width), -LONG(extent.height), 1, 32, BI_RGB, bytes};
            constexpr DWORD offset = sizeof(BITMAPFILEHEADER) + sizeof(header);
            BITMAPFILEHEADER file{0x4d42, offset + bytes, 0, 0, offset};
            std::ofstream out(scene.captureFile, std::ios::binary);
            out.write(reinterpret_cast<const char*>(&file), sizeof(file));
            out.write(reinterpret_cast<const char*>(&header), sizeof(header));
            out.write(static_cast<const char*>(memory.mapMemory(0, bytes)), bytes);
            memory.unmapMemory();
            require(bool(out), "capture write");
        }
        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
            dirty = true;
        else
            require(result == VK_SUCCESS, "present");
    }
};
} // namespace host
