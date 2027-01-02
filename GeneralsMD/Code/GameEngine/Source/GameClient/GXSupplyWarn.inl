// GXSupplyWarn.inl
// GeneralsX @feature A supply pile near the player's supply centre is running low, see GXSupplyWarn.h. Included by InGameUI.cpp
// (a new .cpp would have to be listed in GameEngine/CMakeLists.txt, which is inside the SimID digest).

#include "GameClient/GXSupplyWarn.h"

#include <vector>

namespace GXSupplyWarn
{

struct Pile
{
	ObjectID id;
	Coord3D at;
	GXSupplyWarnRule::State state;
	Bool seen;			///< in this look
};

static Int s_on = -1;								///< GXHud.ini SupplyWarn, -1 = not read yet for this match
static Bool s_looked = FALSE;				///< the first look of a match is silent
static UnsignedInt s_last = 0;			///< the frame of the last look
static std::vector<Pile> s_piles;		///< the piles in reach, as the last look left them

static void tell( GXSupplyWarnRule::Say what, const Coord3D &at, Int money )
{
	if (what == GXSupplyWarnRule::NOTHING || TheInGameUI == nullptr)
		return;
	UnicodeString words;
	if (what == GXSupplyWarnRule::SAY_LOW)
		words.format( L"Supplies are running low: $%d left in a pile at your supply centre.", money );
	else
		words = L"A supply pile at your supply centre has run out.";
	TheInGameUI->messageNoFormat( words );
	if (TheRadar != nullptr)
		TheRadar->createEvent( &at, RADAR_EVENT_INFORMATION, 6.0f );
	fprintf( stderr, "[GXSUPPLY] %s $%d at %.0f %.0f\n", what == GXSupplyWarnRule::SAY_LOW ? "low" : "empty", money, at.x, at.y );
}

static void look()
{
	const Player *local = ThePlayerList != nullptr ? ThePlayerList->getLocalPlayer() : nullptr;
	if (local == nullptr)
		return;

	std::vector<Coord3D> centres;
	for (Object *o = TheGameLogic->getFirstObject(); o != nullptr; o = o->getNextObject())
		if (o->isKindOf( KINDOF_FS_SUPPLY_CENTER ) && o->getControllingPlayer() == local && !o->isEffectivelyDead()
			&& !o->getStatusBits().test( OBJECT_STATUS_UNDER_CONSTRUCTION ))
			centres.push_back( *o->getPosition() );

	for (size_t i = 0; i < s_piles.size(); ++i)
		s_piles[i].seen = FALSE;

	static const NameKeyType key = TheNameKeyGenerator->nameToKey( "SupplyWarehouseDockUpdate" );
	const Bool silent = !s_looked;
	for (Object *o = centres.empty() ? nullptr : TheGameLogic->getFirstObject(); o != nullptr; o = o->getNextObject())
	{
		if (!o->isKindOf( KINDOF_SUPPLY_SOURCE ) || o->isEffectivelyDead())
			continue;
		SupplyWarehouseDockUpdate *dock = (SupplyWarehouseDockUpdate *)o->findUpdateModule( key );
		if (dock == nullptr)
			continue;
		const Coord3D at = *o->getPosition();
		Bool close = FALSE;
		for (size_t c = 0; !close && c < centres.size(); ++c)
			close = GXSupplyWarnRule::inReach( centres[c].x - at.x, centres[c].y - at.y );
		if (!close)
			continue;		// a pile out of reach is not looked at; if it was in reach before, it is forgotten below

		const Int money = dock->getBoxesStored() * TheGlobalData->m_baseValuePerSupplyBox;
		const GXSupplyWarnRule::State now = GXSupplyWarnRule::stateOf( money );
		size_t p = 0;
		while (p < s_piles.size() && s_piles[p].id != o->getID())
			++p;
		if (p == s_piles.size())
		{
			Pile pile;
			pile.id = o->getID();
			pile.at = at;
			pile.state = GXSupplyWarnRule::FINE;		// a pile that comes into reach low is told of, but not on the first look
			pile.seen = TRUE;
			s_piles.push_back( pile );
		}
		if (!silent)
			tell( GXSupplyWarnRule::say( s_piles[p].state, now ), at, money );
		s_piles[p].state = now;
		s_piles[p].seen = TRUE;
	}

	// piles that are no longer there, or no longer in reach (the supply centre is gone: nothing to warn about)
	size_t kept = 0;
	for (size_t i = 0; i < s_piles.size(); ++i)
	{
		if (s_piles[i].seen)
		{
			s_piles[kept++] = s_piles[i];
			continue;
		}
		if (!silent && !centres.empty() && TheGameLogic->findObjectByID( s_piles[i].id ) == nullptr)
			tell( GXSupplyWarnRule::gone( s_piles[i].state ), s_piles[i].at, 0 );
	}
	s_piles.resize( kept );
	s_looked = TRUE;
}

}  // namespace GXSupplyWarn

void gxSupplyWarnReset()
{
	using namespace GXSupplyWarn;
	s_on = -1;
	s_looked = FALSE;
	s_piles.clear();
}

void gxSupplyWarnUpdate()
{
	using namespace GXSupplyWarn;
	if (TheGameLogic == nullptr || TheInGameUI == nullptr || TheGlobalData == nullptr)
		return;
	if (!TheGameLogic->isInGame() || TheGameLogic->isInShellGame() || TheGameLogic->isLoadingMap() || TheGameLogic->isInReplayGame())
		return;
	if (s_on < 0)
		s_on = ( !TheGlobalData->m_headless && gxHudSetting( "SupplyWarn", 1 ) != 0 ) ? 1 : 0;
	if (s_on == 0)
		return;
	const UnsignedInt frame = TheGameLogic->getFrame();
	if (s_looked && !GXSupplyWarnRule::due( frame, s_last, LOGICFRAMES_PER_SECOND ))
		return;
	s_last = frame;
	look();
}
