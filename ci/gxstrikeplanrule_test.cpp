// Checks of GameLogic/GXStrikePlanRule.h on its own (test-strike-plan-rule.yml). Not part of Generals Vanguard.

#include "GameLogic/GXStrikePlanRule.h"

#include <cstdio>

using namespace GXStrikePlanRule;

static int s_failed = 0;
#define CHECK( what ) do { if (!( what )) { ++s_failed; std::printf( "line %d: %s\n", __LINE__, #what ); } } while (0)

static Damage all( size_t jets, size_t targets, float each ) { return Damage( jets, std::vector<float>( targets, each ) ); }

static int shotsAt( const Plan &plan, int target )
{
	int n = 0;
	for (const auto &jet : plan)
		for (const Leg &leg : jet)
			if (leg.target == target)
				n += leg.shots;
	return n;
}

static int shotsOf( const std::vector<Leg> &jet )
{
	int n = 0;
	for (const Leg &leg : jet)
		n += leg.shots;
	return n;
}

int main()
{
	// which weapons: a Raptor, an Aurora and the Laser Stealth Fighter; not the MiG Bomber, the Spectre, a gun that never runs dry
	CHECK( weaponCounts( 4, true, 100.0f ) && weaponCounts( 1, true, 400.0f ) && weaponCounts( 60, true, 20.0f ) );
	CHECK( !weaponCounts( 4, true, 0.01f ) && !weaponCounts( 150, true, 80.0f ) && !weaponCounts( 0, true, 50.0f ) && !weaponCounts( 1, false, 1400.0f ) );

	// missiles for a target: enough, never one for nothing
	CHECK( shotsFor( 400, 100 ) == 4 && shotsFor( 401, 100 ) == 5 && shotsFor( 1, 100 ) == 1 && shotsFor( 300, 0.1f * 1000 ) == 3 );
	CHECK( shotsFor( 100, 0 ) == 0 && shotsFor( 0, 100 ) == 0 );

	// a gun misses a part, a missile does not; the tank of 400 took 15 shots of 28 and lived (Laser Stealth Fighter, seen in the game)
	CHECK( counted( 100, 4 ) == 100 && counted( 0.5f, 4 ) == 0 && counted( 1.0f, 60 ) == 0 );
	CHECK( shotsFor( 400, counted( 28, 60 ) ) >= 21 && shotsFor( 400, counted( 28, 60 ) ) <= 23 );

	// who is first
	CHECK( rank( true, false, false, false ) < rank( false, true, true, false ) );
	CHECK( rank( false, true, true, false ) < rank( false, false, true, false ) );
	CHECK( rank( false, false, true, false ) < rank( false, false, false, true ) );
	CHECK( rank( false, false, false, true ) < rank( false, false, false, false ) );
	CHECK( rank( false, true, false, true ) == rank( false, true, true, false ) );		// a soldier with a Stinger counts as one
	{
		const Found a = { 1, 50.0f, 9 }, b = { 2, 1.0f, 1 }, c = { 1, 60.0f, 2 }, d = { 1, 50.0f, 3 };
		CHECK( before( a, b ) && !before( b, a ) && before( a, c ) && before( d, a ) && !before( a, a ) );
	}

	// four Raptors, four tanks of 400: one each, all missiles
	{
		const std::vector<Jet> jets( 4, Jet{ 4, 0, 0 } );
		const std::vector<Target> tanks( 4, Target{ 100, 0, 400 } );
		const Plan plan = share( jets, tanks, all( 4, 4, 100 ) );
		for (const auto &jet : plan)
			CHECK( jet.size() == 1 && jet[0].shots == 4 );
		for (int t = 0; t < 4; ++t)
			CHECK( shotsAt( plan, t ) == 4 );
	}
	// eight targets of one missile for two jets: side by side, four each, in the order of the list
	{
		const std::vector<Jet> jets( 2, Jet{ 4, 0, 0 } );
		const std::vector<Target> men( 8, Target{ 100, 0, 90 } );
		const Plan plan = share( jets, men, all( 2, 8, 100 ) );
		CHECK( plan[0].size() == 4 && plan[1].size() == 4 );
		CHECK( plan[0][0].target < plan[0][1].target && plan[0][1].target < plan[0][2].target );
	}
	// enough for every target: the rest stays on the jets
	{
		const Plan plan = share( std::vector<Jet>( 3, Jet{ 4, 0, 0 } ), { { 0, 0, 200 } }, all( 3, 1, 100 ) );
		CHECK( shotsAt( plan, 0 ) == 2 && shotsOf( plan[0] ) + shotsOf( plan[1] ) + shotsOf( plan[2] ) == 2 );
	}
	// the nearest jet takes it
	{
		const Plan plan = share( { { 4, 1000, 0 }, { 4, 10, 0 } }, { { 0, 0, 100 } }, all( 2, 1, 100 ) );
		CHECK( plan[0].empty() && plan[1].size() == 1 );
	}
	// no jet alone can do it: two Auroras on one
	{
		const Plan plan = share( std::vector<Jet>( 3, Jet{ 1, 0, 0 } ), { { 0, 0, 500 }, { 0, 0, 300 } }, all( 3, 2, 400 ) );
		CHECK( shotsAt( plan, 0 ) == 2 && shotsAt( plan, 1 ) == 1 );
		for (const auto &jet : plan)
			CHECK( jet.size() == 1 );
	}
	// too big for what is left: passed over for a smaller one, then gets the rest
	{
		const Plan plan = share( { { 6, 0, 0 } }, { { 0, 0, 200 }, { 0, 0, 5000 }, { 0, 0, 300 } }, all( 1, 3, 100 ) );
		CHECK( shotsAt( plan, 0 ) == 2 && shotsAt( plan, 2 ) == 3 && shotsAt( plan, 1 ) == 1 );
		CHECK( plan[0].size() == 3 && plan[0][2].target == 1 );
	}
	// but the first one, under the mouse, is never passed over
	{
		const Plan plan = share( std::vector<Jet>( 2, Jet{ 4, 0, 0 } ), { { 0, 0, 5000 }, { 0, 0, 100 } }, all( 2, 2, 100 ) );
		CHECK( shotsAt( plan, 0 ) == 8 && shotsAt( plan, 1 ) == 0 );
	}
	// a target only one kind of jet can hit, and different damage
	{
		const Damage damage = { { 100, 0 }, { 50, 50 } };
		const Plan plan = share( { { 4, 0, 0 }, { 6, 0, 0 } }, { { 0, 0, 200 }, { 0, 0, 150 } }, damage );
		CHECK( shotsAt( plan, 1 ) == 3 && plan[1].size() >= 1 );
		for (const Leg &leg : plan[0])
			CHECK( leg.target == 0 );
	}
	// nothing to share
	CHECK( share( {}, { { 0, 0, 100 } }, {} ).empty() );
	{
		const Plan plan = share( { { 0, 0, 0 }, { 4, 0, 0 } }, { { 0, 0, 100 } }, { { 100 }, { 0 } } );
		CHECK( plan.size() == 2 && plan[0].empty() && plan[1].empty() );
	}
	// never more than a jet has, and no target twice in one jet's list
	for (int jetsN = 1; jetsN <= 6; ++jetsN)
		for (int targetsN = 1; targetsN <= 12; ++targetsN)
		{
			std::vector<Jet> jets;
			std::vector<Target> targets;
			for (int i = 0; i < jetsN; ++i)
				jets.push_back( Jet{ 1 + i * 7 % 5, i * 13.0f, i * 5.0f } );
			for (int i = 0; i < targetsN; ++i)
				targets.push_back( Target{ i * 31.0f, i * 3.0f, 60.0f + i * 211 % 700 } );
			const Plan plan = share( jets, targets, all( jets.size(), targets.size(), 90 ) );
			CHECK( plan.size() == jets.size() );
			for (size_t j = 0; j < plan.size(); ++j)
			{
				CHECK( shotsOf( plan[j] ) <= jets[j].ammo );
				for (size_t a = 0; a < plan[j].size(); ++a)
					for (size_t b = 0; b < a; ++b)
						CHECK( plan[j][a].target != plan[j][b].target );
			}
		}

	std::printf( s_failed ? "%d FAILED\n" : "all passed\n", s_failed );
	return s_failed != 0;
}
