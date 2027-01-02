// Zero Hour Remastered (wind, switches RemasterWind / RemasterWindStrength): the shared client wind. See W3DRemasterWind.h
// and W3DRemasterWindMath.h. DRAWING ONLY: reads the map name, the game's frame-time step and the trim level; writes nothing
// the game logic reads; no random numbers.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "Common/GlobalData.h"
#include "GameClient/GameClient.h"
#include "GameLogic/GameLogic.h"
#include "W3DDevice/GameClient/W3DRemasterWind.h"
#include "GameClient/GXBattlefieldLooks.h"

namespace
{
	int s_mode = -1;	///< the resolved switch (-1 = not read yet)
	const GXForgetSwitch s_again( &s_mode );
	int s_percent = 50;
	ZhrWind::Params s_params = ZhrWind::makeParams("", 50);
	uint32_t s_mapHash = 0;
	bool s_mapKnown = false;
	const char* s_mapPtr = nullptr;	///< TheGlobalData->m_mapName's text when last looked at
	float s_time = 0.0f;
	UnsignedInt s_lastFrame = 0xffffffffu;
	float s_weight = 1.0f;
	UnsignedInt s_lastMs = 0;

	void resolve()
	{
		s_mode = !TheGlobalData->m_headless && gxLooksSetting("Wind", 1) != 0 ? 1 : 0;
		const Int percent = gxLooksSetting("WindStrength", 50);
		s_percent = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
		if (s_mode)
			gxLooksLog("Wind: on, strength %d%% (one wind per map: trees lean and flutter, smoke drifts; drawing only)", s_percent);
		else
			gxLooksLog("Wind: off");
	}

	/// Once per drawn frame: follow the map, advance the clock, glide the trim weight.
	void refresh()
	{
		if (TheGameClient == nullptr || TheGlobalData == nullptr)
			return;
		const UnsignedInt frame = TheGameClient->getFrame();
		const char* mapName = TheGlobalData->m_mapName.str();
		if (frame == s_lastFrame && mapName == s_mapPtr)
			return;
		s_mapPtr = mapName;
		const uint32_t h = ZhrWind::nameHash(mapName);
		if (!s_mapKnown || h != s_mapHash)
		{
			s_mapKnown = true;
			s_mapHash = h;
			s_params = ZhrWind::makeParams(mapName, s_percent);
			if (mapName != nullptr && *mapName != 0)
			{
				float deg = atan2f(s_params.dirY, s_params.dirX) * 57.29578f;
				if (deg < 0.0f)
					deg += 360.0f;
				gxLooksLog("Wind: map '%s': the wind blows toward %.0f degrees, map strength %.2f x slider %d%% = %.2f",
					mapName, deg, s_params.mapBase, s_percent, s_params.strength);
			}
		}

		if (frame == s_lastFrame)
			return;	// only the map name was looked at again (a new map loads within one client frame)
		const bool first = s_lastFrame == 0xffffffffu;
		s_lastFrame = frame;

		// GeneralsX: the render clock, standing still while the game is paused
		const UnsignedInt nowMs = gxRenderNowMs();
		const bool paused = TheGameLogic != nullptr && TheGameLogic->isGamePaused();
		const float dt = (first || paused) ? 0.0f : (float)(nowMs - s_lastMs) * 0.001f;
		s_lastMs = nowMs;
		if (dt > 0.0f && dt < 1.0f)
		{
			s_time += dt;
			if (s_time > 100000.0f)
				s_time -= 100000.0f;	// keep float precision (the look has no long period worth keeping)
		}
	}
}

bool W3DRemasterWind_On()
{
	if (s_mode < 0)
	{
		if (TheGlobalData == nullptr)
			return false;
		resolve();
	}
	return s_mode == 1;
}

int W3DRemasterWind_StrengthPercent()
{
	W3DRemasterWind_On();
	return s_percent;
}

float W3DRemasterWind_Weight()
{
	if (!W3DRemasterWind_On())
		return 0.0f;
	refresh();
	return s_weight;
}

float W3DRemasterWind_Time()
{
	W3DRemasterWind_On();
	refresh();
	return s_time;
}

const ZhrWind::Params& W3DRemasterWind_Params()
{
	W3DRemasterWind_On();
	refresh();
	return s_params;
}

ZhrWind::Sample W3DRemasterWind_Sample(float x, float y)
{
	W3DRemasterWind_On();
	refresh();
	return ZhrWind::sample(s_params, x, y, s_time);
}
