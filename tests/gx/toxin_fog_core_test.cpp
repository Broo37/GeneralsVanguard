// Host test for the 3D toxin fog's own rules (which fields, how strong, where on the screen). No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\toxin_fog_core_test.cpp && toxin_fog_core_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "../../Core/GameEngineDevice/Source/W3DDevice/GameClient/GXRender/Device/GxFogMath.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterGasMath.h"

#include <cstdio>
#include <vector>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )
static bool near( double a, double b, double e ) { return fabs( a - b ) <= e; }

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

static TestCloud cloudAt( float x, float y, float radius )
{
	TestCloud c = {};
	c.x = x; c.y = y; c.radius = radius;
	c.height = ZHRGas::fogHeight( radius );
	c.opacity = 0.7f; c.density = 0.45f; c.noiseScale = ZHRGas::noiseScale( radius ); c.churn = 1.0f; c.shadow = 0.2f; c.glowRadius = 2.0f * radius;
	return c;
}

// A mod's list, as its gxlists.txt would have it
static const char *const MOD_LIST =
	"[GasWords]\nNerveGas = Viral Field\nAnthraxCloud = Cloud\nViralAcidCloud = Cloud\nOmega = Viral\nAlpha = Toxin\nBeta = Anthrax\n"
	"[GasPictures]\nEXViralGas01 = 0.28 1.0 0.61\nEXViral2 = 1.0 0.21 0.21\nNoColour = 1.0\n";

static void withoutAndOverrides()
{
	using namespace ZHRGas;
	const auto is = []( const char *name, int kind, int role ) { const Gas g = classify( name ); return g.kind == kind && g.role == role; };
	// without a list: the plain game's words, and only those
	CHECK( GXPackLists::lists().names() == 0 );
	CHECK( is( "PoisonFieldLarge", KIND_TOXIN, ROLE_FIELD ) && is( "AnthraxFieldMedium", KIND_ANTHRAX, ROLE_FIELD ) && is( "GC_Chem_AnthraxGammaFieldSmall", KIND_GAMMA, ROLE_FIELD ) );
	CHECK( is( "GLAViralOutbreakClouds", KIND_VIRAL, ROLE_FIELD ) && is( "GLAViralOutbreakFumes", KIND_VIRAL, ROLE_CLOUD ) );
	CHECK( is( "ToxinPuddleLarge", KIND_TOXIN, ROLE_RING ) && is( "AnthraxPuddle", KIND_ANTHRAX, ROLE_PUDDLE ) );
	CHECK( is( "NerveGasFieldSmall", KIND_NONE, ROLE_NONE ) && is( "AnthraxCloud_Beta", KIND_NONE, ROLE_NONE ) && is( "PoisonFieldBetaSmallMedium", KIND_TOXIN, ROLE_FIELD ) );
	float tint[3];
	pictureTint( "EXViral2.tga", tint );
	CHECK( tint[0] == 1.0f && tint[1] == 1.0f && tint[2] == 1.0f );

	// whole names, and another meaning for a word the engine knows
	GXPackLists::lists() = GXPackLists::parse( "[Gas]\nMy_Mist = Viral Cloud\nAnthraxFieldLarge = None\nToxinPuddle* = Gamma Field\nAnthraxFieldSmall = Toxin\n"
		"[GasWords]\nPoison = Viral Field\nToxin = None\n" );
	CHECK( is( "My_Mist", KIND_VIRAL, ROLE_CLOUD ) && is( "My_MistTrail", KIND_NONE, ROLE_NONE ) && is( "AnthraxFieldLarge", KIND_NONE, ROLE_NONE ) );
	CHECK( is( "ToxinPuddleContinuous", KIND_GAMMA, ROLE_FIELD ) && is( "AnthraxFieldSmall", KIND_ANTHRAX, ROLE_FIELD ) );	// (the last: a line with only half an answer)
	CHECK( is( "PoisonFieldLarge", KIND_VIRAL, ROLE_FIELD ) && is( "GC_Chem_ToxinPuddle", KIND_NONE, ROLE_NONE ) );
}

int main()
{
	using namespace ZHRGas;
	withoutAndOverrides();
	GXPackLists::lists() = GXPackLists::parse( MOD_LIST );		// from here on with a mod's list

	// ---- which particle systems are fields (a mod's and the plain game's names)
	const auto is = []( const char *name, int kind, int role ) { const Gas g = classify( name ); return g.kind == kind && g.role == role; };
	CHECK( is( "PoisonFieldLarge", KIND_TOXIN, ROLE_FIELD ) && is( "AnthraxFieldMedium", KIND_ANTHRAX, ROLE_FIELD ) );
	CHECK( is( "GC_Chem_AnthraxGammaFieldSmall", KIND_GAMMA, ROLE_FIELD ) && is( "GC_Chem_AnthraxFieldGammaLarge", KIND_GAMMA, ROLE_FIELD ) );
	CHECK( is( "PoisonFieldBetaSmallMedium", KIND_ANTHRAX, ROLE_FIELD ) && is( "PoisonFieldGammaSmallMedium", KIND_GAMMA, ROLE_FIELD ) );
	CHECK( is( "ScudViralFieldMedium", KIND_VIRAL, ROLE_FIELD ) && is( "NerveGasFieldSmall", KIND_VIRAL, ROLE_FIELD ) );
	CHECK( is( "AnthraxCloud_Alpha", KIND_TOXIN, ROLE_CLOUD ) && is( "AnthraxCloud_Beta", KIND_ANTHRAX, ROLE_CLOUD ) );
	CHECK( is( "ScudStormAnthraxCloud_Gamma", KIND_GAMMA, ROLE_CLOUD ) && is( "AnthraxCloud_OMEGA", KIND_VIRAL, ROLE_CLOUD ) );
	CHECK( is( "NurgleViralAcidCloudPoof", KIND_VIRAL, ROLE_CLOUD ) );
	CHECK( is( "Chem_ViralOutbreakClouds", KIND_VIRAL, ROLE_FIELD ) && is( "Chem_ViralOutbreakFumes", KIND_VIRAL, ROLE_CLOUD ) );
	CHECK( is( "ToxinPuddleLarge", KIND_TOXIN, ROLE_RING ) && is( "AnthraxGammaPuddleLarge", KIND_GAMMA, ROLE_RING ) );
	CHECK( is( "ToxinPuddle", KIND_TOXIN, ROLE_PUDDLE ) && is( "AnthraxPuddleContinuous", KIND_ANTHRAX, ROLE_PUDDLE ) );
	for( const char *other : { "", "RadiationFieldLarge", "FireFieldSmall", "CleanupPuddle", "NapalmFuelPuddleLarge", "AnthraxBombExplosion", "ToxinSpray", "ViralTarget",
			"ScudMissleLauncherViralExplosionTrailSmoke", "AnthraxTrail01", "NurgleViralAcidMissileExhaust" } )
		CHECK( is( other, KIND_NONE, ROLE_NONE ) );
	// a name with several words: the same one decides as ever
	CHECK( is( "AnthraxCloud_OmegaGamma", KIND_VIRAL, ROLE_CLOUD ) && is( "AnthraxCloud_GammaAlpha", KIND_GAMMA, ROLE_CLOUD ) && is( "AnthraxCloud_AlphaBeta", KIND_TOXIN, ROLE_CLOUD ) );
	CHECK( is( "AnthraxCloudField", KIND_ANTHRAX, ROLE_FIELD ) && is( "AnthraxCloudPuddle", KIND_ANTHRAX, ROLE_CLOUD ) && is( "NerveGas", KIND_NONE, ROLE_NONE ) && is( "AnthraxCloudFire", KIND_NONE, ROLE_NONE ) );
	CHECK( KIND_COUNT * ROLE_COUNT < 256 );	// both fit one byte

	// ---- a cloud's fog drifts after it, the same way whatever the number of pictures; a field stands still
	CHECK( driftShare( ROLE_FIELD, 5 ) == 0.0f && driftShare( ROLE_CLOUD, 0 ) == 0.0f && driftShare( ROLE_RING, 5 ) > driftShare( ROLE_CLOUD, 5 ) );
	CHECK( near( 1.0f - driftShare( ROLE_CLOUD, 4 ), pow( 1.0f - driftShare( ROLE_CLOUD, 1 ), 4.0 ), 1e-4 ) && driftShare( ROLE_CLOUD, 90 ) > 0.95f );
	{
		float at = 0.0f, to = 0.0f;	// a cloud at full speed (20 a second), a new system every 15 frames: never far behind, no hops
		float last = 0.0f, worst = 0.0f;
		for( int i = 1; i <= 300; ++i )
		{
			if( i % 15 == 0 )
				to = i * 20.0f / 30.0f;
			last = at;
			at += ( to - at ) * driftShare( ROLE_CLOUD, 1 );
			worst = at - last > worst ? at - last : worst;
		}
		CHECK( 200.0f - at < 30.0f && worst < 1.2f );
	}
	CHECK( fogHeight( 125.0f, ROLE_CLOUD ) > fogHeight( 125.0f, ROLE_FIELD ) && fogHeight( 125.0f, ROLE_FIELD ) == fogHeight( 125.0f ) );

	// ---- a field's life: grows, holds while the weapon fires every 15 frames, fades, ends
	CHECK( strength( 100, 100, 100 ) < 0.05f && near( strength( 140, 100, 135 ), 1.0, 1e-6 ) );
	CHECK( near( strength( 159, 100, 135 ), 1.0, 1e-6 ) && strength( 190, 100, 135 ) < 0.9f && strength( 190, 100, 135 ) > 0.0f );
	CHECK( near( strength( 155, 100, 135 ), 1.0, 1e-6 ) );	// Nurgle's clouds fire every 20 frames: no pulsing
	CHECK( strength( 135 + NEW_SYSTEM_GAP + FADE_OUT_FRAMES, 100, 135 ) < 0.0f );
	CHECK( puddles( 0.0f ) == 1.0f && puddles( 1.0f ) == 0.0f && puddles( 0.25f ) > puddles( 0.75f ) );	// the flat puddles give way
	CHECK( sameField( 0, 0, 100, 5, 5, 100 ) && !sameField( 0, 0, 100, 90, 0, 100 ) && !sameField( 0, 0, 100, 0, 0, 50 ) );
	CHECK( drawRadius( 10.0f, 25.0f ) > 20.0f && near( drawRadius( 100.0f, 25.0f ), 100.0, 1e-6 ) );
	{
		float c[3];
		fogColour( KIND_TOXIN, 0.1f, 0.9f, 0.2f, c );
		CHECK( c[1] > c[0] && c[1] > c[2] && near( c[1], 0.85, 1e-4 ) );
		fogColour( KIND_ANTHRAX, 0.0f, 0.0f, 0.0f, c );
		CHECK( c[2] > c[0] );	// no colour key: beta's blue
		float tint[3];
		pictureTint( "EXViral2.tga", tint );
		fogColour( KIND_VIRAL, tint[0], tint[1], tint[2], c );
		CHECK( c[0] > 2.0f * c[1] );	// white puddles with a red picture: red
		pictureTint( "EXViralGas01.tga", tint );
		fogColour( KIND_GAMMA, 227 / 255.0f * tint[0], 0.0f, 235 / 255.0f * tint[2], c, ROLE_CLOUD );
		CHECK( c[2] > 1.5f * c[0] && c[0] > c[1] && near( c[2], 0.6, 1e-3 ) );	// a magenta key is seen deep purple
		pictureTint( "NoColour.tga", tint );	// (its line has no three numbers)
		CHECK( tint[0] == 1.0f && tint[1] == 1.0f && tint[2] == 1.0f );
		pictureTint( "EXPuddle.tga", tint );
		CHECK( tint[0] == 1.0f && tint[1] == 1.0f && tint[2] == 1.0f );
		fogColour( KIND_VIRAL, 47 / 255.0f, 57 / 255.0f, 2 / 255.0f, c );
		CHECK( c[1] > c[0] && c[0] > c[2] );	// nerve gas keeps its yellow-green
	}

	// ---- the camera sums: a point seen at a pixel is found again from that pixel and its depth
	using namespace GXRender::FogMath;
	const float s = 0.70710678f, camera[3] = { 30.0f, -200.0f, 220.0f };
	const float rows[3][3] = { { 1, 0, 0 }, { 0, s, s }, { 0, -s, s } };
	TestFrame f = {};
	for( int r = 0; r < 3; ++r )
	{
		for( int k = 0; k < 3; ++k )
			f.view[r * 4 + k] = rows[r][k];
		f.view[r * 4 + 3] = -( rows[r][0] * camera[0] + rows[r][1] * camera[1] + rows[r][2] * camera[2] );
	}
	View v = {};
	const float zn = 5.0f, zf = 3000.0f;
	v.p11 = 1.5f; v.p22 = 2.4f; v.p33 = zf / ( zn - zf ); v.p34 = -1.0f; v.p43 = zn * zf / ( zn - zf );
	v.maxZ = 1.0f; v.vw = 1600; v.vh = 1000; v.width = 1600; v.height = 1000; v.lowW = 601; v.lowH = 376;
	f.sunTowards[0] = 3000; f.sunTowards[1] = 2000; f.sunTowards[2] = 9000;
	std::vector<TestCloud> clouds = { cloudAt( 0, 0, 60 ), cloudAt( 80, 120, 100 ), cloudAt( 0, -2000, 50 ), cloudAt( 0, 0, 0.0f / 1.0f ) };
	f.clouds = clouds.data();
	f.count = (unsigned)clouds.size();
	std::vector<Constants> held( 1 );
	Constants &c = held[0];
	CHECK( build( f, v, c ) == 2 );	// one behind the camera, one without a size
	CHECK( near( c.camPos[0], camera[0], 0.01 ) && near( c.camPos[1], camera[1], 0.01 ) && near( c.camPos[2], camera[2], 0.01 ) );
	CHECK( near( c.clouds[0].c0[3], 100, 1e-3 ) && near( c.clouds[1].c0[3], 60, 1e-3 ) );	// the farther one first
	const float p[3] = { 20.0f, 10.0f, 8.0f };
	float e[3];
	for( int r = 0; r < 3; ++r )
		e[r] = p[0] * f.view[r * 4] + p[1] * f.view[r * 4 + 1] + p[2] * f.view[r * 4 + 2] + f.view[r * 4 + 3];
	const float d = -e[2], ndc = ( e[2] * v.p33 + v.p43 ) / d;
	const float px = ( e[0] * v.p11 / d + 1.0f ) * 800.0f, py = ( 1.0f - e[1] * v.p22 / d ) * 500.0f;
	CHECK( near( fabsf( ( c.lin[2] - ndc * c.lin[3] ) / ( ndc * c.lin[1] - c.lin[0] ) ), d, 0.05 ) );	// gx_fog_scene.glsl's depth
	for( int k = 0; k < 3; ++k )
		CHECK( near( c.camPos[k] + d * ( ( px * c.k[0] + c.k[1] ) * c.right[k] + ( py * c.k[2] + c.k[3] ) * c.up[k] + c.fwd[k] ), p[k], 0.05 ) );
	const float cx = px / 800.0f - 1.0f, cy = 1.0f - py / 500.0f;
	const float *near60 = c.clouds[1].rect;
	CHECK( near60[0] < cx && cx < near60[2] && near60[3] < cy && cy < near60[1] );	// the point stands inside the near fog's rectangle
	CHECK( c.fogRect[0] <= near60[0] && c.fogRect[1] >= near60[1] && c.fogRect[2] >= near60[2] && c.fogRect[3] <= near60[3] );
	CHECK( c.clouds[1].c1[3] == 24.0f && c.low[3] == 0.0f );
	f.quality = 1;
	CHECK( build( f, v, c ) == 2 && c.clouds[1].c1[3] == 40.0f && c.low[3] == 4.0f );

	// ---- the noise fills its range and has no seam
	std::vector<unsigned char> noise( 16 * 16 * 16 * 4 );
	makeNoise( noise.data(), 16 );
	int lo = 255, hi = 0;
	for( size_t i = 0; i < noise.size(); i += 4 )
	{
		lo = noise[i] < lo ? noise[i] : lo;
		hi = noise[i] > hi ? noise[i] : hi;
	}
	CHECK( lo < 40 && hi > 215 );
	CHECK( near( perlin( 0.0f, 1.3f, 2.2f, 4, 11u ), perlin( 4.0f, 1.3f, 2.2f, 4, 11u ), 1e-5 ) );

	printf( s_failed ? "%d check(s) failed\n" : "all checks passed\n", s_failed );
	return s_failed ? 1 : 0;
}