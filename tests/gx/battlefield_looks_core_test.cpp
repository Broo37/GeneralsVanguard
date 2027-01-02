// Host test for the battlefield looks' own rules (W3DRemaster*Sim.h, *Math.h, RemasterBattleScars.h). No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\battlefield_looks_core_test.cpp && battlefield_looks_core_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.
// With a file name: a list of effects ("name scorchRadius shake" a line) and what each would leave, for looking at a mod.

#include "GameClient/RemasterBattleScars.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterBattleScarsMath.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterCratersSim.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterShockwavesSim.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterWrecksMath.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterTankDeathsMath.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterRotorWashSim.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterSnowSim.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterRainPick.h"

#include <cstdio>
#include <memory>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

static unsigned s_seed = 1;
static float rnd01() { s_seed = s_seed * 1103515245u + 12345u; return (float)( ( s_seed >> 8 ) & 0xFFFF ) / 65536.0f; }

static int showEffects( const char *file )
{
	FILE *f = fopen( file, "r" );
	if( f == nullptr )
		return 1;
	char name[128];
	float scorch;
	int shake;
	while( fscanf( f, "%127s %f %d", name, &scorch, &shake ) == 3 )
	{
		bool wreck = false;
		const float scar = scorch > 0.0f ? scorch : RemasterBattleScars::autoRadius( name, shake - 1, false, &wreck );
		const float crater = ZHRCraters::pick( name, scorch, shake );
		const ZHRShock::Spec ring = ZHRShock::pick( name, scorch, shake );
		printf( "%-55s scar %5.1f%s crater %4.1f ring %3.0f\n", name, scar, scorch > 0.0f ? " own  " : wreck ? " wreck" : "      ", crater, ring.radius );
	}
	fclose( f );
	return 0;
}

int main( int argc, char **argv )
{
	if( argc > 1 )
		return showEffects( argv[1] );

	// ---- scars: which effects leave one
	{
		using namespace RemasterBattleScars;
		bool wreck = true;
		CHECK( autoRadius( "FX_NukeCannonMuzzleFlash", REMASTER_SCAR_SHAKE_STRONG, false, &wreck ) == 0.0f && !wreck );
		CHECK( autoRadius( "FX_Nuke", REMASTER_SCAR_SHAKE_SEVERE, false, &wreck ) > 100.0f && !wreck );
		CHECK( autoRadius( "FX_Nuke", REMASTER_SCAR_SHAKE_SEVERE, true, &wreck ) == 0.0f );	// it has a scorch of its own
		CHECK( autoRadius( "FX_Nuke", REMASTER_SCAR_SHAKE_NONE, false, &wreck ) == 0.0f );	// and one without a shake leaves none
		CHECK( autoRadius( "FX_CrusaderCatastrophicDeath", REMASTER_SCAR_SHAKE_NORMAL, false, &wreck ) > 0.0f && wreck );
		CHECK( RemasterScarsMath::fade( 0, 27000, 0 ) >= RemasterScarsMath::fade( 26000, 27000, 0 ) );
		CHECK( RemasterScarsMath::fade( 27000, 27000, 0 ) <= 0.001f );
	}

	// ---- craters: the same life in seconds at 30 and 60 logic steps, and the list never outgrows its room
	for( unsigned rate = 30; rate <= 60; rate += 30 )
	{
		using namespace ZHRCraters;
		auto pool = std::make_unique<Pool>();
		pool->setRate( rate );
		CHECK( pool->add( 100, 100, 0, 8, 1000 ) );
		CHECK( pool->alpha( pool->c[0], 1000 + 299 * rate ) == 1.0f );
		pool->age( 1000 + 301 * rate );
		CHECK( pool->count == 1 );
		pool->age( 1000 + 331 * rate );
		CHECK( pool->count == 0 );
		for( int i = 0; i < 2000; ++i )
			pool->add( rnd01() * 5000, rnd01() * 5000, 0, 8, 100000 + i );
		CHECK( pool->count <= pool->cap + SPARE );
		pool->clear();
		pool->add( 100, 100, 0, 8, 1000 );
		CHECK( !pool->add( 101, 100, 0, 8, 1010 ) && pool->count == 1 );	// the same hole
	}
	CHECK( ZHRCraters::pick( "FX_TankGunMuzzleFlash", 0, 1 ) == 0.0f );
	CHECK( ZHRCraters::pick( "WeaponFX_ScudMissileDetonation", 0, 3 ) > 0.0f );
	CHECK( ZHRCraters::pick( nullptr, 0, 0 ) == 0.0f );

	// ---- shockwave rings
	for( int rate = 30; rate <= 60; rate += 30 )
	{
		using namespace ZHRShock;
		Pool pool;
		pool.clear();
		pool.fps = rate;
		const Spec nuke = pick( "FX_Nuke", 320, 4 );
		CHECK( nuke.kind == KIND_NUKE );
		CHECK( pool.add( 0, 0, 0, nuke, 500 ) );
		CHECK( pool.t( pool.r[0], 500 + rate ) > 0.3f && pool.t( pool.r[0], 500 + rate ) < 0.33f );	// 1 s of 3.2 s
		pool.age( 500 + 4 * rate );
		CHECK( pool.count == 0 );
		for( int i = 0; i < 500; ++i )
			pool.add( rnd01() * 5000, rnd01() * 5000, 0, nuke, 1000 );
		CHECK( pool.count <= MAX_RINGS );
		CHECK( radiusAt( nuke, 1.0f ) > radiusAt( nuke, 0.5f ) && fade( 1.0f ) == 0.0f );
		CHECK( pick( "FX_NukeCannonMuzzleFlash", 0, 4 ).kind == KIND_NONE );
		CHECK( pick( "WeaponFX_NukeClearTankShellDetonation", 0, 0 ).kind == KIND_NONE );	// one tank shell
		CHECK( pick( "WeaponFX_NukeTankDetonation", 15, 2 ).kind == KIND_NONE );
		CHECK( pick( "WeaponFX_SoyuzMissileDetonation", 250, 4 ).kind == KIND_BIGBOMB );	// a bomb of its own
	}

	// ---- wrecks: a wreck's light only goes down, and never below the charred floor
	{
		float last = 2.0f;
		for( int i = 0; i <= 100; ++i )
		{
			float mul[3], add[3];
			W3DRemasterWrecks_Light( i / 100.0f, 1.0f, mul, add );
			CHECK( mul[1] <= last + 0.0001f && mul[1] > 0.2f && add[1] >= 0.0f );
			last = mul[1];
		}
	}

	// ---- tank deaths: a turret thrown up comes to rest within a few seconds, whatever the frame rate
	for( int fps = 20; fps <= 240; fps *= 2 )
	{
		W3DRemasterTDBody body = {};
		const float p[3] = { 0, 0, 5 }, v[3] = { 10, 5, 70 }, w[3] = { 3, 2, 1 };
		body.init( p, v, w );
		float t = 0;
		for( ; t < 20.0f && !body.resting; t += 1.0f / fps )
		{
			body.fly( 1.0f / fps, 64.0f );
			if( body.pos[2] < 0.0f )
				body.hitGround( -body.pos[2] );
		}
		CHECK( body.resting && t < 10.0f && body.pos[2] >= -0.01f );
	}

	// ---- helicopter dust and wakes
	CHECK( ZHRRotor::isRotorName( "AmericaVehicleComanche" ) );
	CHECK( ZHRRotor::isRotorName( "AmericaVehicleChinook" ) );
	CHECK( ZHRRotor::isRotorName( "Nuke_ChinaVehicleHelix" ) && !ZHRRotor::isRotorName( "HelixBlades" ) && !ZHRRotor::isRotorName( nullptr ) );
	CHECK( !ZHRRotor::isRotorName( "Infa_ChinaVehicleHind" ) && !ZHRRotor::isRotorName( "Salv_GLAVehicleMI8Gunship" ) );	// a mod's: only with its list
	GXPackLists::lists() = GXPackLists::parse( "[Helicopters]\nhind = Yes\nMI8 = Yes\n" );
	CHECK( ZHRRotor::isRotorName( "Infa_ChinaVehicleHind" ) && ZHRRotor::isRotorName( "Salv_GLAVehicleMI8Gunship" ) && ZHRRotor::isRotorName( "AmericaVehicleComanche" ) );
	CHECK( !ZHRRotor::isRotorName( "AmericaJetRaptor" ) && !ZHRRotor::isRotorName( "RA2Kirov" ) && !ZHRRotor::isRotorName( "MI8HipRocket" ) );
	GXPackLists::lists() = GXPackLists::parse( "[Helicopters]\nHelix = No\nGyro = Yes\nTower = Yes\nDrone = No\n" );		// the list's word counts
	CHECK( !ZHRRotor::isRotorName( "ChinaVehicleHelix" ) && ZHRRotor::isRotorName( "My_TowerGyro" ) && !ZHRRotor::isRotorName( "My_GyroDrone" ) && !ZHRRotor::isRotorName( "My_GyroHull" ) );
	GXPackLists::lists() = GXPackLists::Lists();
	CHECK( ZHRRotor::strength( 5.0f ) > ZHRRotor::strength( 80.0f ) && ZHRRotor::strength( ZHRRotor::HEIGHT_NONE ) == 0.0f );
	{
		auto world = std::make_unique<ZHRWakes::World>();
		world->clear();
		for( int i = 0; i < 5000; ++i )
			ZHRWakes::emitSplash( *world, 0, 0, 0, 1.0f, rnd01 );
		for( int i = 0; i < 60 * 30; ++i )
			ZHRWakes::step( *world, 1.0f / 60 );
		CHECK( world->foam.count() == 0 && world->rings.count() == 0 && world->drops.count() == 0 );	// all gone in 30 s
	}

	// ---- weather
	{
		using namespace ZHRRain;
		CHECK( !pick( 0, "Maps\\Whatever\\Whatever.map", false ) );
		CHECK( pick( 2, "Maps\\Whatever\\Whatever.map", false ) );
		CHECK( !pick( 2, "Maps\\Whatever\\Whatever.map", true ) );
		CHECK( !pick( 1, "Maps\\Tournament Desert\\Tournament Desert.map", false ) );
		CHECK( !pick( 2, "", false ) );
		Look out;
		look( 1.0f, false, out );
		CHECK( out.overcast[0] > 0.7f && out.overcast[0] <= 1.0f );
	}

	printf( s_failed ? "%d checks FAILED\n" : "battlefield looks: all checks passed\n", s_failed );
	return s_failed != 0;
}
