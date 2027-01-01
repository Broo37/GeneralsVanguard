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

// The 3D ground fog of IGxFogPass (GxFogPass.h) on the native device: three passes at the end of the world's transparents.
// 1) the scene's depth in a small picture, 2) the clouds marched into a small RGBA16F picture, 3) that picture over the world's
// colour, choosing by depth. Never asked for (Prepare) = nothing is created. Render-only.
#pragma once

#include "GxFogPass.h"
#include "GxPacketWriter.h"
#include "GxResources.h"
#include "GxSceneCopy.h"

#include <atomic>
#include <map>
#include <string>
#include <thread>
#include <vector>

namespace GXRender { namespace Dev {

class GxFog
{
public:
	enum State { Off = 0, Making, Ready, Failed };

	// FRONT: starts the thread that makes the noise, the layouts and the fixed pipelines (about half a second of one core).
	void prepare(Vk::VkCtx& ctx, uint32_t slots);
	int state() const { return m_state.load(std::memory_order_acquire); }
	const std::string& note() const { return m_note; }   // once state() is Ready or Failed
	// EXEC: records the fog of f over colour. False = nothing recorded (no cloud on the screen, or something is missing).
	bool record(Rec::GxPacketWriter& w, Res::GxResources& res, uint32_t slot, Res::GxImage& colour, VkImageView colourView,
		const GxSceneFrame& scene, const D3DVIEWPORT8& vp, const GxFogFrame& f);
	void dropTargets(Rec::GxPacketWriter& w, Res::GxResources& res);   // Reset: the small pictures go
	void shutdown(Rec::GxPacketWriter& w, Res::GxResources& res);      // the device idle; joins the thread
	uint32_t lastClouds() const { return m_lastClouds; }
	uint32_t lowWidth() const { return m_low[0].width; }
	uint32_t lowHeight() const { return m_low[0].height; }

private:
	bool make(std::string* why);   // the thread
	VkPipeline pipeline(VkShaderModule fs, VkFormat format, VkSampleCountFlagBits samples, int blend);
	bool targets(Rec::GxPacketWriter& w, Res::GxResources& res, uint32_t width, uint32_t height);

	Vk::VkCtx* m_ctx = nullptr;
	std::thread m_thread;
	std::atomic<int> m_state { Off };
	std::string m_note;
	uint32_t m_slots = 0;

	VkImage m_noise = VK_NULL_HANDLE;
	VmaAllocation m_noiseMem = nullptr;
	VkImageView m_noiseView = VK_NULL_HANDLE;
	VkBuffer m_staging = VK_NULL_HANDLE;   // the noise until the first record
	VmaAllocation m_stagingMem = nullptr;
	VkBuffer m_ubo = VK_NULL_HANDLE;
	VmaAllocation m_uboMem = nullptr;
	uint8_t* m_uboMapped = nullptr;
	VkDeviceSize m_uboStride = 0;
	VkSampler m_point = VK_NULL_HANDLE, m_wrap = VK_NULL_HANDLE;
	VkDescriptorSetLayout m_setLayout = VK_NULL_HANDLE;
	VkPipelineLayout m_layout = VK_NULL_HANDLE;
	VkDescriptorPool m_pool = VK_NULL_HANDLE;
	std::vector<VkDescriptorSet> m_sets;
	VkShaderModule m_vs = VK_NULL_HANDLE, m_fsDepth = VK_NULL_HANDLE, m_fsMarch = VK_NULL_HANDLE, m_fsBlast = VK_NULL_HANDLE, m_fsNuke = VK_NULL_HANDLE, m_fsUp = VK_NULL_HANDLE;
	VkPipeline m_pDepth = VK_NULL_HANDLE, m_pMarch = VK_NULL_HANDLE, m_pBlast = VK_NULL_HANDLE, m_pNuke = VK_NULL_HANDLE;
	std::map<uint64_t, VkPipeline> m_up;   // by the world's format and sample count

	Res::GxImage m_low[2];                 // view depth (R32F), fog (RGBA16F)
	VkImageView m_lowView[2] = { VK_NULL_HANDLE, VK_NULL_HANDLE };
	uint32_t m_lastClouds = 0;
};

}} // namespace GXRender::Dev
