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

static Bool orderSees( const Object *target )
{
	Drawable *draw = target != nullptr ? const_cast<Object *>( target )->getDrawable() : nullptr;
	return draw != nullptr && !draw->getFullyObscuredByShroud()
		&& ( target->isLocallyControlled() || !target->testStatus( OBJECT_STATUS_STEALTHED ) || target->testStatus( OBJECT_STATUS_DETECTED ) );
}

/// Where its mark goes: on the target as long as the player sees it, else where it was when the order was given.
static Coord3D orderSpot( const GXWaitingOrder &o )
{
	Coord3D at = o.at;
	const Object *target = o.target != INVALID_ID ? TheGameLogic->findObjectByID( o.target ) : nullptr;
	if (orderSees( target ))
		at = *target->getPosition();
	at.z = TheTerrainLogic->getGroundHeight( at.x, at.y ) + 1.0f;
	return at;
}

struct OrderMark
{
	const GXWaitingOrder *order;	///< null = what the units do now
	GXOrderQueue::Kind kind;
	GameMessage::Type type;
	Coord3D at;
	Int number;
};

/// What a unit does now, as a mark. FALSE = nothing that has a place on the ground.
static Bool orderNow( const Object *unit, OrderMark *m )
{
	AIUpdateInterface *ai = const_cast<Object *>( unit )->getAIUpdateInterface();
	const Object *target = nullptr;
	m->order = nullptr;
	m->number = 1;
	switch (ai->getAIStateType())
	{
		case AI_MOVE_TO:
			m->kind = GXOrderQueue::KIND_MOVE;
			m->type = GameMessage::MSG_DO_MOVETO;
			break;
		case AI_ATTACK_MOVE_TO:
			m->kind = GXOrderQueue::KIND_MOVE;
			m->type = GameMessage::MSG_DO_ATTACKMOVETO;
			break;
		case AI_ATTACK_OBJECT:
		case AI_FORCE_ATTACK_OBJECT:
		case AI_ATTACK_AND_FOLLOW_OBJECT:
			m->kind = GXOrderQueue::KIND_FIGHT;
			m->type = GameMessage::MSG_DO_ATTACK_OBJECT;
			target = ai->getGoalObject();
			break;
		case AI_ENTER:
			m->kind = GXOrderQueue::KIND_WORK;
			m->type = GameMessage::MSG_ENTER;
			target = ai->getGoalObject();
			break;
		case AI_GET_REPAIRED:
			m->kind = GXOrderQueue::KIND_WORK;
			m->type = GameMessage::MSG_GET_REPAIRED;
			target = ai->getGoalObject();
			break;
		default:
			return FALSE;
	}
	if (m->kind == GXOrderQueue::KIND_MOVE)
	{
		const Coord3D *goal = ai->getGoalPosition();
		if (goal == nullptr || ( goal->x == 0.0f && goal->y == 0.0f ))
			return FALSE;
		m->at = *goal;
	}
	else if (orderSees( target ))
		m->at = *target->getPosition();
	else
		return FALSE;
	m->at.z = TheTerrainLogic->getGroundHeight( m->at.x, m->at.y ) + 1.0f;
	return TRUE;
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
	std::vector<OrderMark> marks;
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
		const OrderMark *before = nullptr;
		for (const OrderMark &m : marks)
			if (m.order != nullptr && std::find( m.order->units.begin(), m.order->units.end(), lead->getID() ) != m.order->units.end())
				before = &m;
		Coord3D from = before != nullptr ? before->at : *lead->getPosition();
		Int number = before != nullptr ? before->number + 1 : 1;
		if (before == nullptr && lead->getAIUpdateInterface() != nullptr && gxOrderQueueBusy( lead ))
		{
			// 1 is what it does now
			number = 2;
			OrderMark now;
			if (orderNow( lead, &now ))
			{
				orderLine( from, now.at, orderColour( now.kind, 170 ) );
				from = now.at;
				marks.push_back( now );
			}
		}
		OrderMark m;
		m.order = &o;
		m.kind = o.kind;
		m.type = o.type;
		m.at = orderSpot( o );
		m.number = number;
		orderLine( from, m.at, orderColour( o.kind, 170 ) );
		marks.push_back( m );
	}
	const Int pad = S( 6 ), h = th( 13 ) + 2 * S( 3 );
	std::vector<Rect> used;
	for (size_t i = 0; i < marks.size(); ++i)
	{
		const OrderMark &m = marks[i];
		ICoord2D at;
		if (TheTacticalView->worldToScreenTriReturn( &m.at, &at ) != View::WTS_INSIDE_FRUSTUM)
			continue;
		const Color colour = orderColour( m.kind, 255 );
		const Int dot = S( 4 );
		fill( at.x - dot, at.y - dot, 2 * dot, 2 * dot, colour );
		const Int number = m.number;
		const wchar_t *const word = orderWord( m.type );
		DisplayString *text = txt( "orders.mark", (Int)i, 13, TRUE, (long long)m.type * 100 + number, [number, word]() {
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
