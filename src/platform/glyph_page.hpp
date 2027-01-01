#pragma once

#include <kumihimo/render/glyph_atlas.hpp>
#include <kumihimo/vulkan/renderer.hpp>
#include <vulkan/vulkan_raii.hpp>
#include <cstring>
#include <stdexcept>

namespace host {
namespace ra = vk::raii;

inline uint32_t memoryType(const ra::PhysicalDevice& physical, uint32_t mask, vk::MemoryPropertyFlags flags) {
    auto props = physical.getMemoryProperties();
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i)
        if ((mask & (1u << i)) && (props.memoryTypes[i].propertyFlags & flags) == flags) return i;
    throw std::runtime_error("No compatible Vulkan memory type");
}

// One frame in flight. Keep the binding stable and replace coverage only after retirement.
struct GlyphPage {
    ra::DeviceMemory stagingMemory{nullptr}, imageMemory{nullptr};
    ra::Buffer staging{nullptr};
    ra::Image image{nullptr};
    ra::ImageView view{nullptr};
    ra::Sampler sampler{nullptr};
    vk::Extent3D extent;
    static constexpr vk::ImageSubresourceRange range{vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1};

    GlyphPage(const ra::PhysicalDevice& physical, const ra::Device& device, kumihimo::VulkanRenderer& renderer,
              const kumihimo::GlyphAtlasPage& page)
        : extent(page.size, page.size, 1) {
        using Memory = vk::MemoryPropertyFlagBits;
        staging =
            ra::Buffer(device, vk::BufferCreateInfo({}, page.coverage.size(), vk::BufferUsageFlagBits::eTransferSrc));
        auto req = staging.getMemoryRequirements();
        stagingMemory = device.allocateMemory(
            {req.size, memoryType(physical, req.memoryTypeBits, Memory::eHostVisible | Memory::eHostCoherent)});
        staging.bindMemory(*stagingMemory, 0);

        constexpr auto format = vk::Format::eR8Unorm;
        image = ra::Image(device,
                          vk::ImageCreateInfo({}, vk::ImageType::e2D, format, extent, 1, 1, vk::SampleCountFlagBits::e1,
                                              vk::ImageTiling::eOptimal,
                                              vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled));
        req = image.getMemoryRequirements();
        imageMemory = device.allocateMemory({req.size, memoryType(physical, req.memoryTypeBits, Memory::eDeviceLocal)});
        image.bindMemory(*imageMemory, 0);
        // Sample one byte per texel as white with straight alpha.
        using C = vk::ComponentSwizzle;
        view = ra::ImageView(device, vk::ImageViewCreateInfo({}, *image, vk::ImageViewType::e2D, format,
                                                             {C::eOne, C::eOne, C::eOne, C::eR}, range));
        constexpr auto clamp = vk::SamplerAddressMode::eClampToEdge;
        sampler = ra::Sampler(device, vk::SamplerCreateInfo({}, vk::Filter::eLinear, vk::Filter::eLinear,
                                                            vk::SamplerMipmapMode::eNearest, clamp, clamp, clamp));
        auto errors = renderer.bind_image(page.image, *view, *sampler);
        if (!errors.empty()) throw std::runtime_error(errors.front().message);
    }

    void upload(const ra::CommandBuffer& cmd, const kumihimo::GlyphAtlasPage& page) {
        auto bytes = page.coverage.size();
        std::memcpy(stagingMemory.mapMemory(0, bytes), page.coverage.data(), bytes);
        stagingMemory.unmapMemory();
        using Stage = vk::PipelineStageFlagBits;
        using Layout = vk::ImageLayout;
        using Access = vk::AccessFlagBits;
        vk::ImageMemoryBarrier barrier({}, Access::eTransferWrite, Layout::eUndefined, Layout::eTransferDstOptimal,
                                       VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED, *image, range);
        cmd.pipelineBarrier(Stage::eTopOfPipe, Stage::eTransfer, {}, {}, {}, barrier);
        vk::BufferImageCopy copy(0, 0, 0, {vk::ImageAspectFlagBits::eColor, 0, 0, 1}, {}, extent);
        cmd.copyBufferToImage(*staging, *image, Layout::eTransferDstOptimal, copy);
        barrier.srcAccessMask = Access::eTransferWrite;
        barrier.dstAccessMask = Access::eShaderRead;
        barrier.oldLayout = Layout::eTransferDstOptimal;
        barrier.newLayout = Layout::eShaderReadOnlyOptimal;
        cmd.pipelineBarrier(Stage::eTransfer, Stage::eFragmentShader, {}, {}, {}, barrier);
    }
};
} // namespace host
