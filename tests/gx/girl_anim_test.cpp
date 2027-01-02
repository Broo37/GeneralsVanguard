// Rules of GXGirlAnim.h: the faction girl moves.
#include "GameClient/GXGirlAnim.h"

#include <cstdio>
#include <cstring>

static int s_failed = 0;

#define CHECK( what ) \
	do { if (!(what)) { std::printf( "FAILED line %d: %s\n", __LINE__, #what ); ++s_failed; } } while (0)

using namespace GXGirlAnim;

int main()
{
	// the switch in GXGirl.ini
	CHECK( motionIn( "" ) );		// no line: she moves
	CHECK( motionIn( "Girls = On\nPanel = Both\n" ) );
	CHECK( !motionIn( "Motion = Off\n" ) );
	CHECK( !motionIn( "motion=no\r\n" ) );
	CHECK( !motionIn( "Motion = 0\n" ) );
	CHECK( motionIn( "Motion = On\n" ) );
	CHECK( motionIn( "Girls = On\r\nmotion=yes\r\n" ) );
	CHECK( motionIn( "Motion = 1\n" ) );
	CHECK( !motionIn( "Motion = Off\nMotion = On\n" ) );		// the first line counts
	CHECK( motionIn( "Motions = Off\n" ) );		// another key

	// the second frame's file
	{
		char name[32];
		fileNameB( GXGirl::G_CHINA, GXGirl::F_WORRIED, name );
		CHECK( std::strcmp( name, "GXGirl_china_worried_b.tga" ) == 0 );
		fileNameB( GXGirl::G_NONE, GXGirl::F_CALM, name );
		CHECK( name[0] == 0 );
	}

	// calm: one or two short blinks in every stretch, never at its very start or end, not at the same moment twice
	{
		unsigned firstStart[6];
		for (unsigned turn = 0; turn < 6; ++turn)
		{
			int closed = 0, runs = 0;
			bool was = false;
			firstStart[turn] = 0;
			for (unsigned at = 0; at < (unsigned)BLINK_EVERY_MS; ++at)
			{
				const bool b = frameFor( GXGirl::F_CALM, turn * BLINK_EVERY_MS + at, 77 ) == FR_B;
				if (b && !was)
				{
					if (runs == 0)
						firstStart[turn] = at;
					++runs;
				}
				closed += b ? 1 : 0;
				was = b;
			}
			CHECK( runs == 1 || runs == 2 );
			CHECK( closed == runs * BLINK_MS );
			CHECK( firstStart[turn] >= 400 );
			CHECK( frameFor( GXGirl::F_CALM, turn * BLINK_EVERY_MS, 77 ) == FR_A );
			CHECK( frameFor( GXGirl::F_CALM, turn * BLINK_EVERY_MS + BLINK_EVERY_MS - 1, 77 ) == FR_A );
		}
		CHECK( firstStart[0] != firstStart[1] || firstStart[1] != firstStart[2] );
		// another match, another moment
		bool differs = false;
		for (unsigned at = 0; at < (unsigned)BLINK_EVERY_MS; ++at)
			differs = differs || frameFor( GXGirl::F_CALM, at, 77 ) != frameFor( GXGirl::F_CALM, at, 78 );
		CHECK( differs );
	}

	// the loops: half and half
	CHECK( frameFor( GXGirl::F_HAPPY, 0, 0 ) == FR_A && frameFor( GXGirl::F_HAPPY, CHEER_MS / 2, 0 ) == FR_B );
	CHECK( frameFor( GXGirl::F_HAPPY, CHEER_MS, 0 ) == FR_A );
	CHECK( frameFor( GXGirl::F_PANIC, 0, 0 ) == FR_A && frameFor( GXGirl::F_PANIC, FLAIL_MS / 2, 0 ) == FR_B );
	CHECK( frameFor( GXGirl::F_ANGRY, SCOLD_MS / 2 - 1, 0 ) == FR_A && frameFor( GXGirl::F_ANGRY, SCOLD_MS / 2, 0 ) == FR_B );
	// worried: a glance in every stretch
	CHECK( frameFor( GXGirl::F_WORRIED, 0, 0 ) == FR_A );
	CHECK( frameFor( GXGirl::F_WORRIED, GLANCE_FROM_MS, 0 ) == FR_B );
	CHECK( frameFor( GXGirl::F_WORRIED, GLANCE_FROM_MS + GLANCE_MS, 0 ) == FR_A );
	// explain: she talks, both pictures within a second, no steady beat
	{
		int b = 0, changes = 0, longest = 0, run = 0;
		Frame last = frameFor( GXGirl::F_EXPLAIN, 0, 0 );
		for (unsigned step = 0; step < 8; ++step)
		{
			const Frame f = frameFor( GXGirl::F_EXPLAIN, step * TALK_STEP_MS, 0 );
			b += f == FR_B ? 1 : 0;
			changes += f != last ? 1 : 0;
			run = f == last ? run + 1 : 1;
			longest = run > longest ? run : longest;
			last = f;
		}
		CHECK( b == 4 && changes >= 4 && longest <= 2 );
	}
	// a face that is none
	CHECK( frameFor( GXGirl::F_COUNT, 123, 0 ) == FR_A && frameFor( -1, 123, 0 ) == FR_A );

	// her moves stay inside the room over her head, whatever the face and the moment
	for (int face = 0; face < GXGirl::F_COUNT; ++face)
		for (int unit = 1; unit <= 3; ++unit)
			for (unsigned ms = 0; ms < 8000; ms += 7)
			{
				const int reach = 4 * unit;
				const Move m = moveFor( face, ms, unit, reach );
				CHECK( m.lift >= 0 && m.lift + m.grow <= reach && m.grow >= -reach && m.dx >= -reach && m.dx <= reach );
			}
	// and she does move, with every face
	for (int face = 0; face < GXGirl::F_COUNT; ++face)
	{
		bool moved = false;
		for (unsigned ms = 0; ms < 4000; ms += 5)
		{
			const Move m = moveFor( face, ms, 2, 8 );
			moved = moved || m.dx != 0 || m.lift != 0 || m.grow != 0;
		}
		CHECK( moved );
	}
	// happy: off the ground while the second picture shows
	CHECK( moveFor( GXGirl::F_HAPPY, CHEER_MS * 3 / 4, 2, 8 ).lift == 6 );
	CHECK( moveFor( GXGirl::F_HAPPY, CHEER_MS / 4, 2, 8 ).lift == 0 );
	// angry: the stomp comes with the open mouth
	CHECK( moveFor( GXGirl::F_ANGRY, SCOLD_MS / 2 + 10, 2, 8 ).grow == -4 );
	CHECK( moveFor( GXGirl::F_ANGRY, 10, 2, 8 ).grow == 0 );
	// no room: she stands still
	{
		const Move m = moveFor( GXGirl::F_PANIC, 70, 2, 0 );
		CHECK( m.dx == 0 && m.lift == 0 && m.grow == 0 );
	}

	// a click: up and down again in 0.3 s
	CHECK( jumpFor( 0, 6 ) == 0 && jumpFor( JUMP_MS / 2, 6 ) == 6 && jumpFor( JUMP_MS, 6 ) == 0 && jumpFor( 99999, 6 ) == 0 );
	CHECK( jumpFor( 100, 0 ) == 0 );

	if (s_failed == 0)
		std::printf( "girl_anim_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
