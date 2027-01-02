// ---------------------------------------------------------------------------------------------------------------------
// The stance chip (GameLogic/GXStance.h; included once, inside GXSpectatorHud.inl's namespace): three parts above the
// right end of the economy row while the player has units of his own selected that can fight. The lit part is their
// stance; a click on a part orders it (MSG_GX_STANCE). GXHud.ini "UnitStances = 0": no chip, no stances.
// "StanceSymbols = 0": the parts carry words (FREE / STAND / HOLD) instead of drawn symbols.
// ---------------------------------------------------------------------------------------------------------------------
static Int s_stanceOn = -1;						///< -1 = not read yet for this match
static Int s_stanceSymbols = 1;
static Rect s_stancePart[GXStanceRule::STANCES];
static Bool s_stanceUp = FALSE, s_stancePress = FALSE;
static UnsignedInt s_stanceDrawnMs = 0;

static Bool stanceOn()
{
	if (s_stanceOn < 0)
	{
		s_stanceOn = gxHudSetting( "UnitStances", 1 ) != 0 ? 1 : 0;
		s_stanceSymbols = gxHudSetting( "StanceSymbols", 1 ) != 0 ? 1 : 0;
		fprintf( stderr, "[GXSTANCE] unit stances %d, symbols %d\n", s_stanceOn, s_stanceSymbols );
	}
	return s_stanceOn == 1;
}

static Color stanceColor( Int stance )
{
	return stance == GXStanceRule::HOLD ? red() : stance == GXStanceRule::STAND ? amber() : green();
}

static void stanceRing( Int cx, Int cy, Real r, Real thick, Color c )
{
	const Int parts = 20;
	Int px = cx + (Int)( r + 0.5f ), py = cy;
	for (Int i = 1; i <= parts; ++i)
	{
		const Real a = 6.2831853f * (Real)i / (Real)parts;
		const Int nx = cx + (Int)floorf( cosf( a ) * r + 0.5f ), ny = cy + (Int)floorf( sinf( a ) * r + 0.5f );
		TheDisplay->drawLine( px, py, nx, ny, thick, c );
		px = nx;
		py = ny;
	}
}

/// The stance's symbol around (cx, cy): a crosshair (fire at will), a shield (stand ground), a barred ring (hold fire).
static void stanceSymbol( Int stance, Int cx, Int cy, Color c )
{
	const Real t = (Real)S( 2.0f );
	const Int u = S( 1.0f );
	if (stance == GXStanceRule::STAND)
	{
		const Int w = 8 * u, top = cy - 10 * u, mid = cy + 2 * u, low = cy + 10 * u;
		TheDisplay->drawLine( cx - w, top, cx + w, top, t, c );
		TheDisplay->drawLine( cx + w, top, cx + w, mid, t, c );
		TheDisplay->drawLine( cx + w, mid, cx, low, t, c );
		TheDisplay->drawLine( cx, low, cx - w, mid, t, c );
		TheDisplay->drawLine( cx - w, mid, cx - w, top, t, c );
		return;
	}
	if (stance == GXStanceRule::HOLD)
	{
		stanceRing( cx, cy, 9.5f * u, t, c );
		TheDisplay->drawLine( cx - 7 * u, cy - 7 * u, cx + 7 * u, cy + 7 * u, t, c );
		return;
	}
	stanceRing( cx, cy, 7.0f * u, t, c );
	fill( cx - u, cy - u, 2 * u, 2 * u, c );
	TheDisplay->drawLine( cx, cy - 12 * u, cx, cy - 4 * u, t, c );
	TheDisplay->drawLine( cx, cy + 4 * u, cx, cy + 12 * u, t, c );
	TheDisplay->drawLine( cx - 12 * u, cy, cx - 4 * u, cy, t, c );
	TheDisplay->drawLine( cx + 4 * u, cy, cx + 12 * u, cy, t, c );
}

static void drawStance()
{
	s_stanceUp = FALSE;
	if (!inMatch() || TheDisplay == nullptr || TheInGameUI == nullptr || TheGameLogic == nullptr || ThePlayerList == nullptr || !stanceOn())
		return;
	if (TheGameLogic->isInMultiplayerGame() || TheGameLogic->isInReplayGame() || TheInGameUI->isQuitMenuVisible())
		return;
	const Player *me = ThePlayerList->getLocalPlayer();
	Int count[GXStanceRule::STANCES] = { 0, 0, 0 };
	const DrawableList *picked = TheInGameUI->getAllSelectedDrawables();
	for (DrawableListCIt it = picked->begin(); it != picked->end(); ++it)
	{
		const Object *unit = *it != nullptr ? (*it)->getObject() : nullptr;
		if (!gxStanceCan( unit, me ))
			continue;
		const Int stance = gxStanceOf( unit->getID() );
		if (GXStanceRule::valid( stance ))
			++count[stance];
	}
	const Int lit = GXStanceRule::shown( count );
	if (lit == GXStanceRule::SHOW_NONE)
		return;
	const Rect cw = screenRect( barChild( BW_COMMAND ) ), mo = screenRect( barChild( BW_MONEY ) );
	if (cw.w <= 0)
		return;
	const Rect row = ownRowRect( cw, mo );

	static const char *const ids[GXStanceRule::STANCES] = { "stance.free", "stance.stand", "stance.hold" };
	static const char *const names[GXStanceRule::STANCES] = { "stance.nfree", "stance.nstand", "stance.nhold" };
	DisplayString *words[GXStanceRule::STANCES];
	const Bool symbols = s_stanceSymbols == 1;
	const Int pad = S( 9.0f ), h = symbols ? S( 34.0f ) : S( 24.0f ), gap = S( 2.0f );
	Int w = 0, partW[GXStanceRule::STANCES];
	for (Int i = 0; i < GXStanceRule::STANCES; ++i)
	{
		words[i] = symbols ? fixed( names[i], 12, TRUE, GXStanceRule::name( i ) ) : fixed( ids[i], 12, TRUE, GXStanceRule::shortName( i ) );
		partW[i] = symbols ? S( 44.0f ) : tw( words[i] ) + (pad * 2);
		w += partW[i] + (i > 0 ? gap : 0);
	}
	Int x = row.x + row.w - w;
	const Int y = row.y - h - S( 4.0f );
	for (Int i = 0; i < GXStanceRule::STANCES; ++i)
	{
		const Rect r = { x, y, partW[i], h };
		const Color c = stanceColor( i );
		const Bool on = i == lit, hover = mouseIn( r );
		fill( r, on ? c : GameMakeColor( 10, 16, 28, hover ? 244 : 214 ) );
		if (!on)
		{
			fill( r.x, r.y + r.h - S( 3.0f ), r.w, S( 3.0f ), count[i] > 0 ? c : steelDim() );	// a mixed selection: its stances are underlined
			if (hover)
				box( r, c );
		}
		const Color ink = on ? GameMakeColor( 8, 12, 20, 255 ) : hover ? white() : label();
		if (!symbols)
			put( words[i], r.x + pad, r.y + (r.h - th( 12 )) / 2, ink );
		else
		{
			stanceSymbol( i, r.x + r.w / 2, r.y + (r.h - (on ? 0 : S( 3.0f ))) / 2, ink );
			if (hover && !modalUp())		// the name, so nobody has to guess
			{
				const Rect tag = { row.x + row.w - tw( words[i] ) - (pad * 2), r.y - S( 22.0f ) - S( 3.0f ), tw( words[i] ) + (pad * 2), S( 22.0f ) };
				fill( tag, GameMakeColor( 10, 16, 28, 240 ) );
				box( tag, c );
				put( words[i], tag.x + pad, tag.y + (tag.h - th( 12 )) / 2, white() );
			}
		}
		s_stancePart[i] = r;
		x += r.w + gap;
	}
	s_stanceUp = TRUE;
	s_stanceDrawnMs = timeGetTime();
}

/// The mouse on the chip. A button that goes down on a part is the chip's until it comes up.
static Bool stanceMouse( const GameMessage *msg, GameMessageDisposition *out )
{
	const GameMessage::Type t = msg->getType();
	const Bool down = t == GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_DOWN || t == GameMessage::MSG_RAW_MOUSE_LEFT_DOUBLE_CLICK;
	if (!down && t != GameMessage::MSG_RAW_MOUSE_LEFT_DRAG && t != GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_UP)
		return FALSE;
	if (msg->getArgumentCount() < 1 || msg->getArgumentDataType( 0 ) != ARGUMENTDATATYPE_PIXEL)
		return FALSE;
	const ICoord2D at = msg->getArgument( 0 )->pixel;
	Int hit = -1;
	if (s_stanceUp && (UnsignedInt)timeGetTime() - s_stanceDrawnMs < 300 && !modalUp())
		for (Int i = 0; i < GXStanceRule::STANCES && hit < 0; ++i)
			if (s_stancePart[i].contains( at.x, at.y ))
				hit = i;
	*out = DESTROY_MESSAGE;
	if (down)
	{
		s_stancePress = hit >= 0;
		return s_stancePress;
	}
	if (t == GameMessage::MSG_RAW_MOUSE_LEFT_DRAG)
		return s_stancePress;
	if (!s_stancePress)
		return FALSE;
	s_stancePress = FALSE;
	if (hit < 0 || TheMessageStream == nullptr)
		return TRUE;
	TheMessageStream->appendMessage( GameMessage::MSG_GX_STANCE )->appendIntegerArgument( hit );
	UnicodeString line;
	line.format( L"Stance: %ls", GXStanceRule::name( hit ) );
	TheInGameUI->messageNoFormat( line );
	GXRecorder::note( "stance.set", "stance=%d", hit );
	return TRUE;
}
