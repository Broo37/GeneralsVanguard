// ---------------------------------------------------------------------------------------------------------------------
// Rebuild what I lost (GameClient/GXRebuildLost.h has the rules; included once, inside GXSpectatorHud.inl's namespace, after
// GXBuildTabs.inl, whose orderTo / orderBack give one builder an order without touching what is selected).
//   * Object::onDie tells of a loss (gxRebuildDied): noted there, nothing else. The list itself is kept here, twice a second.
//   * A lost building's picture is a drawable without an object, as the one on the cursor while placing. No click lands on it
//     (DRAWABLE_STATUS_GX_GHOST) and it is in no save.
//   * While it works the orders are the player's own: move there when the fog lies on the spot, place, resume a site.
// Only in an offline game. GXHud.ini "RebuildLost = 0" switches it off.
// ---------------------------------------------------------------------------------------------------------------------
enum LostState { LOST_WAITS, LOST_WALK, LOST_ORDERED, LOST_SITE };
enum LostWhy { LOSTWHY_NONE, LOSTWHY_ENEMY, LOSTWHY_REST, LOSTWHY_BLOCKED, LOSTWHY_NEEDS };

struct Lost
{
	UnsignedInt serial;
	const ThingTemplate *thing;		///< as the builder's button names it
	Coord3D at;
	Real angle;
	UnsignedInt since;						///< the frame it was lost
	UnsignedInt notBefore;				///< its spot rests until then
	Int again;										///< how often it was lost since the list knows the spot
	Int state;										///< LostState
	Bool blocked;									///< the last try found something in the way
	ObjectID builder, site;
	UnsignedInt sent;							///< when the builder got its order
	DrawableID ghost;
	Int tinted;										///< -1 = no tint yet, else red or not
	Int cost;
	Int why;											///< LostWhy: what it waits for while the list works
	Int place;										///< 1 = next; 0 = not in line
	Rect tag;											///< where its price was drawn
	UnsignedInt tagMs;
};

/// What the simulation told, until the interface looks.
struct LostNews
{
	const ThingTemplate *thing;
	Coord3D at;
	Real angle;
	ObjectID id;
	UnsignedInt frame;
	Bool finished;								///< FALSE = it was still being put up
	Bool hole;										///< a GLA hole: `thing` is what it would have put up again
};

struct LostPast { Coord3D at; Int again; };

enum { LOST_MOST = 64 };
static std::vector<Lost> s_lost;
static std::vector<LostNews> s_lostNews;
static std::vector<LostPast> s_lostPast;		///< spots that were built up again: lost once more, they rest longer
static Int s_lostOn = -1;										///< -1 = not read yet for this match
static UnsignedInt s_lostSerial = 0, s_lostThought = 0, s_lostSeen = 0;
static Bool s_lostWorks = FALSE;
static Int s_lostDone = 0;									///< put up again since the key was pressed
static Bool s_lostPoor = FALSE, s_lostNobody = FALSE;
static Rect s_lostLine = { 0, 0, 0, 0 };
static UnsignedInt s_lostLineMs = 0;
static const char s_lostMark[LOST_MOST] = { 0 };		///< "what" of a price tag under the mouse: by serial
static const char s_lostLineMark = 0;

static Bool lostOn()
{
	if (s_lostOn < 0)
	{
		s_lostOn = gxHudSetting( "RebuildLost", 1 ) != 0 ? 1 : 0;
		fprintf( stderr, "[GXLOST] rebuild what I lost %d\n", s_lostOn );
	}
	return s_lostOn == 1 && TheNetwork == nullptr && !TheGameLogic->isInMultiplayerGame() && !TheGameLogic->isInReplayGame();
}

/// The match is over, or a save was loaded: the pictures went with the game's other drawables.
static void lostNewMatch()
{
	s_lost.clear();
	s_lostNews.clear();
	s_lostPast.clear();
	s_lostOn = -1;
	s_lostThought = s_lostSeen = 0;
	s_lostWorks = FALSE;
	s_lostDone = 0;
	s_lostPoor = s_lostNobody = FALSE;
	s_lostLine.w = 0;
}

static void lostGhostGone( Lost &l )
{
	Drawable *ghost = l.ghost != INVALID_DRAWABLE_ID && TheGameClient != nullptr ? TheGameClient->findDrawableByID( l.ghost ) : nullptr;
	if (ghost != nullptr)
		TheGameClient->destroyDrawable( ghost );
	l.ghost = INVALID_DRAWABLE_ID;
	l.tinted = -1;
	l.tagMs = 0;
}

static void lostDrop( size_t i )
{
	lostGhostGone( s_lost[i] );
	s_lost.erase( s_lost.begin() + i );
}

// ---- who builds -----------------------------------------------------------------------------------------------------
struct LostHand
{
	Object *obj;
	AIUpdateInterface *ai;
	DozerAIInterface *dozer;
	Bool used;								///< on its way for the list, or just sent
};

static void lostHandLook( Object *obj, void *userData )
{
	if (obj == nullptr || obj->isEffectivelyDead() || !obj->isKindOf( KINDOF_DOZER ) || obj->isContained() || obj->isDisabled())
		return;
	AIUpdateInterface *ai = obj->getAIUpdateInterface();
	DozerAIInterface *dozer = ai != nullptr ? ai->getDozerAIInterface() : nullptr;
	if (dozer == nullptr)
		return;
	const LostHand h = { obj, ai, dozer, FALSE };
	static_cast<std::vector<LostHand> *>( userData )->push_back( h );
}

/// What the builders' pages call this building, or null: none of them has it. Without a builder its own side's buildings count.
static const ThingTemplate *lostButton( Player *local, const ThingTemplate *thing )
{
	std::vector<LostHand> hands;
	local->iterateObjects( lostHandLook, &hands );
	if (hands.empty())
		return thing->getDefaultOwningSide() == local->getSide() ? thing : nullptr;
	const ThingTemplate *found = nullptr;
	for (size_t i = 0; i < hands.size() && found == nullptr; ++i)
		gxForBuildPages( hands[i].obj, [&found, thing]( const CommandSet *page )
		{
			for (Int k = 0; k < MAX_COMMANDS_PER_SET && found == nullptr; ++k)
			{
				const CommandButton *button = page->getCommandButton( k );
				if (gxIsBuildButton( button ) && ( button->getThingTemplate() == thing || button->getThingTemplate()->isEquivalentTo( thing ) ))
					found = button->getThingTemplate();
			}
			return found != nullptr;
		} );
	return found;
}

/// Stands idle, or does something it thought of itself (a builder that is bored repairs what is near).
static Bool lostIdle( const LostHand &h )
{
	if (h.dozer->isTaskPending( DOZER_TASK_BUILD ))
		return FALSE;
	if (h.ai->isIdle() && !h.dozer->isAnyTaskPending())
		return TRUE;
	return h.ai->getSupplyTruckAIInterface() == nullptr && h.ai->getLastCommandSource() != CMD_FROM_PLAYER;
}

static Bool lostGathers( const LostHand &h )
{
	return h.ai->getSupplyTruckAIInterface() != nullptr && !h.dozer->isAnyTaskPending() && !h.ai->isIdle();
}

/// The nearest builder that may go there for `thing` (null = any), or null: none, or a busy one is so much nearer that it is
/// better to wait for it.
static LostHand *lostHand( std::vector<LostHand> &hands, const ThingTemplate *thing, const Coord3D &at, Bool somebodyWorks )
{
	LostHand *best = nullptr;
	Real away = 0.0f, busy = -1.0f;
	for (LostHand &h : hands)
	{
		if (thing != nullptr && !TheBuildAssistant->isPossibleToMakeUnit( h.obj, thing ))
			continue;
		const Real d = hypotf( h.obj->getPosition()->x - at.x, h.obj->getPosition()->y - at.y );
		// a builder between two sites placed with Shift has work: an order would end its list
		if (h.used || h.dozer->isTaskPending( DOZER_TASK_BUILD ) || gxHasShiftList( h.obj ))
			busy = busy < 0.0f ? d : min( busy, d );
		else if (GXRebuildLost::mayGo( lostIdle( h ) != FALSE, lostGathers( h ) != FALSE, somebodyWorks != FALSE ) && ( best == nullptr || d < away ))
		{
			best = &h;
			away = d;
		}
	}
	return best == nullptr || GXRebuildLost::betterWait( away, busy ) ? nullptr : best;
}

// ---- what is at the spot ----------------------------------------------------------------------------------------------
/// An armed enemy the player sees near it.
static Bool lostEnemyNear( const Player *local, const Coord3D &at )
{
	const Real reach = 250.0f;
	SimpleObjectIterator *iter = ThePartitionManager->iterateObjectsInRange( &at, reach, FROM_CENTER_2D );
	MemoryPoolObjectHolder hold( iter );
	for (Object *o = iter->first(); o != nullptr; o = iter->next())
	{
		if (o->isEffectivelyDead() || !o->isAbleToAttack() || o->getTeam() == nullptr || local->getRelationship( o->getTeam() ) != ENEMIES)
			continue;
		if (o->testStatus( OBJECT_STATUS_STEALTHED ) && !o->testStatus( OBJECT_STATUS_DETECTED ))
			continue;
		// the cells alone: Object::getShroudedStatus keeps what it finds, and the simulation reads that back
		const PartitionData *cells = o->friend_getConstPartitionData();
		if (cells != nullptr && cells->isAnyCellClearForPlayer( local->getPlayerIndex() ))
			return TRUE;
	}
	return FALSE;
}

/// The player's own building on the spot, holes aside; `hole` = look for a hole instead.
static Object *lostOwnThere( const Lost &l, Bool hole )
{
	const Real within = max( 10.0f, l.thing->getTemplateGeometryInfo().getMajorRadius() * 0.7f );
	SimpleObjectIterator *iter = ThePartitionManager->iterateObjectsInRange( &l.at, within, FROM_CENTER_2D );
	MemoryPoolObjectHolder hold( iter );
	for (Object *o = iter->first(); o != nullptr; o = iter->next())
		if (!o->isEffectivelyDead() && o->isLocallyControlled() && ( o->isKindOf( KINDOF_REBUILD_HOLE ) != FALSE ) == ( hole != FALSE )
				&& ( hole || o->isKindOf( KINDOF_STRUCTURE ) ) && !o->isKindOf( KINDOF_MINE ))
			return o;
	return nullptr;
}

static Int &lostAgain( const Coord3D &at )
{
	for (LostPast &p : s_lostPast)
		if (GXRebuildLost::sameSpot( p.at.x, p.at.y, at.x, at.y, 10.0f ))
			return p.again;
	if (s_lostPast.size() >= 2 * LOST_MOST)
		s_lostPast.erase( s_lostPast.begin() );
	const LostPast p = { at, -1 };
	s_lostPast.push_back( p );
	return s_lostPast.back().again;
}

static void lostRest( Lost &l, UnsignedInt frame )
{
	Int &again = lostAgain( l.at );
	l.again = ++again;
	l.since = frame;
	l.notBefore = frame + GXRebuildLost::restSeconds( l.again ) * LOGICFRAMES_PER_SECOND;
	l.state = LOST_WAITS;
	l.builder = l.site = INVALID_ID;
}

static void lostRead( Player *local, UnsignedInt frame )
{
	std::vector<LostNews> news;
	news.swap( s_lostNews );
	for (const LostNews &n : news)
	{
		Bool known = FALSE;
		for (Lost &l : s_lost)
			if (l.state == LOST_SITE && l.site == n.id)
			{
				lostRest( l, n.frame );
				known = TRUE;
			}
		if (!known && frame - n.frame < 5)
		{
			s_lostNews.push_back( n );		// a GLA hole stands on the map's grid only some frames after the building fell
			continue;
		}
		if (known || !n.finished || n.thing == nullptr || TheBuildAssistant->isLineBuildTemplate( n.thing ) || s_lost.size() >= LOST_MOST)
			continue;
		Lost l;
		l.serial = 0;
		l.thing = lostButton( local, n.thing );
		if (l.thing == nullptr)
			continue;
		l.at = n.at;
		l.angle = n.angle;
		l.blocked = FALSE;
		l.sent = 0;
		l.ghost = INVALID_DRAWABLE_ID;
		l.tinted = -1;
		l.cost = l.thing->calcCostToBuild( local );
		l.why = LOSTWHY_NONE;
		l.place = 0;
		l.tag = Rect{ 0, 0, 0, 0 };
		l.tagMs = 0;
		if (!n.hole && lostOwnThere( l, TRUE ) != nullptr)
			continue;		// it puts itself up again
		for (Lost &old : s_lost)
			if (old.thing == l.thing && GXRebuildLost::sameSpot( old.at.x, old.at.y, l.at.x, l.at.y, 10.0f ))
			{
				if (old.state == LOST_WAITS)
					lostRest( old, n.frame );
				known = TRUE;
			}
		if (known)
			continue;
		l.serial = ++s_lostSerial;
		lostRest( l, n.frame );
		s_lost.push_back( l );
		fprintf( stderr, "[GXLOST] f=%u lost %s at %.0f %.0f, $%d, time %d\n", n.frame, l.thing->getName().str(), l.at.x, l.at.y, l.cost, l.again + 1 );
	}
}

// ---- the orders -----------------------------------------------------------------------------------------------------
static Bool lostSpotSeen( const Player *local, const Lost &l )
{
	return ThePartitionManager->getShroudStatusForPlayer( local->getPlayerIndex(), &l.at ) == CELLSHROUD_CLEAR;
}

/// Puts the site down, as a click with this builder would. FALSE = something is in the way; the spot is tried again later.
static Bool lostPlace( Lost &l, Object *builder, UnsignedInt frame )
{
	const LegalBuildCode code = TheBuildAssistant->isLocationLegalToBuild( &l.at, l.thing, l.angle, BuildAssistant::TERRAIN_RESTRICTIONS
		| BuildAssistant::CLEAR_PATH | BuildAssistant::NO_OBJECT_OVERLAP | BuildAssistant::SHROUD_REVEALED, builder, nullptr );
	l.blocked = code != LBC_OK;
	if (l.blocked)
	{
		TheTerrainVisual->removeAllBibs();		// the check marks what is in the way, for a player who is placing
		l.state = LOST_WAITS;
		l.builder = INVALID_ID;
		l.notBefore = frame + 3 * LOGICFRAMES_PER_SECOND;
		fprintf( stderr, "[GXLOST] f=%u %s at %.0f %.0f blocked, code %d\n", frame, l.thing->getName().str(), l.at.x, l.at.y, (Int)code );
		return FALSE;
	}
	orderTo( builder->getID() );
	GameMessage *msg = TheMessageStream->appendMessage( GameMessage::MSG_DOZER_CONSTRUCT );
	msg->appendIntegerArgument( l.thing->getTemplateID() );
	msg->appendLocationArgument( l.at );
	msg->appendRealArgument( l.angle );
	orderBack();
	l.state = LOST_ORDERED;
	l.builder = builder->getID();
	l.sent = frame;
	fprintf( stderr, "[GXLOST] f=%u %u builds %s at %.0f %.0f\n", frame, (unsigned)l.builder, l.thing->getName().str(), l.at.x, l.at.y );
	return TRUE;
}

static void lostSend( const Player *local, Lost &l, Object *builder, UnsignedInt frame )
{
	if (lostSpotSeen( local, l ))
	{
		lostPlace( l, builder, frame );
		return;
	}
	// the game refuses a building where the fog lies: there first
	orderTo( builder->getID() );
	TheMessageStream->appendMessage( GameMessage::MSG_DO_MOVETO )->appendLocationArgument( l.at );
	orderBack();
	l.state = LOST_WALK;
	l.builder = builder->getID();
	l.sent = frame;
	fprintf( stderr, "[GXLOST] f=%u %u walks to %s at %.0f %.0f\n", frame, (unsigned)l.builder, l.thing->getName().str(), l.at.x, l.at.y );
}

static void lostBackInLine( Lost &l, UnsignedInt frame, Int seconds )
{
	l.state = LOST_WAITS;
	l.builder = INVALID_ID;
	l.notBefore = max( l.notBefore, frame + seconds * LOGICFRAMES_PER_SECOND );
}

/// Where each one stands. FALSE = it is off the list.
static Bool lostFollow( const Player *local, Lost &l, UnsignedInt frame )
{
	if (l.state == LOST_SITE)
	{
		const Object *site = TheGameLogic->findObjectByID( l.site );
		if (site == nullptr || site->isEffectivelyDead())
			return FALSE;			// called off by the player: shot down, its news has put it back in line already (lostRead)
		if (site->testStatus( OBJECT_STATUS_SOLD ))
			return FALSE;
		if (site->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ))
			return TRUE;
		++s_lostDone;
		return FALSE;
	}
	const Object *there = lostOwnThere( l, FALSE );
	if (there != nullptr)
	{
		const Bool same = there->getTemplate() == l.thing || there->getTemplate()->isEquivalentTo( l.thing );
		if (!same || !there->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ))
			return FALSE;			// the player put something there
		l.state = LOST_SITE;
		l.site = there->getID();
		l.blocked = FALSE;
		lostGhostGone( l );
		return TRUE;
	}
	if (l.state == LOST_ORDERED)
	{
		if (frame - l.sent > 2 * LOGICFRAMES_PER_SECOND)
			lostBackInLine( l, frame, 3 );
		return TRUE;
	}
	if (l.state != LOST_WALK)
		return TRUE;
	Object *builder = TheGameLogic->findObjectByID( l.builder );
	AIUpdateInterface *ai = builder != nullptr && !builder->isEffectivelyDead() ? builder->getAIUpdateInterface() : nullptr;
	DozerAIInterface *dozer = ai != nullptr ? ai->getDozerAIInterface() : nullptr;
	if (dozer == nullptr || dozer->isAnyTaskPending())
	{
		lostBackInLine( l, frame, 0 );		// dead, or the player needs it elsewhere
		return TRUE;
	}
	if (frame - l.sent < LOGICFRAMES_PER_SECOND)
		return TRUE;
	const Coord3D *goal = ai->isIdle() ? nullptr : ai->getGoalPosition();
	if (goal != nullptr && !GXRebuildLost::sameSpot( goal->x, goal->y, l.at.x, l.at.y, 200.0f ))
		lostBackInLine( l, frame, 0 );		// sent somewhere else by hand
	else if (lostSpotSeen( local, l ))
		lostPlace( l, builder, frame );
	else if (goal == nullptr)
	{
		l.blocked = TRUE;									// it stands still and does not see it
		lostBackInLine( l, frame, 10 );
	}
	return TRUE;
}

static Bool lostSiteAlone( const Lost &l )
{
	const Object *site = TheGameLogic->findObjectByID( l.site );
	const Object *builder = site != nullptr ? TheGameLogic->findObjectByID( site->getBuilderID() ) : nullptr;
	if (site == nullptr || builder == nullptr || builder->isEffectivelyDead())
		return site != nullptr;
	const AIUpdateInterface *ai = builder->getAIUpdateInterface();
	DozerAIInterface *dozer = ai != nullptr ? const_cast<AIUpdateInterface *>( ai )->getDozerAIInterface() : nullptr;
	return dozer == nullptr || !dozer->isTaskPending( DOZER_TASK_BUILD ) || dozer->getTaskTarget( DOZER_TASK_BUILD ) != l.site;
}

static void lostStop()
{
	s_lostWorks = FALSE;
	for (Lost &l : s_lost)
	{
		if (l.state == LOST_WALK)
			l.state = LOST_WAITS;
		l.why = LOSTWHY_NONE;
		l.place = 0;
	}
}

static void lostThink( Player *local, UnsignedInt frame )
{
	for (size_t i = s_lost.size(); i-- > 0; )
		if (!lostFollow( local, s_lost[i], frame ))
			lostDrop( i );

	std::vector<LostHand> hands;
	local->iterateObjects( lostHandLook, &hands );
	for (LostHand &h : hands)
		for (const Lost &l : s_lost)
			h.used = h.used || ( ( l.state == LOST_WALK || l.state == LOST_ORDERED ) && l.builder == h.obj->getID() );

	const Int count = (Int)s_lost.size();
	const Bool powerIsLow = local->getEnergy() != nullptr && !local->getEnergy()->hasSufficientPower();
	std::vector<GXRebuildLost::Want> want( count );
	long long promised = 0;
	Bool somebodyWorks = FALSE;
	for (Int i = 0; i < count; ++i)
	{
		Lost &l = s_lost[i];
		l.cost = l.thing->calcCostToBuild( local );
		l.why = LOSTWHY_NONE;
		l.place = 0;
		GXRebuildLost::Want &w = want[i];
		w.rank = GXRebuildLost::rankOf( l.thing->isKindOf( KINDOF_FS_POWER ) || l.thing->getEnergyProduction() > 0, powerIsLow != FALSE,
			l.thing->isKindOf( KINDOF_COMMANDCENTER ), l.thing->isKindOf( KINDOF_FS_BASE_DEFENSE ) );
		w.serial = l.serial;
		w.cost = l.cost;
		w.taken = l.state != LOST_WAITS;
		w.can = FALSE;
		w.danger = FALSE;
		if (l.state == LOST_WALK || l.state == LOST_ORDERED)
			promised += l.cost;
		if (w.taken)
			somebodyWorks = somebodyWorks || l.state != LOST_SITE || !lostSiteAlone( l );
		if (!s_lostWorks)
			continue;
		if (l.state == LOST_WALK && lostEnemyNear( local, l.at ))
		{
			orderTo( l.builder );
			TheMessageStream->appendMessage( GameMessage::MSG_DO_STOP );
			orderBack();
			lostBackInLine( l, frame, 5 );
			w.taken = FALSE;
		}
		if (w.taken)
			continue;
		for (size_t h = 0; h < hands.size() && !w.can; ++h)
		{
			const CanMakeType make = TheBuildAssistant->canMakeUnit( hands[h].obj, l.thing );
			w.can = make == CANMAKE_OK || make == CANMAKE_NO_MONEY;
		}
		const Bool rests = frame < l.notBefore, enemy = lostEnemyNear( local, l.at );
		w.danger = rests || enemy;
		l.why = enemy ? LOSTWHY_ENEMY : rests ? ( l.blocked ? LOSTWHY_BLOCKED : LOSTWHY_REST ) : !w.can && !hands.empty() ? LOSTWHY_NEEDS : LOSTWHY_NONE;
	}
	s_lostPoor = s_lostNobody = FALSE;
	if (!s_lostWorks)
		return;
	if (count == 0)
	{
		lostStop();
		TheInGameUI->messageNoFormat( UnicodeString( L"Everything you lost is rebuilt" ) );
		fprintf( stderr, "[GXLOST] f=%u all done, %d\n", frame, s_lostDone );
		return;
	}
	s_lostNobody = hands.empty();

	// a site whose builder died or was called away
	for (Lost &l : s_lost)
	{
		if (l.state != LOST_SITE || frame - l.sent < 2 * LOGICFRAMES_PER_SECOND || !lostSiteAlone( l ) || lostEnemyNear( local, l.at ))
			continue;
		LostHand *h = lostHand( hands, nullptr, l.at, somebodyWorks );
		if (h == nullptr)
			continue;
		h->used = somebodyWorks = TRUE;
		l.sent = frame;
		orderTo( h->obj->getID() );
		TheMessageStream->appendMessage( GameMessage::MSG_RESUME_CONSTRUCTION )->appendObjectIDArgument( l.site );
		orderBack();
		fprintf( stderr, "[GXLOST] f=%u %u goes on with %s\n", frame, (unsigned)h->obj->getID(), l.thing->getName().str() );
	}

	std::vector<Int> line( count );
	const Int inLine = GXRebuildLost::lineUp( want.data(), count, line.data() );
	const long long money = (long long)local->getMoney()->countMoney();
	Int place = 0;
	Bool open = TRUE;				// the first one that cannot be paid closes the till: nothing cheaper jumps ahead
	for (Int k = 0; k < inLine; ++k)
	{
		Lost &l = s_lost[line[k]];
		if (open && !GXRebuildLost::pays( money, promised, l.cost ))
		{
			open = FALSE;
			s_lostPoor = TRUE;
		}
		LostHand *h = open ? lostHand( hands, l.thing, l.at, somebodyWorks ) : nullptr;
		if (h != nullptr)
		{
			lostSend( local, l, h->obj, frame );
			if (l.state != LOST_WAITS)
			{
				h->used = somebodyWorks = TRUE;
				promised += l.cost;
				continue;
			}
			l.why = LOSTWHY_BLOCKED;
			continue;
		}
		l.place = ++place;
	}
}

// ---- the pictures -----------------------------------------------------------------------------------------------------
static Bool lostShows()
{
	return inMatch() && s_lostOn == 1 && !gxPhotoOn() && !girlFilm();
}

static void lostGhosts( const Player *local, UnsignedInt frame )
{
	static const RGBColor blue = { 0.05f, 0.30f, 0.65f }, red = { 0.65f, 0.08f, 0.05f };
	const Bool show = lostShows();
	for (Lost &l : s_lost)
	{
		if (l.state == LOST_SITE)
			continue;
		Drawable *ghost = l.ghost != INVALID_DRAWABLE_ID ? TheGameClient->findDrawableByID( l.ghost ) : nullptr;
		if (ghost == nullptr)
		{
			if (frame - l.since < 3 * LOGICFRAMES_PER_SECOND)		// the old one is still falling down
				continue;
			ghost = TheThingFactory->newDrawable( l.thing, DRAWABLE_STATUS_NO_STATE_PARTICLES | DRAWABLE_STATUS_NO_SAVE | DRAWABLE_STATUS_GX_GHOST );
			if (ghost == nullptr)
				continue;
			ghost->enableAmbientSound( FALSE );
			ghost->setShadowsEnabled( FALSE );
			ghost->setIndicatorColor( TheGlobalData->m_timeOfDay == TIME_OF_DAY_NIGHT ? local->getPlayerNightColor() : local->getPlayerColor() );
			Coord3D at = l.at;
			at.z = TheTerrainLogic->getGroundHeight( at.x, at.y );
			ghost->setPosition( &at );
			ghost->setOrientation( l.angle );
			ghost->setDrawableOpacity( 0.45f );
			l.ghost = ghost->getID();
			l.tinted = -1;
		}
		const Int tint = l.why == LOSTWHY_ENEMY || l.why == LOSTWHY_REST ? 1 : 0;
		if (tint != l.tinted)
		{
			ghost->colorTint( tint == 1 ? &red : &blue );
			l.tinted = tint;
		}
		ghost->setDrawableHidden( !show );
	}
}

/// InGameUI::update's hook.
static void lostUpdate()
{
	if (!inMatch() || TheGameClient == nullptr || ThePartitionManager == nullptr || ThePlayerList == nullptr)
		return;
	const UnsignedInt frame = TheGameLogic->getFrame();
	if (frame < s_lostSeen)
		lostNewMatch();
	s_lostSeen = frame;
	Player *local = ThePlayerList->getLocalPlayer();
	if (!lostOn() || local == nullptr || !local->isPlayerActive())
	{
		while (!s_lost.empty())
			lostDrop( s_lost.size() - 1 );
		s_lostNews.clear();
		s_lostWorks = FALSE;
		return;
	}
	if (!s_lostNews.empty())
		lostRead( local, frame );
	if (!s_lost.empty() || s_lostWorks)
	{
		if (frame - s_lostThought >= (UnsignedInt)LOGICFRAMES_PER_SECOND / 2)
		{
			s_lostThought = frame;
			lostThink( local, frame );
		}
		lostGhosts( local, frame );
	}
}

static Rect lostTagRect( const Lost &l, Int w, Int h )
{
	Rect r = { 0, 0, 0, 0 };
	Coord3D top = l.at;
	top.z = TheTerrainLogic->getGroundHeight( top.x, top.y ) + l.thing->getTemplateGeometryInfo().getMaxHeightAbovePosition();
	ICoord2D at;
	if (TheTacticalView->worldToScreenTriReturn( &top, &at ) == View::WTS_INSIDE_FRUSTUM)
		r = Rect{ at.x - w / 2, at.y - h - S( 4 ), w, h };
	return r;
}

/// The line round its footprint.
static void lostFoot( const Lost &l, Color colour )
{
	const GeometryInfo &shape = l.thing->getTemplateGeometryInfo();
	const Real a = shape.getMajorRadius(), b = shape.getGeomType() == GEOMETRY_BOX ? shape.getMinorRadius() : a;
	const Real c = cosf( l.angle ), s = sinf( l.angle );
	static const Int sx[4] = { 1, -1, -1, 1 }, sy[4] = { 1, 1, -1, -1 };
	ICoord2D p[4];
	for (Int i = 0; i < 4; ++i)
	{
		Coord3D w;
		w.x = l.at.x + sx[i] * a * c - sy[i] * b * s;
		w.y = l.at.y + sx[i] * a * s + sy[i] * b * c;
		w.z = TheTerrainLogic->getGroundHeight( w.x, w.y ) + 1.0f;
		if (TheTacticalView->worldToScreenTriReturn( &w, &p[i] ) == View::WTS_INVALID)
			return;
	}
	for (Int i = 0; i < 4; ++i)
		TheDisplay->drawLine( p[i].x, p[i].y, p[(i + 1) % 4].x, p[(i + 1) % 4].y, (Real)max( 1, S( 2 ) ), colour );
}

/// The prices, before the windows paint: the bar lies over them.
static void drawLostTags()
{
	if (s_lost.empty() || !lostShows() || TheTacticalView == nullptr || TheTerrainLogic == nullptr || TheInGameUI->isQuitMenuVisible())
		return;
	const MouseIO *mouse = TheMouse != nullptr ? TheMouse->getMouseStatus() : nullptr;
	Coord3D ground;
	const Bool pointing = mouse != nullptr && !modalUp() && TheTacticalView->screenToTerrain( &mouse->pos, &ground );
	const Lost *hot = nullptr;
	const Int pad = S( 6 ), h = th( 13 ) + 2 * S( 3 );
	for (Lost &l : s_lost)
	{
		if (l.ghost == INVALID_DRAWABLE_ID)
			continue;
		const Bool going = l.state == LOST_WALK || l.state == LOST_ORDERED, waits = l.why == LOSTWHY_ENEMY || l.why == LOSTWHY_REST;
		lostFoot( l, waits ? GameMakeColor( 255, 96, 80, 220 ) : GameMakeColor( 130, 225, 255, 220 ) );
		const Int slot = (Int)( l.serial % LOST_MOST ), cost = l.cost, place = l.place, why = l.why;
		const long long key = (long long)cost * 1000 + place * 10 + ( going ? 9 : why );
		DisplayString *text = txt( "lost.tag", slot, 13, TRUE, key, [cost, place, why, going]() {
			UnicodeString u;
			const std::wstring price = groupedAmount( cost, FALSE, TRUE ).c_str();
			if (going)
				u = L"On the way";
			else if (why == LOSTWHY_ENEMY)
				u = L"Enemy near, waiting";
			else if (why == LOSTWHY_REST)
				u = L"Just lost, waiting";
			else if (why == LOSTWHY_BLOCKED)
				u = L"Can't build here now";
			else if (why == LOSTWHY_NEEDS)
				u = L"Needs another building";
			else if (place == 1)
				u.format( L"Next  %ls", price.c_str() );
			else if (place == 2 || place == 3)
				u.format( place == 2 ? L"2nd  %ls" : L"3rd  %ls", price.c_str() );
			else if (place > 3)
				u.format( L"%dth  %ls", place, price.c_str() );
			else
				u = price.c_str();
			return u;
		} );
		l.tag = lostTagRect( l, tw( text ) + 2 * pad, h );
		if (l.tag.w <= 0)
			continue;
		l.tagMs = timeGetTime();
		if (hot == nullptr && ( mouseIn( l.tag ) || ( pointing && GXRebuildLost::sameSpot( ground.x, ground.y, l.at.x, l.at.y,
				l.thing->getTemplateGeometryInfo().getMajorRadius() ) ) ))
		{
			hot = &l;		// drawn last, as a card
			continue;
		}
		fill( l.tag, GameMakeColor( 10, 22, 44, 216 ) );
		box( l.tag, waits ? red() : place == 1 || going ? green() : steelDim() );
		put( text, l.tag.x + pad, l.tag.y + S( 3 ), waits ? red() : place == 1 || going ? green() : why != LOSTWHY_NONE ? label() : amber() );
	}
	if (hot == nullptr)
		return;
	Lost &l = const_cast<Lost &>( *hot );
	const ThingTemplate *thing = l.thing;
	DisplayString *name = txt( "lost.name", 0, 14, TRUE, (long long)(intptr_t)thing, [thing]() { return thing->getDisplayName(); } );
	DisplayString *price = number( "lost.price", 0, 14, TRUE, l.cost, FALSE, TRUE );
	DisplayString *how = fixed( "lost.how", 11, FALSE, L"Right click here: forget it" );
	const Int wide = max( tw( name ) + S( 12 ) + tw( price ), tw( how ) ) + 2 * S( 8 );
	l.tag = lostTagRect( l, wide, th( 14 ) + th( 11 ) + 2 * S( 5 ) + S( 2 ) );
	fill( l.tag, GameMakeColor( 10, 22, 44, 240 ) );
	box( l.tag, mouseIn( l.tag ) ? white() : steel() );
	put( name, l.tag.x + S( 8 ), l.tag.y + S( 5 ), white() );
	putR( price, l.tag.x + l.tag.w - S( 8 ), l.tag.y + S( 5 ), amber() );
	put( how, l.tag.x + S( 8 ), l.tag.y + S( 5 ) + th( 14 ) + S( 2 ), label() );
}

/// Under the objective list: how many, what they cost, the key.
static void drawLostLine()
{
	if (( s_lost.empty() && !s_lostWorks ) || !lostShows() || TheInGameUI->isQuitMenuVisible())
		return;
	Int y = S( 128.0f );
	if (s_objTab.w > 0 && timeGetTime() - s_objDrawnMs < 300)
		y = ( s_objBody.w > 0 ? s_objBody.y + s_objBody.h : s_objTab.y + s_objTab.h ) + S( 4 );
	const Int pad = S( 10 );
	const Rect r = { S( 8.0f ), y, S( 330.0f ), th( 14 ) + th( 11 ) + 2 * S( 5 ) + S( 2 ) };
	Int waiting = 0, sites = 0, going = 0, dear = 0, held = 0, blocked = 0;
	for (const Lost &l : s_lost)
	{
		if (l.state == LOST_SITE)
		{
			++sites;
			continue;
		}
		++waiting;
		dear += l.cost;
		going += l.state != LOST_WAITS ? 1 : 0;
		held += l.why == LOSTWHY_ENEMY || l.why == LOSTWHY_REST ? 1 : 0;
		blocked += l.why == LOSTWHY_BLOCKED ? 1 : 0;
	}
	if (waiting == 0 && !s_lostWorks)
		return;			// what is left is being put up
	const Bool over = mouseIn( r ) && !modalUp();
	fill( r, GameMakeColor( 10, 22, 44, over ? 244 : 216 ) );
	fill( r.x, r.y, S( 3.0f ), r.h, s_lostWorks ? green() : accent() );
	box( r, over ? white() : steelDim() );
	const Int top = r.y + S( 5 ), low = top + th( 14 ) + S( 2 ), left = r.x + pad, right = r.x + r.w - pad;
	const Int all = waiting + sites + s_lostDone, up = s_lostDone;
	if (s_lostWorks)
		put( txt( "lost.work", 0, 14, TRUE, up * 1000 + all, [up, all]() {
			UnicodeString u;
			u.format( L"REBUILT  %d of %d", up, all );
			return u;
		} ), left, top, white() );
	else
		put( txt( "lost.list", 0, 14, TRUE, waiting, [waiting]() {
			UnicodeString u;
			u.format( L"LOST BUILDINGS  %d", waiting );
			return u;
		} ), left, top, white() );
	if (dear > 0)
		putR( number( "lost.sum", 0, 14, TRUE, dear, FALSE, TRUE ), right, top, s_lostPoor ? red() : amber() );
	const Int what = !s_lostWorks ? 0 : s_lostNobody ? 1 : s_lostPoor ? 2 : sites + going > 0 ? 3 : held > 0 ? 4 : blocked > 0 ? 5 : 6;
	static const wchar_t *const words[] = { L"Right click a price: forget it", L"No builder left", L"Waiting for money", L"Builders at work",
		L"Waiting: fighting there", L"One can't be built now",
		L"Waiting for a free builder" };
	static const char *const ids[] = { "lost.w0", "lost.w1", "lost.w2", "lost.w3", "lost.w4", "lost.w5", "lost.w6" };
	put( fixed( ids[what], 11, FALSE, words[what] ), left, low, what == 1 || what == 2 || what == 4 ? red() : label() );
	const char *const key = gxRebuildKeyText();
	const Bool works = s_lostWorks;
	putR( txt( "lost.key", 0, 11, TRUE, works ? 1 : 0, [key, works]() {
		UnicodeString u;
		u.format( works ? L"%hs: stop" : L"%hs: rebuild", key[0] != 0 ? key : "Click" );
		return u;
	} ), right, low, accent() );
	s_lostLine = r;
	s_lostLineMs = timeGetTime();
}

/// A price tag or the line under the mouse.
static Bool lostUnder( Int x, Int y, const void **what )
{
	const UnsignedInt now = timeGetTime();
	if (s_lostLine.w > 0 && now - s_lostLineMs < 300 && s_lostLine.contains( x, y ))
	{
		*what = &s_lostLineMark;
		return TRUE;
	}
	for (const Lost &l : s_lost)
		if (l.tag.w > 0 && l.tagMs != 0 && now - l.tagMs < 300 && l.tag.contains( x, y ))
		{
			*what = &s_lostMark[l.serial % LOST_MOST];
			return TRUE;
		}
	return FALSE;
}

/// TRUE = the click was for one of these.
static Bool lostClick( const void *what, Int button )
{
	if (what == &s_lostLineMark)
	{
		if (button == 1)
			gxRebuildKey();
		return TRUE;
	}
	for (Int i = 0; i < LOST_MOST; ++i)
	{
		if (what != &s_lostMark[i])
			continue;
		for (size_t k = 0; button == 2 && k < s_lost.size(); ++k)
			if ((Int)( s_lost[k].serial % LOST_MOST ) == i)
			{
				fprintf( stderr, "[GXLOST] forgotten: %s\n", s_lost[k].thing->getName().str() );
				lostDrop( k );
				AudioEventRTS click( "GUIClick" );
				TheAudio->addAudioEvent( &click );
				break;
			}
		return TRUE;
	}
	return FALSE;
}

static const char *lostKey()
{
	if (!inMatch() || !lostOn())
		return "rebuild: off";
	if (s_lostWorks)
	{
		lostStop();
		fprintf( stderr, "[GXLOST] stopped\n" );
		return "rebuild: stopped";
	}
	if (s_lost.empty())
	{
		TheInGameUI->messageNoFormat( UnicodeString( L"You have lost no building" ) );
		return "rebuild: nothing lost";
	}
	s_lostWorks = TRUE;
	s_lostDone = 0;
	s_lostThought = TheGameLogic->getFrame() - LOGICFRAMES_PER_SECOND;		// at once
	AudioEventRTS click( "GUIClick" );
	TheAudio->addAudioEvent( &click );
	fprintf( stderr, "[GXLOST] started, %d on the list\n", (Int)s_lost.size() );
	return "rebuild: started";
}

static void lostTold( const Object *obj )
{
	const Bool hole = obj->isKindOf( KINDOF_REBUILD_HOLE );
	if (( !hole && !obj->isKindOf( KINDOF_STRUCTURE ) ) || !obj->isLocallyControlled() || s_lostOn == 0 || s_lostNews.size() >= LOST_MOST
			|| TheGameLogic == nullptr || TheGameLogic->isClearingGameData())
		return;
	LostNews n;
	n.thing = obj->getTemplate();
	if (hole)
	{
		const RebuildHoleBehaviorInterface *behavior = RebuildHoleBehavior::getRebuildHoleBehaviorInterfaceFromObject( const_cast<Object *>( obj ) );
		n.thing = behavior != nullptr ? behavior->getRebuildTemplate() : nullptr;
	}
	n.at = *obj->getPosition();
	n.angle = obj->getOrientation();
	n.id = obj->getID();
	n.frame = TheGameLogic->getFrame();
	n.finished = !obj->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION );
	n.hole = hole;
	s_lostNews.push_back( n );
}
