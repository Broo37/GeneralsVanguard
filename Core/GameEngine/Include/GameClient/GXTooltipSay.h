/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 TheSuperHackers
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

#pragma once

// What the faction girl says about a unit on its tooltip card: one short line picked from the card's own numbers
// (GameClient/GXTooltipCard.h), in the voice of the player's girl (GameClient/GXGirl.h).
// Nothing of the game is used here, so this header can be built and tested on its own.

#include <string>

#include "GameClient/GXGirl.h"
#include "GameClient/GXTooltipCard.h"

namespace GXTooltipSay
{

/// The one thing worth telling about a unit, most telling first.
enum Point
{
	P_ATTACK,		///< hits hardest of the buttons shown
	P_TANK,			///< takes the most
	P_RANGE,		///< reaches farthest
	P_NO_WEAPON,	///< cannot fight
	P_AIR_ONLY,		///< hits aircraft only
	P_BOTH,			///< hits ground and air
	P_FAST,			///< the fastest
	P_GROUND_ONLY,	///< cannot hit aircraft
	P_PLAIN,		///< nothing stands out
	P_COUNT
};

/// `building`: a building is told about only for what its weapon does; P_COUNT = nothing to say.
inline Point pointOf( const GXTooltipCard::Stats &stats, const GXTooltipCard::Best &best, bool building = false )
{
	const bool armed = stats.has[GXTooltipCard::STAT_ATTACK] || stats.has[GXTooltipCard::STAT_RANGE];
	if( building && !armed )
		return P_COUNT;
	if( best.crown( stats, GXTooltipCard::STAT_ATTACK ) )
		return P_ATTACK;
	if( !building && best.crown( stats, GXTooltipCard::STAT_HP ) )
		return P_TANK;
	if( best.crown( stats, GXTooltipCard::STAT_RANGE ) )
		return P_RANGE;
	if( !armed )
		return P_NO_WEAPON;
	if( stats.labelled && stats.air && !stats.ground )
		return P_AIR_ONLY;
	if( stats.labelled && stats.air && stats.ground )
		return P_BOTH;
	if( !building && best.crown( stats, GXTooltipCard::STAT_SPEED ) )
		return P_FAST;
	if( stats.labelled && stats.ground && !stats.air )
		return P_GROUND_ONLY;
	return building ? P_COUNT : P_PLAIN;
}

/// Does the line get the "cannot hit aircraft" tail? Only where the point itself did not say what it hits.
inline bool noAirTail( const GXTooltipCard::Stats &stats, Point point )
{
	return ( point == P_ATTACK || point == P_TANK || point == P_RANGE || point == P_FAST )
			&& stats.labelled && stats.ground && !stats.air;
}

inline const wchar_t *pointLine( GXGirl::Girl girl, Point point )
{
	static const wchar_t *const lines[GXGirl::G_COUNT][P_COUNT] =
	{
		{	// USA: mission control
			L"Hardest hitter on this line, Commander.",
			L"Toughest armour we can roll out here, Commander.",
			L"Longest reach on this line. Keep it behind the others.",
			L"No weapon on this one, Commander. Keep it out of the fight.",
			L"Air defence only. It cannot touch ground targets.",
			L"Covers ground and sky, Commander. Handy anywhere.",
			L"Fastest thing on this line. Good for a quick strike.",
			L"Ground targets only, Commander. Pair it with air defence.",
			L"A solid all-round pick, Commander."
		},
		{	// China: proud foreman
			L"Nothing from this factory hits harder, General!",
			L"The thickest armour we build here, General!",
			L"It reaches farther than anything else here. Guard it well!",
			L"It carries no weapon, General. Do not send it alone.",
			L"It shoots the sky only. Ground enemies will laugh at it.",
			L"Ground or sky, it fights both, General!",
			L"The quickest one we build here, General!",
			L"It cannot shoot aircraft, General. Bring air defence.",
			L"Honest work, General. It will do its part."
		},
		{	// GLA: desert mechanic
			L"Biggest bite in the workshop, Boss.",
			L"Hardest one to break in here, Boss.",
			L"Shoots from far, far away. Hide it at the back, Boss.",
			L"No gun on it, Boss. Keep it away from trouble.",
			L"Only bites things that fly, Boss.",
			L"Hits the ground and the sky, Boss. Good deal.",
			L"Fastest wheels we have, Boss. Hit and run!",
			L"Useless against planes, Boss. Bring something for the sky.",
			L"Cheap and it works, Boss. What more do you want?"
		}
	};
	if( girl < 0 || girl >= GXGirl::G_COUNT || point < 0 || point >= P_COUNT )
		return L"";
	return lines[girl][point];
}

inline const wchar_t *noAirLine( GXGirl::Girl girl )
{
	return girl == GXGirl::G_USA ? L" No answer to aircraft, though." : girl == GXGirl::G_CHINA ? L" But the sky is not its business."
			: girl == GXGirl::G_GLA ? L" Planes will eat it, though." : L"";
}

/// What she says about the unit of this card; empty when there is no girl.
inline std::wstring lineOf( GXGirl::Girl girl, const GXTooltipCard::Stats &stats, const GXTooltipCard::Best &best, bool building = false )
{
	if( girl < 0 || girl >= GXGirl::G_COUNT )
		return std::wstring();
	const Point point = pointOf( stats, best, building );
	if( point == P_COUNT )
		return std::wstring();
	std::wstring line = pointLine( girl, point );
	if( noAirTail( stats, point ) )
		line += noAirLine( girl );
	return line;
}

}  // namespace GXTooltipSay
