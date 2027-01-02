// Host test for the big blasts' own rules (which effects, how a bomb grows and ends, where on the screen). No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\big_blast_test.cpp && big_blast_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "../../Core/GameEngineDevice/Source/W3DDevice/GameClient/GXRender/Device/GxFogMath.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterFuelAirMath.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/GXNukeCloudMath.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/GXFireTruckMath.h"

#include <cstdio>
#include <initializer_list>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

struct TestCloud	// GxFogCloud's fields
{
	float x, y, z, radius, height, opacity, density, noiseScale, churn, shadow, seed;
	float lit[3], shade[3], glow[3], glowZ, glowRadius, shape[6], ground[36];
	unsigned kind;
	float slopeX, slopeY, scroll;
};
struct TestFrame
{
	unsigned count, quality;
	float time, view[12], sunTowards[3], sunColor[3], skyColor[3], groundColor[3];
	const TestCloud *clouds;
};

// A mod's list, as its gxlists.txt would have it
static const char *const MOD_LIST =
	"[NukeBlasts]\nFX_ChappoNuke = Big 1.0\nFX_MegaChappoNuke = Big 1.3\nMy_Shell = Small 0.66 1.6\n"
	"FX_Nuke = Small 0.80 1.2\n"		// (a smaller one there, and its systems no part of the missile's)
	"[NukeParts]\nNewNukeMushroomStem = Cloud\nMegaNewNukeMushroomStem = Cloud\nNukeDustShockwave = Cloud\nMegaNukeBlastWaveMidAir = Cloud\n"
	"NewNukeFla* = Flash\nMegaNewNukeFla* = Flash\nPostNuclear* = Haze\nMegaPostNuclear* = Haze\n"
	"NukeMushroomExplosion = None\nNukeMushroomCloudRing = None\nNukeMushroomRing = None\nNukeMushroomStem = None\nNukeRing = None\n"
	"NukeBlastWave = None\nNukeShockwave = None\nNukeShockwaveInverted = None\nNukeFlare = None\nNukeRadiationInitial = None\n"
	"[SmallNukeParts]\nMy_Flare = Flash Shared\nNukeBombTruck = Family\nSiegeCannonShockwaveTruck = Family\n"
	"MushroomExplosion2 = Ending\nMushroomRingSmoke = Ending\nShockwaveInvertedThree = Ending\n"
	"[FuelBombs]\nFX_FuelAirBombExplosion = Burning\nMy_BigGas = BlastAlone Moab\n";

// The particle systems of the plain game's nuclear missile (FX_Nuke), and what a smaller nuke makes of them
static const struct { const char *system; GXNuke::Part big, little; } MISSILE[] = {
	{ "NukeMushroomExplosion", GXNuke::PART_CLOUD, GXNuke::PART_CLOUD }, { "NukeMushroomCloudRing", GXNuke::PART_CLOUD, GXNuke::PART_CLOUD },
	{ "NukeMushroomRing", GXNuke::PART_CLOUD, GXNuke::PART_CLOUD }, { "NukeMushroomStem", GXNuke::PART_CLOUD, GXNuke::PART_CLOUD },
	{ "NukeRing", GXNuke::PART_CLOUD, GXNuke::PART_CLOUD }, { "NukeBlastWave", GXNuke::PART_CLOUD, GXNuke::PART_CLOUD },
	{ "NukeShockwave", GXNuke::PART_CLOUD, GXNuke::PART_CLOUD }, { "NukeShockwaveInverted", GXNuke::PART_CLOUD, GXNuke::PART_CLOUD },
	{ "NukeFlare", GXNuke::PART_FLASH, GXNuke::PART_FLASH }, { "NukeRadiationInitial", GXNuke::PART_HAZE, GXNuke::PART_NONE } };

static void plainGame()		// without a list: the plain game's names, and only those
{
	CHECK( GXPackLists::lists().names() == 0 );
	using namespace GXNuke;
	for( const char *fx : { "FX_ChappoNuke", "FX_MegaChappoNuke", "FX_NukeGLA", "FX_BaikonurNuke", "WeaponFX_NukeCannon", "My_Shell", "" } )
		CHECK( sizeOf( fx ) == 0.0f );
	CHECK( sizeOf( "FX_Nuke" ) == SIZE && smallOf( "FX_Nuke" ).size == 0.0f && sizeOf( nullptr ) == 0.0f );
	CHECK( sizeOf( "SupW_FX_Nuke" ) == SIZE && smallOf( "SupW_FX_Nuke" ).size == 0.0f && sizeOf( "My_Nuke" ) == 0.0f );	// the other plain missile
	for( const auto &m : MISSILE )
		CHECK( GXNuke::partOf( m.system ) == m.big && smallPartOf( m.system ).part == m.little && !smallPartOf( m.system ).shared );
	for( const char *system : { "", "Nuke", "NukeCannonMushroomStem", "NukeGLARing", "NukeFlareX", "ExplosionNeutron" } )
		CHECK( GXNuke::partOf( system ) == GXNuke::PART_NONE );
	CHECK( smallOf( "FX_NukeGLA" ).size == 0.80f && smallOf( "FX_NukeGLA" ).speed == 1.2f && smallOf( "WeaponFX_NukeCannon" ).size == 0.46f && smallOf( "My_Shell" ).size == 0.0f );
	for( const char *system : { "NewNukeMushroomStem", "MegaNewNukeMushroomStem", "NewNukeFlash", "PostNuclearBlastRadiationCore", "MegaRadiationFieldLarge" } )
		CHECK( GXNuke::partOf( system ) == GXNuke::PART_NONE );
	CHECK( GXNuke::partOf( "RadiationFieldLarge" ) == PART_HAZE );
	for( const char *system : { "My_Flare", "NukeBombTruckShockwave", "NukeBombTruckFlare", "SiegeCannonShockwaveTruckMushroomRing", "NukeCannonMushroomExplosion2", "NukeShockwaveInvertedThree" } )
		CHECK( smallPartOf( system ).part == GXNuke::PART_NONE );
	CHECK( smallPartOf( "NukeCannonMushroomStem" ).part == PART_CLOUD && smallPartOf( "NukeFlare" ).part == PART_FLASH && smallPartOf( "NeutronFlare" ).shared );
	CHECK( ZHRFuelAir::signOf( "FX_FuelAirBombExplosion" ).step == ZHRFuelAir::STEP_NONE && ZHRFuelAir::signOf( "FX_DaisyCutterExplode" ).step == ZHRFuelAir::STEP_OPEN );
}

static void overrides()		// a list's line for a name the engine knows counts, one that says nothing does not
{
	GXPackLists::lists() = GXPackLists::parse( "[NukeBlasts]\nFX_Nuke = Big 1.2\nFX_NukeGLA = None\nWeaponFX_NukeCannon = Small 0.5\nFX_BaikonurNuke = Huge 9\n"
		"[NukeParts]\nNukeMushroomStem = Haze\nNukeRing = None\nNukeFlare = Sparkle\nRadiationFieldLarge = None\n[SmallNukeParts]\nNukeGLA* = None\nNukeGLARing = Haze\nNeutronFlare = Cloud\n"
		"[FuelBombs]\nFX_DaisyCutterIgnite = Blast\nFX_MOABExplode = None\nFX_MOABIgnite = Sparkle\n" );
	using namespace GXNuke;
	CHECK( sizeOf( "FX_Nuke" ) == 1.2f && smallOf( "FX_Nuke" ).size == 0.0f && smallOf( "FX_NukeGLA" ).size == 0.0f );
	CHECK( smallOf( "WeaponFX_NukeCannon" ).size == 0.5f && smallOf( "WeaponFX_NukeCannon" ).speed == 1.0f && smallOf( "FX_BaikonurNuke" ).size == 0.80f );
	CHECK( GXNuke::partOf( "NukeMushroomStem" ) == PART_HAZE && GXNuke::partOf( "NukeRing" ) == GXNuke::PART_NONE && GXNuke::partOf( "NukeFlare" ) == PART_FLASH && GXNuke::partOf( "RadiationFieldLarge" ) == GXNuke::PART_NONE );
	CHECK( smallPartOf( "NukeGLAShockwave" ).part == GXNuke::PART_NONE && smallPartOf( "NukeGLARing" ).part == PART_HAZE && smallPartOf( "NukeCannonRing" ).part == PART_CLOUD );
	CHECK( smallPartOf( "NeutronFlare" ).part == PART_CLOUD && !smallPartOf( "NeutronFlare" ).shared );
	using ZHRFuelAir::signOf;
	CHECK( signOf( "FX_DaisyCutterIgnite" ).step == ZHRFuelAir::STEP_BLAST && signOf( "FX_MOABExplode" ).step == ZHRFuelAir::STEP_NONE && !signOf( "FX_MOABExplode" ).moab );
	CHECK( signOf( "FX_MOABIgnite" ).step == ZHRFuelAir::STEP_IGNITE && signOf( "FX_MOABIgnite" ).moab );
	// the missile itself: another size, a smaller one, none, and lines that say nothing
	const struct { const char *line; float big, little, speed; } MISSILES[] = { { "Big", SIZE, 0.0f, 1.0f }, { "Small 0.80 1.2", 0.0f, 0.80f, 1.2f },
		{ "Small 0.5", 0.0f, 0.5f, 1.0f }, { "None", 0.0f, 0.0f, 1.0f }, { "Huge 9", SIZE, 0.0f, 1.0f }, { "Small", SIZE, 0.0f, 1.0f } };
	for( const auto &m : MISSILES )
	{
		GXPackLists::lists() = GXPackLists::parse( std::string( "[NukeBlasts]\nFX_Nuke = " ) + m.line );
		CHECK( sizeOf( "FX_Nuke" ) == m.big && smallOf( "FX_Nuke" ).size == m.little && smallOf( "FX_Nuke" ).speed == m.speed );
	}
}

int main()
{
	plainGame();
	overrides();
	GXPackLists::lists() = GXPackLists::parse( MOD_LIST );		// from here on with a mod's list

	using namespace ZHRFuelAir;
	// ---- the effect lists of bombs
	CHECK( signOf( "My_BigGas" ).step == STEP_BLAST_ALONE && signOf( "My_BigGas" ).moab );
	CHECK( signOf( "FX_FuelAirBombExplosion" ).step == STEP_OPEN_BURNING && OWN_BLAST < WAIT_BLAST && !signOf( "FX_FuelAirBombExplosion" ).moab );
	CHECK( signOf( "FX_DaisyCutterIgnite" ).step == STEP_IGNITE && signOf( "FX_DaisyCutterFinalExplosion" ).step == STEP_BLAST );
	CHECK( signOf( "WeaponFX_MOAB_Blast" ).step == STEP_BLAST_ALONE && signOf( "WeaponFX_MOAB_Blast" ).moab );
	for( const char *other : { "", "FX_Nuke", "WeaponFX_NukeCannon", "FX_DaisyCutter", "AirF_FX_AuroraBombExplode" } )
		CHECK( signOf( other ).step == STEP_NONE );
	CHECK( signOf( nullptr ).step == STEP_NONE );
	CHECK( partOf( "DaisyExplosion" ) == PART_FIRE && partOf( "MOABMushroomStem" ) == PART_FIRE && partOf( "MOABsparks" ) == PART_FIRE && partOf( "BuggySubExplosion" ) == PART_OPENING );
	CHECK( partOf( "NukeCannonBlastWave" ) == PART_OPENING && partOf( "StructureTransitionLargeFlare" ) == PART_OPENING );
	for( const char *stays : { "GasSpray", "NukeMushroomStem", "" } )
		CHECK( partOf( stays ) == PART_NONE );

	CHECK( partOf( "DaisyExplosionGas" ) == PART_GAS && gasLeft( -1.0f ) == 1.0f && gasLeft( 0.5f ) == 1.0f && gasLeft( OWN_BLAST ) == 0.0f );

	// ---- every moment of both bombs gives numbers the device takes, on a slope too, and each ends
	for( int moab = 0; moab < 2; ++moab )
	{
		bool drawn = false, ended = false;
		float widest = 0.0f, last = 0.0f, jump = 0.0f;
		for( int i = 0; i < 15 * 60; ++i )
		{
			const float s = i / 60.0f;
			Times t = { s, s - 1.0f / 30.0f, s - 1.1f };
			if( moab )
				t = { s, -1.0f, s };
			if( t.ignite < 0.0f ) t.ignite = -1.0f;
			if( t.blast < 0.0f ) t.blast = -1.0f;
			TestCloud c;
			const bool any = cloudAt( t, 500.0f, 400.0f, 20.0f, 0.2f, -0.25f, 431.0f, 0.5f, moab ? MOAB_SIZE : 1.0f, c );
			ended = over( t );
			CHECK( !( any && ended ) );
			if( !any )
				continue;
			drawn = true;
			if( !GXRender::FogMath::usable( c ) )
			{
				CHECK( !"a number out of range" );
				printf( "  moab %d at %.2f s\n", moab, s );
				break;
			}
			const float r = c.shape[0];
			if( t.blast > 0.6f )
				jump = fabsf( r - last ) > jump ? fabsf( r - last ) : jump;
			last = r;
			widest = r > widest ? r : widest;
		}
		CHECK( drawn && ended && widest > 1.2f && widest < 1.5f && jump < 0.02f );
	}
	{
		// a step that is never told (the fog of war): the vapour and the flames go by themselves
		CHECK( over( Times{ WAIT_IGNITE + 1.1f, -1.0f, -1.0f } ) && over( Times{ 5.0f, WAIT_BLAST + 1.1f, -1.0f } ) && !over( Times{ 2.0f, 1.0f, -1.0f } ) );
		CHECK( frontAt( -1.0f ) == 0.0f && crawlAt( -1.0f ) == 0.0f && frontAt( 1.05f ) > 100.0f );
		CHECK( nightAmount( 1, 1, 1, false ) == 0.0f && nightAmount( 1, 1, 1, true ) == 1.0f && nightAmount( 0.1f, 0.1f, 0.1f, false ) == 1.0f );
	}

	// ---- the nuclear missile
	{
		using GXNuke::sizeOf;
		using GXNuke::partOf;
		CHECK( sizeOf( "FX_ChappoNuke" ) == 1.0f && sizeOf( "FX_MegaChappoNuke" ) == 1.3f );
		CHECK( sizeOf( "FX_ChappoNuke" ) > 0.5f && sizeOf( "FX_MegaChappoNuke" ) > sizeOf( "FX_ChappoNuke" ) );
		for( const char *other : { "", "FX_NukeInitial", "FX_Nuke", "WeaponFX_NukeCannon", "WeaponFX_MOAB_Blast" } )
			CHECK( sizeOf( other ) == 0.0f );
		CHECK( sizeOf( nullptr ) == 0.0f );
		CHECK( GXNuke::smallOf( "FX_Nuke" ).size == 0.80f && GXNuke::smallOf( "FX_Nuke" ).speed == 1.2f );
		for( const auto &m : MISSILE )
			CHECK( partOf( m.system ) == GXNuke::PART_NONE && GXNuke::smallPartOf( m.system ).part == m.little );
		CHECK( partOf( "NewNukeMushroomStem" ) == GXNuke::PART_CLOUD && partOf( "MegaNewNukeMushroomStem" ) == GXNuke::PART_CLOUD && partOf( "NukeDustShockwave" ) == GXNuke::PART_CLOUD && partOf( "MegaNukeBlastWaveMidAir" ) == GXNuke::PART_CLOUD );
		for( const char *stays : { "", "Mega", "NukeRadiationInitial", "ChinaNukeInitialHeatRing", "NukeMushroomStem", "DaisyExplosion" } )
			CHECK( partOf( stays ) == GXNuke::PART_NONE );
		for( const float size : { GXNuke::sizeOf( "FX_ChappoNuke" ), GXNuke::sizeOf( "FX_MegaChappoNuke" ) } )
		{
			float lastTop = 0.0f, lastR = 0.0f;
			bool fine = true, steady = true;
			for( int i = 0; i < 20 * 60; ++i )
			{
				const float s = i / 60.0f;
				TestCloud c;
				const bool any = GXNuke::cloudAt( s, 500.0f, 400.0f, 20.0f, 0.2f, -0.25f, 431.0f, 0.5f, size, c );
				CHECK( any == ( s < GXNuke::LIFE ) );
				if( !any )
					break;
				fine = fine && GXRender::FogMath::usable( c );
				const float top = ( c.glow[1] + 0.66f * c.glow[2] ) * 10.0f * size;	// where the cap ends
				steady = steady && top >= lastTop && ( i == 0 || top - lastTop < 8.0f * size ) && ( i < 30 || fabsf( c.shape[0] - lastR ) < 0.02f );
				CHECK( top < c.height * 1.45f + 60.0f && top < 400.0f );	// inside its box, under the camera
				lastTop = top;
				lastR = c.shape[0];
			}
			CHECK( fine && steady && lastTop > 140.0f );
		}
		CHECK( GXNuke::partOf( "PostNuclearBlastRadiationCore" ) == GXNuke::PART_HAZE && GXNuke::partOf( "MegaPostNuclearExplosionRadiationFloat" ) == GXNuke::PART_HAZE && GXNuke::partOf( "RadiationFieldLarge" ) == GXNuke::PART_HAZE );
		for( const char *flash : { "NewNukeFlash", "MegaNewNukeFlash", "NewNukeFlashGroundAligned", "NewNukeFlashGroundAlignedCritical", "NewNukeFlare" } )
			CHECK( partOf( flash ) == GXNuke::PART_FLASH );
		CHECK( GXNuke::flashLeft( 0.0f ) == 1.0f && GXNuke::flashLeft( 2.5f ) == 0.0f );
		CHECK( GXNuke::hazeLeft( 3.0f ) == 0.0f && GXNuke::hazeLeft( 10.0f ) < 0.2f && GXNuke::hazeLeft( 17.0f ) == 1.0f && GXNuke::hazeLeft( GXNuke::LIFE ) == 1.0f );
	}

	// ---- the smaller nukes
	{
		using GXNuke::smallOf;
		using GXNuke::smallPartOf;
		CHECK( smallOf( "WeaponFX_NukeCannon" ).size > 0.3f && smallOf( "FX_NukeGLA" ).size > smallOf( "WeaponFX_NukeCannon" ).size && smallOf( "WeaponFX_NukeCannon" ).speed > 1.0f );
		for( const char *other : { "", "FX_ChappoNuke", "FX_NukeInitial", "WeaponFX_NukeCannonMuzzleFlash", "Neutron_WeaponFX_NukeCannon", "WeaponFX_MOAB_Blast", "FX_NukeCannonDamageTransition" } )
			CHECK( smallOf( other ).size == 0.0f );
		CHECK( smallOf( "My_Shell" ).size == 0.66f && smallOf( "My_Shell" ).speed == 1.6f );
		CHECK( smallPartOf( "My_Flare" ).part == GXNuke::PART_FLASH && smallPartOf( "My_Flare" ).shared && smallPartOf( "NukeBombTruck" ).part == GXNuke::PART_NONE );
		CHECK( smallOf( nullptr ).size == 0.0f && GXNuke::sizeOf( "WeaponFX_NukeCannon" ) == 0.0f );
		for( const char *cloud : { "NukeCannonMushroomStem", "NukeCannonMushroomExplosion2", "NukeGLAMushroomCloudRing", "NukeBombTruckShockwave", "NukeBaikonurRing", "NukeShockwaveInvertedThree", "NukeMushroomRingSmoke", "SiegeCannonShockwaveTruckMushroomRing", "NukeCannonBlastWave" } )
			CHECK( smallPartOf( cloud ).part == GXNuke::PART_CLOUD && !smallPartOf( cloud ).shared && partOf( cloud ) != PART_GAS && GXNuke::partOf( cloud ) == GXNuke::PART_NONE );
		for( const char *flash : { "NukeFlare", "NukeCannonFlare", "NukeGLAFlare", "NukeBombTruckFlare" } )
			CHECK( smallPartOf( flash ).part == GXNuke::PART_FLASH && !smallPartOf( flash ).shared );
		CHECK( smallPartOf( "NeutronFlare" ).shared && smallPartOf( "NeutronDustRingDust" ).part == GXNuke::PART_CLOUD );
		for( const char *stays : { "", "Nuke", "NukeRadiationInitial", "NukeCannonMuzzleFlash", "SeismicShockwave", "NewNukeMushroomStem", "NukeDustShockwave" } )
			CHECK( smallPartOf( stays ).part == GXNuke::PART_NONE );
		CHECK( smallPartOf( "RadiationFieldMedium" ).part == GXNuke::PART_HAZE && smallPartOf( "RadiationFieldSmall" ).part == GXNuke::PART_HAZE && GXNuke::smallHazeLeft( 0.0f ) > 0.1f && GXNuke::smallHazeLeft( 14.0f ) > 0.99f );
		for( const float size : { 0.32f, 0.46f, 0.56f, 0.66f, 0.80f } )
			for( float s = 0.0f; s < GXNuke::LIFE; s += 0.05f )
			{
				TestCloud c;
				CHECK( GXNuke::cloudAt( s, 500.0f, 400.0f, 20.0f, 0.2f, -0.25f, 431.0f, 0.5f, size, c ) && GXRender::FogMath::usable( c ) );
			}
	}

	// ---- a blast among two fogs: its own kind, steps and slope reach the shader, in the right order
	{
		using namespace GXRender::FogMath;
		TestCloud c[3] = {};
		for( int i = 0; i < 3; i += 2 )
		{
			c[i].radius = 80.0f; c[i].height = 25.0f; c[i].opacity = 0.7f; c[i].density = 0.5f; c[i].noiseScale = 40.0f; c[i].shadow = 0.2f; c[i].glowRadius = 100.0f;
		}
		c[0].y = 200.0f;	// further away
		c[2].y = -200.0f;	// nearer
		CHECK( cloudAt( Times{ 2.0f, 2.0f, 1.0f }, 0.0f, 0.0f, 0.0f, 0.1f, -0.2f, 3.0f, 0.0f, 1.0f, c[1] ) );
		TestFrame f = {};
		f.count = 3;
		f.clouds = c;
		// from the south, 45 degrees down, 900 away: right = x, up = (0, s, s), back = (0, -s, s)
		const float s = 0.70710678f, d = 900.0f;
		const float view[12] = { 1, 0, 0, 0, 0, s, s, 0, 0, -s, s, -d };
		memcpy( f.view, view, sizeof( view ) );
		f.sunTowards[2] = 1.0f;
		View v = {};
		v.p11 = 1.2f; v.p22 = 1.9f; v.p33 = -1.001f; v.p34 = -1.0f; v.p43 = -10.0f;
		v.maxZ = 1.0f;
		v.vw = v.width = 1920; v.vh = v.height = 1080;
		v.lowW = 721; v.lowH = 406;
		static Constants k;
		CHECK( build( f, v, k ) == 3 );
		CHECK( k.clouds[0].c8[3] == 0.0f && k.clouds[1].c8[3] == 1.0f && k.clouds[2].c8[3] == 0.0f );
		CHECK( k.clouds[1].c1[3] == (float)kBlastSteps && k.clouds[1].c5[0] == 0.1f && k.clouds[1].c5[1] == -0.2f && k.clouds[1].c6[2] == c[1].scroll );
		CHECK( k.clouds[1].boxMax[2] > c[1].height && k.clouds[1].boxMin[0] == -c[1].radius );
		CHECK( k.clouds[0].c5[1] == 200.0f && k.clouds[0].c6[2] == 0.0f );	// a fog's glow stands where it did
		CHECK( GXNuke::cloudAt( 3.0f, 0.0f, 0.0f, 0.0f, 0.1f, -0.2f, 3.0f, 0.0f, GXNuke::SIZE, c[1] ) && build( f, v, k ) == 3 );
		CHECK( k.clouds[1].c8[3] == 2.0f && k.clouds[1].c1[3] == (float)kBlastSteps && k.clouds[1].c5[1] == -0.2f );
		c[1].kind = 3;
		CHECK( build( f, v, k ) == 2 );
	}

	// ---- bomb trucks (FireTrucks): which lists, which systems, and the fuel air bomb's cloud smaller and quicker
	{
		const char *const plain[] = { "WeaponFX_BombTruckDefaultBombDetonation", "Demo_WeaponFX_BombTruckDefaultBombDetonation",
			"WeaponFX_BombTruckHighExplosiveBombDetonation", "Demo_WeaponFX_BombTruckHighExplosiveBombDetonation",
			"WeaponFX_BombTruckHighExplosiveBioBombDetonation" };	// (the last: one that always carries toxin)
		CHECK( GXTruck::blastOf( plain[4] ).size == GXTruck::blastOf( plain[2] ).size && GXTruck::blastOf( plain[4] ).speed == GXTruck::blastOf( plain[2] ).speed );
		for( const char *fx : plain )
			CHECK( GXTruck::blastOf( fx ).size > 0.2f && GXTruck::blastOf( fx ).size < 0.8f && GXTruck::blastOf( fx ).speed >= 1.0f );
		CHECK( GXTruck::blastOf( plain[2] ).size > GXTruck::blastOf( plain[0] ).size && GXTruck::blastOf( plain[1] ).size == GXTruck::blastOf( plain[0] ).size );
		// anthrax is blue on purpose, the nuclear one is a small nuke's, the rest is no truck
		for( const char *fx : { "WeaponFX_BombTruckBioBombDetonation", "WeaponFX_BombTruckAnthraxBombDetonation", "WeaponFX_BombTruckAnthraxGammaBombDetonation",
			"WeaponFX_BombTruckHighExplosiveAnthraxBombDetonation", "FX_Demo_BombTruckNukeDetonation",
			"FX_BombTruckDisguise", "FX_BombTruckDisguiseReveal", "FX_FuelAirBombExplosion", "WeaponFX_MOAB_Blast", "" } )
			CHECK( GXTruck::blastOf( fx ).size == 0.0f );
		CHECK( GXTruck::blastOf( nullptr ).size == 0.0f );
		for( const char *fx : plain )	// one list, one meaning
			CHECK( ZHRFuelAir::signOf( fx ).step == ZHRFuelAir::STEP_NONE && GXNuke::sizeOf( fx ) == 0.0f && GXNuke::smallOf( fx ).size == 0.0f );

		for( const char *own : { "BombTruckDefaultExplosionArms", "Demo_BombTruckDefaultExplosionArms", "BombTruckDefaultExplosionTrailArms",
			"Demo_BombTruckDefaultExplosionTrailArms", "BombTruckHEExplosionArms", "Demo_BombTruckHEExplosionArms", "BombTruckHEExplosionTrailArms",
			"Demo_BombTruckHEExplosionTrailArms", "BombTruckHEShockwave", "Demo_BombTruckHEShockwave",
			// what rides on the carriers' particles: the fire balls, their smoke, the burning trails and theirs
			"BombTruckDefaultExplosion", "Demo_BombTruckDefaultExplosion", "BombTruckHEExplosion", "Demo_BombTruckHEExplosion", "BombTruckDefaultSmoke",
			"BombTruckHESmoke", "Demo_BombTruckHESmoke", "BombTruckDefaultExplosionTrail", "BombTruckHEExplosionTrail", "Demo_BombTruckHEExplosionTrail",
			"BombTruckDefaultExplosionTrailSmoke", "BombTruckHEExplosionTrailSmoke", "Demo_BombTruckDefaultExplosionTrailSmoke",
			// the GLA truck's own
			"BombTruckHEBioExplosionArms", "BombTruckHEBioExplosionTrailArms", "BombTruckHEBioShockwave", "BombTruckHEBioExplosion", "BombTruckHEBioExplosionTrail",
			"BombTruckHEBioExplosionTrailSmoke", "BombTruckHEBioSmoke" } )
		{
			CHECK( GXTruck::partOf( own ).part == GXTruck::PART_FIRE && !GXTruck::partOf( own ).shared );
			CHECK( GXTruck::partOf( own ).rides == ( strstr( own, "Arms" ) == nullptr && strstr( own, "Shockwave" ) == nullptr ) );
			CHECK( ZHRFuelAir::partOf( own ) == ZHRFuelAir::PART_NONE && GXNuke::partOf( own ) == GXNuke::PART_NONE && GXNuke::smallPartOf( own ).part == GXNuke::PART_NONE );
		}
		for( const char *shared : { "UpgradeCarpetBombWave", "UpgradeCarpetBombExplosionPuff", "seismicDust", "BuggyNewExplosionSmoke", "BuggyNewExplosionFlameSlave",
			"SpectreHowitzerExplosionCloud", "SpectreHotPillarArmFlame", "SpectreHotPillarArmFlameSlave" } )
			CHECK( GXTruck::partOf( shared ).part == GXTruck::PART_FIRE && GXTruck::partOf( shared ).shared && !GXTruck::partOf( shared ).rides );
		// the flare, the dust and the flying dirt stay, and so does every toxin truck's own
		for( const char *flare : { "BombTruckDefaultLenzFlare", "Demo_BombTruckDefaultLenzFlare", "BombTruckHELenzFlare", "Demo_BombTruckHELenzFlare", "BombTruckHEBioLenzFlare" } )
			CHECK( GXTruck::partOf( flare ).part == GXTruck::PART_FLARE && !GXTruck::partOf( flare ).shared && !GXTruck::partOf( flare ).rides );
		CHECK( GXTruck::flareLeft( 0.0f ) == 1.0f && GXTruck::flareLeft( 0.3f ) == 1.0f && GXTruck::flareLeft( 0.55f ) < 0.9f && GXTruck::flareLeft( 0.8f ) == 0.0f && GXTruck::flareLeft( 5.0f ) == 0.0f );
		// anthrax is blue: it stays
		for( const char *stays : { "BombTruckHEAnthraxExplosionArms", "BombTruckHEAnthraxExplosion", "BombTruckHEAnthraxSmoke", "BombTruckHEAnthraxLenzFlare",
			"BombTruckHEAnthraxShockwave", "BombTruckHEAnthraxExplosionTrailArms", "BombTruckHEAnthraxExplosionTrail", "BombTruckSeismicDebris", "SeismicShockwave",
			"SeismicShockwave", "BuggyNewExplosionDebris2", "BuggyNewExplosionShockwave", "RodFromGodDebrisTwo", "RodFromGodDebrisThree", "B52MissileExplosionDirt", "BombTruckExplosion", "BombTruckDefault", "BombTruckBioExplosion", "BombTruckAnthraxSmoke", "BombTruckHEExplosionTrailSmokeX", "Demo_", "DaisyExplosion", "" } )
			CHECK( GXTruck::partOf( stays ).part == GXTruck::PART_NONE );
		CHECK( GXTruck::OWN_WAIT > 0.1f && GXTruck::SHARED_WAIT > 0.0f && GXTruck::SHARED_WAIT <= GXTruck::OWN_WAIT && GXTruck::RIDE_WAIT > 250.0f / 30.0f );

		for( const char *fx : { plain[0], plain[2] } )
		{
			const GXTruck::Blast is = GXTruck::blastOf( fx );
			CHECK( GXTruck::lifeOf( is.speed ) < ZHRFuelAir::BLAST_LIFE && GXTruck::lifeOf( is.speed ) > 5.0f );
			CHECK( ZHRFuelAir::over( GXTruck::timesOf( GXTruck::lifeOf( is.speed ) + 0.01f, is.speed ) ) && !ZHRFuelAir::over( GXTruck::timesOf( GXTruck::lifeOf( is.speed ) - 0.05f, is.speed ) ) );
			float widest = 0.0f;
			for( float s = 0.0f; s < GXTruck::lifeOf( is.speed ) - 0.05f; s += 0.05f )
			{
				TestCloud c;
				CHECK( ZHRFuelAir::cloudAt( GXTruck::timesOf( s, is.speed ), 500.0f, 400.0f, 20.0f, 0.2f, -0.25f, 431.0f, 0.5f, is.size, c ) && GXRender::FogMath::usable( c ) );
				CHECK( c.kind == 1 && c.height == 200.0f * is.size && c.shade[2] < 0.2f );	// (no mist to speak of: it goes off at once)
				widest = c.shape[0] > widest ? c.shape[0] : widest;
			}
			CHECK( widest * 100.0f * is.size > 45.0f && widest * 100.0f * is.size < 95.0f );	// the fire: about as far as the truck hurts (65 / 85)
		}
	}

	if( s_failed == 0 )
		printf( "all checks passed\n" );
	return s_failed != 0;
}
