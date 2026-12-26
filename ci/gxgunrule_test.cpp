// Checks of GameClient/GXGunRule.h and GameClient/GXFirstPersonRule.h on their own (test-gun-rule.yml). Not part of Generals Vanguard.

#include "GameClient/GXGunRule.h"
#include "GameClient/GXFirstPersonRule.h"

#include <cstdio>
#include <cstring>

using namespace GXGunRule;

static int s_failed = 0;
#define CHECK( what ) do { if (!( what )) { ++s_failed; std::printf( "line %d: %s\n", __LINE__, #what ); } } while (0)
static bool about( float a, float b, float slack = 0.001f ) { return std::fabs( a - b ) <= slack; }

static Kind of( const char *soldier, const char *weapon, const char *projectile, Harm harm, float range, int clip, bool laser = false )
{
	const Facts f = { soldier, weapon, projectile, laser, harm, range, clip };
	return kindOf( f );
}

static Now standing( float seconds )
{
	Now n = {};
	n.seconds = seconds;
	n.moves = n.kicks = true;
	return n;
}

int main()
{
	// words in a name
	CHECK( has( "GLARebelMachineGun", "rebel" ) && has( "abcMINIGUN", "xx minigun" ) && !has( "mini gun", "minigun" ) );
	CHECK( !has( "", "a" ) && !has( "abc", "" ) && !has( "mini", "minigun" ) );

	// one soldier of each kind, as Shockwave Chaos and the game itself name them
	CHECK( of( "AmericaInfantryRanger", "RangerAdvancedCombatRifle", "", HARM_OTHER, 110, 4 ) == CARBINE );
	CHECK( of( "ChinaInfantryRedguard", "RedguardMachineGun", "", HARM_OTHER, 110, 0 ) == AK );
	CHECK( of( "GLAInfantryRebel", "GLARebelMachineGun", "", HARM_OTHER, 110, 4 ) == AK );
	CHECK( of( "GLAInfantryRebel", "GLARebelRPDMachineGun", "GenericMachinegunProjectile", HARM_OTHER, 175, 0 ) == MACHINEGUN );
	CHECK( of( "Armor_AmericaInfantryRangerSquadUnit", "ArmorMarineLightMachineGunWeapon", "", HARM_OTHER, 150, 150 ) == MACHINEGUN );
	CHECK( of( "Infa_ChinaInfantryMiniGunner", "Infa_MiniGunnerGunAir", "", HARM_OTHER, 270, 0 ) == MINIGUN );
	CHECK( of( "AmericaInfantryPathfinder", "USAPathfinderSniperRifle", "", HARM_OTHER, 300, 0 ) == SNIPER );
	CHECK( of( "AmericaInfantryColonelBurton", "ColonelBurtonAntiMaterialRifleWeapon", "GenericAutoCannonCannonProjectile", HARM_OTHER, 350, 1 ) == SNIPER );
	CHECK( of( "AmericaInfantryMissileDefender", "MissileDefenderMissileWeapon", "MissileDefenderMissile", HARM_MISSILE, 175, 0 ) == LAUNCHER );
	CHECK( of( "GLAInfantryTunnelDefender", "TunnelDefenderRocketWeapon", "TunnelDefenderMissile", HARM_MISSILE, 175, 0 ) == LAUNCHER );
	CHECK( of( "Slth_GLAInfantryRocketSniper", "GLARocketSniperWeapon", "RocketSniperProjectile", HARM_OTHER, 460, 0 ) == LAUNCHER );
	CHECK( of( "Infa_ChinaInfantryMissileStorm", "MissileStormAntiAirWeaponRegular", "MissileStormInfantryMissileAir", HARM_BEAM, 450, 14 ) == LAUNCHER );
	CHECK( of( "ChinaInfantryFlamethrower", "FlameTrooperWeapon", "PyroFlameProjectile", HARM_FLAME, 110, 30 ) == SPRAYER );
	CHECK( of( "Chem_GLAInfantryRebel", "GC_Chem_GLARebelGunBeta", "ToxinRebelStreamProjectile", HARM_POISON, 100, 30 ) == SPRAYER );
	CHECK( of( "Lazr_AmericaInfantryRanger", "Lasr_RangerAdvancedCombatRifleRAVE", "", HARM_OTHER, 110, 0, true ) == LASER );
	CHECK( of( "Salv_GLAInfantryShotgunner", "ShotgunMegaBuckshot", "ShotgunManiacProjectile", HARM_OTHER, 100, 0 ) == SHOTGUN );
	CHECK( of( "ChinaInfantryOfficer", "ChinaOfficerPistolWeapon", "", HARM_OTHER, 120, 0 ) == PISTOL );
	CHECK( of( "GLAInfantryAngryMobMolotov02", "GLAAngryMobMolotovCocktailProjectileWeapon", "GLAAngryMobMolotovCocktailProjectileObject", HARM_OTHER, 120, 1 ) == BOTTLE );
	CHECK( of( "GLAInfantryAngryMobRock02", "GLAAngryMobRockProjectileWeapon", "GLAAngryMobRockVariator", HARM_OTHER, 100, 1 ) == BOTTLE );
	CHECK( of( "Demo_GLAInfantryAngryMobPistol01", "Demo_GLAAngryMobRocketWeapon", "TunnelDefenderMissile", HARM_OTHER, 120, 0 ) == LAUNCHER );
	// no gun: nothing to shoot with, a hammer, a bomb round the belly, a spotter
	CHECK( of( "AmericaInfantryMedic", "", "", HARM_OTHER, 100, 0 ) == NONE );
	CHECK( of( "GLAInfantryWorker", "WorkerHammerWeapon", "", HARM_OTHER, 8, 1 ) == NONE );
	CHECK( of( "GLAInfantryTerrorist", "TerroristSuicideWeapon", "", HARM_OTHER, 1, 1 ) == NONE );
	CHECK( of( "Infa_ChinaInfantrySpotter", "ChinaInfantrySpottingWeapon", "", HARM_NOTHING, 275, 0 ) == NONE );
	CHECK( closerLens( SNIPER ) < closerLens( CARBINE ) && !showsFire( BOTTLE ) && !showsFire( SPRAYER ) && showsFire( LASER ) );

	const float hip[3] = { 22, -9, -13 }, aim[3] = { 17, 0, -10 };
	// it comes up from under the picture and stays at the hip; the size setting moves it closer or farther
	{
		Hold h;
		CHECK( placeOf( h, hip, aim, 1, 1 ).up < -30 );
		for (int i = 0; i < 180; ++i) step( h, standing( 1.0f / 60 ) );
		const Place p = placeOf( h, hip, aim, 1, 1 );
		CHECK( about( p.ahead, 22 ) && about( p.left, -9 ) && about( p.up, -13 ) && about( p.nose, 0 ) && about( p.roll, 0 ) );
		CHECK( placeOf( h, hip, aim, 1, 1.25f ).ahead < p.ahead && placeOf( h, hip, aim, 1, 0.8f ).ahead > p.ahead );
		// aiming: in front of the eye, straight, whatever the size
		Now n = standing( 1.0f / 60 );
		n.aiming = true;
		for (int i = 0; i < 120; ++i) step( h, n );
		const Place a = placeOf( h, hip, aim, 1, 1.4f );
		CHECK( about( a.ahead, 17, 0.01f ) && about( a.left, 0, 0.01f ) && about( a.up, -10, 0.01f ) && about( a.yaw, 0 ) );
		// a reload lets it dip; the next bottle comes from out of the picture
		n.down = DIP;
		for (int i = 0; i < 60; ++i) step( h, n );
		CHECK( h.aim > 0.99f && placeOf( h, hip, aim, 1, 1 ).up < -11 && placeOf( h, hip, aim, 1, 1 ).up > -14 );
		n.down = 1;
		for (int i = 0; i < 60; ++i) step( h, n );
		CHECK( h.aim < 0.01f && placeOf( h, hip, aim, 1, 1 ).up < -30 );
	}
	// a shot: back, nose up, fire for a moment, then as before; fast shots do not add up for ever
	{
		Hold h;
		h.low = 0;
		Now n = standing( 1.0f / 60 );
		n.shot = true;
		step( h, n );
		const Place p = placeOf( h, hip, aim, 1, 1 );
		CHECK( p.ahead < 21 && p.nose > 0 && h.fire > 0 );
		for (int i = 0; i < 50; ++i) step( h, n );
		CHECK( h.kick <= 1.6f && h.spinning > 0.9f );
		n.shot = false;
		for (int i = 0; i < 120; ++i) step( h, n );
		CHECK( h.kick < 0.001f && h.fire == 0 && h.spinning < 0.1f );
		n.shot = true;
		n.kicks = false;
		step( h, n );
		CHECK( h.kick < 0.001f && h.fire == 0 );
	}
	// turning and running swing it within limits; the setting stops that
	{
		Hold h;
		h.low = 0;
		Now n = standing( 1.0f / 60 );
		n.turnLeft = 0.3f;
		n.turnUp = -0.3f;
		n.pace = 1;
		float lowest = 0, highest = -100;
		for (int i = 0; i < 300; ++i)
		{
			step( h, n );
			const Place p = placeOf( h, hip, aim, 1, 1 );
			lowest = std::fmin( lowest, p.up );
			highest = std::fmax( highest, p.up );
			CHECK( std::fabs( p.left + 9 ) < 3 && std::fabs( p.up + 13 ) < 3 );
		}
		CHECK( h.swingLeft == SWING_LIMIT && h.swingUp == -SWING_LIMIT && highest - lowest > 0.3f );
		n.moves = false;
		step( h, n );
		CHECK( h.swingLeft == 0 && h.pace == 0 );
	}
	// the same at 30 and at 240 pictures a second
	{
		Hold a, b;
		Now na = standing( 1.0f / 30 ), nb = standing( 1.0f / 240 );
		na.aiming = nb.aiming = true;
		for (int i = 0; i < 6; ++i) step( a, na );
		for (int i = 0; i < 48; ++i) step( b, nb );
		CHECK( about( a.aim, b.aim, 0.01f ) && about( a.low, b.low, 0.01f ) );
	}

	// the settings page
	{
		using namespace GXFirstPersonRule;
		int values[COUNT];
		for (int i = 0; i < COUNT; ++i)
		{
			values[i] = ROWS[i].normal;
			CHECK( ROWS[i].key != nullptr && ROWS[i].label != nullptr && ROWS[i].tip != nullptr );
			CHECK( ROWS[i].lowest < ROWS[i].highest && inRange( i, ROWS[i].normal ) == ROWS[i].normal );
			CHECK( ROWS[i].needs < i || i == ON );
			for (int k = 0; k < i; ++k)
				CHECK( std::strcmp( ROWS[i].key, ROWS[k].key ) != 0 );
		}
		CHECK( ROWS[ON].normal == 1 && isBox( ON ) && !isBox( GUN_SIZE ) && !isBox( VIEW_WIDTH ) );
		CHECK( inRange( VIEW_WIDTH, 500 ) == 110 && inRange( VIEW_WIDTH, -5 ) == 60 && inRange( ON, 7 ) == 1 );
		for (int i = 0; i < COUNT; ++i) CHECK( counts( i, values ) );
		values[GUN] = 0;
		CHECK( !counts( SCOPE, values ) && !counts( GUN_SIZE, values ) && counts( GUN, values ) && counts( CROSS, values ) );
		values[GUN] = 1;
		values[ON] = 0;
		for (int i = 0; i < COUNT; ++i) CHECK( counts( i, values ) == (i == ON) );
	}

	std::printf( s_failed == 0 ? "all fine\n" : "%d failed\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
