/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 GeneralsX contributors
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// GxFog.h.
#include "GxFog.h"

#include "GxFogMath.h"
#include "GxFormat.h"
#include "VkAllocPolicy.h"
#include "shaders/gx_fog.vert.h"
#include "shaders/gx_fog_blast.frag.h"
#include "shaders/gx_fog_depth.frag.h"
#include "shaders/gx_fog_march.frag.h"
#include "shaders/gx_fog_nuke.frag.h"
#include "shaders/gx_fog_up.frag.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace GXRender { namespace Dev {

namespace R = GXRender::Res;
namespace Rc = GXRender::Rec;

namespace {

static_assert(FogMath::kMax == int(GX_FOG_MAX) && FogMath::kGroundN == int(GX_FOG_GROUND_N), "GxFogPass.h and GxFogMath.h agree");
static_assert(sizeof(FogMath::Cloud) == 21 * 16 && sizeof(FogMath::Constants) == 14 * 16 + 96 * 21 * 16, "gx_fog_common.glsl's block");

const R::FormatInfo* smallFormat(int i)   // the small pictures: no D3D8 format maps to them
{
	static R::FormatInfo f[2];
	static const bool made = [] {
		f[0].vk = VK_FORMAT_R32_SFLOAT;
		f[0].blockBytes = 4;
		f[0].name = "R32F(fog depth)";
		f[1].vk = VK_FORMAT_R16G16B16A16_SFLOAT;
		f[1].blockBytes = 8;
		f[1].name = "RGBA16F(fog)";
		f[0].aspect = f[1].aspect = VK_IMAGE_ASPECT_COLOR_BIT;
		return true;
	}();
	(void)made;
	return &f[i];
}

enum { BlendNone = 0, BlendCloud, BlendScene };   // colour + below x alpha; Scene keeps the target's own alpha

} // namespace

void GxFog::prepare(Vk::VkCtx& ctx, uint32_t slots)
{
	if (state() != Off)
		return;
	m_ctx = &ctx;
	m_slots = slots;
	m_state.store(Making, std::memory_order_release);
	m_thread = std::thread([this] {
		const auto t0 = std::chrono::steady_clock::now();
		std::string why;
		const bool ok = make(&why);
		const long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
		m_note = ok ? "ready in " + std::to_string(ms) + " ms" : why;
		m_state.store(ok ? Ready : Failed, std::memory_order_release);
	});
}

bool GxFog::make(std::string* why)
{
	const VkDevice dev = m_ctx->device();
	auto module = [&](const uint32_t* code, size_t bytes) {
		VkShaderModuleCreateInfo ci = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
		ci.codeSize = bytes;
		ci.pCode = code;
		VkShaderModule m = VK_NULL_HANDLE;
		vkCreateShaderModule(dev, &ci, nullptr, &m);
		return m;
	};
	m_vs = module(spv_gx_fog_vert, sizeof(spv_gx_fog_vert));
	m_fsDepth = module(spv_gx_fog_depth_frag, sizeof(spv_gx_fog_depth_frag));
	m_fsMarch = module(spv_gx_fog_march_frag, sizeof(spv_gx_fog_march_frag));
	m_fsBlast = module(spv_gx_fog_blast_frag, sizeof(spv_gx_fog_blast_frag));
	m_fsNuke = VK_NULL_HANDLE;
	if (const char* file = std::getenv("XX_NUKE_SPV"))	// PROBE: a newer shader from a file
		if (FILE* in = std::fopen(file, "rb")) {
			std::vector<uint32_t> words(1 << 20);
			words.resize(std::fread(words.data(), 4, words.size(), in));
			std::fclose(in);
			std::fprintf(stderr, "[STEPS] nuke shader from a file, %u words\n", unsigned(words.size()));
			m_fsNuke = module(words.data(), words.size() * 4);
		}
	if (!m_fsNuke)
		m_fsNuke = module(spv_gx_fog_nuke_frag, sizeof(spv_gx_fog_nuke_frag));
	m_fsUp = module(spv_gx_fog_up_frag, sizeof(spv_gx_fog_up_frag));
	if (!m_vs || !m_fsDepth || !m_fsMarch || !m_fsBlast || !m_fsNuke || !m_fsUp) {
		*why = "shader modules";
		return false;
	}

	VkSamplerCreateInfo sc = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };   // the pictures are read with texelFetch
	sc.magFilter = sc.minFilter = VK_FILTER_NEAREST;
	sc.addressModeU = sc.addressModeV = sc.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	VkSamplerCreateInfo wc = sc;
	wc.magFilter = wc.minFilter = VK_FILTER_LINEAR;
	wc.addressModeU = wc.addressModeV = wc.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	VkDescriptorSetLayoutBinding b[5] = {};
	for (uint32_t i = 0; i < 5; ++i) {
		b[i].binding = i;
		b[i].descriptorType = i ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		b[i].descriptorCount = 1;
		b[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT | (i ? 0 : VK_SHADER_STAGE_VERTEX_BIT);
	}
	VkDescriptorSetLayoutCreateInfo lc = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
	lc.bindingCount = 5;
	lc.pBindings = b;
	const VkPushConstantRange pr = { VK_SHADER_STAGE_VERTEX_BIT, 0, 4 };
	VkPipelineLayoutCreateInfo pl = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
	pl.setLayoutCount = 1;
	pl.pSetLayouts = &m_setLayout;
	pl.pushConstantRangeCount = 1;
	pl.pPushConstantRanges = &pr;
	const VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, m_slots }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4 * m_slots } };
	VkDescriptorPoolCreateInfo pc = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
	pc.maxSets = m_slots;
	pc.poolSizeCount = 2;
	pc.pPoolSizes = ps;
	if (vkCreateSampler(dev, &sc, nullptr, &m_point) != VK_SUCCESS || vkCreateSampler(dev, &wc, nullptr, &m_wrap) != VK_SUCCESS ||
		vkCreateDescriptorSetLayout(dev, &lc, nullptr, &m_setLayout) != VK_SUCCESS ||
		vkCreatePipelineLayout(dev, &pl, nullptr, &m_layout) != VK_SUCCESS || vkCreateDescriptorPool(dev, &pc, nullptr, &m_pool) != VK_SUCCESS) {
		*why = "samplers / layouts / pool";
		return false;
	}
	m_sets.assign(m_slots, VK_NULL_HANDLE);
	const std::vector<VkDescriptorSetLayout> layouts(m_slots, m_setLayout);
	VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
	da.descriptorPool = m_pool;
	da.descriptorSetCount = m_slots;
	da.pSetLayouts = layouts.data();
	if (vkAllocateDescriptorSets(dev, &da, m_sets.data()) != VK_SUCCESS) {
		*why = "descriptor sets";
		return false;
	}

	// the constants, one slice per slot
	m_uboStride = (sizeof(FogMath::Constants) + 255) & ~VkDeviceSize(255);   // 256 covers every device's offset rule
	VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
	bi.size = m_uboStride * m_slots;
	bi.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
	VmaAllocationCreateInfo ai = {};
	ai.usage = VMA_MEMORY_USAGE_AUTO;
	ai.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
	VmaAllocationInfo info = {};
	if (Vk::gxCreateBuffer(m_ctx->allocator(), nullptr, "fog-constants", &bi, &ai, &m_ubo, &m_uboMem, &info) != VK_SUCCESS || !info.pMappedData) {
		*why = "constants buffer";
		return false;
	}
	m_uboMapped = static_cast<uint8_t*>(info.pMappedData);

	// the noise: into a staging buffer, copied by the first record
	const uint32_t n = uint32_t(FogMath::kNoise);
	bi.size = VkDeviceSize(n) * n * n * 4;
	bi.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	info = {};
	if (Vk::gxCreateBuffer(m_ctx->allocator(), nullptr, "fog-noise-staging", &bi, &ai, &m_staging, &m_stagingMem, &info) != VK_SUCCESS || !info.pMappedData) {
		*why = "noise staging";
		return false;
	}
	std::vector<unsigned char> noise(size_t(bi.size));
	FogMath::makeNoise(noise.data(), int(n));
	std::memcpy(info.pMappedData, noise.data(), noise.size());
	vmaFlushAllocation(m_ctx->allocator(), m_stagingMem, 0, VK_WHOLE_SIZE);
	VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
	ii.imageType = VK_IMAGE_TYPE_3D;
	ii.format = VK_FORMAT_R8G8B8A8_UNORM;
	ii.extent = { n, n, n };
	ii.mipLevels = ii.arrayLayers = 1;
	ii.samples = VK_SAMPLE_COUNT_1_BIT;
	ii.tiling = VK_IMAGE_TILING_OPTIMAL;
	ii.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
	VmaAllocationCreateInfo na = {};
	na.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
	if (Vk::gxCreateImage(m_ctx->allocator(), nullptr, "fog-noise", bi.size, &ii, &na, &m_noise, &m_noiseMem, nullptr) != VK_SUCCESS) {
		*why = "noise image";
		return false;
	}
	VkImageViewCreateInfo vc = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
	vc.image = m_noise;
	vc.viewType = VK_IMAGE_VIEW_TYPE_3D;
	vc.format = ii.format;
	vc.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
	if (vkCreateImageView(dev, &vc, nullptr, &m_noiseView) != VK_SUCCESS) {
		*why = "noise view";
		return false;
	}
	m_pDepth = pipeline(m_fsDepth, smallFormat(0)->vk, VK_SAMPLE_COUNT_1_BIT, BlendNone);
	m_pMarch = pipeline(m_fsMarch, smallFormat(1)->vk, VK_SAMPLE_COUNT_1_BIT, BlendCloud);
	m_pBlast = pipeline(m_fsBlast, smallFormat(1)->vk, VK_SAMPLE_COUNT_1_BIT, BlendCloud);
	m_pNuke = pipeline(m_fsNuke, smallFormat(1)->vk, VK_SAMPLE_COUNT_1_BIT, BlendCloud);
	if (!m_pDepth || !m_pMarch || !m_pBlast || !m_pNuke) {
		*why = "pipelines";
		return false;
	}
	return true;
}

VkPipeline GxFog::pipeline(VkShaderModule fs, VkFormat format, VkSampleCountFlagBits samples, int blend)
{
	VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO },
		{ VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } };
	st[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
	st[0].module = m_vs;
	st[0].pName = "main";
	st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	st[1].module = fs;
	st[1].pName = "main";
	VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
	ri.colorAttachmentCount = 1;
	ri.pColorAttachmentFormats = &format;
	VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
	VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
	ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
	vp.viewportCount = 1;
	vp.scissorCount = 1;
	VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
	rs.cullMode = VK_CULL_MODE_NONE;
	rs.polygonMode = VK_POLYGON_MODE_FILL;
	rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	rs.lineWidth = 1.0f;
	VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
	ms.rasterizationSamples = samples;
	VkPipelineColorBlendAttachmentState cb = {};
	cb.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT;
	if (blend != BlendScene)
		cb.colorWriteMask |= VK_COLOR_COMPONENT_A_BIT;
	cb.blendEnable = blend != BlendNone;
	cb.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
	cb.dstColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
	cb.colorBlendOp = VK_BLEND_OP_ADD;
	cb.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
	cb.dstAlphaBlendFactor = blend == BlendCloud ? VK_BLEND_FACTOR_SRC_ALPHA : VK_BLEND_FACTOR_ONE;
	cb.alphaBlendOp = VK_BLEND_OP_ADD;
	VkPipelineColorBlendStateCreateInfo cbs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
	cbs.attachmentCount = 1;
	cbs.pAttachments = &cb;
	const VkDynamicState dyn[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
	VkPipelineDynamicStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
	ds.dynamicStateCount = 2;
	ds.pDynamicStates = dyn;
	VkGraphicsPipelineCreateInfo pi = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
	pi.pNext = &ri;
	pi.stageCount = 2;
	pi.pStages = st;
	pi.pVertexInputState = &vi;
	pi.pInputAssemblyState = &ia;
	pi.pViewportState = &vp;
	pi.pRasterizationState = &rs;
	pi.pMultisampleState = &ms;
	pi.pColorBlendState = &cbs;
	pi.pDynamicState = &ds;
	pi.layout = m_layout;
	VkPipeline p = VK_NULL_HANDLE;
	if (vkCreateGraphicsPipelines(m_ctx->device(), VK_NULL_HANDLE, 1, &pi, nullptr, &p) != VK_SUCCESS)
		return VK_NULL_HANDLE;
	return p;
}

void GxFog::dropTargets(Rc::GxPacketWriter& w, R::GxResources& res)
{
	for (int i = 0; i < 2; ++i) {
		if (!m_low[i].image)
			continue;
		w.forget(&m_low[i]);
		if (const VkImageView v = m_lowView[i]) {
			const VkDevice dev = m_ctx->device();
			m_ctx->retire(Vk::QueueKind::Graphics, m_low[i].lastUse, [dev, v]() { vkDestroyImageView(dev, v, nullptr); });
		}
		m_low[i].destroy(res);
		m_low[i] = R::GxImage();
		m_lowView[i] = VK_NULL_HANDLE;
	}
}

bool GxFog::targets(Rc::GxPacketWriter& w, R::GxResources& res, uint32_t width, uint32_t height)
{
	if (m_low[1].image && m_low[1].width == width && m_low[1].height == height)
		return true;
	dropTargets(w, res);
	for (int i = 0; i < 2; ++i) {
		std::string why;
		if (!m_low[i].create(res, smallFormat(i), width, height, 1, VK_SAMPLE_COUNT_1_BIT,
				VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, &why)) {
			dropTargets(w, res);
			return false;
		}
		VkImageViewCreateInfo vc = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
		vc.image = m_low[i].image;
		vc.viewType = VK_IMAGE_VIEW_TYPE_2D;
		vc.format = smallFormat(i)->vk;
		vc.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		if (vkCreateImageView(m_ctx->device(), &vc, nullptr, &m_lowView[i]) != VK_SUCCESS) {
			m_lowView[i] = VK_NULL_HANDLE;
			dropTargets(w, res);
			return false;
		}
	}
	return true;
}

bool GxFog::record(Rc::GxPacketWriter& w, R::GxResources& res, uint32_t slot, R::GxImage& colour, VkImageView colourView,
	const GxSceneFrame& scene, const D3DVIEWPORT8& vp, const GxFogFrame& f)
{
	m_lastClouds = 0;
	if (state() != Ready || slot >= m_slots || !colourView || !colour.format || !scene.depth || !scene.depthImage ||
		scene.width != colour.width || scene.height != colour.height)
		return false;
	const float s = FogMath::scale(f.quality);
	const uint32_t lw = uint32_t(float(colour.width) * s) + 1, lh = uint32_t(float(colour.height) * s) + 1;
	FogMath::View v = {};
	v.p11 = f.proj._11;
	v.p22 = f.proj._22;
	v.p31 = f.proj._31;
	v.p32 = f.proj._32;
	v.p33 = f.proj._33;
	v.p34 = f.proj._34;
	v.p43 = f.proj._43;
	v.p44 = f.proj._44;
	v.minZ = vp.MinZ;
	v.maxZ = vp.MaxZ;
	v.vx = vp.X;
	v.vy = vp.Y;
	v.vw = vp.Width;
	v.vh = vp.Height;
	v.width = colour.width;
	v.height = colour.height;
	v.lowW = lw;
	v.lowH = lh;
	static thread_local FogMath::Constants constants;   // 32 KB
	const int n = FogMath::build(f, v, constants);
	if (n <= 0)
		return false;
	const uint64_t key = (uint64_t(colour.format->vk) << 8) | uint64_t(colour.samples);
	VkPipeline& up = m_up[key];
	if (!up)
		up = pipeline(m_fsUp, colour.format->vk, colour.samples, BlendScene);
	if (!up || !targets(w, res, lw, lh))
		return false;
	const VkDevice dev = m_ctx->device();
	const VkDeviceSize at = m_uboStride * slot;
	std::memcpy(m_uboMapped + at, &constants, FogMath::bytes(n));
	vmaFlushAllocation(m_ctx->allocator(), m_uboMem, at, m_uboStride);

	const VkDescriptorBufferInfo bi = { m_ubo, at, sizeof(FogMath::Constants) };
	const VkDescriptorImageInfo im[4] = { { m_point, scene.depthView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
		{ m_wrap, m_noiseView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }, { m_point, m_lowView[0], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
		{ m_point, m_lowView[1], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL } };
	VkWriteDescriptorSet wr[5] = {};
	for (uint32_t i = 0; i < 5; ++i) {
		wr[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		wr[i].dstSet = m_sets[slot];
		wr[i].dstBinding = i;
		wr[i].descriptorCount = 1;
		wr[i].descriptorType = i ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		wr[i].pBufferInfo = i ? nullptr : &bi;
		wr[i].pImageInfo = i ? &im[i - 1] : nullptr;
	}
	vkUpdateDescriptorSets(dev, 5, wr, 0, nullptr);

	const uint64_t use = res.nextUseValue();
	Rc::GxImageTracker& tr = w.tracker();
	auto pass = [&](VkCommandBuffer cmd, VkImageView target, uint32_t tw, uint32_t th, VkAttachmentLoadOp load, VkPipeline p, const VkRect2D& scissor,
		int whole, uint32_t vertices) {
		VkRenderingAttachmentInfo a = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
		a.imageView = target;
		a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		a.loadOp = load;
		a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		a.clearValue.color.float32[3] = 1.0f;   // no fog: nothing added, all of the scene kept
		VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO };
		ri.renderArea = { { 0, 0 }, { tw, th } };
		ri.layerCount = 1;
		ri.colorAttachmentCount = 1;
		ri.pColorAttachments = &a;
		vkCmdBeginRendering(cmd, &ri);
		const VkViewport view = { 0.f, 0.f, float(tw), float(th), 0.f, 1.f };
		vkCmdSetViewport(cmd, 0, 1, &view);
		vkCmdSetScissor(cmd, 0, 1, &scissor);
		if (p)
			vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 0, 1, &m_sets[slot], 0, nullptr);
		vkCmdPushConstants(cmd, m_layout, VK_SHADER_STAGE_VERTEX_BIT, 0, 4, &whole);
		if (p)
			vkCmdDraw(cmd, vertices, 1, 0, 0);
		for (int a = 0; !p && a < n; ) {   // the clouds, back to front, in runs of one kind
			const float kind = constants.clouds[a].c8[3];
			int b = a + 1;
			while (b < n && constants.clouds[b].c8[3] == kind)
				++b;
			vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, kind == float(GX_FOG_KIND_BLAST) ? m_pBlast : kind == float(GX_FOG_KIND_NUKE) ? m_pNuke : m_pMarch);
			vkCmdDraw(cmd, 6 * uint32_t(b - a), 1, 6 * uint32_t(a), 0);
			a = b;
		}
		vkCmdEndRendering(cmd);
	};
	R::GxImage* touched[1] = { &colour };
	w.outsideScope([&](VkCommandBuffer cmd) {
		if (m_staging) {   // once: the noise
			VkImageMemoryBarrier2 mb = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
			mb.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
			mb.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
			mb.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			mb.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			mb.srcQueueFamilyIndex = mb.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			mb.image = m_noise;
			mb.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
			VkDependencyInfo dep = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
			dep.imageMemoryBarrierCount = 1;
			dep.pImageMemoryBarriers = &mb;
			vkCmdPipelineBarrier2(cmd, &dep);
			VkBufferImageCopy c = {};
			c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
			c.imageExtent = { uint32_t(FogMath::kNoise), uint32_t(FogMath::kNoise), uint32_t(FogMath::kNoise) };
			vkCmdCopyBufferToImage(cmd, m_staging, m_noise, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
			mb.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
			mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
			mb.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
			mb.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
			mb.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			mb.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			vkCmdPipelineBarrier2(cmd, &dep);
			const VmaAllocator a = m_ctx->allocator();
			const VkBuffer sb = m_staging;
			const VmaAllocation sm = m_stagingMem;
			m_ctx->retire(Vk::QueueKind::Graphics, use, [a, sb, sm]() { vmaDestroyBuffer(a, sb, sm); });
			m_staging = VK_NULL_HANDLE;
			m_stagingMem = nullptr;
		}
		const VkRect2D whole = { { 0, 0 }, { lw, lh } };
		tr.need(*scene.depthImage, Rc::Use::sampled());
		tr.need(m_low[0], Rc::Use::colorAttachment(true));
		tr.flush(cmd);
		pass(cmd, m_lowView[0], lw, lh, VK_ATTACHMENT_LOAD_OP_DONT_CARE, m_pDepth, whole, 1, 6);
		tr.need(m_low[0], Rc::Use::sampled());
		tr.need(m_low[1], Rc::Use::colorAttachment(true));
		tr.flush(cmd);
		pass(cmd, m_lowView[1], lw, lh, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_NULL_HANDLE, whole, 0, 0);
		tr.need(m_low[1], Rc::Use::sampled());
		tr.need(colour, Rc::Use::colorAttachment(false));
		tr.flush(cmd);
		VkRect2D view = { { int32_t(vp.X), int32_t(vp.Y) }, { 0, 0 } };
		if (vp.X < colour.width && vp.Y < colour.height)
			view.extent = { vp.Width < colour.width - vp.X ? vp.Width : colour.width - vp.X, vp.Height < colour.height - vp.Y ? vp.Height : colour.height - vp.Y };
		pass(cmd, colourView, colour.width, colour.height, VK_ATTACHMENT_LOAD_OP_LOAD, up, view, 1, 6);
	}, touched, 1);
	for (R::GxImage* i : { scene.depthImage, &m_low[0], &m_low[1] })
		i->markUsed(use);
	for (R::GxImage& i : m_low)
		i.mainWrite = w.frameValue();
	m_lastClouds = uint32_t(n);
	return true;
}

void GxFog::shutdown(Rc::GxPacketWriter& w, R::GxResources& res)
{
	if (m_thread.joinable())
		m_thread.join();
	if (!m_ctx)
		return;
	dropTargets(w, res);
	const VkDevice dev = m_ctx->device();
	const VmaAllocator a = m_ctx->allocator();
	for (auto& kv : m_up)
		if (kv.second)
			vkDestroyPipeline(dev, kv.second, nullptr);
	m_up.clear();
	for (VkPipeline p : { m_pDepth, m_pMarch, m_pBlast, m_pNuke })
		if (p)
			vkDestroyPipeline(dev, p, nullptr);
	for (VkShaderModule m : { m_vs, m_fsDepth, m_fsMarch, m_fsBlast, m_fsNuke, m_fsUp })
		if (m)
			vkDestroyShaderModule(dev, m, nullptr);
	if (m_pool)
		vkDestroyDescriptorPool(dev, m_pool, nullptr);
	if (m_layout)
		vkDestroyPipelineLayout(dev, m_layout, nullptr);
	if (m_setLayout)
		vkDestroyDescriptorSetLayout(dev, m_setLayout, nullptr);
	for (VkSampler s : { m_point, m_wrap })
		if (s)
			vkDestroySampler(dev, s, nullptr);
	if (m_noiseView)
		vkDestroyImageView(dev, m_noiseView, nullptr);
	if (m_noise)
		vmaDestroyImage(a, m_noise, m_noiseMem);
	if (m_staging)
		vmaDestroyBuffer(a, m_staging, m_stagingMem);
	if (m_ubo)
		vmaDestroyBuffer(a, m_ubo, m_uboMem);
	m_pDepth = m_pMarch = m_pBlast = m_pNuke = VK_NULL_HANDLE;
	m_vs = m_fsDepth = m_fsMarch = m_fsBlast = m_fsNuke = m_fsUp = VK_NULL_HANDLE;
	m_pool = VK_NULL_HANDLE;
	m_layout = VK_NULL_HANDLE;
	m_setLayout = VK_NULL_HANDLE;
	m_point = m_wrap = VK_NULL_HANDLE;
	m_noiseView = VK_NULL_HANDLE;
	m_noise = VK_NULL_HANDLE;
	m_staging = m_ubo = VK_NULL_HANDLE;
	m_uboMapped = nullptr;
	m_sets.clear();
	m_ctx = nullptr;
	m_state.store(Off, std::memory_order_release);
}

}} // namespace GXRender::Dev
