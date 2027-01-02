// GXNeutralRule.h
// GeneralsX: what a "neutral building" is: a map's own capturable tech building (derrick, hospital, refinery, artillery platform)
// or a civilian structure that soldiers can garrison, whoever holds it now. The one place that decides it.
//
// This header is pure (no engine types): tests/gx/neutral_rule_test.cpp compiles it alone. GameLogic/GXNeutralBuilding.h asks the
// game for the facts.

#pragma once

namespace GXNeutralRule
{
	struct Facts
	{
		bool structure = false;
		bool tech = false;					///< a tech building ...
		bool capturable = false;		///< ... that can be captured
		bool garrison = false;			///< soldiers can go in
		bool faction = false;				///< a side's own building: power plant, bunker, or anything else a playable side builds
		bool never = false;					///< supply pile, bridge, wall, tree, prop, mine, GLA hole
	};

	inline bool isTech( const Facts &f ) { return f.tech && f.capturable; }

	inline bool counts( const Facts &f )
	{
		if( !f.structure || f.never )
			return false;
		return isTech( f ) || ( f.garrison && !f.faction );
	}
}
