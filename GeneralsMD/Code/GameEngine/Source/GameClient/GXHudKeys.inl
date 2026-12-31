// ---------------------------------------------------------------------------------------------------------------------
// The select buttons right of the command grid and the "!" in the column left of it (GameClient/GXSelectKeys.h; included once,
// inside GXSpectatorHud.inl's namespace, ahead of GXHudPicks.inl, which hands them their clicks):
//   * WHOLE ARMY: the game's own select-all key: what is on the screen, again the whole map. A right click: the whole map.
//   * SOLDIERS, VEHICLES, AIRCRAFT: a click selects the next one without an order and goes there, with Shift all of those, a
//     right click everyone of that kind (the screen first, then the map). A gold number says how many wait.
//   * "!": the game's own jump to the last alert, again soon after the one before.
// The idea is Zero Hour Reforged's (olcayseygan, GPL-3.0). Selecting only, with the messages a click or a key sends: the
// simulation is as it was. GXHud.ini "SelectKeys = 0" and "AlertKey = 0" switch them off.
// ---------------------------------------------------------------------------------------------------------------------
struct SelectKey
{
	Rect r;											///< where it was drawn; w 0 = not there
	Int all;										///< how many of the kind there are
	std::vector<Object *> idle;	///< who waits, by id; good only in the frame they were gathered
	ObjectID last;							///< the one it picked last
};
static SelectKey s_keys[GXSelectKeys::KEYS];
static Rect s_keyPanel = { 0, 0, 0, 0 };
static UnsignedInt s_keysMs = 0, s_keysFrame = 0, s_keysDrawnMs = 0;
static Int s_keysOn = -1, s_alertOn = -1;		///< -1 = not read yet for this match

struct KeyFace
{
	VideoBuffer *picture;		///< the whole button, painted once for its size
	Int w, h;
	UnsignedInt under;
};
static KeyFace s_keyFaces[GXSelectKeys::KEYS][GXSelectKeys::FACES];

/// The painted buttons go with InGameUI, ahead of the display.
static void keysFreeFaces()
{
	for (Int k = 0; k < GXSelectKeys::KEYS; ++k)
		for (Int f = 0; f < GXSelectKeys::FACES; ++f)
		{
			delete s_keyFaces[k][f].picture;
			s_keyFaces[k][f].picture = nullptr;
		}
}

static void keysNewMatch()
{
	for (SelectKey &k : s_keys)
	{
		k.r = Rect{ 0, 0, 0, 0 };
		k.all = 0;
		k.idle.clear();
		k.last = INVALID_ID;
	}
	s_keyPanel.w = 0;
	s_keysMs = 0;
	s_keysOn = s_alertOn = -1;
}

/// Soldiers or vehicles for the buttons: what the select-all key takes, without builders, supply trucks and the drones that
/// follow a vehicle (they take no orders).
static Bool keyKind( const Object *obj, Int key )
{
	if (obj->isKindOf( KINDOF_DOZER ) || obj->isKindOf( KINDOF_HARVESTER ) || obj->isKindOf( KINDOF_IGNORES_SELECT_ALL )
		|| obj->isKindOf( KINDOF_IGNORED_IN_GUI ) || obj->isKindOf( KINDOF_NO_SELECT ))
		return FALSE;
	switch (key)
	{
		case GXSelectKeys::SOLDIERS: return obj->isKindOf( KINDOF_INFANTRY );
		case GXSelectKeys::VEHICLES: return obj->isKindOf( KINDOF_VEHICLE ) && !obj->isKindOf( KINDOF_AIRCRAFT );
		case GXSelectKeys::AIRCRAFT: return obj->isKindOf( KINDOF_AIRCRAFT );
		default: return TRUE;
	}
}

static void keysLook( Object *obj, void * )
{
	if (obj == nullptr || obj->isEffectivelyDead() || obj->isContained() || !obj->isLocallyControlled() || obj->isOffMap()
		|| obj->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) || obj->getDrawable() == nullptr || !obj->isMassSelectable())
		return;
	if (!keyKind( obj, GXSelectKeys::ARMY ))
		return;
	++s_keys[GXSelectKeys::ARMY].all;
	for (Int k = GXSelectKeys::SOLDIERS; k <= GXSelectKeys::AIRCRAFT; ++k)
	{
		if (!keyKind( obj, k ))
			continue;
		++s_keys[k].all;
		if (k == GXSelectKeys::AIRCRAFT)
		{
			gxFindIdleJet( obj, &s_keys[k].idle );		// the same rule as the ready-aircraft key
			continue;
		}
		const AIUpdateInterface *ai = obj->getAIUpdateInterface();
		if (ai != nullptr && ai->isIdle() && !obj->isDisabled())
			s_keys[k].idle.push_back( obj );
	}
}

/// Who there is and who waits. Four times a second for the numbers; a click asks again, so it never works on old names.
static void keysGather( Bool now )
{
	Player *local = ThePlayerList != nullptr ? ThePlayerList->getLocalPlayer() : nullptr;
	const UnsignedInt ms = timeGetTime(), frame = TheGameLogic->getFrame();
	if (local == nullptr || (!now && s_keysMs != 0 && ms - s_keysMs < 250 && frame >= s_keysFrame))
		return;
	s_keysMs = ms != 0 ? ms : 1;
	s_keysFrame = frame;
	for (SelectKey &k : s_keys)
	{
		k.all = 0;
		k.idle.clear();
	}
	local->iterateObjects( keysLook, nullptr );
	for (SelectKey &k : s_keys)
		std::sort( k.idle.begin(), k.idle.end(), []( const Object *a, const Object *b ) { return a->getID() < b->getID(); } );
}

/// Paints the button once for its size, then draws it from that picture.
static void drawKeyFace( Int key, Int face, const Rect &r, const GXSelectKeys::Rgb &under )
{
	KeyFace &f = s_keyFaces[key][face];
	const UnsignedInt behind = ((UnsignedInt)under.r << 16) | ((UnsignedInt)under.g << 8) | (UnsignedInt)under.b;
	if (f.picture == nullptr || f.w != r.w || f.h != r.h || f.under != behind)
	{
		if (f.picture == nullptr)
			f.picture = TheDisplay->createVideoBuffer();
		f.w = r.w;
		f.h = r.h;
		f.under = behind;
		if (f.picture != nullptr && f.picture->allocate( r.w, r.h ))
		{
			const VideoBuffer::Type type = f.picture->format();
			const Bool deep = type == VideoBuffer::TYPE_X8R8G8B8, wide = type == VideoBuffer::TYPE_R5G6B5;
			UnsignedByte *line = deep || wide ? (UnsignedByte *)f.picture->lock() : nullptr;
			if (line != nullptr)
			{
				for (Int y = 0; y < r.h; ++y, line += f.picture->pitch())
					for (Int x = 0; x < r.w; ++x)
					{
						const GXSelectKeys::Rgb c = GXSelectKeys::pixel( (GXSelectKeys::Key)key, (GXSelectKeys::Face)face, x, y, r.w, r.h, under );
						if (deep)
							((UnsignedInt *)line)[x] = 0xFF000000u | ((UnsignedInt)c.r << 16) | ((UnsignedInt)c.g << 8) | (UnsignedInt)c.b;
						else
							((UnsignedShort *)line)[x] = (UnsignedShort)(((c.r >> 3) << 11) | ((c.g >> 2) << 5) | (c.b >> 3));
					}
				f.picture->unlock();
			}
			else
				f.picture->free();
		}
	}
	if (f.picture != nullptr && f.picture->valid())
		TheDisplay->drawVideoBuffer( f.picture, r.x, r.y, r.x + r.w, r.y + r.h );
	else
		fill( r, navyDeep( 255 ) );
}

/// " (Q)": the key that sends this message now, out of the game's key map; empty when none does.
static UnicodeString keyHint( GameMessage::Type meta )
{
	UnicodeString text;
	for (const MetaMapRec *rec = TheMetaMap != nullptr ? TheMetaMap->getFirstMetaMapRec() : nullptr; rec != nullptr; rec = rec->m_next)
	{
		if (rec->m_meta != meta || rec->m_key == MK_NONE)
			continue;
		const char *name = nullptr;
		for (const LookupListRec *k = KeyNames; k->name != nullptr && name == nullptr; ++k)
			if (k->value == rec->m_key)
				name = k->name;
		if (name == nullptr)
			return text;
		if (strncmp( name, "KEY_", 4 ) == 0)
			name += 4;
		text.format( L" (%hs%hs%hs%hs)", (rec->m_modState & CTRL) ? "Ctrl+" : "", (rec->m_modState & ALT) ? "Alt+" : "",
			(rec->m_modState & SHIFT) ? "Shift+" : "", name );
		break;
	}
	return text;
}

static Int tabsHeight();		// GXBuildTabs.inl

static void drawKeyTip( Int key, const Rect &at, Int above, Int limit )
{
	static const wchar_t *const names[GXSelectKeys::KEYS] = { L"Whole army", L"Soldiers", L"Tanks and vehicles", L"Aircraft", L"Last alert" };
	static const wchar_t *const hows[GXSelectKeys::KEYS] = {
		L"Click: all on the screen, again: the whole map   |   Right click: the whole map",
		L"Click: the next one without an order   |   Shift+click: all of those   |   Right click: every soldier",
		L"Click: the next one without an order   |   Shift+click: all of those   |   Right click: every vehicle",
		L"Click: the next one that is ready   |   Shift+click: all of those   |   Right click: every aircraft",
		L"Click: go there   |   Again: the one before it" };
	static const char *const howIds[GXSelectKeys::KEYS] = { "sk.how0", "sk.how1", "sk.how2", "sk.how3", "sk.how4" };
	const Int waiting = (Int)s_keys[key].idle.size(), all = s_keys[key].all;
	DisplayString *name = txt( "sk.name", key, 14, TRUE, ((long long)all << 32) | (UnsignedInt)waiting, [key, waiting, all]() {
		UnicodeString u;
		if (key == GXSelectKeys::ALERT || key == GXSelectKeys::ARMY)
		{
			const UnicodeString hint = keyHint( key == GXSelectKeys::ALERT ? GameMessage::MSG_META_VIEW_LAST_RADAR_EVENT : GameMessage::MSG_META_SELECT_ALL );
			if (key == GXSelectKeys::ARMY)
				u.format( L"%ls: %d%ls", names[key], all, hint.str() );
			else
				u.format( L"%ls%ls", names[key], hint.str() );
		}
		else
			u.format( key == GXSelectKeys::AIRCRAFT ? L"%ls: %d of %d ready" : L"%ls: %d of %d without an order", names[key], waiting, all );
		return u;
	} );
	DisplayString *how = fixed( howIds[key], 11, FALSE, hows[key] );
	const Int pad = S( 8 );
	Rect tip;
	tip.w = max( tw( name ), tw( how ) ) + 2 * pad;
	tip.h = th( 14 ) + th( 11 ) + S( 3 ) + 2 * S( 5 );
	tip.x = GXSelectKeys::cardX( at.x, tip.w, limit );
	tip.y = above - tip.h - S( 5 );
	fill( tip, GameMakeColor( 10, 22, 44, 240 ) );
	box( tip, steel() );
	put( name, tip.x + pad, tip.y + S( 5 ), white() );
	put( how, tip.x + pad, tip.y + S( 5 ) + th( 14 ) + S( 3 ), label() );
}

static GXSelectKeys::Spot keySpot( Int i )
{
	const Rect r = screenRect( barChild( i ) );
	const GXSelectKeys::Spot s = { r.x, r.y, r.w, r.h };
	return s;
}

static void drawSelectKeys()
{
	s_keyPanel.w = 0;
	for (SelectKey &k : s_keys)
		k.r.w = 0;
	if (s_keysOn < 0)
	{
		s_keysOn = 1;	// always on: the "SelectKeys" switch of GXHud.ini is retired (2026-12-31)
		s_alertOn = 1;	// always on: the "AlertKey" switch of GXHud.ini is retired (2026-12-31)
	}
	const Rect cw = screenRect( barChild( BW_COMMAND ) ), up = screenRect( barChild( BW_UPGRADES ) );
	const GXSelectKeys::Spot options = keySpot( BW_OPTIONS ), worker = keySpot( BW_WORKER );
	if ((s_keysOn == 0 && s_alertOn == 0) || cw.w <= 0 || options.w <= 0 || worker.w <= 0)
		return;

	// the slate buttons have cut corners: the colour of the panel under them
	const GXFactionTheme::Faction faction = ownFaction();
	const GXFactionTheme::Rgb glass = GXFactionTheme::glass( faction );
	const GXSelectKeys::Rgb plain = { 10, 26, 54 }, tint = { glass.r, glass.g, glass.b };
	const GXSelectKeys::Rgb under = faction != GXFactionTheme::FACTION_NONE ? GXSelectKeys::mix( plain, tint, 150, 255 ) : plain;
	const Int limit = (up.w > 0 ? up.x : (Int)TheDisplay->getWidth()) - S( 6 );		// the unit panel begins here
	Int hot = -1;

	if (s_keysOn != 0)
	{
		keysGather( FALSE );
		const Int pitch = worker.y - options.y, pad = max( 4, S( 8 ) );
		const GXSelectKeys::Spot command = { cw.x, cw.y, cw.w, cw.h };
		const GXSelectKeys::Spot panel = GXSelectKeys::column( command, options.y, options.w, options.h, pitch, pad, limit );
		if (panel.w > 0)
		{
			s_keyPanel = Rect{ panel.x, panel.y, panel.w, panel.h };
			plate( s_keyPanel );
			themeGlass( s_keyPanel, faction );
			if (faction != GXFactionTheme::FACTION_NONE)
				box( s_keyPanel, themeColor( GXFactionTheme::frame( faction ), 255 ) );
			for (Int i = 0; i < GXSelectKeys::COLUMN; ++i)
			{
				const GXSelectKeys::Spot at = GXSelectKeys::columnKey( panel, i, options.w, options.h, pitch, pad );
				SelectKey &k = s_keys[i];
				k.r = Rect{ at.x, at.y, at.w, at.h };
				const Int waiting = (Int)k.idle.size();
				const Int face = i == GXSelectKeys::ARMY ? GXSelectKeys::face( k.all, k.all ) : GXSelectKeys::face( k.all, waiting );
				drawKeyFace( i, face, k.r, under );
				const Bool over = mouseIn( k.r );
				if (over)
				{
					hot = i;
					fill( k.r, GameMakeColor( 150, 200, 255, 36 ) );
				}
				if (waiting > 0)
				{
					DisplayString *count = number( "sk.count", i, 12, TRUE, waiting );
					const Int w = tw( count ) + S( 6 );
					fill( k.r.x + k.r.w - w - 1, k.r.y + 1, w, th( 12 ), GameMakeColor( 0, 0, 0, 190 ) );
					putR( count, k.r.x + k.r.w - 1 - S( 3 ), k.r.y + 1, amber() );
				}
				if (over)
					box( k.r, white() );
			}
		}
	}
	if (s_alertOn != 0)
	{
		GameWindow *beacon = barChild( BW_BEACON );
		const GXSelectKeys::Spot at = GXSelectKeys::alertKey( keySpot( BW_BEACON ), beacon != nullptr && !beacon->winIsHidden() );
		if (at.w > 0)
		{
			SelectKey &k = s_keys[GXSelectKeys::ALERT];
			k.r = Rect{ at.x, at.y, at.w, at.h };
			const Bool told = TheRadar != nullptr && TheRadar->getLastEventLoc( nullptr ), live = GXAttackAlert::state().count > 0;
			drawKeyFace( GXSelectKeys::ALERT, GXSelectKeys::face( told ? 1 : 0, live ? 1 : 0 ), k.r, under );
			if (live)
			{
				// a fight is on: it beats red
				const Real beat = 0.5f + 0.5f * cosf( (Real)(timeGetTime() % 1000u) * (6.2831853f / 1000.0f) );
				fill( Rect{ k.r.x + 1, k.r.y + 1, k.r.w - 2, k.r.h - 2 }, GameMakeColor( 230, 30, 20, 50 + (Int)(80.0f * beat) ) );
				box( k.r, red() );
			}
			if (mouseIn( k.r ))
			{
				hot = GXSelectKeys::ALERT;
				fill( k.r, GameMakeColor( 150, 200, 255, 36 ) );
				box( k.r, white() );
			}
		}
	}
	if (hot >= 0 && !modalUp())
	{
		const Rect row = ownRowRect( cw, screenRect( barChild( BW_MONEY ) ) );
		drawKeyTip( hot, s_keys[hot].r, min( row.y, cw.y ) - tabsHeight(), limit );
	}
	s_keysDrawnMs = timeGetTime();
}

/// These units and no others, with the message a drawn box sends.
static Int keySelect( const std::vector<Object *> &units )
{
	TheInGameUI->deselectAllDrawables();
	GameMessage *group = TheMessageStream->appendMessage( GameMessage::MSG_CREATE_SELECTED_GROUP );
	group->appendBooleanArgument( TRUE );
	Int count = 0;
	for (Object *obj : units)
	{
		if (TheInGameUI->getMaxSelectCount() > 0 && count >= TheInGameUI->getMaxSelectCount())
			break;
		group->appendObjectIDArgument( obj->getID() );
		TheInGameUI->selectDrawable( obj->getDrawable() );
		++count;
	}
	return count;
}

/// Everyone of the kind: the screen first, again the whole map (the select-all key's own way). Anything else leaves.
static void keyEveryone( Int key, Bool wholeMap )
{
	KindOfMaskType need, never;
	never.set( KINDOF_DOZER );
	never.set( KINDOF_HARVESTER );
	never.set( KINDOF_IGNORES_SELECT_ALL );
	never.set( KINDOF_NO_SELECT );
	if (key == GXSelectKeys::SOLDIERS)
		need.set( KINDOF_INFANTRY );
	else if (key == GXSelectKeys::VEHICLES)
	{
		need.set( KINDOF_VEHICLE );
		never.set( KINDOF_AIRCRAFT );
	}
	else if (key == GXSelectKeys::AIRCRAFT)
		need.set( KINDOF_AIRCRAFT );
	const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
	for (DrawableListCIt it = selected->begin(); it != selected->end(); ++it)
	{
		const Object *obj = *it != nullptr ? (*it)->getObject() : nullptr;
		if (obj != nullptr && obj->isLocallyControlled() && !obj->isKindOf( KINDOF_STRUCTURE ) && obj->isKindOfMulti( need, never ))
			continue;
		TheInGameUI->deselectAllDrawables();
		break;
	}
	if (wholeMap)
		TheInGameUI->selectAllUnitsByTypeAcrossMap( need, never );
	else
		TheInGameUI->selectAllUnitsByType( need, never );
}

/// The key `what` was pressed on (picksUnder), or -1.
static Int keyOf( const void *what )
{
	for (Int k = 0; k < GXSelectKeys::KEYS; ++k)
		if (what == &s_keys[k])
			return k;
	return -1;
}

static void keyClick( Int key, Int button, Bool shift )
{
	if (key == GXSelectKeys::ALERT)
	{
		TheMessageStream->appendMessage( GameMessage::MSG_META_VIEW_LAST_RADAR_EVENT );
		return;
	}
	if (key == GXSelectKeys::ARMY)
	{
		if (button == 2 || shift)
			keyEveryone( key, TRUE );
		else
			TheMessageStream->appendMessage( GameMessage::MSG_META_SELECT_ALL );
		return;
	}
	if (button == 2)
	{
		keyEveryone( key, FALSE );
		return;
	}
	if (key == GXSelectKeys::AIRCRAFT && !shift)
	{
		gxNextIdleJet();
		return;
	}
	keysGather( TRUE );
	SelectKey &k = s_keys[key];
	if (k.idle.empty())
	{
		// what is selected stays
		TheInGameUI->message( UnicodeString( key == GXSelectKeys::SOLDIERS ? L"No soldier waits for an order"
			: key == GXSelectKeys::VEHICLES ? L"No vehicle waits for an order" : L"No aircraft ready" ) );
		return;
	}
	if (shift)
	{
		const Int count = keySelect( k.idle );
		GXRecorder::note( "key.idle.all", "key=%d n=%d", key, count );
		return;
	}
	std::vector<unsigned> ids;
	for (const Object *obj : k.idle)
		ids.push_back( (unsigned)obj->getID() );
	Object *pick = k.idle[GXSelectKeys::next( ids.data(), (int)ids.size(), (unsigned)k.last )];
	k.last = pick->getID();
	keySelect( std::vector<Object *>( 1, pick ) );
	if (TheTacticalView != nullptr)
		TheTacticalView->userLookAt( pick->getPosition() );
	GXRecorder::note( "key.idle.next", "key=%d id=%u of %d", key, (unsigned)pick->getID(), (int)ids.size() );
}
