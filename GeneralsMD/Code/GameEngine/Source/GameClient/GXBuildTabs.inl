// ---------------------------------------------------------------------------------------------------------------------
// Four tabs over the command window (GameClient/GXBuildTabs.h; included once, inside GXSpectatorHud.inl's namespace, after
// GXHudPicks.inl, which hands them their clicks): BUILDINGS, SOLDIERS, VEHICLES, AIRCRAFT, as symbols (GXTabSymbols.h) or words.
//   * An open tab shows everything of that kind the player's factories or builders can make, in place of the commands. A click
//     again, or selecting something new, brings the commands back.
//   * A unit: a click orders one from the factory that would have it out first, Shift five (shared among the factories), a right
//     click takes the newest one back out of its queue, paid back.
//   * A building: a click puts it on the cursor; the builder without an order nearest to the spot goes (else the nearest one that
//     is not putting something up). What is selected stays selected.
// The idea is Zero Hour Reforged's (olcayseygan, GPL-3.0). The orders are the ones the bar's own buttons send, to a factory that is
// selected for that moment. Only in a game against the computer. GXHud.ini "BuildTabs = 0" switches them off.
// ---------------------------------------------------------------------------------------------------------------------
struct TabCell
{
	const CommandButton *button;
	const ThingTemplate *thing;
	std::vector<ObjectID> makers;		///< who has the button on one of its pages
	Bool can;											///< one of them can make it now
	CanMakeType why;							///< if not: why
	Bool busy;										///< the builders are all putting something up
	Int queued;										///< how many of it are on their way
	Real done;										///< the soonest of those
	long long order;							///< its place on the page
	Rect r;
};

static Int s_tabsOn = -1;								///< -1 = not read yet for this match
static Int s_tab = GXBuildTabs::NONE;
static Rect s_ears[GXBuildTabs::TABS];
static Rect s_tabPage = { 0, 0, 0, 0 };
static std::vector<TabCell> s_tabCells;
static Int s_tabLeaf = 0, s_tabLeaves = 1;		///< more pictures than fit: which of the leaves is shown
static Rect s_tabTurn[2];									///< the arrows beside the ears: the leaf before, the next one
static UnsignedInt s_tabsMs = 0, s_tabsFrame = 0, s_tabsDrawnMs = 0;
static std::set<ObjectID> s_tabSeen;			///< what was selected when the tab was last drawn
static const ThingTemplate *s_tabPlace = nullptr;	///< the building a tab has put on the cursor
static ObjectID s_tabPlaceFrom = INVALID_ID;
static std::vector<ObjectID> s_tabHands;	///< the builders that can put it up

static void tabsNewMatch()
{
	s_tabsOn = -1;
	s_tab = GXBuildTabs::NONE;
	s_tabCells.clear();
	s_tabSeen.clear();
	s_tabHands.clear();
	s_tabPlace = nullptr;
	s_tabPlaceFrom = INVALID_ID;
	s_tabPage.w = s_tabTurn[0].w = s_tabTurn[1].w = 0;
	for (Rect &e : s_ears)
		e.w = 0;
	s_tabsMs = 0;
}

static Int tabOf( const ThingTemplate *thing )
{
	return thing->isKindOf( KINDOF_STRUCTURE ) ? GXBuildTabs::BUILDINGS : thing->isKindOf( KINDOF_AIRCRAFT ) ? GXBuildTabs::AIR
		: thing->isKindOf( KINDOF_INFANTRY ) || thing->isKindOf( KINDOF_MOB_NEXUS ) ? GXBuildTabs::SOLDIERS : GXBuildTabs::VEHICLES;
}

struct TabMakers
{
	std::map<std::pair<const ThingTemplate *, std::string>, std::vector<Object *>> groups;		///< by what they are and the page they show
};

static void tabLook( Object *obj, void *userData )
{
	if (obj == nullptr || obj->isEffectivelyDead() || obj->getStatusBits().test( OBJECT_STATUS_SOLD )
		|| obj->getStatusBits().test( OBJECT_STATUS_UNDER_CONSTRUCTION ) || obj->getDrawable() == nullptr)
		return;
	const Bool builder = obj->isKindOf( KINDOF_DOZER ) && !obj->isContained() && obj->getAIUpdateInterface() != nullptr
		&& obj->getAIUpdateInterface()->getDozerAIInterface() != nullptr;
	if (!builder && !( obj->isKindOf( KINDOF_STRUCTURE ) && obj->getProductionUpdateInterface() != nullptr ))
		return;
	static_cast<TabMakers *>( userData )->groups[std::make_pair( obj->getTemplate(), std::string( obj->getCommandSetString().str() ) )].push_back( obj );
}

/// A page's buttons that build something of this tab.
static Int tabCount( const CommandSet *page, Int tab )
{
	Int count = 0;
	for (Int i = 0; i < MAX_COMMANDS_PER_SET; ++i)
		if (gxIsBuildButton( page->getCommandButton( i ) ) && tabOf( page->getCommandButton( i )->getThingTemplate() ) == tab)
			++count;
	return count;
}

/// What the open tab shows. Five times a second; `now` before a click, so it never works on old names.
static void tabGather( Player *local, Bool now )
{
	const UnsignedInt ms = timeGetTime(), frame = TheGameLogic->getFrame();
	if (!now && s_tabsMs != 0 && ms - s_tabsMs < 200 && frame >= s_tabsFrame)
		return;
	s_tabsMs = ms != 0 ? ms : 1;
	s_tabsFrame = frame;
	TabMakers makers;
	local->iterateObjects( tabLook, &makers );
	std::vector<TabCell> cells;
	const Int tab = s_tab;
	for (const auto &group : makers.groups)
	{
		std::vector<const CommandSet *> pages;
		gxForBuildPages( group.second.front(), [&pages, tab]( const CommandSet *page )
		{
			if (tabCount( page, tab ) > 0)
				pages.push_back( page );
			return false;
		} );
		// the fuller page first (structures ahead of defenses), whichever of them the builder shows now
		std::sort( pages.begin(), pages.end(), [tab]( const CommandSet *a, const CommandSet *b )
		{
			const Int ca = tabCount( a, tab ), cb = tabCount( b, tab );
			return ca != cb ? ca > cb : strcmp( a->getName().str(), b->getName().str() ) < 0;
		} );
		for (size_t p = 0; p < pages.size(); ++p)
			for (Int i = 0; i < MAX_COMMANDS_PER_SET; ++i)
			{
				const CommandButton *button = pages[p]->getCommandButton( i );
				if (!gxIsBuildButton( button ) || tabOf( button->getThingTemplate() ) != tab)
					continue;
				const ThingTemplate *thing = button->getThingTemplate();
				const long long order = ( (long long)group.first.first->getTemplateID() << 16 ) | ( (long long)p << 8 ) | i;
				size_t k = 0;
				while (k < cells.size() && cells[k].thing != thing && !cells[k].thing->isEquivalentTo( thing ))
					++k;
				if (k == cells.size())
				{
					TabCell c;
					c.button = button;
					c.thing = thing;
					c.can = c.busy = FALSE;
					c.why = CANMAKE_NO_PREREQ;
					c.queued = 0;
					c.done = 0.0f;
					c.order = order;
					c.r = Rect{ 0, 0, 0, 0 };
					cells.push_back( c );
				}
				else if (order < cells[k].order)
				{
					cells[k].order = order;
					cells[k].button = button;
				}
				for (const Object *obj : group.second)
					if (std::find( cells[k].makers.begin(), cells[k].makers.end(), obj->getID() ) == cells[k].makers.end())
						cells[k].makers.push_back( obj->getID() );
			}
	}
	queueGather( local, frame );
	s_tabCells.clear();
	for (TabCell &c : cells)
	{
		Bool hidden = TRUE;
		Int building = 0;
		for (size_t m = 0; m < c.makers.size() && !c.can; ++m)
		{
			Object *obj = TheGameLogic->findObjectByID( c.makers[m] );
			const CommandAvailability a = TheControlBar->getCommandAvailability( c.button, obj, nullptr );
			if (a == COMMAND_HIDDEN)
				continue;
			hidden = FALSE;
			c.can = a == COMMAND_AVAILABLE;
			DozerAIInterface *dozer = obj->isKindOf( KINDOF_DOZER ) ? obj->getAIUpdateInterface()->getDozerAIInterface() : nullptr;
			if (dozer != nullptr && dozer->isTaskPending( DOZER_TASK_BUILD ))
				++building;
			const CanMakeType why = TheBuildAssistant->canMakeUnit( obj, c.thing );
			if (m == 0 || why == CANMAKE_OK)
				c.why = why;
		}
		if (hidden)
			continue;
		c.busy = !c.can && c.why == CANMAKE_OK && building == (Int)c.makers.size();
		for (const QueueCell &q : s_queue)
			if (q.thing != nullptr && ( q.thing == c.thing || c.thing->isEquivalentTo( q.thing ) ))
			{
				c.queued += q.run;
				c.done = max( c.done, q.done );
			}
		s_tabCells.push_back( c );
	}
	std::sort( s_tabCells.begin(), s_tabCells.end(), []( const TabCell &a, const TabCell &b ) { return a.order < b.order; } );
}

static Bool tabPlacing()
{
	return s_tabPlace != nullptr && TheInGameUI->getPendingPlaceType() == s_tabPlace && TheInGameUI->getPendingPlaceSourceObjectID() == s_tabPlaceFrom;
}

/// Something was selected that was not when the tab was drawn last: its commands come back.
static Bool tabSelectionGrew()
{
	std::set<ObjectID> now;
	const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
	Bool grew = FALSE;
	for (DrawableListCIt it = selected->begin(); it != selected->end(); ++it)
		if (*it != nullptr && (*it)->getObject() != nullptr)
		{
			const ObjectID id = (*it)->getObject()->getID();
			now.insert( id );
			grew = grew || s_tabSeen.find( id ) == s_tabSeen.end();
		}
	s_tabSeen.swap( now );
	return grew;
}

/// Does Shift place buildings in a row in this match (Common/GXShiftBuild.h)?
static Bool tabShift() { return TheGameLogic->isGxProRule( GXProRules::SHIFT_PLACE_BUILDINGS ); }

static Int tabsHeight()
{
	return s_ears[0].w > 0 && timeGetTime() - s_tabsDrawnMs < 300 ? s_ears[0].h : 0;
}

/// The line over the ears: what a click does, or why nothing happens.
static void drawTabTip( const TabCell *cell, Int ear, Int x, Int above )
{
	DisplayString *how = nullptr;
	Color colour = label();
	if (cell == nullptr && s_tabsOn == 2)
	{
		// a symbol says less than a word: the name first
		static const wchar_t *const names[GXBuildTabs::TABS] = { L"Buildings", L"Soldiers", L"Tanks and vehicles", L"Aircraft" };
		const Bool open = ear == s_tab;
		how = txt( "bt.what", ear, 11, FALSE, open ? 1 : 0, [ear, open]() {
			UnicodeString u;
			u.format( L"%ls   |   %ls", names[ear], open ? L"Click: back to the commands" : L"Click: build from anywhere, without selecting the factory" );
			return u;
		} );
	}
	else if (cell == nullptr)
		how = ear == s_tab ? fixed( "bt.close", 11, FALSE, L"Click: back to the commands" )
			: fixed( "bt.open", 11, FALSE, L"Click: build from anywhere, without selecting the factory" );
	else if (!cell->can)
	{
		colour = red();
		how = cell->busy ? ( tabShift() ? fixed( "bt.busyshift", 11, TRUE, L"Every builder is putting something up   |   Hold Shift: after that one" )
				: fixed( "bt.busy", 11, TRUE, L"Every builder is putting something up" ) )
			: cell->why == CANMAKE_NO_MONEY ? fixed( "bt.money", 11, TRUE, L"Not enough money" )
			: cell->why == CANMAKE_QUEUE_FULL ? fixed( "bt.full", 11, TRUE, L"Every queue is full" )
			: cell->why == CANMAKE_PARKING_PLACES_FULL ? fixed( "bt.park", 11, TRUE, L"No parking place free" )
			: cell->why == CANMAKE_MAXED_OUT_FOR_PLAYER ? fixed( "bt.max", 11, TRUE, L"You have the most you can have" )
			: fixed( "bt.need", 11, TRUE, L"Not available yet" );
	}
	else if (cell->thing->isKindOf( KINDOF_STRUCTURE ))
		how = tabShift() ? fixed( "bt.placeshift", 11, FALSE, L"Click: place it, the nearest free builder goes   |   Hold Shift: place several" )
			: fixed( "bt.place", 11, FALSE, L"Click: place it, the nearest free builder goes" );
	else
		how = fixed( "bt.order", 11, FALSE, L"Click: one   |   Shift+click: five   |   Right click: cancel the newest" );
	const Int pad = S( 8 );
	const Rect tip = { x, above - th( 11 ) - 2 * S( 4 ) - S( 4 ), tw( how ) + 2 * pad, th( 11 ) + 2 * S( 4 ) };
	fill( tip, GameMakeColor( 10, 22, 44, 240 ) );
	box( tip, steel() );
	put( how, tip.x + pad, tip.y + S( 4 ), colour );
}

/// "< 1/3 >" right of the ears.
static void drawTabTurn( const Rect &ear, GXFactionTheme::Faction faction )
{
	const Int leaf = s_tabLeaf + 1, leaves = s_tabLeaves;
	DisplayString *text = txt( "bt.leaf", 0, 12, TRUE, leaf * 1000 + leaves, [leaf, leaves]() {
		UnicodeString u;
		u.format( L"%d / %d", leaf, leaves );
		return u;
	} );
	const Int side = ear.h, mid = tw( text ) + S( 12 ), x = ear.x + ear.w + S( 12 ), ty = ear.y + ( ear.h - th( 12 ) ) / 2;
	s_tabTurn[0] = Rect{ x, ear.y, side, side };
	s_tabTurn[1] = Rect{ x + side + mid, ear.y, side, side };
	const Rect whole = { x, ear.y, 2 * side + mid, side };
	fill( whole, navyDeep( 226 ) );
	themeGlass( whole, faction );
	box( whole, steel() );
	putC( text, x + whole.w / 2, ty, white() );
	for (Int i = 0; i < 2; ++i)
	{
		const Bool over = mouseIn( s_tabTurn[i] );
		if (over)
			fill( s_tabTurn[i], GameMakeColor( 150, 200, 255, 60 ) );
		putC( i == 0 ? fixed( "bt.turn0", 14, TRUE, L"<" ) : fixed( "bt.turn1", 14, TRUE, L">" ), s_tabTurn[i].x + side / 2, ear.y + ( ear.h - th( 14 ) ) / 2, over ? white() : amber() );
		box( s_tabTurn[i], over ? white() : steel() );
	}
}

/// A tab's symbol, with how many are being made beside it.
static void drawTabSymbol( Int tab, const Rect &r, Int making, Bool bright )
{
	static GXTabSymbols::Picture s_symbols[GXBuildTabs::TABS];
	static Int s_ofHeight = 0;
	const Int h = r.h - 2 * S( 4 );
	if (s_ofHeight != h)
	{
		for (Int i = 0; i < GXBuildTabs::TABS; ++i)
			s_symbols[i] = GXTabSymbols::picture( i, h );
		s_ofHeight = h;
	}
	const GXTabSymbols::Picture &p = s_symbols[tab];
	DisplayString *many = making > 0 ? number( "bt.making", tab, 14, TRUE, making ) : nullptr;
	const Int gap = many != nullptr ? S( 6 ) : 0;
	const Int x = r.x + ( r.w - p.w - gap - tw( many ) ) / 2, y = r.y + ( r.h - h ) / 2 + S( 1 );
	for (const GXTabSymbols::Run &run : p.runs)
		fill( x + run.x, y + run.y, run.w, 1, bright ? GameMakeColor( 238, 243, 250, run.alpha ) : GameMakeColor( 186, 210, 244, run.alpha ) );
	put( many, x + p.w + gap, r.y + ( r.h - th( 14 ) ) / 2, amber() );
}

static Bool tabRepeats( const TabCell &c );		// repeat production, below with the orders

static void drawBuildTabs()
{
	for (Rect &e : s_ears)
		e.w = 0;
	s_tabPage.w = s_tabTurn[0].w = s_tabTurn[1].w = 0;
	if (!tabPlacing())
		s_tabPlace = nullptr;
	if (s_tabsOn < 0)
		s_tabsOn = gxHudSetting( "BuildTabs", 2 ) == 1 ? 1 : 2;		// 1 = words on the tabs, else symbols; the tabs are always there
	Player *local = ThePlayerList != nullptr ? ThePlayerList->getLocalPlayer() : nullptr;
	const Rect cw = screenRect( barChild( BW_COMMAND ) );
	const GXSelectKeys::Spot options = keySpot( BW_OPTIONS );
	if (local == nullptr || !local->isPlayerActive() || cw.w <= S( 200 ) || options.w <= 0
		|| TheGameLogic->isInMultiplayerGame() || TheGameLogic->isInReplayGame() || !TheInGameUI->getInputEnabled())
	{
		s_tab = GXBuildTabs::NONE;
		return;
	}
	if (tabSelectionGrew())
		s_tab = GXBuildTabs::NONE;

	const GXFactionTheme::Faction faction = ownFaction();
	const Rect row = ownRowRect( cw, screenRect( barChild( BW_MONEY ) ) );
	static const wchar_t *const names[GXBuildTabs::TABS] = { L"BUILDINGS", L"SOLDIERS", L"VEHICLES", L"AIRCRAFT" };
	static const char *const ids[GXBuildTabs::TABS] = { "bt.ear0", "bt.ear1", "bt.ear2", "bt.ear3" };
	Int making[GXBuildTabs::TABS] = { 0, 0, 0, 0 };
	queueGather( local, TheGameLogic->getFrame() );
	for (const QueueCell &q : s_queue)
		if (q.thing != nullptr)
			making[tabOf( q.thing )] += q.run;
	Int hotEar = -1;
	const Bool symbols = s_tabsOn == 2;
	const Int earH = symbols ? max( th( 13 ), S( 16 ) ) + 2 * S( 3 ) : th( 13 ) + 2 * S( 4 );
	for (Int i = 0; i < GXBuildTabs::TABS; ++i)
	{
		const GXBuildTabs::Spot e = GXBuildTabs::ear( i, cw.x, min( row.y, cw.y ), S( symbols ? 62.0f : 112.0f ), earH, S( 3 ) );
		const Rect r = { e.x, e.y, e.w, e.h };
		const Bool open = s_tab == i, over = mouseIn( r );
		s_ears[i] = r;
		fill( r, navyDeep( open ? 255 : 226 ) );
		themeGlass( r, faction );
		if (open)
			fill( r.x + 1, r.y + 1, r.w - 2, max( 2, S( 3 ) ), amber() );
		if (over)
		{
			hotEar = i;
			fill( r, GameMakeColor( 150, 200, 255, 36 ) );
		}
		box( r, over ? white() : open ? amber() : steel() );
		if (symbols)
		{
			drawTabSymbol( i, r, making[i], open || over );
			continue;
		}
		DisplayString *name = fixed( ids[i], 12, TRUE, names[i] );
		const Int y = r.y + ( r.h - th( 12 ) ) / 2;
		if (making[i] > 0)
		{
			DisplayString *many = number( "bt.making", i, 12, TRUE, making[i] );
			const Int w = tw( name ) + S( 6 ) + tw( many ), x = r.x + ( r.w - w ) / 2;
			put( name, x, y, open ? white() : label() );
			put( many, x + tw( name ) + S( 6 ), y, amber() );
		}
		else
			putC( name, r.x + r.w / 2, y, open ? white() : label() );
	}
	s_tabsDrawnMs = timeGetTime();

	const TabCell *hot = nullptr;
	if (s_tab != GXBuildTabs::NONE)
	{
		tabGather( local, FALSE );
		const GXBuildTabs::Spot command = { cw.x, cw.y, cw.w, cw.h };
		const GXBuildTabs::Spot at = GXBuildTabs::page( command, options.x + options.w, options.y, 2 );
		if (at.w <= 0)
			return;
		s_tabPage = Rect{ at.x, at.y, at.w, at.h };
		fill( s_tabPage, navyDeep( 255 ) );
		themeGlass( s_tabPage, faction );
		box( s_tabPage, steelDim() );
		const Int pad = max( 2, S( 4 ) ), count = (Int)s_tabCells.size();
		if (count == 0)
			putC( s_tab == GXBuildTabs::BUILDINGS ? fixed( "bt.none0", 15, TRUE, L"No builder" )
				: s_tab == GXBuildTabs::SOLDIERS ? fixed( "bt.none1", 15, TRUE, L"No barracks" )
				: s_tab == GXBuildTabs::VEHICLES ? fixed( "bt.none3", 15, TRUE, L"No war factory" )
				: fixed( "bt.none2", 15, TRUE, L"No airfield" ), at.x + at.w / 2, at.y + ( at.h - th( 15 ) ) / 2, label() );
		const GXBuildTabs::Grid grid = GXBuildTabs::grid( count, at.w - 2 * pad, at.h - 2 * pad, pad );
		const Int places = grid.cols * grid.rows;
		s_tabLeaves = GXBuildTabs::leaves( grid, count );
		s_tabLeaf = min( s_tabLeaf, s_tabLeaves - 1 );
		if (s_tabLeaves > 1)
			drawTabTurn( s_ears[GXBuildTabs::TABS - 1], faction );
		for (Int i = 0; i < count; ++i)
		{
			TabCell &c = s_tabCells[i];
			c.r.w = 0;
			if (places <= 0 || i / places != s_tabLeaf)
				continue;
			const GXBuildTabs::Spot p = GXBuildTabs::cell( grid, i % places, at.x + pad, at.y + pad );
			const Rect r = { p.x, p.y, p.w, p.h };
			c.r = r;
			const Image *picture = c.button->getButtonImage() != nullptr ? c.button->getButtonImage() : c.thing->getButtonImage();
			const Bool over = mouseIn( r ), onCursor = s_tabPlace != nullptr && s_tabPlace == c.thing;
			if (picture != nullptr)
				TheDisplay->drawImage( picture, r.x, r.y, r.x + r.w, r.y + r.h, 0xFFFFFFFF, c.can ? Display::DRAW_IMAGE_ALPHA : Display::DRAW_IMAGE_GRAYSCALE );
			if (!c.can)
				fill( r, GameMakeColor( 0, 0, 0, 90 ) );
			gxDrawCommandName( c.button, c.can, r.x, r.y, r.w, r.h );		// its name and badges, as on the bar's own button
			if (tabRepeats( c ))
				gxDrawRepeatMark( r.x, r.y, r.w, r.h );		// repeat production: a factory keeps making it
			if (c.queued > 0)
			{
				// the corners belong to the badges: the number stands in the middle, what is done of the soonest along the top
				DisplayString *text = number( "bt.queued", i, 16, TRUE, c.queued );
				const Int w = tw( text ) + S( 12 ), y = r.y + ( r.h - th( 16 ) ) * 2 / 5;
				fill( r.x + ( r.w - w ) / 2, y, w, th( 16 ), GameMakeColor( 0, 0, 0, 200 ) );
				putC( text, r.x + r.w / 2, y, amber() );
				const Int bar = max( 2, S( 3 ) );
				fill( r.x, r.y, r.w, bar, GameMakeColor( 0, 0, 0, 200 ) );
				fill( r.x, r.y, (Int)( r.w * c.done ), bar, green() );
			}
			if (over)
			{
				hot = &c;
				fill( r, GameMakeColor( 150, 200, 255, 40 ) );
			}
			box( r, over ? white() : onCursor ? amber() : steelDim() );
			if (onCursor)
				box( Rect{ r.x + 1, r.y + 1, r.w - 2, r.h - 2 }, amber() );
		}
	}
	if (modalUp() || ( hot == nullptr && hotEar < 0 ))
		return;
	drawTabTip( hot, hotEar, cw.x, s_ears[0].y );
	if (hot != nullptr)
	{
		std::vector<const CommandButton *> menu;
		for (const TabCell &c : s_tabCells)
			menu.push_back( c.button );
		TheControlBar->gxShowBuildCard( hot->button, TheGameLogic->findObjectByID( hot->makers.front() ), menu );
	}
}

/// What lies under the mouse: an ear, a picture (*what = its place), or only the page.
static Bool tabsUnder( Int x, Int y, const void **what )
{
	if (timeGetTime() - s_tabsDrawnMs >= 300)
		return FALSE;
	for (const Rect &e : s_ears)
		if (e.w > 0 && e.contains( x, y ))
		{
			*what = &e;
			return TRUE;
		}
	for (const Rect &t : s_tabTurn)
		if (t.w > 0 && t.contains( x, y ))
		{
			*what = &t;
			return TRUE;
		}
	if (s_tabPage.w <= 0 || !s_tabPage.contains( x, y ))
		return FALSE;
	for (const TabCell &c : s_tabCells)
		if (c.r.w > 0 && c.r.contains( x, y ))
			*what = c.thing;
	return TRUE;
}

// ---- the orders -----------------------------------------------------------------------------------------------------
/// The next orders go to this one object, whatever the player has selected on the screen; orderBack gives them back to that.
static void orderTo( ObjectID id )
{
	GameMessage *pick = TheMessageStream->appendMessage( GameMessage::MSG_CREATE_SELECTED_GROUP_NO_SOUND );
	pick->appendBooleanArgument( TRUE );
	pick->appendObjectIDArgument( id );
}

static void orderBack()
{
	const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
	GameMessage *back = nullptr;
	for (DrawableListCIt it = selected->begin(); it != selected->end(); ++it)
		if (*it != nullptr && (*it)->getObject() != nullptr)
		{
			if (back == nullptr)
			{
				back = TheMessageStream->appendMessage( GameMessage::MSG_CREATE_SELECTED_GROUP_NO_SOUND );
				back->appendBooleanArgument( TRUE );
			}
			back->appendObjectIDArgument( (*it)->getObject()->getID() );
		}
	if (back == nullptr)
		TheMessageStream->appendMessage( GameMessage::MSG_DESTROY_SELECTED_GROUP );
}

/// Repeat production (Common/GXRepeatBuild.h): does one of the unit's factories keep making it?
static Bool tabRepeats( const TabCell &c )
{
	if (ProductionUpdate::gxRepeatingAnywhere() <= 0 || c.thing == nullptr || c.thing->isKindOf( KINDOF_STRUCTURE ))
		return FALSE;
	for (ObjectID id : c.makers)
		if (gxRepeatBuildOf( TheGameLogic->findObjectByID( id ), c.thing ))
			return TRUE;
	return FALSE;
}

/// Alt + click on a unit's tab cell: all its factories keep making it, or, when one already does, none.
static void tabRepeatSwitch( const TabCell &c )
{
	const Bool was = tabRepeats( c );
	Bool sent = FALSE;
	for (ObjectID id : c.makers)
	{
		Object *obj = TheGameLogic->findObjectByID( id );
		if (obj == nullptr || obj->getProductionUpdateInterface() == nullptr || gxRepeatBuildOf( obj, c.thing ) != was)
			continue;		// already what the others become
		orderTo( id );
		gxRepeatBuildSend( c.thing, was, !sent );
		sent = TRUE;
	}
	if (sent)
		orderBack();
	GXRecorder::note( "tab.repeat", "%s %s", c.thing->getName().str(), was ? "off" : "on" );
}

/// The words the bar's own button would say.
static void tabRefuse( const TabCell &c )
{
	if (c.why == CANMAKE_NO_MONEY)
	{
		TheEva->setShouldPlay( EVA_InsufficientFunds );
		TheInGameUI->message( "GUI:NotEnoughMoneyToBuild" );
	}
	else if (c.why == CANMAKE_QUEUE_FULL)
		TheInGameUI->message( "GUI:ProductionQueueFull" );
	else if (c.why == CANMAKE_PARKING_PLACES_FULL)
		TheInGameUI->message( "GUI:ParkingPlacesFull" );
	else if (c.why == CANMAKE_MAXED_OUT_FOR_PLAYER)
		TheInGameUI->message( "GUI:UnitMaxedOut" );
	else
		TheInGameUI->message( UnicodeString( c.busy ? L"Every builder is putting something up" : L"Not available yet" ) );
}

/// `orders` of a unit, shared among the factories that can make it now.
static void tabOrder( Player *local, const TabCell &c, Int orders )
{
	std::vector<GXBuildTabs::Maker> line;
	std::vector<ObjectID> who;
	for (ObjectID id : c.makers)
	{
		Object *obj = TheGameLogic->findObjectByID( id );
		if (obj == nullptr || TheControlBar->getCommandAvailability( c.button, obj, nullptr ) != COMMAND_AVAILABLE)
			continue;
		const ProductionUpdateInterface *pu = obj->getProductionUpdateInterface();
		if (pu == nullptr)
			continue;
		GXBuildTabs::Maker m = { 0, (Int)min( pu->getMaxQueueEntries(), (UnsignedInt)MAX_BUILD_QUEUE_BUTTONS ) - (Int)pu->getProductionCount() };
		Bool first = TRUE;
		for (const ProductionEntry *e = pu->firstProduction(); e != nullptr; e = pu->nextProduction( e ), first = FALSE)
		{
			const ThingTemplate *thing = e->getProductionType() == PRODUCTION_UNIT ? e->getProductionObject() : nullptr;
			const UpgradeTemplate *upgrade = e->getProductionType() == PRODUCTION_UPGRADE ? e->getProductionUpgrade() : nullptr;
			const Int frames = thing != nullptr ? thing->calcTimeToBuild( local ) : upgrade != nullptr ? upgrade->calcTimeToBuild( local ) : 0;
			m.left += first ? GXBuildClock::framesLeft( e->getPercentComplete(), frames ) : max( 0, frames );
		}
		line.push_back( m );
		who.push_back( id );
	}
	std::vector<Int> given( line.size(), 0 );
	const Int wanted = GXBuildTabs::paid( orders, (long long)local->getMoney()->countMoney(), c.thing->calcCostToBuild( local ) );
	const Int placed = GXBuildTabs::share( line.data(), given.data(), (Int)line.size(), wanted, c.thing->calcTimeToBuild( local ) );
	if (placed <= 0)
	{
		tabRefuse( c );
		return;
	}
	for (size_t i = 0; i < who.size(); ++i)
	{
		if (given[i] <= 0)
			continue;
		orderTo( who[i] );
		for (Int k = 0; k < given[i]; ++k)
		{
			GameMessage *msg = TheMessageStream->appendMessage( GameMessage::MSG_QUEUE_UNIT_CREATE );
			msg->appendIntegerArgument( c.thing->getTemplateID() );
			msg->appendIntegerArgument( 0 );
		}
	}
	orderBack();
	s_queueMs = 0;
	GXRecorder::note( "tab.order", "%s x%d of %d, %d factories", c.thing->getName().str(), placed, orders, (Int)who.size() );
}

/// The builder that goes to `spot`, or null.
static Object *tabHand( const std::vector<ObjectID> &hands, const ThingTemplate *thing, const Coord3D *spot, Bool queued )
{
	std::vector<Object *> who;
	std::vector<GXBuildTabs::Hand> list;
	for (ObjectID id : hands)
	{
		Object *obj = TheGameLogic->findObjectByID( id );
		AIUpdateInterface *ai = obj != nullptr && !obj->isEffectivelyDead() && obj->isLocallyControlled() && !obj->isDisabled()
			&& !obj->isContained() ? obj->getAIUpdateInterface() : nullptr;
		DozerAIInterface *dozer = ai != nullptr ? ai->getDozerAIInterface() : nullptr;
		if (dozer == nullptr || !TheBuildAssistant->isPossibleToMakeUnit( obj, thing ))
			continue;
		const Coord3D *at = obj->getPosition();
		const Real dx = at->x - spot->x, dy = at->y - spot->y;
		const GXBuildTabs::Hand h = { dozer->isTaskPending( DOZER_TASK_BUILD ) ? GXBuildTabs::BUILDING
			: dozer->isAnyTaskPending() || !ai->isIdle() ? GXBuildTabs::OTHER : GXBuildTabs::FREE, dx * dx + dy * dy };
		who.push_back( obj );
		list.push_back( h );
	}
	const Int best = GXBuildTabs::hand( list.data(), (Int)list.size(), queued != FALSE );
	return best >= 0 ? who[best] : nullptr;
}

/// `queued`: with Shift a builder at work takes it on too, for after the one it is on.
static void tabStartPlacing( const TabCell &c, Bool queued )
{
	Object *builder = ( c.can || ( queued && c.busy ) ) && TheTacticalView != nullptr
		? tabHand( c.makers, c.thing, &TheTacticalView->getPosition(), queued ) : nullptr;
	if (builder == nullptr)
	{
		tabRefuse( c );
		return;
	}
	TheInGameUI->setGUICommand( nullptr );
	TheInGameUI->placeBuildAvailable( c.thing, builder->getDrawable() );
	s_tabPlace = c.thing;
	s_tabPlaceFrom = builder->getID();
	s_tabHands = c.makers;
	GXRecorder::note( "tab.place", "%s, %d builders", c.thing->getName().str(), (Int)c.makers.size() );
}

/// The wheel over the page or the arrows turns the leaf; elsewhere it is the camera's.
static Bool tabsWheel( Int x, Int y, Real notches )
{
	const void *what = nullptr;
	if (s_tab == GXBuildTabs::NONE || !s_inputLive || modalUp() || !tabsUnder( x, y, &what ))
		return FALSE;
	static Real rest = 0.0f;		// a touchpad's fractions wait until they make a notch
	rest += notches;
	const Int steps = (Int)rest;
	rest -= (Real)steps;
	s_tabLeaf = GXBuildTabs::turned( s_tabLeaf, -steps, s_tabLeaves );
	return TRUE;
}

static Bool tabsClick( const void *what, Int button, Bool shift )
{
	for (Int i = 0; i < 2; ++i)
		if (what == &s_tabTurn[i])
		{
			if (button == 1)
				s_tabLeaf = GXBuildTabs::turned( s_tabLeaf, i == 0 ? -1 : 1, s_tabLeaves );
			return TRUE;
		}
	for (Int i = 0; i < GXBuildTabs::TABS; ++i)
		if (what == &s_ears[i])
		{
			if (button == 1)
			{
				s_tab = s_tab == i ? (Int)GXBuildTabs::NONE : i;
				s_tabsMs = 0;
				s_tabLeaf = 0;
				s_tabCells.clear();
				AudioEventRTS click( "GUIClick" );
				TheAudio->addAudioEvent( &click );
			}
			return TRUE;
		}
	Player *local = ThePlayerList != nullptr ? ThePlayerList->getLocalPlayer() : nullptr;
	if (s_tab == GXBuildTabs::NONE || local == nullptr)
		return FALSE;
	tabGather( local, TRUE );
	for (const TabCell &found : s_tabCells)
	{
		if (found.thing != what)
			continue;
		const TabCell c = found;
		const Bool building = c.thing->isKindOf( KINDOF_STRUCTURE );
		if (button == 2 && tabPlacing())
			TheInGameUI->placeBuildAvailable( nullptr, nullptr );
		else if (button == 2 && !building)
		{
			// the last of them to come out
			const QueueCell *last = nullptr;
			for (const QueueCell &q : s_queue)
				if (q.kind == QUEUE_UNIT && ( q.thing == c.thing || c.thing->isEquivalentTo( q.thing ) ) && ( last == nullptr || q.left > last->left ))
					last = &q;
			if (last != nullptr)
			{
				const QueueCell q = *last;
				queueCancel( q );
			}
		}
		else if (button == 1)
		{
			AudioEventRTS click( "GUIClick" );
			TheAudio->addAudioEvent( &click );
			if (building)
				tabStartPlacing( c, shift && tabShift() );
			else if (gxRepeatBuildClick())
				tabRepeatSwitch( c );		// repeat production: the switch, with an empty bank too
			else if (!c.can)
				tabRefuse( c );
			else
				tabOrder( local, c, shift ? 5 : 1 );
		}
		s_tabsMs = 0;
		return TRUE;
	}
	return s_tabPage.w > 0;
}
