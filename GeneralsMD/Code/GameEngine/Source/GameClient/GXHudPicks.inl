// ---------------------------------------------------------------------------------------------------------------------
// Three parts of the player's HUD that take clicks (included once, inside GXSpectatorHud.inl's namespace; the select buttons of
// GXHudKeys.inl get their clicks here too):
//   * THE QUEUE STRIP over the radar (GameClient/GXQueueStrip.h): what the whole base makes and puts up, soonest first. A
//     click takes the camera to the building; a right click takes the newest of a run back out of its queue, paid back.
//   * PICK A KIND (GameClient/GXPickTypes.h): with units of several kinds selected the unit box shows one picture a kind
//     with its count. A click keeps only that kind, with Shift that kind leaves the selection. "PickTypes = 2", the usual
//     one, shows a small picture a unit with its health instead, in pages, as StarCraft does.
//   * THE SUPERWEAPONS at the top right (GameClient/GXWeaponPictures.h): a picture a countdown, the player's own apart from
//     the enemy's. A click on an own one takes the camera to its building.
// The ideas are Zero Hour Reforged's (olcayseygan, GPL-3.0). They send the orders a click on the bar sends and nothing
// else, so the simulation is as it was. GXHud.ini "QueueStrip = 0", "PickTypes = 0" and "WeaponPictures = 0" switch them off.
// ---------------------------------------------------------------------------------------------------------------------
enum QueueKind { QUEUE_UNIT, QUEUE_UPGRADE, QUEUE_SITE };

struct QueueCell
{
	ObjectID at;								///< the building that makes it, or the one that is being put up
	Int kind;
	const ThingTemplate *thing;
	const UpgradeTemplate *upgrade;
	Int run;									///< how many of it in a row
	ProductionID newest;				///< the last one of the run
	Int left;									///< frames until the first of the run is ready
	Real done;
	Bool still;
	Bool waits;								///< a site placed with Shift: its builder gets to it
	Rect r;										///< where it was drawn; w 0 = behind the row
};

static std::vector<QueueCell> s_queue;
static UnsignedInt s_queueMs = 0, s_queueFrame = 0, s_queueDrawnMs = 0;
static Rect s_queueTray = { 0, 0, 0, 0 };
static Int s_queueOn = -1, s_pickOn = -1;		///< -1 = not read yet for this match

struct PickKind
{
	const ThingTemplate *thing;
	Int count;
	Rect r;
};
static std::vector<PickKind> s_kinds;
static Rect s_kindBox = { 0, 0, 0, 0 };
static UnsignedInt s_kindDrawnMs = 0;

/// PickTypes = 2: a picture a unit.
struct PickUnit
{
	ObjectID id;
	const ThingTemplate *thing;
	Int order;								///< what it is, for the order in the box: tanks, aircraft, soldiers, the rest
	Real health;							///< 0 to 1
	Rect r;										///< where it was drawn; w 0 = on another page
};
static std::vector<PickUnit> s_pickUnits;		///< the selected ones, a kind together
static const char s_unitMark = 0;					///< "what" of a unit's picture under the mouse; "at" is the unit
static const char s_pageMark[40] = { 0 };	///< "what" of a page number
static Rect s_pageTab[40];
static Int s_pickPage = 0, s_pickPages = 1, s_pickCount = 0;

struct WeaponCell
{
	ObjectID at;							///< its building; INVALID_ID = not the player's own, a click does nothing
	const void *what;
	Rect r;
};
static std::vector<WeaponCell> s_weapons;
static UnsignedInt s_weaponsMs = 0;
static Int s_weaponsOn = -1;

/// What the pressed button went down on; its release acts only on the same thing.
static Int s_picksPress = 0;							///< mouse buttons (1 left, 2 right) that went down on these
static ObjectID s_pressAt = INVALID_ID;
static const void *s_pressWhat = nullptr;

static Bool tabsUnder( Int x, Int y, const void **what );		// GXBuildTabs.inl
static Bool tabsClick( const void *what, Int button, Bool shift );
static Bool tabsWheel( Int x, Int y, Real notches );
static Bool lostUnder( Int x, Int y, const void **what );		// GXRebuildLost.inl
static Bool lostClick( const void *what, Int button );

static const void *queueWhat( const QueueCell &c )
{
	return c.kind == QUEUE_UPGRADE ? (const void *)c.upgrade : (const void *)c.thing;
}

/// A new match: the templates of the last one may be gone.
static void picksNewMatch()
{
	s_queue.clear();
	s_kinds.clear();
	s_pickUnits.clear();
	s_pickPage = s_pickCount = 0;
	s_pickPages = 1;
	s_queueTray.w = s_kindBox.w = 0;
	s_weapons.clear();
	s_queueOn = s_pickOn = s_weaponsOn = -1;
	s_picksPress = 0;
	s_queueMs = 0;
}

static void queueLook( Object *obj, void *userData )
{
	std::vector<QueueCell> &out = *(std::vector<QueueCell> *)userData;
	if (obj == nullptr || obj->isEffectivelyDead() || obj->getStatusBits().test( OBJECT_STATUS_SOLD ))
		return;
	QueueCell c;
	c.at = obj->getID();
	c.kind = QUEUE_SITE;
	c.thing = nullptr;
	c.upgrade = nullptr;
	c.run = 1;
	c.newest = PRODUCTIONID_INVALID;
	c.left = 0;
	c.done = 0.0f;
	c.still = c.waits = FALSE;
	c.r = Rect{ 0, 0, 0, 0 };
	if (obj->getStatusBits().test( OBJECT_STATUS_UNDER_CONSTRUCTION ))
	{
		if (!obj->isKindOf( KINDOF_STRUCTURE ) || obj->getConstructionPercent() < 0.0f)
			return;
		c.thing = obj->getTemplate();
		c.left = GXBuildFramesLeft( obj, &c.still );
		c.waits = c.still && gxSiteWaits( obj );
		c.done = GXBuildClock::done( obj->getConstructionPercent() );
		out.push_back( c );
		return;
	}
	const ProductionUpdateInterface *pu = obj->getProductionUpdateInterface();
	const ProductionEntry *e = pu != nullptr ? pu->firstProduction() : nullptr;
	Player *owner = obj->getControllingPlayer();
	if (e == nullptr || owner == nullptr)
		return;
	const Bool still = obj->isDisabled();
	const size_t from = out.size();
	Int64 total = 0;
	for (Bool first = TRUE; e != nullptr; e = pu->nextProduction( e ), first = FALSE)
	{
		const Bool unit = e->getProductionType() == PRODUCTION_UNIT;
		const ThingTemplate *thing = unit ? e->getProductionObject() : nullptr;
		const UpgradeTemplate *upgrade = !unit && e->getProductionType() == PRODUCTION_UPGRADE ? e->getProductionUpgrade() : nullptr;
		if (thing == nullptr && upgrade == nullptr)
			continue;
		const Int frames = thing != nullptr ? thing->calcTimeToBuild( owner ) : upgrade->calcTimeToBuild( owner );
		total += first ? GXBuildClock::framesLeft( e->getPercentComplete(), frames ) : max( 0, frames );
		if (out.size() > from && thing != nullptr && out.back().kind == QUEUE_UNIT && out.back().thing == thing)
		{
			++out.back().run;
			out.back().newest = e->getProductionID();
			continue;
		}
		c.kind = unit ? QUEUE_UNIT : QUEUE_UPGRADE;
		c.thing = thing;
		c.upgrade = upgrade;
		c.run = 1;
		c.newest = e->getProductionID();
		c.left = total > 100000000 ? 100000000 : (Int)total;
		c.done = first ? GXBuildClock::done( e->getPercentComplete() ) : 0.0f;
		c.still = still;
		out.push_back( c );
	}
}

/// Ten times a second is enough for a clock that shows seconds: the walk over the player's things is not free.
static void queueGather( Player *local, UnsignedInt frame )
{
	const UnsignedInt now = timeGetTime();
	if (s_queueMs != 0 && now - s_queueMs < 100 && frame >= s_queueFrame)
		return;
	s_queueMs = now != 0 ? now : 1;
	s_queueFrame = frame;
	std::vector<QueueCell> all;
	local->iterateObjects( queueLook, &all );
	std::vector<GXQueueStrip::Order> order;
	for (size_t i = 0; i < all.size(); ++i)
	{
		const GXQueueStrip::Order o = { all[i].left, all[i].still != FALSE, (UnsignedInt)all[i].at, (Int)i, (Int)i };
		order.push_back( o );
	}
	GXQueueStrip::sort( order );
	s_queue.clear();
	for (const GXQueueStrip::Order &o : order)
		s_queue.push_back( all[o.cell] );
}

static UnicodeString queueName( const QueueCell &c )
{
	if (c.thing != nullptr)
		return c.thing->getDisplayName();
	return c.upgrade != nullptr && TheGameText != nullptr ? TheGameText->fetch( c.upgrade->getDisplayNameLabel() ) : UnicodeString::TheEmptyString;
}

static void drawQueueStrip()
{
	s_queueTray.w = 0;
	if (s_queueOn < 0)
		s_queueOn = 1;	// always on: the "QueueStrip" switch of GXHud.ini is retired (2026-12-31)
	Player *local = ThePlayerList != nullptr ? ThePlayerList->getLocalPlayer() : nullptr;
	const Rect radar = screenRect( barChild( BW_RADAR ) );
	if (s_queueOn == 0 || local == nullptr || radar.w <= S( 60 ))
		return;
	queueGather( local, TheGameLogic->getFrame() );
	if (s_queue.empty())
		return;

	const GXQueueStrip::Strip strip = GXQueueStrip::strip( radar.x, radar.w, radar.y - S( 12 ), max( 2, S( 4 ) ), (Int)s_queue.size() );
	const Rect tray = { strip.x, strip.y, strip.w, strip.h };
	fill( tray, GameMakeColor( 10, 22, 44, 226 ) );
	box( tray, steelDim() );
	std::vector<Int> runs;
	const QueueCell *hot = nullptr;
	for (size_t i = 0; i < s_queue.size(); ++i)
	{
		QueueCell &c = s_queue[i];
		runs.push_back( c.run );
		c.r.w = 0;
		if (i >= GXQueueStrip::CELLS)
			continue;
		c.r = Rect{ strip.cellX( (Int)i ), strip.cellY(), strip.cellW, strip.cellH };
		const Rect r = c.r;
		const Image *picture = c.thing != nullptr ? c.thing->getButtonImage() : c.upgrade != nullptr ? c.upgrade->getButtonImage() : nullptr;
		fill( r, navyDeep( 255 ) );
		if (picture != nullptr)
			TheDisplay->drawImage( picture, r.x, r.y, r.x + r.w, r.y + r.h );
		// what is still to come lies in the dark; the shade goes round as it is made
		if (c.done < 1.0f)
			TheDisplay->drawRemainingRectClock( r.x, r.y, r.w, r.h, (Int)(c.done * 100.0f), GameMakeColor( 0, 0, 0, 120 ) );
		const Bool over = mouseIn( r );
		if (over)
			hot = &c;
		box( r, over ? white() : c.waits ? steel() : c.still ? red() : c.kind == QUEUE_SITE ? green() : c.kind == QUEUE_UPGRADE ? amber() : accent() );

		const Int seconds = GXFactoryPicture::secondsLeft( (UnsignedInt)max( 0, c.left ), LOGICFRAMES_PER_SECOND );
		DisplayString *time = txt( "qs.time", (Int)i, 12, TRUE, seconds, [seconds]() {
			char t[6];
			GXFactoryPicture::timeText( seconds, t );
			UnicodeString u;
			u.format( L"%hs", t );
			return u;
		} );
		fill( r.x + 1, r.y + r.h - th( 12 ) - 1, tw( time ) + S( 6 ), th( 12 ), GameMakeColor( 0, 0, 0, 190 ) );
		put( time, r.x + 1 + S( 3 ), r.y + r.h - th( 12 ) - 1, c.still && !c.waits ? red() : white() );
		if (c.run > 1)
		{
			const Int run = c.run;
			DisplayString *many = txt( "qs.run", (Int)i, 13, TRUE, run, [run]() {
				UnicodeString u;
				u.format( L"x%d", run );
				return u;
			} );
			fill( r.x + r.w - 1 - tw( many ) - S( 6 ), r.y + 1, tw( many ) + S( 6 ), th( 13 ), GameMakeColor( 0, 0, 0, 190 ) );
			putR( many, r.x + r.w - 1 - S( 3 ), r.y + 1, amber() );
		}
	}
	const Int more = GXQueueStrip::hidden( runs );
	Rect whole = tray;
	if (more > 0)
	{
		DisplayString *tag = txt( "qs.more", 0, 13, TRUE, more, [more]() {
			UnicodeString u;
			u.format( L"+%d more", more );
			return u;
		} );
		const Rect t = { tray.x + tray.w - tw( tag ) - S( 14 ), tray.y - th( 13 ) - S( 3 ), tw( tag ) + S( 14 ), th( 13 ) + S( 4 ) };
		fill( t, GameMakeColor( 10, 22, 44, 226 ) );
		box( t, steelDim() );
		putC( tag, t.x + t.w / 2, t.y + S( 2 ), white() );
		whole.y = t.y;
	}
	if (hot != nullptr)
	{
		// the name, and what a click does, over the strip
		const QueueCell c = *hot;
		DisplayString *name = txt( "qs.name", 0, 14, TRUE, (long long)(intptr_t)queueWhat( c ), [c]() { return queueName( c ); } );
		DisplayString *how = c.kind == QUEUE_SITE
			? (c.waits ? fixed( "qs.howwaits", 11, FALSE, L"Its builder comes here later   |   Click: go there" )
				: c.still ? fixed( "qs.howstill", 11, FALSE, L"No builder works on it   |   Click: go there" ) : fixed( "qs.howsite", 11, FALSE, L"Click: go there" ))
			: c.still ? fixed( "qs.howoff", 11, FALSE, L"The building is switched off   |   Click: go there   |   Right click: cancel" )
			: fixed( "qs.how", 11, FALSE, L"Click: go there   |   Right click: cancel the newest" );
		const Int pad = S( 8 );
		Rect tip;
		tip.w = max( tw( name ), tw( how ) ) + 2 * pad;
		tip.h = th( 14 ) + th( 11 ) + S( 3 ) + 2 * S( 5 );
		tip.x = tray.x;
		tip.y = whole.y - tip.h - S( 5 );
		fill( tip, GameMakeColor( 10, 22, 44, 240 ) );
		box( tip, steel() );
		put( name, tip.x + pad, tip.y + S( 5 ), white() );
		put( how, tip.x + pad, tip.y + S( 5 ) + th( 14 ) + S( 3 ), label() );
	}
	s_queueTray = tray;
	s_queueDrawnMs = timeGetTime();
}

/// The kind a selected unit counts as. The people of an angry mob count as the mob.
static const ThingTemplate *kindOf( const Object *obj )
{
	if (obj == nullptr)
		return nullptr;
	if (obj->isKindOf( KINDOF_IGNORED_IN_GUI ))
	{
		const Object *mob = TheGameLogic->findObjectByID( obj->getProducerID() );
		if (mob != nullptr)
			return mob->getTemplate();
	}
	return obj->getTemplate();
}

/// The unit a selected one counts as: the people of an angry mob are the mob.
static ObjectID unitOf( const Object *obj )
{
	return obj->isKindOf( KINDOF_IGNORED_IN_GUI ) && TheGameLogic->findObjectByID( obj->getProducerID() ) != nullptr ? obj->getProducerID() : obj->getID();
}

/// The box with a picture a unit: page numbers at the left when there is more than one page, two lines of text at the foot.
static void drawPickUnits( const Rect &in, Int kinds )
{
	std::sort( s_pickUnits.begin(), s_pickUnits.end(), []( const PickUnit &a, const PickUnit &b )
	{
		if (a.order != b.order)
			return a.order < b.order;
		if (a.thing != b.thing)
			return a.thing->getTemplateID() < b.thing->getTemplateID();
		return a.id < b.id;
	} );
	const Int count = (Int)s_pickUnits.size(), gap = max( 1, S( 2 ) );
	const Int foot = th( 13 ) + th( 11 ) + S( 5 );
	const GXPickTypes::Units g = GXPickTypes::units( count, in.x, in.y, in.w, in.h - foot, gap, S( 22 ), S( 30 ) );
	s_pickPages = min( g.pages, (Int)ARRAY_SIZE( s_pageTab ) );
	s_pickPage = GXPickTypes::pageOf( s_pickPage, s_pickPages );
	for (Int i = 0; i < (Int)ARRAY_SIZE( s_pageTab ); ++i)
		s_pageTab[i].w = 0;
	for (Int i = 0; g.tabW > 0 && i < s_pickPages; ++i)
	{
		const GXPickTypes::Place p = g.tab( i );
		const Rect r = s_pageTab[i] = Rect{ p.x, p.y, p.w, p.h };
		const Bool open = i == s_pickPage, over = mouseIn( r );
		fill( r, open ? GameMakeColor( 40, 78, 140, 255 ) : GameMakeColor( 14, 30, 58, 255 ) );
		box( r, open || over ? white() : steelDim() );
		if (r.h >= th( 13 ))
			putC( number( "pu.page", i, 13, TRUE, i + 1 ), r.x + r.w / 2, r.y + (r.h - th( 13 )) / 2, open ? white() : label() );
	}

	const Bool ctrl = TheKeyboard != nullptr && TheKeyboard->isCtrl(), shift = TheKeyboard != nullptr && TheKeyboard->isShift();
	const Int first = s_pickPage * g.perPage(), last = min( count, first + g.perPage() );
	const PickUnit *hot = nullptr;
	for (Int i = first; i < last; ++i)
	{
		const GXPickTypes::Place p = g.cell( i - first );
		s_pickUnits[i].r = Rect{ p.x, p.y, p.w, p.h };
		if (mouseIn( s_pickUnits[i].r ))
			hot = &s_pickUnits[i];
	}
	const Int bar = max( 3, S( 4 ) );
	for (Int i = first; i < last; ++i)
	{
		const PickUnit &u = s_pickUnits[i];
		const Rect r = u.r;
		const Image *picture = u.thing->getButtonImage() != nullptr ? u.thing->getButtonImage() : u.thing->getSelectedPortraitImage();
		fill( r, GameMakeColor( 20, 34, 60, 255 ) );
		if (picture != nullptr)
			TheDisplay->drawImage( picture, r.x, r.y, r.x + r.w, r.y + r.h );
		// what a click now is about: this one, or with Ctrl all of its kind
		const Bool meant = hot != nullptr && (ctrl ? hot->thing == u.thing : hot == &u);
		if (meant)
			fill( r, shift ? GameMakeColor( 220, 50, 40, 90 ) : GameMakeColor( 120, 180, 255, 55 ) );
		const Color health = u.health > 0.6f ? green() : u.health > 0.3f ? amber() : red();
		fill( r.x + 1, r.y + r.h - bar - 1, r.w - 2, bar, GameMakeColor( 0, 0, 0, 210 ) );
		fill( r.x + 1, r.y + r.h - bar, max( 1, (Int)((r.w - 2) * u.health) ), bar - 1, health );
		// the first of a kind says how many there are
		if (i == 0 || i == first || s_pickUnits[i - 1].thing != u.thing)
		{
			Int many = 0;
			for (const PickUnit &o : s_pickUnits)
				many += o.thing == u.thing ? 1 : 0;
			if (many > 1)
			{
				DisplayString *text = number( "pu.many", i - first, 13, TRUE, many );
				fill( r.x, r.y, tw( text ) + S( 6 ), th( 13 ), GameMakeColor( 0, 0, 0, 200 ) );
				put( text, r.x + S( 3 ), r.y, amber() );
			}
		}
		box( r, meant ? (shift ? red() : white()) : steelDim() );
	}

	DisplayString *line, *how;
	const Int room = in.w - S( 8 );
	if (hot != nullptr)
	{
		const ThingTemplate *thing = hot->thing;
		line = txt( "pu.name", 0, 13, TRUE, (long long)(intptr_t)thing, [thing, room]() { return ellipsize( thing->getDisplayName(), 13, TRUE, room, nullptr ); } );
		how = ctrl && shift ? fixed( "pu.dropkind", 11, FALSE, L"Click: all of this kind out" )
			: ctrl ? fixed( "pu.onlykind", 11, FALSE, L"Click: only this kind" )
			: shift ? fixed( "pu.dropthis", 11, FALSE, L"Click: this one out" )
			: fixed( "pu.how", 11, FALSE, L"Click: only this one   |   Ctrl: its kind   |   Shift: out" );
	}
	else
	{
		line = txt( "pu.all", 0, 13, TRUE, (long long)count * 1000 + kinds, [count, kinds]() {
			UnicodeString u;
			u.format( L"%d units, %d kinds", count, kinds );
			return u;
		} );
		how = g.pages > 1 ? fixed( "pu.wheel", 11, FALSE, L"Mouse wheel: next page" ) : nullptr;
	}
	put( line, in.x + S( 4 ), in.y + in.h - foot + S( 3 ), white() );
	if (how != nullptr)
		put( how, in.x + S( 4 ), in.y + in.h - th( 11 ) - S( 1 ), label() );
}

static void drawPickKinds()
{
	s_kindBox.w = 0;
	if (s_pickOn < 0)
		s_pickOn = clamp( 0, gxHudSetting( "PickTypes", 2 ), 2 );
	s_kinds.clear();
	s_pickUnits.clear();
	if (s_pickOn == 0 || TheInGameUI->getSelectCount() < 2)
	{
		s_pickPage = s_pickCount = 0;
		return;
	}
	const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
	for (DrawableListCIt it = selected->begin(); it != selected->end(); ++it)
	{
		const Object *obj = *it != nullptr ? (*it)->getObject() : nullptr;
		if (obj == nullptr || obj->isKindOf( KINDOF_IGNORED_IN_GUI ))
			continue;
		if (!obj->isLocallyControlled())
		{
			s_kinds.clear();
			s_pickUnits.clear();
			return;
		}
		const ThingTemplate *thing = obj->getTemplate();
		size_t k = 0;
		while (k < s_kinds.size() && s_kinds[k].thing != thing && !s_kinds[k].thing->isEquivalentTo( thing ))
			++k;
		if (k == s_kinds.size())
			s_kinds.push_back( PickKind{ thing, 0, Rect{ 0, 0, 0, 0 } } );
		++s_kinds[k].count;
		if (s_pickOn == 2)
		{
			const BodyModuleInterface *body = obj->getBodyModule();
			const Real most = body != nullptr ? body->getMaxHealth() : 0.0f;
			PickUnit u;
			u.id = obj->getID();
			u.thing = s_kinds[k].thing;		// two looks of one unit are one kind
			u.order = obj->isKindOf( KINDOF_AIRCRAFT ) ? 1 : obj->isKindOf( KINDOF_VEHICLE ) ? 0 : obj->isKindOf( KINDOF_INFANTRY ) ? 2 : 3;
			u.health = most > 0.0f ? clamp( 0.0f, body->getHealth() / most, 1.0f ) : 1.0f;
			u.r = Rect{ 0, 0, 0, 0 };
			s_pickUnits.push_back( u );
		}
	}
	const Rect hud = screenRect( barChild( BW_RIGHTHUD ) );
	if (s_kinds.size() < 2 || hud.w <= S( 40 ) || hud.h <= S( 40 ))
	{
		s_kinds.clear();
		s_pickUnits.clear();
		s_pickPage = s_pickCount = 0;
		return;
	}
	// more than there were: another selection, from its first page
	const Int all = s_pickOn == 2 ? (Int)s_pickUnits.size() : (Int)s_kinds.size();
	if (all > s_pickCount)
		s_pickPage = 0;
	s_pickCount = all;
	const Rect in = hud;		// all of it: the first unit's portrait and upgrades lie under this
	fill( in, navyDeep( 255 ) );
	const Int kinds = (Int)s_kinds.size();
	if (s_pickOn == 2)
	{
		drawPickUnits( in, kinds );
		s_kindBox = in;
		s_kindDrawnMs = timeGetTime();
		return;
	}
	const Int shown = GXPickTypes::kindsPerPage( kinds );
	s_pickPages = GXPickTypes::pages( kinds, shown );
	s_pickPage = GXPickTypes::pageOf( s_pickPage, s_pickPages );
	const Int first = s_pickPage * shown;
	const GXPickTypes::Grid g = GXPickTypes::grid( kinds );
	const Int px = g.cols == 3 ? 11 : 13;
	s_pageTab[0].w = 0;
	for (Int i = 0; i < min( kinds, (Int)GXPickTypes::MOST ); ++i)
	{
		const GXPickTypes::Place p = GXPickTypes::place( g, i, in.x, in.y, in.w, in.h, max( 1, S( 2 ) ) );
		const Rect r = { p.x, p.y, p.w, p.h };
		if (i >= shown)
		{
			// the last place turns the page
			const Int page = s_pickPage + 1, pages = s_pickPages;
			s_pageTab[0] = r;
			fill( r, mouseIn( r ) ? GameMakeColor( 40, 78, 140, 255 ) : GameMakeColor( 14, 30, 58, 255 ) );
			box( r, mouseIn( r ) ? white() : steelDim() );
			putC( txt( "pk.more", 0, 18, TRUE, page * 1000 + pages, [page, pages]() {
				UnicodeString u;
				u.format( L"%d / %d", page, pages );
				return u;
			} ), r.x + r.w / 2, r.y + r.h / 2 - th( 18 ), white() );
			putC( fixed( "pk.next", 11, FALSE, L"Next page" ), r.x + r.w / 2, r.y + r.h / 2 + S( 2 ), label() );
			break;
		}
		if (first + i >= kinds)
			continue;
		PickKind &k = s_kinds[first + i];
		k.r = r;
		// the button picture keeps its 5 to 4 in the narrow places, the portrait fills the wide ones
		const Image *picture = g.cols < 3 && k.thing->getSelectedPortraitImage() != nullptr ? k.thing->getSelectedPortraitImage() : k.thing->getButtonImage();
		if (picture == nullptr)
			picture = k.thing->getSelectedPortraitImage();
		if (picture != nullptr)
			TheDisplay->drawImage( picture, r.x, r.y, r.x + r.w, r.y + r.h );
		const Bool over = mouseIn( r );
		const Bool drop = over && TheKeyboard != nullptr && TheKeyboard->isShift();
		if (over)
			fill( r, drop ? GameMakeColor( 220, 50, 40, 70 ) : GameMakeColor( 120, 180, 255, 45 ) );

		const ThingTemplate *thing = k.thing;
		const Int room = r.w - S( 6 );
		DisplayString *name = txt( "pk.name", i, px, TRUE, (long long)(intptr_t)thing * 4 + (g.cols == 3 ? 1 : 0),
			[thing, px, room]() { return ellipsize( thing->getDisplayName(), px, TRUE, room, nullptr ); } );
		fill( r.x, r.y + r.h - th( px ) - S( 2 ), r.w, th( px ) + S( 2 ), GameMakeColor( 0, 0, 0, 170 ) );
		putC( name, r.x + r.w / 2, r.y + r.h - th( px ) - S( 1 ), white() );
		DisplayString *count = number( "pk.count", i, 16, TRUE, k.count );
		fill( r.x, r.y, tw( count ) + S( 10 ), th( 16 ) + S( 1 ), GameMakeColor( 0, 0, 0, 190 ) );
		put( count, r.x + S( 5 ), r.y, amber() );
		box( r, drop ? red() : over ? white() : steelDim() );
	}
	s_kindBox = in;
	s_kindDrawnMs = timeGetTime();
}

/// The picture of the button that fires `power`: the building's own button first, then any that has one (a General's power is
/// on no building's bar), then the building.
static const Image *weaponPicture( const Object *obj, const SpecialPowerTemplate *power )
{
	const CommandSet *set = TheControlBar != nullptr ? TheControlBar->findCommandSet( obj->getCommandSetString() ) : nullptr;
	for (Int i = 0; set != nullptr && i < MAX_COMMANDS_PER_SET; ++i)
	{
		const CommandButton *b = set->getCommandButton( i );
		if (b != nullptr && b->getSpecialPowerTemplate() == power && b->getButtonImage() != nullptr)
			return b->getButtonImage();
	}
	for (const CommandButton *b = TheControlBar != nullptr ? TheControlBar->getCommandButtons() : nullptr; b != nullptr; b = b->getNext())
		if (b->getSpecialPowerTemplate() == power && b->getButtonImage() != nullptr)
			return b->getButtonImage();
	return obj->getTemplate()->getButtonImage();
}

/// The superweapon countdowns InGameUI::postDraw gathered, as pictures. FALSE = not here: they are drawn as text.
static Bool drawWeapons( const std::vector<GxSwTime> &times, const std::vector<GxSwRow> &rows, Int right, Int top )
{
	s_weapons.clear();
	if (s_weaponsOn < 0)
		s_weaponsOn = 1;	// always on: the "WeaponPictures" switch of GXHud.ini is retired (2026-12-31)
	GameWindow *bar = barWindow();
	if (s_weaponsOn == 0 || s_mode != MODE_PLAYER || bar == nullptr)
		return FALSE;

	std::vector<const GxSwTime *> group[GXWeaponPictures::GROUPS];
	for (const GxSwRow &row : rows)
		for (Int k = row.first; k < row.first + row.count; ++k)
			if (row.group >= 0 && row.group < GXWeaponPictures::GROUPS)
				group[row.group].push_back( &times[k] );

	const Int cw = S( 58 ), ch = S( 46 ), gap = max( 3, S( 5 ) ), headH = th( 11 ) + S( 2 );
	Int tall = 0;
	for (const std::vector<const GxSwTime *> &g : group)
		if (!g.empty())
			tall += headH + GXWeaponPictures::height( (Int)g.size(), ch, gap ) + S( 7 );
	// a column of powers at the edge (PowersGrid = 0, or a very tall block): beside it
	Int tray[4];
	if (gxSwShortcutTrayRect( tray ) && tray[1] < top + tall && tray[3] > top && tray[0] < right)
		right = tray[0] - S( 10 );

	static const wchar_t *const heads[GXWeaponPictures::GROUPS] = { L"YOURS", L"ALLIES", L"ENEMIES" };
	static const char *const headIds[GXWeaponPictures::GROUPS] = { "sw.own", "sw.ally", "sw.enemy" };
	const Color headColors[GXWeaponPictures::GROUPS] = { green(), accent(), red() };
	const GxSwTime *hot = nullptr;
	Int y = top, serial = 0;
	for (Int gi = 0; gi < GXWeaponPictures::GROUPS; ++gi)
	{
		std::vector<const GxSwTime *> &g = group[gi];
		if (g.empty())
			continue;
		std::stable_sort( g.begin(), g.end(), []( const GxSwTime *a, const GxSwTime *b ) { return gxSwSooner( *a, *b ); } );
		const Int n = (Int)g.size(), shown = GXWeaponPictures::shown( n );
		DisplayString *head = fixed( headIds[gi], 11, TRUE, heads[gi] );
		fill( right - tw( head ) - S( 10 ), y, tw( head ) + S( 10 ), th( 11 ) + S( 1 ), GameMakeColor( 10, 22, 44, 200 ) );
		putR( head, right - S( 5 ), y, headColors[gi] );
		gxSwDrawnAdd( right - tw( head ) - S( 10 ), y, right, y + headH );
		y += headH;
		for (Int i = 0; i < GXWeaponPictures::places( n ); ++i, ++serial)
		{
			const Rect r = { GXWeaponPictures::cellX( n, i, right, cw, gap ), GXWeaponPictures::cellY( i, y, ch, gap ), cw, ch };
			fill( r, navyDeep( 235 ) );
			gxSwDrawnAdd( r.x, r.y, r.x + r.w, r.y + r.h );
			if (i >= shown)
			{
				const Int more = n - shown;
				putC( txt( "sw.more", gi, 16, TRUE, more, [more]() {
					UnicodeString u;
					u.format( L"+%d", more );
					return u;
				} ), r.x + r.w / 2, r.y + (r.h - th( 16 )) / 2, label() );
				box( r, steelDim() );
				continue;
			}
			const GxSwTime &t = *g[i];
			const Object *obj = TheGameLogic->findObjectByID( t.info->m_id );
			const SpecialPowerTemplate *power = t.info->getSpecialPowerTemplate();
			const SpecialPowerModuleInterface *module = obj != nullptr ? obj->getSpecialPowerModule( power ) : nullptr;
			if (module == nullptr)
				continue;
			const Player *owner = obj->getControllingPlayer();
			const Color colour = owner != nullptr ? brightenForText( owner->getPlayerColor() ) : steel();
			const Image *picture = weaponPicture( obj, power );
			if (picture != nullptr)
				TheDisplay->drawImage( picture, r.x, r.y, r.x + r.w, r.y + r.h );
			const Bool off = !t.ready && obj->isDisabled();
			if (!t.ready)
				TheDisplay->drawRemainingRectClock( r.x, r.y, r.w, r.h, (Int)(clamp( 0.0f, module->getPercentReady(), 1.0f ) * 100.0f), GameMakeColor( 0, 0, 0, 130 ) );

			// the time, or READY across the foot: green for a friend's, a red that breathes for an enemy's
			const Int footH = th( 12 ) + S( 1 );
			if (t.ready)
			{
				const Real k = 0.5f + 0.5f * cosf( (Real)(timeGetTime() % 1200u) * (6.2831853f / 1200.0f) );
				fill( r.x, r.y + r.h - footH, r.w, footH, gi == 2 ? GameMakeColor( 170, 24, 20, 150 + (Int)(90.0f * k) ) : GameMakeColor( 8, 60, 24, 215 ) );
				putC( fixed( "sw.ready", 12, TRUE, L"READY" ), r.x + r.w / 2, r.y + r.h - footH, gi == 2 ? white() : green() );
			}
			else
			{
				const Int secs = t.secs;
				DisplayString *time = off ? fixed( "sw.off", 12, TRUE, L"OFF" ) : txt( "sw.time", serial, 12, TRUE, secs, [secs]() {
					UnicodeString u;
					u.format( L"%d:%2.2d", secs / 60, secs % 60 );
					return u;
				} );
				fill( r.x, r.y + r.h - footH, tw( time ) + S( 8 ), footH, GameMakeColor( 0, 0, 0, 200 ) );
				put( time, r.x + S( 4 ), r.y + r.h - footH, off ? red() : white() );
			}
			if (t.launchers > 1)
			{
				const Int many = t.launchers;
				DisplayString *count = txt( "sw.many", serial, 13, TRUE, many, [many]() {
					UnicodeString u;
					u.format( L"x%d", many );
					return u;
				} );
				fill( r.x + r.w - tw( count ) - S( 7 ), r.y, tw( count ) + S( 7 ), th( 13 ), GameMakeColor( 0, 0, 0, 200 ) );
				putR( count, r.x + r.w - S( 4 ), r.y, amber() );
			}
			const Bool over = mouseIn( r );
			if (over)
				hot = &t;
			const Color edgeColor = over && gi == 0 ? white() : colour;
			box( r, edgeColor );
			box( Rect{ r.x - 1, r.y - 1, r.w + 2, r.h + 2 }, edgeColor );
			s_weapons.push_back( WeaponCell{ gi == 0 ? t.info->m_id : INVALID_ID, gi == 0 ? (const void *)power : nullptr, r } );
		}
		y += GXWeaponPictures::height( n, ch, gap ) + S( 7 );
	}
	s_weaponsMs = timeGetTime();

	const Object *obj = hot != nullptr ? TheGameLogic->findObjectByID( hot->info->m_id ) : nullptr;
	Player *owner = obj != nullptr ? obj->getControllingPlayer() : nullptr;
	if (owner != nullptr)
	{
		// what it is and whose, under the pictures
		const ThingTemplate *thing = obj->getTemplate();
		DisplayString *name = txt( "sw.name", 0, 14, TRUE, (long long)(intptr_t)thing, [thing]() { return thing->getDisplayName(); } );
		DisplayString *whose = txt( "sw.whose", 0, 11, FALSE, owner->getPlayerIndex(), [owner]() { return owner->getPlayerDisplayName(); } );
		DisplayString *how = owner->isLocalPlayer() ? fixed( "sw.how", 11, FALSE, L"Click: go there" ) : whose;
		const Int pad = S( 8 );
		Rect tip;
		tip.w = max( tw( name ), tw( how ) ) + 2 * pad;
		tip.h = th( 14 ) + th( 11 ) + S( 3 ) + 2 * S( 5 );
		tip.x = right - tip.w;
		tip.y = y;
		fill( tip, GameMakeColor( 10, 22, 44, 240 ) );
		box( tip, steel() );
		put( name, tip.x + pad, tip.y + S( 5 ), white() );
		put( how, tip.x + pad, tip.y + S( 5 ) + th( 14 ) + S( 3 ), owner->isLocalPlayer() ? label() : brightenForText( owner->getPlayerColor() ) );
	}
	return TRUE;
}

/// Takes the newest of a run back out of its building's queue. The order works on the one selected building, so the building
/// is selected for it and what was selected comes back after it, all in one go: the same orders the player's own clicks send.
static void queueCancel( const QueueCell &c )
{
	Object *obj = TheGameLogic->findObjectByID( c.at );
	if (obj == nullptr || !obj->isLocallyControlled() || c.kind == QUEUE_SITE)
		return;
	const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
	std::vector<ObjectID> was;
	for (DrawableListCIt it = selected->begin(); it != selected->end(); ++it)
		if (*it != nullptr && (*it)->getObject() != nullptr)
			was.push_back( (*it)->getObject()->getID() );
	const Bool alone = was.size() == 1 && was[0] == c.at;
	if (!alone)
	{
		GameMessage *pick = TheMessageStream->appendMessage( GameMessage::MSG_CREATE_SELECTED_GROUP_NO_SOUND );
		pick->appendBooleanArgument( TRUE );
		pick->appendObjectIDArgument( c.at );
	}
	if (c.kind == QUEUE_UPGRADE)
		TheMessageStream->appendMessage( GameMessage::MSG_CANCEL_UPGRADE )->appendIntegerArgument( (Int)c.upgrade->getWireId() );
	else
		TheMessageStream->appendMessage( GameMessage::MSG_CANCEL_UNIT_CREATE )->appendIntegerArgument( c.newest );
	if (!alone)
	{
		if (was.empty())
			TheMessageStream->appendMessage( GameMessage::MSG_DESTROY_SELECTED_GROUP );
		else
		{
			GameMessage *back = TheMessageStream->appendMessage( GameMessage::MSG_CREATE_SELECTED_GROUP_NO_SOUND );
			back->appendBooleanArgument( TRUE );
			for (ObjectID id : was)
				back->appendObjectIDArgument( id );
		}
	}
	s_queueMs = 0;
	GXRecorder::note( "queue.cancel", "at=%u kind=%d", (unsigned)c.at, c.kind );
}

/// A click on a kind: the rest leaves, or with Shift that kind leaves, as Shift and a click on the unit itself does.
static void pickKind( const ThingTemplate *kind, Bool shift )
{
	const DrawableList selected = *TheInGameUI->getAllSelectedDrawables();		// a copy: deselectDrawable changes the list
	GameMessage *remove = nullptr;
	Int gone = 0;
	for (DrawableListCIt it = selected.begin(); it != selected.end(); ++it)
	{
		Drawable *draw = *it;
		const Object *obj = draw != nullptr ? draw->getObject() : nullptr;
		const ThingTemplate *thing = kindOf( obj );
		if (thing == nullptr || !GXPickTypes::leaves( thing == kind || kind->isEquivalentTo( thing ), shift != FALSE ))
			continue;
		if (remove == nullptr)
			remove = TheMessageStream->appendMessage( GameMessage::MSG_REMOVE_FROM_SELECTED_GROUP );
		remove->appendObjectIDArgument( obj->getID() );
		TheInGameUI->deselectDrawable( draw );
		++gone;
	}
	GXRecorder::note( "pick.kind", "%s shift=%d gone=%d", kind->getName().str(), shift ? 1 : 0, gone );
}

/// A click on a unit's picture: only this one stays, with Ctrl its kind; Shift takes it, or its kind, out.
static void pickUnit( ObjectID id, Bool ctrl, Bool shift )
{
	const Object *meant = TheGameLogic->findObjectByID( id );
	const ThingTemplate *kind = kindOf( meant );
	if (kind == nullptr)
		return;
	const GXPickTypes::Click how = GXPickTypes::click( ctrl != FALSE, shift != FALSE );
	const DrawableList selected = *TheInGameUI->getAllSelectedDrawables();		// a copy: deselectDrawable changes the list
	GameMessage *remove = nullptr;
	Int gone = 0;
	for (DrawableListCIt it = selected.begin(); it != selected.end(); ++it)
	{
		Drawable *draw = *it;
		const Object *obj = draw != nullptr ? draw->getObject() : nullptr;
		const ThingTemplate *thing = kindOf( obj );
		if (thing == nullptr || !GXPickTypes::goes( how, unitOf( obj ) == id, thing == kind || kind->isEquivalentTo( thing ) ))
			continue;
		if (remove == nullptr)
			remove = TheMessageStream->appendMessage( GameMessage::MSG_REMOVE_FROM_SELECTED_GROUP );
		remove->appendObjectIDArgument( obj->getID() );
		TheInGameUI->deselectDrawable( draw );
		++gone;
	}
	GXRecorder::note( "pick.unit", "%s how=%d gone=%d", kind->getName().str(), (Int)how, gone );
}

/// The left button came up on something of the unit box.
static void pickClick( ObjectID unit, const void *what )
{
	const Bool ctrl = TheKeyboard != nullptr && TheKeyboard->isCtrl(), shift = TheKeyboard != nullptr && TheKeyboard->isShift();
	if (what == &s_unitMark)
	{
		pickUnit( unit, ctrl, shift );
		return;
	}
	for (Int i = 0; i < (Int)ARRAY_SIZE( s_pageMark ); ++i)
		if (what == &s_pageMark[i])
		{
			s_pickPage = s_pickOn == 2 ? i : GXPickTypes::nextPage( s_pickPage, s_pickPages );
			return;
		}
	pickKind( (const ThingTemplate *)what, shift );
}

/// The wheel over the unit box turns its pages; with one page it does nothing, but it is not the camera's either.
static Bool pickWheel( Int x, Int y, Real notches )
{
	if (!s_inputLive || s_mode != MODE_PLAYER || modalUp() || s_kindBox.w <= 0 || timeGetTime() - s_kindDrawnMs >= 300 || !s_kindBox.contains( x, y ))
		return FALSE;
	static Real rest = 0.0f;		// a touchpad's fractions wait until they make a notch
	rest += notches;
	const Int steps = (Int)rest;
	rest -= (Real)steps;
	s_pickPage = GXPickTypes::pageOf( s_pickPage - steps, s_pickPages );
	return TRUE;
}

/// What lies under the mouse: a picture of the strip (*cell, *at, *what), an own superweapon (*at, *what), a unit
/// of the unit box (*at, *what the mark), a kind, a page or a select button (*what), or nothing on a tray.
static Bool picksUnder( Int x, Int y, ObjectID *at, const void **what, const QueueCell **cell )
{
	*at = INVALID_ID;
	*what = nullptr;
	*cell = nullptr;
	if (!s_inputLive || s_mode != MODE_PLAYER || modalUp())
		return FALSE;
	if (tabsUnder( x, y, what ))
		return TRUE;
	const UnsignedInt now = timeGetTime();
	if (s_kindBox.w > 0 && now - s_kindDrawnMs < 300 && s_kindBox.contains( x, y ))
	{
		for (Int i = 0; i < (Int)ARRAY_SIZE( s_pageTab ) && i < s_pickPages; ++i)
			if (s_pickPages > 1 && s_pageTab[i].w > 0 && s_pageTab[i].contains( x, y ))
				*what = &s_pageMark[i];
		if (s_pickOn == 2)
		{
			for (const PickUnit &u : s_pickUnits)
				if (u.r.w > 0 && u.r.contains( x, y ))
				{
					*at = u.id;
					*what = &s_unitMark;
				}
			return TRUE;
		}
		for (const PickKind &k : s_kinds)
			if (k.r.w > 0 && k.r.contains( x, y ))
				*what = k.thing;
		return TRUE;
	}
	if (now - s_keysDrawnMs < 300)
	{
		// the "!" stands on the bar whether the column is there or not
		for (const SelectKey &k : s_keys)
			if (k.r.w > 0 && k.r.contains( x, y ))
			{
				*what = &k;
				return TRUE;
			}
		if (s_keyPanel.w > 0 && s_keyPanel.contains( x, y ))
			return TRUE;
	}
	if (now - s_weaponsMs < 300)
		for (const WeaponCell &w : s_weapons)
			if (w.r.contains( x, y ))
			{
				*at = w.at;
				*what = w.what;
				return TRUE;
			}
	if (s_queueTray.w > 0 && now - s_queueDrawnMs < 300 && s_queueTray.contains( x, y ))
	{
		for (const QueueCell &c : s_queue)
			if (c.r.w > 0 && c.r.contains( x, y ))
			{
				*at = c.at;
				*what = queueWhat( c );
				*cell = &c;
			}
		return TRUE;
	}
	return lostUnder( x, y, what );
}

/// The mouse is on one of these: the battlefield behind it says nothing (its text would lie over the pictures).
static void picksHush()
{
	const MouseIO *m = TheMouse != nullptr ? TheMouse->getMouseStatus() : nullptr;
	ObjectID at;
	const void *what;
	const QueueCell *cell;
	if (m != nullptr && picksUnder( m->pos.x, m->pos.y, &at, &what, &cell ))
		TheMouse->setCursorTooltip( UnicodeString::TheEmptyString );
}

/// The mouse on the strip and on the kinds. It is asked in BoardGate, ahead of the game's own windows: the unit box is one.
/// A button that goes down here is ours until it comes up. TRUE = the message is ours and goes no further.
static Bool picksMouse( const GameMessage *msg )
{
	const GameMessage::Type t = msg->getType();
	const Bool leftDown = t == GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_DOWN || t == GameMessage::MSG_RAW_MOUSE_LEFT_DOUBLE_CLICK;
	const Bool rightDown = t == GameMessage::MSG_RAW_MOUSE_RIGHT_BUTTON_DOWN || t == GameMessage::MSG_RAW_MOUSE_RIGHT_DOUBLE_CLICK;
	const Bool leftUp = t == GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_UP, rightUp = t == GameMessage::MSG_RAW_MOUSE_RIGHT_BUTTON_UP;
	if (t == GameMessage::MSG_RAW_MOUSE_LEFT_DRAG)
		return (s_picksPress & 1) != 0;
	if (t == GameMessage::MSG_RAW_MOUSE_RIGHT_DRAG)
		return (s_picksPress & 2) != 0;
	if (t == GameMessage::MSG_RAW_MOUSE_WHEEL)
	{
		const ICoord2D spot = msg->getArgument( 0 )->pixel;
		return tabsWheel( spot.x, spot.y, msg->getArgument( 1 )->real ) || pickWheel( spot.x, spot.y, msg->getArgument( 1 )->real );
	}
	if (!leftDown && !rightDown && !leftUp && !rightUp)
		return FALSE;
	const ICoord2D at = msg->getArgument( 0 )->pixel;
	const Int button = leftDown || leftUp ? 1 : 2;
	ObjectID building = INVALID_ID;
	const void *what = nullptr;
	const QueueCell *cell = nullptr;
	const Bool inside = picksUnder( at.x, at.y, &building, &what, &cell );
	if (leftDown || rightDown)
	{
		s_picksPress &= ~button;
		if (!inside)
			return FALSE;
		s_picksPress |= button;
		s_pressAt = building;
		s_pressWhat = what;
		return TRUE;
	}
	if ((s_picksPress & button) == 0)
		return FALSE;
	s_picksPress &= ~button;
	if (!inside || what == nullptr || what != s_pressWhat || building != s_pressAt)
		return TRUE;
	const void *tab = nullptr;
	if (s_kindBox.w > 0 && s_kindBox.contains( at.x, at.y ) && !tabsUnder( at.x, at.y, &tab ))
	{
		// ahead of the build tabs: an open one takes every click that is left
		if (button == 1)
			pickClick( building, what );
		return TRUE;
	}
	if (lostClick( what, button ))
		return TRUE;
	if (cell == nullptr && building == INVALID_ID && tabsClick( what, button, TheKeyboard != nullptr && TheKeyboard->isShift() ))
		return TRUE;
	const Int key = keyOf( what );
	if (key >= 0)
	{
		keyClick( key, button, TheKeyboard != nullptr && TheKeyboard->isShift() );
		return TRUE;
	}
	if (cell == nullptr && building == INVALID_ID)
		return TRUE;
	if (button == 2)
	{
		if (cell != nullptr)
		{
			const QueueCell c = *cell;
			queueCancel( c );
		}
		return TRUE;
	}
	const Object *obj = TheGameLogic->findObjectByID( building );
	if (obj != nullptr && TheTacticalView != nullptr)
	{
		TheTacticalView->lookAt( obj->getPosition() );
		GXRecorder::note( "queue.look", "at=%u", (unsigned)building );
	}
	return TRUE;
}
