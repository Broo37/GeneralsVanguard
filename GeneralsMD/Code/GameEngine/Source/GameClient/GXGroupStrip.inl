// ---------------------------------------------------------------------------------------------------------------------
// The control groups at the left edge (GameClient/GXGroupStrip.h; included once, inside GXSpectatorHud.inl's namespace):
// a row for each group with living units - its key, the picture of the kind it has most of, how many, all their health
// together, a bright frame when it is what is selected, red while it is hit and amber while it only shoots.
// A click is the group's key, a double click the key twice, Shift and a click the add-team key: the strip sends the same
// messages the keys send. It reads and selects, nothing else. The idea is Zero Hour Reforged's (GPL-3.0), the code is ours.
// GXHud.ini "GroupStrip = 0": nothing is drawn and no click is taken.
// ---------------------------------------------------------------------------------------------------------------------
struct GroupRow
{
	Int alive;						///< living members, those in a transport, a building or a tunnel too
	Int health;						///< thousandths
	const Image *picture;
	GXGroupStrip::Fight fight;
	GXGroupStrip::Mark mark;
	Bool rides;						///< nobody of it can be selected now
};
static GroupRow s_group[GXGroupStrip::GROUPS];		///< by the game's number, not by place
static Int s_groupsOn = -1;						///< -1 = not read yet for this match
static UnsignedInt s_groupsMs = 0, s_groupsFrame = 0, s_groupsDrawnMs = 0;
static Int s_groupsPicked = 0;				///< what was selected when the rows were counted: how many, and the first one
static DrawableID s_groupsFirst = INVALID_DRAWABLE_ID;
static Bool s_groupsUp = FALSE;
static Int s_groupRows = 0;						///< rows drawn this frame
static Rect s_groupRect[GXGroupStrip::GROUPS];
static Int s_groupOf[GXGroupStrip::GROUPS];
static Int s_groupPress = -1, s_groupLast = -1;		///< the group under the pressed button; the last one clicked
static Bool s_groupTwice = FALSE;
static Rect s_groupTaken[24];					///< what InGameUI::postDraw wrote this frame: messages, a caption, named timers
static Int s_groupTakenCount = 0;

static void groupsNewMatch()
{
	s_groupsOn = -1;
	s_groupsMs = s_groupsFrame = 0;
	s_groupsUp = FALSE;
	s_groupRows = 0;
	s_groupPress = s_groupLast = -1;
	s_groupTwice = FALSE;
	for (GroupRow &row : s_group)
	{
		row.alive = 0;
		row.picture = nullptr;		// the pictures and ids of the last match mean nothing in this one
	}
}

static Bool groupsOn()
{
	if (s_groupsOn < 0)
	{
		s_groupsOn = gxHudSetting( "GroupStrip", 1 ) != 0 ? 1 : 0;
		fprintf( stderr, "[GXGROUPS] on %d\n", s_groupsOn );
	}
	return s_groupsOn == 1;
}

/// Was that unit hit by an enemy lately? An attacker that is gone by now counts too: nobody can tell its side any more.
static Bool groupUnitHit( const Object *obj, const Player *me, UnsignedInt frame, UnsignedInt span )
{
	const BodyModuleInterface *body = obj->getBodyModule();
	UnsignedInt when = 0;
	const ObjectID by = body != nullptr ? body->gxGetLastHitter( when ) : INVALID_ID;
	if (by == INVALID_ID || !GXGroupStrip::recent( frame, when, span ))
		return FALSE;
	const Object *attacker = TheGameLogic->findObjectByID( by );
	return attacker == nullptr || attacker->getTeam() == nullptr || me->getRelationship( attacker->getTeam() ) == ENEMIES;
}

/// Did that unit fire at something lately? Not a shot that only hides or heals: some of Chaos's trucks hide themselves with a "weapon" that
/// fires several times a second (CameleonCamoflaugeWeapon, damage type STATUS), and medics heal with one.
static Bool groupUnitFired( const Object *obj, UnsignedInt frame, UnsignedInt span )
{
	for (Int slot = 0; slot < WEAPONSLOT_COUNT; ++slot)
	{
		const Weapon *weapon = obj->getWeaponInWeaponSlot( (WeaponSlotType)slot );
		if (weapon != nullptr && GXGroupStrip::recent( frame, weapon->getLastShotFrame(), span )
				&& weapon->getDamageType() != DAMAGE_STATUS && weapon->getDamageType() != DAMAGE_HEALING)
			return TRUE;
	}
	return FALSE;
}

/// Counts one group. Called a few times a second; no object is remembered.
static void groupGather( Player *me, Int group, UnsignedInt frame )
{
	GroupRow &row = s_group[group];
	row.alive = 0;
	row.health = 1000;
	row.picture = nullptr;
	row.fight = GXGroupStrip::CALM;
	row.mark = GXGroupStrip::PLAIN;
	row.rides = FALSE;
	Squad *squad = me->getHotkeySquad( group );
	if (squad == nullptr || squad->getSizeOfGroup() <= 0)
		return;
	const UnsignedInt span = (UnsignedInt)GXGroupStrip::FIGHT_SECONDS * LOGICFRAMES_PER_SECOND;
	GXGroupStrip::Kind kind[GXGroupStrip::KINDS];
	const ThingTemplate *thing[GXGroupStrip::KINDS];
	Int kinds = 0, can = 0, are = 0;
	Real now = 0.0f, full = 0.0f, mobNow = 0.0f, mobFull = 0.0f;
	Bool hit = FALSE, fired = FALSE;
	const VecObjectPtr &all = squad->getAllObjects();		// not getLiveObjects: that one leaves out who rides
	for (const Object *obj : all)
	{
		if (obj == nullptr || obj->isEffectivelyDead() || obj->isDestroyed() || obj->testStatus( OBJECT_STATUS_SOLD )
				|| obj->getControllingPlayer() != me)
			continue;
		if (obj->isSelectable())
		{
			++can;
			const Drawable *draw = obj->getDrawable();
			if (draw != nullptr && draw->isSelected())
				++are;
		}
		hit = hit || groupUnitHit( obj, me, frame, span );
		fired = fired || groupUnitFired( obj, frame, span );
		if (const BodyModuleInterface *body = obj->getBodyModule())
		{
			// an angry mob is one unit; its health is its people's, not that of the thing that leads them
			const Bool leads = obj->isKindOf( KINDOF_MOB_NEXUS );
			(leads ? mobNow : now) += body->getHealth();
			(leads ? mobFull : full) += body->getMaxHealth();
		}
		if (obj->isKindOf( KINDOF_IGNORED_IN_GUI ))
		{
			const Object *mob = TheGameLogic->findObjectByID( obj->getProducerID() );
			if (mob != nullptr && !mob->isEffectivelyDead() && squad->isOnSquad( mob ))
				continue;
		}
		++row.alive;
		const ThingTemplate *what = kindOf( obj );
		Int k = 0;
		while (k < kinds && thing[k] != what && !thing[k]->isEquivalentTo( what ))
			++k;
		if (k == kinds)
		{
			if (kinds >= GXGroupStrip::KINDS)
				continue;
			thing[kinds] = what;
			kind[kinds].count = 0;
			kind[kinds].cost = what->calcCostToBuild( me );
			++kinds;
		}
		++kind[k].count;
	}
	if (row.alive <= 0)
		return;
	const Int best = GXGroupStrip::bestKind( kind, kinds );
	if (best >= 0)
		row.picture = thing[best]->getButtonImage() != nullptr ? thing[best]->getButtonImage() : thing[best]->getSelectedPortraitImage();
	row.health = full > 0.0f ? GXGroupStrip::share( now, full ) : GXGroupStrip::share( mobNow, mobFull );
	row.fight = GXGroupStrip::fight( hit != FALSE, fired != FALSE );
	row.mark = GXGroupStrip::mark( can, are, TheInGameUI->getSelectCount() );
	row.rides = can == 0;
}

/// Five times a second, and soon after the selection changed.
static void groupsGather( Player *me )
{
	const UnsignedInt ms = timeGetTime(), frame = TheGameLogic->getFrame();
	const Drawable *first = TheInGameUI->getFirstSelectedDrawable();
	const DrawableID firstID = first != nullptr ? first->getID() : INVALID_DRAWABLE_ID;
	const Int picked = TheInGameUI->getSelectCount();
	const UnsignedInt age = ms - s_groupsMs;
	if (s_groupsMs != 0 && frame >= s_groupsFrame && age < 200 && (age < 50 || (picked == s_groupsPicked && firstID == s_groupsFirst)))
		return;
	s_groupsMs = ms;
	s_groupsFrame = frame;
	s_groupsPicked = picked;
	s_groupsFirst = firstID;
	for (Int g = 0; g < GXGroupStrip::GROUPS; ++g)
		groupGather( me, g, frame );
}

/// The height that is free at the left edge for a strip `wide` pixels wide from `x`.
static GXGroupStrip::Span groupsRoom( Int x, Int wide )
{
	const Int sh = TheDisplay->getHeight(), gap = S( 6 );
	GXGroupStrip::Span room = { S( 64 ), sh * 7 / 10 };
	const Rect radar = screenRect( barChild( BW_RADAR ) );
	if (radar.w > S( 60 ) && radar.y > sh / 3)
	{
		// over the queue strip's place and its "+2 more", whether it is there now or not: the rows do not jump with it
		const GXQueueStrip::Strip queue = GXQueueStrip::strip( radar.x, radar.w, radar.y - S( 12 ), max( 2, S( 4 ) ), GXQueueStrip::CELLS );
		room.bottom = queue.y - th( 13 ) - S( 3 ) - gap;
	}
	const UnsignedInt now = timeGetTime();
	// what hangs from the top: the PLAYERS bar, the objective list, the news feed, the line of lost buildings
	if (s_mode == MODE_PLAYER && !soloMap() && s_barHome.w > 0 && s_barHome.x < x + wide && s_barHome.y < sh / 3)
		room = GXGroupStrip::under( room, s_barHome.y + s_barHome.h, S( 26 ) );
	if (s_objTab.w > 0 && now - s_objDrawnMs < 300)
	{
		room = GXGroupStrip::under( room, s_objTab.y + s_objTab.h, gap );
		if (s_objBody.w > 0)
			room = GXGroupStrip::under( room, s_objBody.y + s_objBody.h, gap );
	}
	if (s_newsFoot > 0)
		room = GXGroupStrip::under( room, s_newsFoot, gap );		// its tab, its rows, the opened list; drawn just before this
	if (s_lostLine.w > 0 && now - s_lostLineMs < 300)
		room = GXGroupStrip::under( room, s_lostLine.y + s_lostLine.h, gap );
	// what the map, the game or the player's settings may put anywhere: the readouts, messages, captions, named timers
	for (Int i = 0; i < ::s_gxReadoutCount; ++i)
	{
		const Int *r = ::s_gxReadout[i];
		if (r[0] < x + wide && r[0] + r[2] > x)
			room = GXGroupStrip::keepOff( room, r[1], r[1] + r[3], gap );
	}
	for (Int i = 0; i < s_groupTakenCount; ++i)
	{
		const Rect &r = s_groupTaken[i];
		if (r.x < x + wide && r.x + r.w > x)
			room = GXGroupStrip::keepOff( room, r.y, r.y + r.h, gap );
	}
	return room;
}

static Color groupColor( GXGroupStrip::Colour c )
{
	return c == GXGroupStrip::GREEN ? green() : c == GXGroupStrip::AMBER ? amber() : red();
}

static void drawGroupRow( Int group, const Rect &r, Int px )
{
	const GroupRow &row = s_group[group];
	const Bool sole = row.mark == GXGroupStrip::SELECTED, over = mouseIn( r ) && !modalUp();
	const Int edgeW = max( 2, r.h / 11 ), pad = max( 1, r.h / 15 ), bar = max( 3, r.h / 8 );
	fill( r, sole ? GameMakeColor( 30, 62, 112, 236 ) : GameMakeColor( 10, 16, 28, over ? 244 : 214 ) );
	if (row.fight == GXGroupStrip::HIT)
		fill( r, GameMakeColor( 230, 30, 20, GXGroupStrip::pulse( timeGetTime(), 10, 150 ) ) );
	fill( r.x, r.y, edgeW, r.h, row.fight == GXGroupStrip::HIT ? red() : row.fight == GXGroupStrip::FIRING ? amber() : steelDim() );

	const Int inner = r.h - bar - 3 * pad, pictureW = inner * 5 / 4, numberW = r.h * 9 / 20;
	const Int x = r.x + edgeW, y = r.y + pad;
	putC( number( "grp.key", group, px, TRUE, group ), x + numberW / 2, y + (inner - th( px )) / 2, row.rides ? dim() : white() );
	const Rect pic = { x + numberW, y, pictureW, inner };
	fill( pic, navyDeep( 255 ) );
	if (row.picture != nullptr)
		TheDisplay->drawImage( row.picture, pic.x, pic.y, pic.x + pic.w, pic.y + pic.h, 0xFFFFFFFF,
				row.rides ? Display::DRAW_IMAGE_GRAYSCALE : Display::DRAW_IMAGE_ALPHA );
	const Int countX = pic.x + pic.w;
	putC( number( "grp.count", group, px, TRUE, row.alive ), countX + (r.x + r.w - countX) / 2, y + (inner - th( px )) / 2,
			row.rides ? dim() : amber() );

	const Rect full = { x + pad, r.y + r.h - bar - pad, r.w - edgeW - 2 * pad, bar };
	fill( full, GameMakeColor( 0, 0, 0, 210 ) );
	fill( full.x, full.y, GXGroupStrip::barPixels( row.health, full.w ), full.h, groupColor( GXGroupStrip::healthColour( row.health ) ) );
	if (row.rides)
		fill( r, GameMakeColor( 6, 10, 18, 110 ) );		// all of it rides: there is nobody to select

	box( r, sole || over ? white() : row.fight == GXGroupStrip::HIT ? red() : row.mark == GXGroupStrip::AMONG ? accent() : steelDim() );
	if (sole || row.mark == GXGroupStrip::AMONG)
		box( Rect{ r.x - 1, r.y - 1, r.w + 2, r.h + 2 }, sole ? white() : accent() );
	if (over && TheMouse != nullptr)
		TheMouse->setCursorTooltip( UnicodeString::TheEmptyString );		// the battlefield behind it says nothing
}

/// The player whose groups may be shown now, or none.
static Player *groupsPlayer()
{
	if (!inMatch() || TheInGameUI == nullptr || ThePlayerList == nullptr || s_mode == MODE_SPECTATOR || TheGameLogic->isInReplayGame())
		return nullptr;
	Player *me = ThePlayerList->getLocalPlayer();
	if (me == nullptr || me->isPlayerObserver() || !groupsOn())
		return nullptr;
	// not without the bar (F10), in a film, in a photo or under the quit menu
	GameWindow *bar = barWindow();
	if (bar == nullptr || bar->winIsHidden() || girlFilm() || gxPhotoOn() || TheInGameUI->isQuitMenuVisible())
		return nullptr;
	return me;
}

static void drawGroups()
{
	s_groupsUp = FALSE;
	s_groupRows = 0;
	Player *me = groupsPlayer();
	if (me == nullptr)
		return;
	groupsGather( me );
	Int group[GXGroupStrip::GROUPS], groups = 0;
	for (Int i = 0; i < GXGroupStrip::GROUPS; ++i)
		if (s_group[GXGroupStrip::groupAt( i )].alive > 0)
			group[groups++] = GXGroupStrip::groupAt( i );
	if (groups == 0)
		return;

	const Int x = S( 8 );
	const GXGroupStrip::Layout at = GXGroupStrip::layout( groups, groupsRoom( x, S( 110 ) ), s_scale );
	const Int wide = at.rowH * 5 / 2;
	for (Int i = 0; i < at.shown; ++i)
	{
		const Rect r = { x, at.rowY( i ), wide, at.rowH };
		drawGroupRow( group[i], r, at.font );
		s_groupRect[i] = r;
		s_groupOf[i] = group[i];
	}
	s_groupRows = at.shown;
	if (at.more > 0)
	{
		const Int more = at.more;
		const Rect tag = { x, at.tagY(), wide, at.tagH };
		fill( tag, GameMakeColor( 10, 16, 28, 214 ) );
		putC( txt( "grp.more", 0, 12, TRUE, more, [more]() {
			UnicodeString u;
			u.format( L"+%d", more );
			return u;
		} ), tag.x + tag.w / 2, tag.y + (tag.h - th( 12 )) / 2, label() );
	}
	s_groupsUp = TRUE;
	s_groupsDrawnMs = timeGetTime();
}

/// What the group's keys do, by the messages they send; SelectionXlat.cpp does the rest.
static void groupClick( Int group, Bool twice )
{
	Player *me = groupsPlayer();
	if (me == nullptr || TheMessageStream == nullptr)
		return;
	groupGather( me, group, TheGameLogic->getFrame() );		// it may have died since the row was drawn
	s_groupsMs = 0;
	if (s_group[group].alive <= 0)
		return;
	const GXGroupStrip::Act act = GXGroupStrip::act( twice != FALSE, TheKeyboard != nullptr && TheKeyboard->isShift() );
	if (act == GXGroupStrip::ADD)
		TheMessageStream->appendMessage( (GameMessage::Type)(GameMessage::MSG_META_ADD_TEAM0 + group) );
	else
		TheMessageStream->appendMessage( (GameMessage::Type)(GameMessage::MSG_META_SELECT_TEAM0 + group) );
	// The select message looks at the camera by itself when the last one was short ago, measured from release to release.
	// The second press of a double click can be held longer than that, so the camera is asked for: twice the same spot is one.
	if (act == GXGroupStrip::SELECT_VIEW)
		TheMessageStream->appendMessage( (GameMessage::Type)(GameMessage::MSG_META_VIEW_TEAM0 + group) );
	static const char *const names[3] = { "select", "select and view", "add" };
	fprintf( stderr, "[GXGROUPS] %s group %d, %d alive\n", names[act], group, s_group[group].alive );
	GXRecorder::note( "groups.click", "group=%d act=%d", group, (Int)act );
}

/// The left button on a row. A press that began on a row is the strip's until it comes up; all else is the game's.
static Bool groupsMouse( const GameMessage *msg, GameMessageDisposition *out )
{
	const GameMessage::Type t = msg->getType();
	const Bool twice = t == GameMessage::MSG_RAW_MOUSE_LEFT_DOUBLE_CLICK;
	const Bool down = twice || t == GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_DOWN;
	if (!down && t != GameMessage::MSG_RAW_MOUSE_LEFT_DRAG && t != GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_UP)
		return FALSE;
	if (msg->getArgumentCount() < 1 || msg->getArgumentDataType( 0 ) != ARGUMENTDATATYPE_PIXEL)
		return FALSE;
	const ICoord2D at = msg->getArgument( 0 )->pixel;
	Int hit = -1;
	if (s_groupsUp && (UnsignedInt)timeGetTime() - s_groupsDrawnMs < 300 && !modalUp())
		for (Int i = 0; i < s_groupRows && hit < 0; ++i)
			if (s_groupRect[i].contains( at.x, at.y ))
				hit = s_groupOf[i];
	*out = DESTROY_MESSAGE;
	if (down)
	{
		s_groupPress = hit;
		s_groupTwice = twice && hit == s_groupLast;
		s_groupLast = -1;
		return hit >= 0;
	}
	if (s_groupPress < 0)
		return FALSE;
	if (t == GameMessage::MSG_RAW_MOUSE_LEFT_DRAG)
		return TRUE;
	const Int pressed = s_groupPress;
	s_groupPress = -1;
	if (hit == pressed)
	{
		s_groupLast = pressed;
		groupClick( pressed, s_groupTwice );
	}
	return TRUE;
}
