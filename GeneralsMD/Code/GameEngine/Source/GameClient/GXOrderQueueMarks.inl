// ---------------------------------------------------------------------------------------------------------------------
// Orders one after another (Common/GXOrderQueue.h): what the selected units will do next, as numbers on the ground with lines
// between them. Included once, inside GXSpectatorHud.inl's namespace. Only reads the simulation's list.
// ---------------------------------------------------------------------------------------------------------------------
enum { ORDER_MARKS_MOST = 48 };

static Color orderColour( GXOrderQueue::Kind kind, Int alpha )
{
	switch (kind)
	{
		case GXOrderQueue::KIND_FIGHT:	return GameMakeColor( 255, 96, 80, alpha );
		case GXOrderQueue::KIND_GUARD:	return GameMakeColor( 111, 190, 255, alpha );
		case GXOrderQueue::KIND_WORK:		return GameMakeColor( 240, 192, 82, alpha );
		default:												return GameMakeColor( 120, 230, 120, alpha );
	}
}

static const wchar_t *orderWord( GameMessage::Type type )
{
	switch (type)
	{
		case GameMessage::MSG_DO_ATTACKMOVETO:				return L"Attack move";
		case GameMessage::MSG_DO_ATTACK_OBJECT:
		case GameMessage::MSG_DO_FORCE_ATTACK_OBJECT:	return L"Attack";
		case GameMessage::MSG_DO_GUARD_POSITION:
		case GameMessage::MSG_DO_GUARD_OBJECT:				return L"Guard";
		case GameMessage::MSG_ENTER:									return L"Go in";
		case GameMessage::MSG_DOCK:										return L"Supplies";
		case GameMessage::MSG_GET_REPAIRED:
		case GameMessage::MSG_DO_REPAIR:							return L"Repair";
		case GameMessage::MSG_GET_HEALED:							return L"Heal";
		case GameMessage::MSG_RESUME_CONSTRUCTION:		return L"Build on";
		case GameMessage::MSG_DO_SALVAGE:							return L"Pick up";
		default:																			return L"Move";
	}
}

/// Where its mark goes: on the target as long as the player sees it, else where it was when the order was given.
static Coord3D orderSpot( const GXWaitingOrder &o )
{
	Coord3D at = o.at;
	const Object *target = o.target != INVALID_ID ? TheGameLogic->findObjectByID( o.target ) : nullptr;
	const Drawable *draw = target != nullptr ? target->getDrawable() : nullptr;
	if (draw != nullptr && !const_cast<Drawable *>( draw )->getFullyObscuredByShroud()
			&& ( target->isLocallyControlled() || !target->testStatus( OBJECT_STATUS_STEALTHED ) || target->testStatus( OBJECT_STATUS_DETECTED ) ))
		at = *target->getPosition();
	at.z = TheTerrainLogic->getGroundHeight( at.x, at.y ) + 1.0f;
	return at;
}

static void orderLine( const Coord3D &a, const Coord3D &b, Color colour )
{
	// in pieces: one end far behind the camera must not take the whole line away
	const Real dx = b.x - a.x, dy = b.y - a.y, away = hypotf( dx, dy );
	const Int pieces = min( 60, max( 1, (Int)( away / 40.0f ) ) );
	ICoord2D last;
	Bool lastIn = FALSE;
	for (Int i = 0; i <= pieces; ++i)
	{
		Coord3D w;
		w.x = a.x + dx * i / pieces;
		w.y = a.y + dy * i / pieces;
		w.z = TheTerrainLogic->getGroundHeight( w.x, w.y ) + 2.0f;
		ICoord2D p;
		const Bool in = TheTacticalView->worldToScreenTriReturn( &w, &p ) != View::WTS_INVALID;
		if (in && lastIn)
			TheDisplay->drawLine( last.x, last.y, p.x, p.y, (Real)max( 1, S( 2 ) ), colour );
		last = p;
		lastIn = in;
	}
}

static void drawOrderMarks()
{
	const std::vector<GXWaitingOrder> &list = gxOrderQueueList();
	if (list.empty() || !gxOrderQueueOn() || TheTacticalView == nullptr || TheTerrainLogic == nullptr || TheInGameUI->isQuitMenuVisible()
			|| gxPhotoOn() || girlFilm())
		return;
	struct Mark { const GXWaitingOrder *o; Coord3D at; Int number; };
	std::vector<Mark> marks;
	for (const GXWaitingOrder &o : list)
	{
		const Object *lead = nullptr;
		for (size_t k = 0; k < o.units.size() && lead == nullptr; ++k)
		{
			const Object *unit = TheGameLogic->findObjectByID( o.units[k] );
			if (unit != nullptr && unit->isLocallyControlled() && unit->getDrawable() != nullptr && unit->getDrawable()->isSelected())
				lead = unit;
		}
		if (lead == nullptr || marks.size() >= ORDER_MARKS_MOST)
			continue;
		const Mark *before = nullptr;
		for (const Mark &m : marks)
			if (std::find( m.o->units.begin(), m.o->units.end(), lead->getID() ) != m.o->units.end())
				before = &m;
		Coord3D from = before != nullptr ? before->at : *lead->getPosition();
		if (before == nullptr)
		{
			// what it does now comes first
			AIUpdateInterface *ai = const_cast<Object *>( lead )->getAIUpdateInterface();
			const Coord3D *goal = ai != nullptr && gxOrderQueueBusy( lead ) && ai->getAIStateType() == AI_MOVE_TO ? ai->getGoalPosition() : nullptr;
			if (goal != nullptr && ( goal->x != 0.0f || goal->y != 0.0f ))
			{
				orderLine( from, *goal, orderColour( GXOrderQueue::KIND_MOVE, 120 ) );
				from = *goal;
			}
		}
		Mark m;
		m.o = &o;
		m.at = orderSpot( o );
		m.number = before != nullptr ? before->number + 1 : 1;
		orderLine( from, m.at, orderColour( o.kind, 170 ) );
		marks.push_back( m );
	}
	const Int pad = S( 6 ), h = th( 13 ) + 2 * S( 3 );
	std::vector<Rect> used;
	for (size_t i = 0; i < marks.size(); ++i)
	{
		const Mark &m = marks[i];
		ICoord2D at;
		if (TheTacticalView->worldToScreenTriReturn( &m.at, &at ) != View::WTS_INSIDE_FRUSTUM)
			continue;
		const Color colour = orderColour( m.o->kind, 255 );
		const Int dot = S( 4 );
		fill( at.x - dot, at.y - dot, 2 * dot, 2 * dot, colour );
		const Int number = m.number;
		const wchar_t *const word = orderWord( m.o->type );
		DisplayString *text = txt( "orders.mark", (Int)i, 13, TRUE, (long long)m.o->type * 100 + number, [number, word]() {
			UnicodeString u;
			u.format( L"%d  %ls", number, word );
			return u;
		} );
		Rect r = { at.x + dot + S( 4 ), at.y - h / 2, tw( text ) + 2 * pad, h };
		for (const Rect &u : used)		// two orders for one spot: under each other
			if (r.x < u.x + u.w && u.x < r.x + r.w && r.y < u.y + u.h && u.y < r.y + r.h)
				r.y = u.y + u.h + S( 2 );
		used.push_back( r );
		fill( r, GameMakeColor( 10, 22, 44, 216 ) );
		box( r, colour );
		put( text, r.x + pad, r.y + S( 3 ), colour );
	}
}
