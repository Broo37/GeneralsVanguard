// ---------------------------------------------------------------------------------------------------------------------
// The subtitle box (GameClient/GXSubtitleBox.h; included once, in InGameUI.cpp): the plate behind the typed mission
// caption and behind a spoken line. Drawing only. GXHud.ini "SubtitleBox = 0": the bare words, as before.
// ---------------------------------------------------------------------------------------------------------------------
static Int s_gxSubBoxOn = -1;		///< -1 = not read yet for this match
static const GXForgetSwitch s_gxSubBoxOnAgain( &s_gxSubBoxOn );
static DisplayString *s_gxSubBoxTag[GXSubtitleBoxRule::WHOS] = { nullptr, nullptr, nullptr };
static Int s_gxSubBoxTagPx = 0;
static Int s_gxCaptionW = 0, s_gxCaptionH = 0;		///< the typed caption's size once every letter is there
static GXSubtitleBoxRule::Box s_gxCaptionBox = { 0, 0, 0, 0 };		///< the caption's plate with its tag, as drawn this frame
static Bool s_gxCaptionBoxLive = FALSE;

static Bool gxSubBoxOn()
{
	if (s_gxSubBoxOn < 0)
	{
		s_gxSubBoxOn = gxHudSetting( "SubtitleBox", 1 ) != 0 ? 1 : 0;
		fprintf( stderr, "[GXSUBBOX] subtitle box %d\n", s_gxSubBoxOn );
	}
	return s_gxSubBoxOn == 1;
}

static void gxSubBoxFreeTags()
{
	for (Int i = 0; i < GXSubtitleBoxRule::WHOS; ++i)
	{
		if (s_gxSubBoxTag[i] != nullptr && TheDisplayStringManager != nullptr)
			TheDisplayStringManager->freeDisplayString( s_gxSubBoxTag[i] );
		s_gxSubBoxTag[i] = nullptr;
	}
}

static void gxSubBoxReset()
{
	gxSubBoxFreeTags();
	s_gxSubBoxOn = -1;
	s_gxCaptionW = s_gxCaptionH = 0;
	s_gxCaptionBoxLive = FALSE;
}

/// The plate for a body of that place and size. unit: the height of the line's letters. alpha: the line's own fade.
static void gxSubBoxDraw( GXSubtitleBoxRule::Who who, Int bodyX, Int bodyY, Int bodyW, Int bodyH, Int unit, Int alpha,
		GXSubtitleBoxRule::Rgb tint, const AsciiString &fontName )
{
	if (TheDisplay == nullptr || TheDisplayStringManager == nullptr || TheFontLibrary == nullptr || bodyW <= 0 || bodyH <= 0)
		return;
	const Int px = GXSubtitleBoxRule::tagPx( unit );
	if (px != s_gxSubBoxTagPx)
	{
		gxSubBoxFreeTags();		// the screen's size changed
		s_gxSubBoxTagPx = px;
	}
	DisplayString *&tag = s_gxSubBoxTag[who];
	if (tag == nullptr)
	{
		tag = TheDisplayStringManager->newDisplayString();
		if (tag != nullptr)
		{
			tag->setFont( TheFontLibrary->getFont( fontName, px, TRUE ) );
			tag->setText( UnicodeString( GXSubtitleBoxRule::tagWords( who ) ) );
		}
	}
	Int tagW = 0, tagH = 0;
	if (tag != nullptr)
		tag->getSize( &tagW, &tagH );

	const GXSubtitleBoxRule::Box body = { bodyX, bodyY, bodyW, bodyH };
	const GXSubtitleBoxRule::Plate p = GXSubtitleBoxRule::plate( body, unit, tagW );
	const Color c = GameMakeColor( tint.r, tint.g, tint.b, GXSubtitleBoxRule::faded( alpha, 255 ) );
	TheDisplay->drawFillRect( p.body.x, p.body.y, p.body.w, p.body.h, GameMakeColor( 8, 12, 20, GXSubtitleBoxRule::faded( alpha, 222 ) ) );
	TheDisplay->drawOpenRect( p.body.x, p.body.y, p.body.w, p.body.h, 1.0f, GameMakeColor( 96, 118, 150, GXSubtitleBoxRule::faded( alpha, 170 ) ) );
	TheDisplay->drawFillRect( p.bar.x, p.bar.y, p.bar.w, p.bar.h, c );
	TheDisplay->drawFillRect( p.cornerH.x, p.cornerH.y, p.cornerH.w, p.cornerH.h, c );
	TheDisplay->drawFillRect( p.cornerV.x, p.cornerV.y, p.cornerV.w, p.cornerV.h, c );
	if (tag != nullptr)
	{
		TheDisplay->drawFillRect( p.tag.x, p.tag.y, p.tag.w, p.tag.h, c );
		const Color ink = GameMakeColor( 8, 12, 20, GXSubtitleBoxRule::faded( alpha, 255 ) );
		tag->draw( p.tag.x + (p.tag.w - tagW) / 2, p.tag.y + (p.tag.h - tagH) / 2, ink, GameMakeColor( 0, 0, 0, 0 ) );
	}
}

/// A typed caption begins: how large it will be with every letter there, so its plate does not grow with the typing.
/// The first line is in the title's font, the rest in the caption's, and no more lines than the caption keeps.
static void gxCaptionMeasure( const UnicodeString &words, GameFont *titleFont, GameFont *lineFont, Int mostLines )
{
	s_gxCaptionW = s_gxCaptionH = 0;
	if (TheDisplayStringManager == nullptr || !gxSubBoxOn())
		return;
	DisplayString *ds = TheDisplayStringManager->newDisplayString();
	if (ds == nullptr)
		return;
	const WideChar *p = words.str();
	for (Int line = 0; line < mostLines; ++line)
	{
		UnicodeString one;
		while (*p != 0 && *p != L'\n')
			one.concat( *p++ );
		ds->reset();
		ds->setFont( line == 0 ? titleFont : lineFont );
		ds->setText( one );
		Int w = 0, h = 0;
		ds->getSize( &w, &h );
		if (w > s_gxCaptionW)
			s_gxCaptionW = w;
		s_gxCaptionH += h;
		if (*p == 0)
			break;
		++p;
	}
	TheDisplayStringManager->freeDisplayString( ds );
}

/// The plate behind the typed caption. (x, y): where its first line is drawn. drawnW, drawnH: the size of what is typed
/// so far. letterH: the height of its letters. colour: the caption's own colour, with its fade.
static void gxCaptionPlate( Int x, Int y, Int drawnW, Int drawnH, Int letterH, Color colour, const AsciiString &fontName )
{
	if (!gxSubBoxOn() || TheDisplay == nullptr)
		return;
	UnsignedByte r, g, b, a;
	GameGetColorComponents( colour, &r, &g, &b, &a );
	// the same measure as a spoken line's plate, whatever the size of the mod's caption letters
	Int unit = TheDisplay->getHeight() / 64;
	if (unit < 12)
		unit = 12;
	// + the typing block, which stands after the last letter
	const Int w = max( s_gxCaptionW, drawnW ) + letterH;
	const Int h = max( s_gxCaptionH, drawnH );
	const GXSubtitleBoxRule::Box body = GXSubtitleBoxRule::onScreenLeft( GXSubtitleBoxRule::around( x, y, w, h, unit ) );
	const GXSubtitleBoxRule::Rgb tint = GXSubtitleBoxRule::captionTint( r, g, b );
	gxSubBoxDraw( GXSubtitleBoxRule::CAPTION, body.x, body.y, body.w, body.h, unit, a, tint, fontName );
	const Int tagH = GXSubtitleBoxRule::tagHeight( unit );
	s_gxCaptionBox.x = body.x;
	s_gxCaptionBox.y = body.y - tagH;
	s_gxCaptionBox.w = body.w;
	s_gxCaptionBox.h = body.h + tagH;
	s_gxCaptionBoxLive = TRUE;
}
