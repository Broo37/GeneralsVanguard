// GXStrikePlan.inl
// GeneralsX @feature Strike plan, the simulation's half (GameLogic/GXStrikePlan.h). The jet's list is after PilotAssist by
// Shakbobi (github.com/Shakbobi/PilotAssist, GPL-3.0), JetAIUpdate.cpp.
//
// Included by JetAIUpdate.cpp alone. The list is not in the save file: a jet loaded in the middle of it finishes the target
// it is on and flies home.

#include <algorithm>

#include "Common/MessageStream.h"
#include "Common/Player.h"
#include "Common/Recorder.h"
#include "GameLogic/AI.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/GXStrikePlan.h"

Bool gxStrikeAllowed()
{
	const Int mode = TheGameLogic->isInReplayGame() && TheRecorder != nullptr ? TheRecorder->getGameMode() : (Int)TheGameLogic->getGameMode();
	return mode == GAME_SINGLE_PLAYER || mode == GAME_SKIRMISH;
}

/// The weapon a plan counts on, nullptr = this is no jet for it. The Laser Stealth Fighter of Chaos has a second one that
/// only draws its ammo marks: the one that does most with a full magazine is meant.
static Weapon *gxStrikeWeapon( const Object *jet )
{
	if (jet == nullptr || jet->isEffectivelyDead() || jet->isKindOf( KINDOF_PRODUCED_AT_HELIPAD ))
		return nullptr;
	const AIUpdateInterface *ai = jet->getAIUpdateInterface();
	const JetAIUpdate *jetAI = ai != nullptr ? ai->getJetAIUpdate() : nullptr;
	if (jetAI == nullptr || !jetAI->friend_needsRunway())
		return nullptr;
	Weapon *best = nullptr;
	Real most = 0.0f;
	for (Int i = 0; i < WEAPONSLOT_COUNT; ++i)
	{
		Weapon *weapon = jet->getWeaponInWeaponSlot( (WeaponSlotType)i );
		if (weapon == nullptr)
			continue;
		const Real damage = weapon->estimateWeaponDamage( jet, jet->getPosition() );	// against bare ground: before any armour
		const Int clip = weapon->getClipSize();
		if (!GXStrikePlanRule::weaponCounts( clip, weapon->getReloadType() == RETURN_TO_BASE_TO_RELOAD, damage ))
			continue;
		if (best == nullptr || damage * (Real)clip > most)
		{
			best = weapon;
			most = damage * (Real)clip;
		}
	}
	return best;
}

Int gxStrikeAmmo( const Object *jet )
{
	const Weapon *weapon = gxStrikeWeapon( jet );
	return weapon != nullptr ? (Int)weapon->getRemainingAmmo() : 0;
}

GXStrikePlanRule::Plan gxStrikeShare( const std::vector<Object *> &jets, const std::vector<Object *> &targets )
{
	std::vector<GXStrikePlanRule::Jet> flying;
	std::vector<GXStrikePlanRule::Target> aims;
	GXStrikePlanRule::Damage damage( jets.size(), std::vector<float>( targets.size(), 0.0f ) );
	for (const Object *target : targets)
	{
		const GXStrikePlanRule::Target aim = { target->getPosition()->x, target->getPosition()->y, target->getBodyModule()->getHealth() };
		aims.push_back( aim );
	}
	for (size_t j = 0; j < jets.size(); ++j)
	{
		const GXStrikePlanRule::Jet jet = { gxStrikeAmmo( jets[j] ), jets[j]->getPosition()->x, jets[j]->getPosition()->y };
		flying.push_back( jet );
		Weapon *weapon = gxStrikeWeapon( jets[j] );
		for (size_t t = 0; weapon != nullptr && t < targets.size(); ++t)
		{
			if (TheActionManager->getCanAttackObject( jets[j], targets[t], CMD_FROM_PLAYER, ATTACK_NEW_TARGET ) == ATTACKRESULT_NOT_POSSIBLE)
				continue;
			const Real each = weapon->estimateWeaponDamage( jets[j], targets[t] );
			damage[j][t] = each > GXStrikePlanRule::LEAST_DAMAGE ? each : 0.0f;
		}
	}
	return GXStrikePlanRule::share( flying, aims, damage );
}

/// The targets as the key found them, one object each.
void gxStrikeOrder( const GameMessage *msg, const Player *sender, const std::vector<ObjectID> &selected )
{
	const Int count = msg->getArgumentCount();
	if (!gxStrikeAllowed() || sender == nullptr || count < 1 || count > GXStrikePlanRule::MOST_TARGETS)
		return;
	std::vector<Object *> targets, jets;
	for (Int i = 0; i < count; ++i)
	{
		if (msg->getArgumentDataType( i ) != ARGUMENTDATATYPE_OBJECTID)
			return;
		Object *target = TheGameLogic->findObjectByID( msg->getArgument( i )->objectID );
		if (target != nullptr && !target->isEffectivelyDead() && target->getBodyModule() != nullptr
			&& std::find( targets.begin(), targets.end(), target ) == targets.end())
			targets.push_back( target );
	}
	for (const ObjectID id : selected)
	{
		Object *jet = TheGameLogic->findObjectByID( id );
		if (jet != nullptr && jet->getControllingPlayer() == sender && gxStrikeAmmo( jet ) > 0)
			jets.push_back( jet );
	}
	if (targets.empty() || jets.empty())
		return;

	const GXStrikePlanRule::Plan plan = gxStrikeShare( jets, targets );
	for (size_t j = 0; j < jets.size(); ++j)
	{
		std::vector<GXStrikeLeg> legs;
		for (const GXStrikePlanRule::Leg &leg : plan[j])
		{
			const GXStrikeLeg mine = { targets[(size_t)leg.target]->getID(), leg.shots };
			legs.push_back( mine );
			fprintf( stderr, "[GXSTRIKE] frame %u: %s %u, %d shots at %s %u\n", TheGameLogic->getFrame(), jets[j]->getTemplate()->getName().str(),
				(unsigned)jets[j]->getID(), (int)leg.shots, targets[(size_t)leg.target]->getTemplate()->getName().str(), (unsigned)mine.target );
		}
		if (!legs.empty())
			jets[j]->getAIUpdateInterface()->getJetAIUpdate()->gxSetStrike( legs );
	}
}

//-------------------------------------------------------------------------------------------------
void JetAIUpdate::gxSetStrike( const std::vector<GXStrikeLeg> &legs )
{
	m_gxStrike = legs;
	m_gxStrikeLeg = -1;
	gxNextStrikeLeg();
}

void JetAIUpdate::gxDropStrike()
{
	m_gxStrike.clear();
	m_gxStrikeLeg = -1;
}

void JetAIUpdate::gxNextStrikeLeg()
{
	while (++m_gxStrikeLeg < (Int)m_gxStrike.size())
	{
		const GXStrikeLeg leg = m_gxStrike[(size_t)m_gxStrikeLeg];
		Object *victim = TheGameLogic->findObjectByID( leg.target );
		if (victim == nullptr || victim->isEffectivelyDead())
			continue;
		m_gxStrikeAmmo = gxStrikeAmmo( getObject() );
		m_gxStrikeFrame = TheGameLogic->getFrame();
		m_gxStrikeOrders = TRUE;
		getObject()->releaseWeaponLock( LOCKED_TEMPORARILY );
		aiAttackObject( victim, leg.shots, CMD_FROM_PLAYER );
		m_gxStrikeOrders = FALSE;
		return;
	}

	// done: home at once, as after a target that died, not a circle over the enemy until it gets bored
	gxDropStrike();
	fprintf( stderr, "[GXSTRIKE] frame %u: jet %u done, %d shots left\n", TheGameLogic->getFrame(), (unsigned)getObject()->getID(), (int)gxStrikeAmmo( getObject() ) );
	if (!getFlag( ALLOW_AIR_LOCO ) || getFlag( TAKEOFF_IN_PROGRESS ) || getFlag( LANDING_IN_PROGRESS ))
		return;
	m_returnToBaseFrame = 0;
	setFlag( USE_SPECIAL_RETURN_LOCO, isOutOfSpecialReloadAmmo() );
	setLastCommandSource( CMD_FROM_AI );
	getStateMachine()->setState( RETURNING_FOR_LANDING );
}

/// Once a tick: is the jet done with this target?
void JetAIUpdate::gxFlyStrike()
{
	if (m_gxStrikeLeg < 0)
		return;
	const GXStrikeLeg &leg = m_gxStrike[(size_t)m_gxStrikeLeg];
	const Int ammo = gxStrikeAmmo( getObject() );
	if (ammo > m_gxStrikeAmmo)
		m_gxStrikeAmmo = ammo;			// it was still loading
	const Object *victim = TheGameLogic->findObjectByID( leg.target );
	const Bool gaveUp = AIUpdateInterface::isIdle() && !getFlag( HAS_PENDING_COMMAND )
		&& TheGameLogic->getFrame() > m_gxStrikeFrame + LOGICFRAMES_PER_SECOND;			// out of sight, out of reach
	if (m_gxStrikeAmmo - ammo >= leg.shots || victim == nullptr || victim->isEffectivelyDead() || gaveUp)
		gxNextStrikeLeg();
}
