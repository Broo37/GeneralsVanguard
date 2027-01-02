// ---------------------------------------------------------------------------------------------------------------------
// The placement card (GameClient/GXPlaceCard.h; included once, inside GXSpectatorHud.inl's namespace): while a building
// is being placed, a small card at the mouse with the power left once it stands (PlacePower) and how many of the
// player's armed structures reach the spot (PlaceCover). Display only; either line can be switched off in GXHud.ini.
// ---------------------------------------------------------------------------------------------------------------------
static Int s_placeCardBits = -1;				///< -1 = not read yet for this match; 1 = power line, 2 = cover line

static Int placeCardBits()
{
	if (s_placeCardBits < 0)
	{
		const Int power = gxHudSetting( "PlacePower", 1 ) != 0 ? 1 : 0, cover = gxHudSetting( "PlaceCover", 1 ) != 0 ? 1 : 0;
		s_placeCardBits = power | (cover << 1);
		fprintf( stderr, "[GXPLACE] power after placing %d, cover at the spot %d\n", power, cover );
	}
	return s_placeCardBits;
}

static Color placeMoodColor( GXPlaceCardRule::Mood mood )
{
	return mood == GXPlaceCardRule::BAD ? red() : mood == GXPlaceCardRule::WARN ? amber() : green();
}

static void drawPlaceCard()
{
	GXPlaceCardRule::State &st = GXPlaceCardRule::state();
	if (!inMatch() || TheInGameUI == nullptr || ThePlayerList == nullptr || TheMouse == nullptr)
	{
		st.coverOn = false;
		return;
	}
	const Int bits = placeCardBits();
	st.coverOn = (bits & 2) != 0;
	const ThingTemplate *placing = bits != 0 ? TheInGameUI->getPendingPlaceType() : nullptr;
	const Player *me = ThePlayerList->getLocalPlayer();
	if (placing == nullptr || me == nullptr || modalUp() || TheInGameUI->isQuitMenuVisible())
		return;
	const ICoord2D at = TheMouse->getMouseStatus()->pos;
	const Rect cw = screenRect( barChild( BW_COMMAND ) );
	if (cw.w > 0 && at.y >= cw.y)
		return;		// the mouse is on the bar, not on the ground

	// what to say
	const Int energy = placing->getEnergyProduction();
	const Bool powerRow = (bits & 1) != 0 && GXPlaceCardRule::powerLine( energy ) && me->getEnergy() != nullptr;
	const Bool coverRow = (bits & 2) != 0 && GXPlaceCardRule::fresh( st, (UnsignedInt)timeGetTime() );
	if (!powerRow && !coverRow)
		return;

	GXPlaceCardRule::Mood edge = GXPlaceCardRule::GOOD;
	DisplayString *powerLabel = nullptr, *powerNow = nullptr, *powerArrow = nullptr, *powerThen = nullptr, *powerWarn = nullptr;
	GXPlaceCardRule::Mood powerMood = GXPlaceCardRule::GOOD;
	if (powerRow)
	{
		const GXPlaceCardRule::Power now = { me->getEnergy()->getProduction(), me->getEnergy()->getConsumption() };
		const GXPlaceCardRule::Power then = GXPlaceCardRule::after( now, energy );
		const Int left = GXPlaceCardRule::spare( now ), leftThen = GXPlaceCardRule::spare( then );
		powerMood = GXPlaceCardRule::powerMood( then );
		edge = GXPlaceCardRule::worst( edge, powerMood );
		powerLabel = fixed( "place.power", 10, TRUE, L"POWER" );
		powerNow = txt( "place.now", 0, 12, FALSE, left, [left]() {
			wchar_t text[16];
			GXPlaceCardRule::signedNumber( text, 16, left );
			return UnicodeString( text );
		} );
		powerArrow = fixed( "place.arrow", 12, FALSE, L">" );
		powerThen = txt( "place.then", 0, 12, TRUE, leftThen, [leftThen]() {
			wchar_t text[16];
			GXPlaceCardRule::signedNumber( text, 16, leftThen );
			return UnicodeString( text );
		} );
		if (powerMood == GXPlaceCardRule::BAD)
			powerWarn = fixed( "place.low", 10, TRUE, L"LOW POWER" );
		else if (powerMood == GXPlaceCardRule::WARN)
			powerWarn = fixed( "place.none", 10, TRUE, L"NOTHING SPARE" );
	}
	DisplayString *coverLabel = nullptr, *coverGround = nullptr, *coverAir = nullptr;
	if (coverRow)
	{
		const Int ground = st.cover.ground, air = st.cover.air;
		edge = GXPlaceCardRule::worst( edge, GXPlaceCardRule::coverMood( st.cover ) );
		coverLabel = fixed( "place.cover", 10, TRUE, L"COVER" );
		coverGround = txt( "place.ground", 0, 12, TRUE, ground, [ground]() {
			UnicodeString text;
			text.format( L"GROUND %d", ground );
			return text;
		} );
		coverAir = txt( "place.air", 0, 12, TRUE, air, [air]() {
			UnicodeString text;
			text.format( L"AIR %d", air );
			return text;
		} );
	}

	// where
	const Int pad = S( 8.0f ), gap = S( 7.0f ), rowH = S( 20.0f ), bar = S( 3.0f );
	const Int labelW = max( tw( powerLabel ), tw( coverLabel ) );
	const Int powerW = powerRow ? tw( powerNow ) + gap + tw( powerArrow ) + gap + tw( powerThen ) + (powerWarn != nullptr ? gap + tw( powerWarn ) : 0) : 0;
	const Int coverW = coverRow ? tw( coverGround ) + (gap * 2) + tw( coverAir ) : 0;
	const Int rows = (powerRow ? 1 : 0) + (coverRow ? 1 : 0);
	Rect card = { at.x + S( 28.0f ), at.y + S( 28.0f ), bar + pad + labelW + gap + max( powerW, coverW ) + pad, (rows * rowH) + S( 6.0f ) };
	if (card.x + card.w > (Int)TheDisplay->getWidth() - S( 4.0f ))
		card.x = at.x - S( 28.0f ) - card.w;
	if (cw.w > 0 && card.y + card.h > cw.y - S( 4.0f ))
		card.y = at.y - S( 28.0f ) - card.h;

	fill( card, GameMakeColor( 10, 16, 28, 222 ) );
	box( card, steelDim() );
	fill( card.x, card.y, bar, card.h, placeMoodColor( edge ) );
	Int y = card.y + S( 3.0f );
	const Int valueX = card.x + bar + pad + labelW + gap;
	if (powerRow)
	{
		const Int ty = y + (rowH - th( 12 )) / 2;
		put( powerLabel, card.x + bar + pad, y + (rowH - th( 10 )) / 2, label() );
		Int x = valueX;
		put( powerNow, x, ty, dim() );
		x += tw( powerNow ) + gap;
		put( powerArrow, x, ty, dim() );
		x += tw( powerArrow ) + gap;
		put( powerThen, x, ty, placeMoodColor( powerMood ) );
		x += tw( powerThen ) + gap;
		put( powerWarn, x, y + (rowH - th( 10 )) / 2, placeMoodColor( powerMood ) );
		y += rowH;
	}
	if (coverRow)
	{
		const Int ty = y + (rowH - th( 12 )) / 2;
		put( coverLabel, card.x + bar + pad, y + (rowH - th( 10 )) / 2, label() );
		put( coverGround, valueX, ty, st.cover.ground > 0 ? green() : amber() );
		put( coverAir, valueX + tw( coverGround ) + (gap * 2), ty, st.cover.air > 0 ? green() : amber() );
	}
}
