// GXStance.inl
// GeneralsX @feature Unit stances, the simulation's half (GameLogic/GXStance.h). Included once, in GameLogic.cpp.
// The stances live here, by unit: nothing is added to a unit's saved data, so a save made with them loads anywhere.

#include "GameLogic/GXStance.h"

#include <unordered_map>

namespace GXStance
{
	/// Only units that are NOT on free fire. Looked up, never walked in an order that could matter to the simulation.
	static std::unordered_map<UnsignedInt, UnsignedByte> s_stance;

	static Bool rightKindOfMatch()
	{
		const Int mode = TheGameLogic->isInReplayGame() && TheRecorder != nullptr ? TheRecorder->getGameMode() : (Int)TheGameLogic->getGameMode();
		return mode == GAME_SINGLE_PLAYER || mode == GAME_SKIRMISH;
	}
}

Bool gxStanceCan( const Object *unit, const Player *owner )
{
	return unit != nullptr && owner != nullptr && unit->getControllingPlayer() == owner && !unit->isEffectivelyDead()
		&& unit->getAIUpdateInterface() != nullptr && unit->isAbleToAttack();
}

Int gxStanceOf( ObjectID unit )
{
	if (GXStance::s_stance.empty())
		return GXStanceRule::FREE;
	const std::unordered_map<UnsignedInt, UnsignedByte>::const_iterator it = GXStance::s_stance.find( (UnsignedInt)unit );
	return it == GXStance::s_stance.end() ? (Int)GXStanceRule::FREE : (Int)it->second;
}

void gxStanceOrder( const GameMessage *msg, const Player *sender, const std::vector<ObjectID> &selected )
{
	using namespace GXStance;
	if (msg->getArgumentCount() != 1 || msg->getArgumentDataType( 0 ) != ARGUMENTDATATYPE_INTEGER || sender == nullptr)
		return;
	const Int stance = msg->getArgument( 0 )->integer;
	if (!GXStanceRule::valid( stance ) || !rightKindOfMatch())
		return;

	// units that are gone keep no entry
	for (std::unordered_map<UnsignedInt, UnsignedByte>::iterator it = s_stance.begin(); it != s_stance.end(); )
	{
		const Object *there = TheGameLogic->findObjectByID( (ObjectID)it->first );
		if (there == nullptr || there->isEffectivelyDead())
			it = s_stance.erase( it );
		else
			++it;
	}

	Int set = 0;
	for (size_t i = 0; i < selected.size(); ++i)
	{
		Object *unit = TheGameLogic->findObjectByID( selected[i] );
		if (!gxStanceCan( unit, sender ))
			continue;
		if (stance == GXStanceRule::FREE)
			s_stance.erase( (UnsignedInt)selected[i] );
		else
			s_stance[(UnsignedInt)selected[i]] = (UnsignedByte)stance;
		++set;
		// hold fire: what it shoots at now, it lets go
		AIUpdateInterface *ai = unit->getAIUpdateInterface();
		if (stance == GXStanceRule::HOLD && ai->isAttacking())
			ai->aiIdle( CMD_FROM_AI );
	}
	fprintf( stderr, "[GXSTANCE] stance %d for %d of %d selected, %d units not on free fire\n", stance, set, (Int)selected.size(), (Int)s_stance.size() );
}

void gxStanceReset() { GXStance::s_stance.clear(); }
