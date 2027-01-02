/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 0 Hour Remastered contributors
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

// W3DRemasterGasFog.h. The fields are followed as 0 Hour Remastered does (its W3DRemasterGasClouds.cpp / W3DRemasterGasSink.cpp);
// the drawing is the native device's (GxFogPass.h). Reads the game's particle systems while they are drawn; no random numbers.

#include <math.h>
#include <string.h>
#include <iterator>
#include <unordered_map>

#include "Common/GlobalData.h"
#include "GameClient/GXBattlefieldLooks.h"
#include "GameClient/ParticleSys.h"
#include "GameClient/View.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/TerrainLogic.h"
#include "W3DDevice/GameClient/GxFogPass.h"
#include "W3DDevice/GameClient/W3DRemasterBigBlast.h"
#include "W3DDevice/GameClient/W3DRemasterGasFog.h"
#include "W3DDevice/GameClient/W3DRemasterGasMath.h"
#include "W3DDevice/GameClient/W3DRemasterWind.h"
#include "W3DDevice/GameClient/W3DShadow.h"
#include "WW3D2/camera.h"
#include "WW3D2/dx8wrapper.h"
#include "WW3D2/rinfo.h"

namespace
{
	struct Field
	{
		bool used;
		int kind, role;
		float x, y, z, radius, drawRadius;
		float toX, toY;	///< where its newest system stands: a cloud's fog drifts there
		float colour[3];
		float ground[ZHRGas::GROUND_N * ZHRGas::GROUND_N];	///< the ground minus z
		int firstFrame, lastNewFrame;
		float strongest;	///< the strongest its fog was drawn: the puddles give way by it
		unsigned int maxSystemId, seed, serial;
	};

	struct Followed	///< a gas particle system seen before
	{
		int field;				///< its slot in s_fields; -1 = a stream's puddle
		unsigned int serial;	///< that field's: another number there = its field has ended
		int lastSeen;
		bool hidden;			///< the fog took its place: it does not come back
	};

	int s_mode = -1;			///< GXHud.ini ToxinFog, read once
	const GXForgetSwitch s_again( &s_mode );
	int s_thickness = 2;
	IGxFogPass* s_pass = nullptr;
	bool s_asked = false, s_dead = false, s_wanted = false, s_armed = false, s_drawn = false;
	Field s_fields[ZHRGas::MAX_FIELDS];
	std::unordered_map<const ParticleSystemTemplate*, unsigned char> s_kinds;	///< templates live as long as the game
	std::unordered_map<unsigned int, Followed> s_followed;	///< by system id
	int s_lastFrame = -1, s_step = 0;	///< frames at 30 a second; how many since the last picture
	unsigned int s_fieldsTotal = 0;

	void resolve()
	{
		const Int mode = TheGlobalData->m_headless ? 0 : gxLooksSetting("ToxinFog", 0);
		s_mode = mode < 0 ? 0 : (mode > 2 ? 2 : mode);
		s_thickness = gxLooksSetting("ToxinFogThickness", 2);
		gxLooksLog("ToxinFog: %s", s_mode == 0 ? "off" : (s_mode == 1 ? "on, fast (toxin and anthrax fields are 3D ground fog; Native renderer only)"
			: "on, fine (toxin and anthrax fields are 3D ground fog; Native renderer only)"));
	}

	/// The device's fog, asked for once per device. Null on Classic.
	IGxFogPass* pass()
	{
		if (s_asked)
			return s_pass;
		s_asked = true;
		DX8Ring::Drain();
		IDirect3DDevice8* dev = DX8Wrapper::_Get_D3D_Device8();
		void* p = nullptr;
		if (dev != nullptr && SUCCEEDED(dev->QueryInterface(IID_GxFogPass, &p)))
			s_pass = static_cast<IGxFogPass*>(p);
		if (s_pass == nullptr)
			gxLooksLog("ToxinFog, BigBlasts: not on this renderer (Native only): the classic puddles and blasts stay");
		else if (FAILED(s_pass->Prepare()))
			s_dead = true;
		return s_pass;
	}

	ZHRGas::Gas gasOf(ParticleSystem* sys)
	{
		ZHRGas::Gas gas = { ZHRGas::KIND_NONE, ZHRGas::ROLE_NONE };
		const ParticleSystemTemplate* tmpl = sys->getTemplate();
		if (tmpl == nullptr)
			return gas;
		const auto it = s_kinds.find(tmpl);
		if (it != s_kinds.end())
		{
			gas.kind = it->second / ZHRGas::ROLE_COUNT;
			gas.role = it->second % ZHRGas::ROLE_COUNT;
			return gas;
		}
		gas = ZHRGas::classify(tmpl->getName().str());
		// puddles lie on the ground, clouds stand; a fog's systems are sent out over a cylinder
		const bool stands = sys->getParticleAlignment() == ParticleSystemInfo::PARTICLE_ALIGNMENT_BILLBOARD;
		if (stands != (gas.role == ZHRGas::ROLE_CLOUD) || (gas.role != ZHRGas::ROLE_PUDDLE && sys->getEmisionVolumeType() != ParticleSystemInfo::CYLINDER))
		{
			gas.kind = ZHRGas::KIND_NONE;
			gas.role = ZHRGas::ROLE_NONE;
		}
		s_kinds[tmpl] = (unsigned char)(gas.kind * ZHRGas::ROLE_COUNT + gas.role);
		return gas;
	}

	float groundAt(float x, float y)
	{
		Real waterZ = 0.0f;	// over water the fog lies on the water
		return TheTerrainLogic->isUnderwater(x, y, &waterZ) ? waterZ : TheTerrainLogic->getGroundHeight(x, y);
	}

	void layOnGround(Field& f)
	{
		if (TheTerrainLogic == nullptr)
			return;
		float height[ZHRGas::GROUND_N * ZHRGas::GROUND_N], sum = 0.0f;
		for (int j = 0; j < ZHRGas::GROUND_N; ++j)
			for (int i = 0; i < ZHRGas::GROUND_N; ++i)
			{
				const float z = groundAt(f.x + ZHRGas::groundNode(i, f.drawRadius), f.y + ZHRGas::groundNode(j, f.drawRadius));
				height[j * ZHRGas::GROUND_N + i] = z;
				sum += z;
			}
		f.z = sum / (float)(ZHRGas::GROUND_N * ZHRGas::GROUND_N);
		for (int k = 0; k < ZHRGas::GROUND_N * ZHRGas::GROUND_N; ++k)
			f.ground[k] = height[k] - f.z;
	}

	void start(Field& f, const ZHRGas::Gas& gas, ParticleSystem* sys, const Coord3D& pos, float radius, int now, unsigned int seed)
	{
		memset(&f, 0, sizeof(f));
		f.used = true;
		f.kind = gas.kind;
		f.role = gas.role;
		f.x = f.toX = pos.x;
		f.y = f.toY = pos.y;
		f.z = pos.z;
		f.radius = radius;
		// a puddle's size at mid-life: it starts at Size and grows by SizeRate a frame
		const float size = 0.5f * (sys->m_startSize.getMinimumValue() + sys->m_startSize.getMaximumValue());
		const float rate = 0.5f * (sys->m_sizeRate.getMinimumValue() + sys->m_sizeRate.getMaximumValue());
		const float life = 0.5f * (sys->m_lifetime.getMinimumValue() + sys->m_lifetime.getMaximumValue());
		f.drawRadius = ZHRGas::drawRadius(radius, size + rate * life * 0.5f);
		layOnGround(f);
		float best = -1.0f, rgb[3] = { 0.0f, 0.0f, 0.0f };
		for (int i = 0; i < MAX_KEYFRAMES; ++i)
		{
			const RGBColor& c = sys->m_colorKey[i].color;
			const float top = c.red > c.green ? (c.red > c.blue ? c.red : c.blue) : (c.green > c.blue ? c.green : c.blue);
			if (top > best)
			{
				best = top;
				rgb[0] = c.red;
				rgb[1] = c.green;
				rgb[2] = c.blue;
			}
		}
		float tint[3];
		ZHRGas::pictureTint(sys->getParticleTypeName().str(), tint);
		ZHRGas::fogColour(gas.kind, rgb[0] * tint[0], rgb[1] * tint[1], rgb[2] * tint[2], f.colour, f.role);
		f.firstFrame = f.lastNewFrame = now;
		f.maxSystemId = (unsigned int)sys->getSystemID();
		f.seed = seed;
		f.serial = ++s_fieldsTotal;
		if (s_fieldsTotal <= 24)
			gxLooksLog("ToxinFog: field %u: %s at %.0f,%.0f radius %.0f (fog %.0f, %.0f high)", s_fieldsTotal, sys->getTemplate()->getName().str(),
				f.x, f.y, radius, f.drawRadius, ZHRGas::fogHeight(f.drawRadius, f.role));
	}

	void toCloud(const Field& f, float strength, float sunMax, GxFogCloud& c)
	{
		const ZHRGas::DensityLook look = ZHRGas::densityLook(s_thickness);
		memset(&c, 0, sizeof(c));
		c.x = f.x;
		c.y = f.y;
		c.z = f.z;
		c.radius = f.drawRadius * ZHRGas::FOG_RADIUS;
		c.height = ZHRGas::fogHeight(f.drawRadius, f.role);
		c.opacity = strength * look.opacity;
		c.density = look.density;
		c.noiseScale = ZHRGas::noiseScale(f.drawRadius, f.role);
		c.churn = 1.0f;
		c.shadow = 0.2f;
		c.seed = (float)(f.seed % 1000u);
		const float glow = ZHRGas::glowForSun(sunMax) * look.glow;
		for (int k = 0; k < 3; ++k)
		{
			c.lit[k] = f.colour[k] * 0.95f + 0.03f;	// the tops keep the field's own colour, the shaded parts are deep
			c.shade[k] = f.colour[k] * 0.3f;
			c.glow[k] = f.colour[k] * glow;
		}
		c.glowZ = f.z + c.height * 0.15f;
		c.glowRadius = f.drawRadius * 2.0f;
		c.shape[0] = 0.35f;
		c.shape[1] = 0.25f;
		c.shape[2] = look.heavy;
		c.shape[3] = look.seeThrough;
		c.shape[4] = look.bottomClear;
		c.shape[5] = ZHRGas::clearBand(c.height);
		static_assert(sizeof(c.ground) == sizeof(f.ground), "the ground grids agree");
		memcpy(c.ground, f.ground, sizeof(c.ground));
	}
}

namespace
{
	/// The field a new system belongs to, the nearest one, or -1
	int fieldOf(int kind, float x, float y, float radius)
	{
		int best = -1;
		float bestDist = 0.0f;
		for (int i = 0; i < ZHRGas::MAX_FIELDS; ++i)
		{
			const Field& f = s_fields[i];
			if (!f.used || f.kind != kind || !ZHRGas::sameField(f.toX, f.toY, f.radius, x, y, radius))
				continue;
			const float dx = f.toX - x, dy = f.toY - y, dist = dx * dx + dy * dy;
			if (best < 0 || dist < bestDist)
			{
				best = i;
				bestDist = dist;
			}
		}
		return best;
	}

	/// How much of a stream's puddle at (x, y) is drawn: as much as the thickest fog over it leaves
	float puddleAt(float x, float y)
	{
		float share = 1.0f;
		for (const Field& f : s_fields)
		{
			const float dx = f.x - x, dy = f.y - y, r = f.drawRadius * 0.9f;
			if (f.used && dx * dx + dy * dy <= r * r)
			{
				const float s = ZHRGas::puddles(f.strongest);
				if (s < share)
					share = s;
			}
		}
		return share;
	}

	/// Switched off in the match: every field shows its flat puddles again.
	void dropFields()
	{
		if (s_mode != 0 || s_followed.empty())
			return;
		for (Field& f : s_fields)
			f.used = false;
		s_followed.clear();
	}

	bool begin()
	{
		if (s_mode < 0)
		{
			if (TheGlobalData == nullptr)
				return false;
			resolve();
		}
		const bool blasts = W3DRemasterBigBlast_On();	// asked always: the first time is what makes it listen
		if ((s_mode == 0 && !blasts) || s_dead || TheGameLogic == nullptr || TheParticleSystemManager == nullptr || pass() == nullptr)
			return false;
		const int now = (int)(TheGameLogic->getFrame() / (UnsignedInt)(LOGICFRAMES_PER_SECOND / BaseFps));	// 30 a second at any rate
		if (now < s_lastFrame || now > s_lastFrame + 300)	// another game
		{
			for (Field& f : s_fields)
				f.used = false;
			s_followed.clear();
			s_lastFrame = now;
		}
		s_step = now - s_lastFrame;
		s_lastFrame = now;
		return true;
	}

	void follow(ParticleSystem* sys)
	{
		const ZHRGas::Gas gas = gasOf(sys);
		if (gas.role == ZHRGas::ROLE_NONE)
			return;
		const unsigned int id = (unsigned int)sys->getSystemID();
		const auto seen = s_followed.find(id);
		if (seen != s_followed.end())
		{
			seen->second.lastSeen = s_lastFrame;
			return;
		}
		if (gas.role == ZHRGas::ROLE_PUDDLE)
			return;
		const float radius = sys->m_emissionVolume.cylinder.radius;
		if (!(radius > 0.5f))
			return;
		Coord3D pos;
		sys->getPosition(&pos);
		if (gas.role == ZHRGas::ROLE_CLOUD && TheTerrainLogic != nullptr && pos.z > groundAt(pos.x, pos.y) + ZHRGas::CLOUD_ABOVE_GROUND)
			return;
		int slot = fieldOf(gas.kind, pos.x, pos.y, radius);
		if (slot >= 0)
		{
			Field& f = s_fields[slot];
			if (id > f.maxSystemId)
			{
				f.maxSystemId = id;
				f.lastNewFrame = s_lastFrame;
				if (gas.role == ZHRGas::ROLE_CLOUD || gas.role == ZHRGas::ROLE_RING)
				{
					f.toX = pos.x;
					f.toY = pos.y;
				}
			}
		}
		for (int i = 0; slot < 0 && i < ZHRGas::MAX_FIELDS; ++i)	// more fields than that: the rest keep the classic puddles only
			if (!s_fields[i].used)
			{
				start(s_fields[i], gas, sys, pos, radius, s_lastFrame, (unsigned int)i * 2654435761u + (unsigned int)s_lastFrame);
				slot = i;
			}
		if (slot < 0)
			return;
		const Followed followed = { slot, s_fields[slot].serial, s_lastFrame, false };
		s_followed[id] = followed;
	}

	/// Moving fields go on towards their newest system
	void drift()
	{
		if (s_step <= 0)
			return;
		for (Field& f : s_fields)
		{
			const float dx = f.toX - f.x, dy = f.toY - f.y;
			if (!f.used || dx * dx + dy * dy < 0.01f)
				continue;
			const float k = ZHRGas::driftShare(f.role, s_step);
			f.x += dx * k;
			f.y += dy * k;
			layOnGround(f);
		}
	}

	/// Particle systems that are gone are forgotten, now and then
	void forget()
	{
		static int s_nextFrame = 0;
		if (s_lastFrame < s_nextFrame && s_lastFrame > s_nextFrame - 90)
			return;
		s_nextFrame = s_lastFrame + 60;
		for (auto it = s_followed.begin(); it != s_followed.end(); )
			it = it->second.lastSeen < s_lastFrame - 60 ? s_followed.erase(it) : std::next(it);
	}
}

void W3DRemasterGasFog_NewFrame()
{
	s_armed = true;
}

bool W3DRemasterGasFog_Drawn()
{
	return s_drawn && s_mode > 0;	// (the pass may have drawn blasts only)
}

float W3DRemasterGasFog_Puddles(ParticleSystem* sys)
{
	const ZHRGas::Gas gas = gasOf(sys);
	if (gas.role == ZHRGas::ROLE_NONE)
		return 1.0f;
	const unsigned int id = (unsigned int)sys->getSystemID();
	const auto it = s_followed.find(id);
	if (it != s_followed.end())
	{
		Followed& known = it->second;
		if (known.hidden)
			return 0.0f;
		if (known.field < 0 || !s_fields[known.field].used || s_fields[known.field].serial != known.serial)
			return 1.0f;	// its field ended before the fog had taken over
		const float share = ZHRGas::puddles(s_fields[known.field].strongest);
		known.hidden = share < 0.02f;
		return share;
	}
	if (gas.role != ZHRGas::ROLE_PUDDLE)
		return 1.0f;	// high in the air, or more fields than the fog follows
	Coord3D pos;
	sys->getPosition(&pos);
	const float share = puddleAt(pos.x, pos.y);
	if (share < 0.02f)
	{
		const Followed covered = { -1, 0, s_lastFrame, true };
		s_followed[id] = covered;
	}
	return share;
}

void W3DRemasterGasFog_Draw(RenderInfoClass& rinfo)
{
	if (!s_armed)
		return;
	s_armed = false;
	s_drawn = false;
	W3DRemasterBigBlast_Drawn(false);
	if (!begin())
	{
		dropFields();
		if (s_mode == 0 && s_wanted && s_pass != nullptr)	// (and no 3D blasts: begin())
		{
			s_wanted = false;
			DX8Ring::Drain();
			s_pass->Want(FALSE);
		}
		return;
	}
	if (s_mode != 0)
	{
		for (ParticleSystem* sys : TheParticleSystemManager->getRenderableSystems())	// on the screen or not
			if (sys != nullptr)
				follow(sys);
		drift();
		forget();
	}
	else
		dropFields();
	const RGBColor& a = TheGlobalData->m_terrainAmbient[0];
	const RGBColor& d = TheGlobalData->m_terrainDiffuse[0];
	const float amb[3] = { a.red, a.green, a.blue }, dif[3] = { d.red, d.green, d.blue };
	const float sunMax = dif[0] > dif[1] ? (dif[0] > dif[2] ? dif[0] : dif[2]) : (dif[1] > dif[2] ? dif[1] : dif[2]);
	static GxFogCloud clouds[GX_FOG_MAX];
	static_assert((int)GX_FOG_MAX == ZHRGas::MAX_FIELDS && (int)GX_FOG_GROUND_N == ZHRGas::GROUND_N, "GxFogPass.h agrees");
	GxFogFrame frame;
	memset(&frame, 0, sizeof(frame));
	bool any = false;
	for (Field& f : s_fields)
	{
		if (!f.used)
			continue;
		const float s = ZHRGas::strength(s_lastFrame, f.firstFrame, f.lastNewFrame);
		if (s < 0.0f)
		{
			for (auto& known : s_followed)	// what is left of its puddles does not come back
				if (known.second.field == (int)(&f - s_fields) && known.second.serial == f.serial && f.strongest > 0.5f)
					known.second.hidden = true;
			f.used = false;
			continue;
		}
		any = true;
		if (s > 0.004f)
			toCloud(f, s, sunMax, clouds[frame.count++]);
	}
	bool blasts = false;
	frame.count += W3DRemasterBigBlast_Clouds(clouds + frame.count, GX_FOG_MAX - frame.count, blasts);
	any = any || blasts;
	if (any != s_wanted)	// the depth copy costs a little every frame: only while there is a field or a blast
	{
		s_wanted = any;
		DX8Ring::Drain();
		s_pass->Want(any ? TRUE : FALSE);
	}
	if (frame.count == 0)
	{
		s_drawn = true;	// nothing to draw is no failure: what is left of a field or a blast that ended does not come back
		W3DRemasterBigBlast_Drawn(true);
		return;
	}

	frame.quality = s_mode == 2 ? 1u : 0u;
	frame.time = W3DRemasterWind_Time();
	Matrix3D view;
	rinfo.Camera.Get_View_Matrix(&view);
	for (int r = 0; r < 3; ++r)
		for (int k = 0; k < 4; ++k)
			frame.view[r * 4 + k] = view[r][k];
	Matrix4x4 proj;
	rinfo.Camera.Get_D3D_Projection_Matrix(&proj);
	const Matrix4x4 projT = proj.Transpose();	// as CameraClass::Apply hands it to the device
	static_assert(sizeof(frame.proj) == sizeof(projT), "4 x 4 floats");
	memcpy(&frame.proj, &projT, sizeof(frame.proj));
	const Vector3 light = TheW3DShadowManager != nullptr ? TheW3DShadowManager->getLightPosWorld(0) : Vector3(0.3f, 0.2f, 1.0f);
	frame.sunTowards[0] = light.X;	// the map's sun stands 10000 units away
	frame.sunTowards[1] = light.Y;
	frame.sunTowards[2] = light.Z;
	for (int k = 0; k < 3; ++k)
	{
		frame.sunColor[k] = dif[k] * 1.1f;
		frame.skyColor[k] = amb[k] * 1.15f + 0.05f;
		frame.groundColor[k] = dif[k] * 0.25f + amb[k] * 0.2f;
	}
	frame.clouds = clouds;
	DX8Ring::Drain();	// a direct device call
	const HRESULT hr = s_pass->Draw(&frame);
	s_dead = FAILED(hr);
	if (hr != S_OK)	// not ready yet, or no depth this time: the puddles stay
		return;
	s_drawn = true;
	W3DRemasterBigBlast_Drawn(true);
	for (Field& f : s_fields)
	{
		const float s = f.used ? ZHRGas::strength(s_lastFrame, f.firstFrame, f.lastNewFrame) : 0.0f;
		if (s > f.strongest)
			f.strongest = s;
	}
}

void W3DRemasterGasFog_Release()
{
	if (s_pass != nullptr)
		s_pass->Release();
	s_pass = nullptr;
	s_asked = s_dead = s_wanted = s_armed = s_drawn = false;
}
