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

// IGxFogPass on the native device (GxFogPass.h, GxFog.h): front halves here, the drawing one async command, stream-ordered with
// the draws around it.
#include "GxNativeDevice.h"

#include <cstring>

namespace GXRender { namespace Dev {

HRESULT GxNativeDevice::fogPrepare()
{
	if (!m_sceneInit)
		return E_NOTIMPL;
	const uint32_t slots = 4;   // one draw a frame; a slot is waited for before it is written again
	if (m_fog.state() == GxFog::Off) {
		m_fog.prepare(m_ctx, slots);
		m_fogUse.reset(slots);
	}
	const int s = m_fog.state();
	if (s == GxFog::Making)
		return S_FALSE;
	if (!m_fogNoted) {
		m_fogNoted = true;
		logLine("[GXFOG] %s: %s", s == GxFog::Ready ? "on" : "unavailable", m_fog.note().c_str());
	}
	return s == GxFog::Ready ? S_OK : E_FAIL;
}

HRESULT GxNativeDevice::fogDraw(const GxFogFrame* f)
{
	static_assert(sizeof(GxFogFrame) % alignof(GxFogFrame) == 0 && alignof(GxFogCloud) <= alignof(GxFogFrame), "one block: the frame, then its clouds");
	if (!f || !f->count || !f->clouds)
		return S_FALSE;
	const HRESULT ready = fogPrepare();
	if (ready != S_OK)
		return ready;
	if (!m_sceneTapped)
		return S_FALSE;   // no depth copy this frame
	D3DVIEWPORT8 vp = {};
	GetViewport(&vp);
	const uint32_t n = f->count < GX_FOG_MAX ? f->count : GX_FOG_MAX;
	m_fogCall.resize(sizeof(GxFogFrame) + n * sizeof(GxFogCloud));
	std::memcpy(m_fogCall.data(), f, sizeof(GxFogFrame));
	std::memcpy(m_fogCall.data() + sizeof(GxFogFrame), f->clouds, n * sizeof(GxFogCloud));
	csCopy([this, vp, n](const uint8_t* p, size_t) {
		GxFogFrame frame;
		std::memcpy(&frame, p, sizeof(frame));
		frame.count = n;
		frame.clouds = reinterpret_cast<const GxFogCloud*>(p + sizeof(frame));
		ensureFrame();
		Res::GxImage* const colour = m_wRt ? m_wRt->image() : nullptr;
		if (!colour || !m_scene.frame().depth)
			return;
		const uint32_t slot = m_fogUse.take(m_ctx, m_gx.nextUseValue());
		if (slot == ~0u)
			return;   // drawn already this frame
		const bool drew = m_fog.record(m_writer, m_gx, slot, *colour, m_wRt->attachmentView(), m_scene.frame(), vp, frame);
		if (drew && m_fogDrawn++ == 0)
			logLine("[GXFOG] first fog: %u clouds, small picture %ux%u for %ux%u x%u", m_fog.lastClouds(), m_fog.lowWidth(), m_fog.lowHeight(),
				colour->width, colour->height, unsigned(colour->samples));
	}, m_fogCall.data(), m_fogCall.size());
	return S_OK;
}

}} // namespace GXRender::Dev
