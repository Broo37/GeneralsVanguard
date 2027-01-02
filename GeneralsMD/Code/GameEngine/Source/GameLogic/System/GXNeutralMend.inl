// GXNeutralMend.inl
// GeneralsX @feature Neutral buildings repair themselves (GameLogic/GXNeutralMend.h). Included once, in GameLogic.cpp.

#include "GameLogic/GXNeutralBuilding.h"
#include "GameLogic/GXNeutralMend.h"
#include "GameLogic/GXNeutralMendRule.h"
#include "GameLogic/Module/AutoHealBehavior.h"

static Int s_gxMendOn = -1;		///< -1 = GXHud.ini is not read yet for this match

void gxMendReset() { s_gxMendOn = -1; }

/// Its own module repairs it already: that one goes on alone. A hospital's, which heals soldiers only, does not count.
static Bool gxMendsByItself( const Object *obj )
{
	static const NameKeyType key = NAMEKEY( "AutoHealBehavior" );
	for( BehaviorModule **m = obj->getBehaviorModules(); *m; ++m )
		if( (*m)->getModuleNameKey() == key && static_cast<const AutoHealBehavior *>( *m )->gxHealsItself() )
			return TRUE;
	return FALSE;
}

void gxMendUpdate()
{
	const UnsignedInt now = TheGameLogic->getFrame();
	if( s_gxMendOn == 0 || now % LOGICFRAMES_PER_SECOND != 0 || !gxNeutralMatch() )
		return;
	if( s_gxMendOn < 0 )
	{
		s_gxMendOn = gxLooksSetting( "NeutralMend", 1 ) != 0 ? 1 : 0;
		fprintf( stderr, "[GXMEND] neutral buildings mend %d\n", s_gxMendOn );
		if( s_gxMendOn == 0 )
			return;
	}
	for( Object *obj = TheGameLogic->getFirstObject(); obj != nullptr; obj = obj->getNextObject() )
	{
		// the cheap questions first: nearly everything on a map ends here
		if( !obj->isKindOf( KINDOF_STRUCTURE ) || obj->isEffectivelyDead() || obj->isDestroyed() )
			continue;
		const BodyModuleInterface *body = obj->getBodyModule();
		const Real amount = body != nullptr ? GXNeutralMendRule::amount( body->getHealth(), body->getMaxHealth() ) : 0.0f;
		if( amount <= 0.0f || obj->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) || obj->testStatus( OBJECT_STATUS_SOLD ) )
			continue;
		const UnsignedInt *hit = body->getLastDamageTimestamp();
		if( !GXNeutralMendRule::quiet( now, hit != nullptr && *hit != 0xffffffffu, hit != nullptr ? *hit : 0, LOGICFRAMES_PER_SECOND )
				|| !gxIsNeutralBuilding( obj ) || gxMendsByItself( obj ) )
			continue;
		// the game's own healing: the picture follows the damage state, and GarrisonContain lets soldiers in again above "really damaged"
		obj->attemptHealing( amount, nullptr );
	}
}
