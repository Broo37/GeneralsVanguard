// ---------------------------------------------------------------------------------------------------------------------
// The news feed (GameClient/GXNewsFeed.h; included once, inside GXSpectatorHud.inl's namespace): every line the game
// tells the player as a slim row at the left, under the objectives tab, and the newest danger as a banner at the top
// centre. A row with a place takes a click: the camera goes there. The NEWS tab opens the last lines.
// Drawing and clicks only, by the wall clock: the simulation is as it was. GXHud.ini "NewsFeed = 0": the plain lines.
// ---------------------------------------------------------------------------------------------------------------------
static GXNewsFeed::Feed s_news;
static Int s_newsOn = -1;						///< -1 = not read yet for this match
static UnsignedInt s_newsDrawnMs = 0;
static Bool s_newsOpen = FALSE, s_newsPress = FALSE;

struct NewsHit
{
	Rect r;
	Bool tab;			///< the NEWS tab; else a row with a place
	Real x, y;
};
static NewsHit s_newsHit[GXNewsFeed::MAX_LOG + 2];
static Int s_newsHits = 0;

static Bool newsOn()
{
	if (s_newsOn < 0)
		s_newsOn = gxHudSetting( "NewsFeed", 1 ) != 0 ? 1 : 0;
	return s_newsOn == 1;
}

static Color newsColor( const GXNewsFeed::Row &row )
{
	switch (row.kind)
	{
		case GXNewsFeed::DANGER:	return GameMakeColor( 240, 84, 72, 255 );
		case GXNewsFeed::WARN:		return amber();
		case GXNewsFeed::GOOD:		return green();
		case GXNewsFeed::CHAT:		return (Color)row.colour;
		default:									return GameMakeColor( 104, 178, 248, 255 );
	}
}

static DisplayString *newsMark( GXNewsFeed::Kind kind, Int px )
{
	const wchar_t *mark = kind == GXNewsFeed::DANGER || kind == GXNewsFeed::WARN ? L"!" : kind == GXNewsFeed::GOOD ? L"+"
			: kind == GXNewsFeed::CHAT ? L">" : L"i";
	return txt( "news.mark", (Int)kind * 100 + px, px, TRUE, 0, [mark]() { return UnicodeString( mark ); } );
}

static void newsHit( const Rect &r, Bool tab, Real x, Real y )
{
	if (s_newsHits >= GXNewsFeed::MAX_LOG + 2)
		return;
	NewsHit &hit = s_newsHit[s_newsHits++];
	hit.r = r;
	hit.tab = tab;
	hit.x = x;
	hit.y = y;
}

/// A small framed word at x. Returns the room it took.
static Int newsChip( DisplayString *words, Int x, Int y, Int h, Int px, Color c )
{
	if (words == nullptr)
		return 0;
	const Rect r = { x, y, tw( words ) + S( 10.0f ), h };
	box( r, c );
	put( words, r.x + S( 5.0f ), r.y + (r.h - th( px )) / 2, c );
	return r.w + S( 6.0f );
}

/// One slim row. `stamp`: with the match time it came in, for the list.
static void newsRow( const GXNewsFeed::Row &row, Int slot, Int x, Int y, Int h, Bool stamp )
{
	const Int pad = S( 7.0f ), bar = S( 4.0f ), mark = h - S( 8.0f );
	const Color c = newsColor( row );
	wchar_t headText[GXNewsFeed::HEAD_CHARS];
	const wchar_t *restText = GXNewsFeed::splitHead( row.text, headText, row.kind != GXNewsFeed::CHAT );
	const long long key = (long long)row.serial;
	const wchar_t *headPtr = headText;
	DisplayString *head = headText[0] != 0 ? txt( "news.head", slot, 14, TRUE, key, [headPtr]() { return UnicodeString( headPtr ); } ) : nullptr;
	DisplayString *rest = txt( "news.rest", slot, 14, FALSE, key, [restText]() { return UnicodeString( restText ); } );
	const UnsignedInt frame = row.frame;
	DisplayString *when = stamp ? txt( "news.when", slot, 12, FALSE, (long long)frame, [frame]() { return clockText( frame ); } ) : nullptr;
	const Int count = row.count;
	DisplayString *many = count > 1 ? txt( "news.many", slot, 12, TRUE, count, [count]() {
		UnicodeString u;
		u.format( L"x%d", count );
		return u;
	} ) : nullptr;
	DisplayString *space = !stamp && row.hasSpot && row.serial == s_news.spaceSerial ? fixed( "news.space", 11, TRUE, L"SPACE" ) : nullptr;

	Int w = bar + pad + mark + pad + tw( rest ) + pad;
	if (when != nullptr)
		w += tw( when ) + pad;
	if (head != nullptr)
		w += tw( head ) + S( 8.0f );
	if (many != nullptr)
		w += tw( many ) + S( 16.0f );
	if (space != nullptr)
		w += tw( space ) + S( 16.0f );
	const Rect r = { x, y, w, h };
	const Bool hover = row.hasSpot && mouseIn( r );
	fill( r, GameMakeColor( 12, 16, 24, hover ? 244 : 214 ) );
	fill( x, y, bar, h, c );
	const Rect m = { x + bar + pad, y + (h - mark) / 2, mark, mark };
	box( m, c );
	DisplayString *letter = newsMark( row.kind, 13 );
	put( letter, m.x + (m.w - tw( letter )) / 2, m.y + (m.h - th( 13 )) / 2, c );
	Int tx = m.x + m.w + pad;
	const Int ty = y + (h - th( 14 )) / 2;
	if (when != nullptr)
	{
		put( when, tx, y + (h - th( 12 )) / 2, dim() );
		tx += tw( when ) + pad;
	}
	if (head != nullptr)
	{
		put( head, tx, ty, c );
		tx += tw( head ) + S( 8.0f );
	}
	put( rest, tx, ty, white() );
	tx += tw( rest ) + pad;
	tx += newsChip( many, tx, y + S( 4.0f ), h - S( 8.0f ), 12, c );
	newsChip( space, tx, y + S( 4.0f ), h - S( 8.0f ), 11, white() );
	if (hover)
		box( r, c );
	if (row.hasSpot)
		newsHit( r, FALSE, row.x, row.y );
}

/// The newest danger, at the top centre (over the strike box's place, which starts lower).
static void newsBanner( const GXNewsFeed::Row &row, Int sw )
{
	const Int pad = S( 12.0f ), h = S( 58.0f ), mark = S( 36.0f ), edge = S( 4.0f );
	const Color c = newsColor( row );
	wchar_t headText[GXNewsFeed::HEAD_CHARS];
	const wchar_t *restText = GXNewsFeed::splitHead( row.text, headText, TRUE );
	if (headText[0] == 0)
	{
		// no headline of its own: a short line is the headline, a long one gets "ALERT"
		Int n = 0;
		while (row.text[n] != 0 && n < GXNewsFeed::HEAD_CHARS)
			++n;
		if (n < GXNewsFeed::HEAD_CHARS)
		{
			for (Int i = 0; i <= n; ++i)
				headText[i] = GXNewsFeed::upper( row.text[i] );
			restText = L"";
		}
		else
		{
			const wchar_t alert[] = L"ALERT";
			for (Int i = 0; i < 6; ++i)
				headText[i] = alert[i];
		}
	}
	const wchar_t *headPtr = headText;
	const Int count = row.count;
	DisplayString *head = txt( "news.bhead", 0, 20, TRUE, (long long)row.serial * 4096 + count, [headPtr, count]() {
		UnicodeString u;
		if (count > 1)
			u.format( L"%ls   x%d", headPtr, count );
		else
			u = UnicodeString( headPtr );
		return u;
	} );
	DisplayString *rest = txt( "news.brest", 0, 15, FALSE, (long long)row.serial, [restText]() { return UnicodeString( restText ); } );
	DisplayString *chip = !row.hasSpot ? nullptr : row.serial == s_news.spaceSerial ? fixed( "news.bspace", 12, TRUE, L"SPACE" )
			: fixed( "news.bclick", 12, TRUE, L"CLICK" );
	const Int chipW = chip != nullptr ? tw( chip ) + S( 10.0f ) + pad : 0;
	Rect r;
	r.w = max( S( 440.0f ), pad + mark + pad + max( tw( head ), tw( rest ) ) + pad + chipW + pad );
	r.h = h;
	r.x = (sw - r.w) / 2;
	r.y = S( 40.0f );
	const Bool hover = row.hasSpot && mouseIn( r );
	fill( r, GameMakeColor( 44, 10, 10, hover ? 246 : 230 ) );
	fill( r.x, r.y, r.w, edge, c );
	fill( r.x, r.y + r.h - edge, r.w, edge, c );
	const Rect m = { r.x + pad, r.y + (h - mark) / 2, mark, mark };
	box( m, c );
	DisplayString *letter = newsMark( row.kind, 22 );
	put( letter, m.x + (m.w - tw( letter )) / 2, m.y + (m.h - th( 22 )) / 2, c );
	const Int tx = m.x + m.w + pad;
	if (restText[0] != 0)
	{
		put( head, tx, r.y + edge + S( 5.0f ), c );
		put( rest, tx, r.y + h - edge - S( 5.0f ) - th( 15 ), white() );
	}
	else
		put( head, tx, r.y + (h - th( 20 )) / 2, c );
	if (chip != nullptr)
		newsChip( chip, r.x + r.w - pad - tw( chip ) - S( 10.0f ), r.y + (h - S( 22.0f )) / 2, S( 22.0f ), 12, white() );
	if (row.hasSpot)
		newsHit( r, FALSE, row.x, row.y );
}

static void drawNews()
{
	s_newsHits = 0;
	if (!inMatch() || TheDisplay == nullptr || !newsOn())
		return;
	const UnsignedInt now = timeGetTime();
	{
		// PROBE ONLY: XX_NEWS_DEMO=1 tells three made-up lines, two and four seconds after the first frame
		static const Bool demo = getenv( "XX_NEWS_DEMO" ) != nullptr;
		static UnsignedInt first = 0;
		static Int told = 0;
		if (first == 0)
			first = now;
		if (demo && told == 0 && now - first > 2000)
		{
			told = 1;
			gxNewsLine( L"Supplies are running low: $2900 left in a pile at your supply centre.", false, 0 );
			gxNewsSpot( 3275.0f, 300.0f, false );
			gxNewsLine( L"Rally point removed: War Factory", false, 0 );
		}
		if (demo && told == 1 && now - first > 4000)
		{
			told = 2;
			gxNewsLine( L"Quick save 96:47  (Ctrl+L goes back to it)", false, 0 );
			gxNewsLine( L"Rally point removed: War Factory", false, 0 );
		}
	}
	GXNewsFeed::tick( s_news, now );
	s_newsDrawnMs = now;
	if (TheInGameUI != nullptr && TheInGameUI->isQuitMenuVisible())
		return;
	const Int gap = S( 4.0f ), rowH = S( 28.0f ), x = S( 8.0f );
	Int y = max( ::s_gxHudRowBottom + S( 8.0f ), S( 56.0f ) );
	if (s_objTab.w > 0)
		y = max( y, s_objTab.y + s_objTab.h + S( 6.0f ) );
	if (s_objTab.w > 0 && s_objOpen && s_objBody.w > 0)
		y = max( y, s_objBody.y + s_objBody.h + S( 6.0f ) );

	if (s_news.logCount > 0)
	{
		const Rect tab = { x, y, S( 112.0f ), S( 22.0f ) };
		fill( tab, GameMakeColor( 10, 22, 44, mouseIn( tab ) ? 244 : 200 ) );
		fill( tab.x, tab.y, S( 3.0f ), tab.h, steel() );
		objTriangle( tab.x + S( 9.0f ), tab.y + (tab.h - S( 10.0f )) / 2, S( 10.0f ), s_newsOpen, label() );
		put( fixed( "news.title", 12, TRUE, L"NEWS" ), tab.x + S( 26.0f ), tab.y + (tab.h - th( 12 )) / 2, white() );
		const Int lines = s_news.logCount;
		putR( txt( "news.lines", 0, 12, FALSE, lines, [lines]() {
			UnicodeString u;
			u.format( L"%d", lines );
			return u;
		} ), tab.x + tab.w - S( 8.0f ), tab.y + (tab.h - th( 12 )) / 2, label() );
		newsHit( tab, TRUE, 0.0f, 0.0f );
		y += tab.h + gap;
	}
	const Int top = GXNewsFeed::banner( s_news );
	if (s_newsOpen)
	{
		for (Int i = 0; i < s_news.logCount; ++i, y += rowH + gap)
			newsRow( s_news.log[i], 100 + i, x, y, rowH, TRUE );
	}
	else
	{
		for (Int i = 0; i < s_news.rowCount; ++i)
		{
			if (i == top)
				continue;
			newsRow( s_news.rows[i], i, x, y, rowH, FALSE );
			y += rowH + gap;
		}
	}
	if (top >= 0)
		newsBanner( s_news.rows[top], TheDisplay->getWidth() );
}

/// The mouse on the feed. A button that goes down on the tab or on a row with a place is the feed's until it comes up.
static Bool newsMouse( const GameMessage *msg, GameMessageDisposition *out )
{
	const GameMessage::Type t = msg->getType();
	const Bool down = t == GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_DOWN || t == GameMessage::MSG_RAW_MOUSE_LEFT_DOUBLE_CLICK;
	if (!down && t != GameMessage::MSG_RAW_MOUSE_LEFT_DRAG && t != GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_UP)
		return FALSE;
	if (msg->getArgumentCount() < 1 || msg->getArgumentDataType( 0 ) != ARGUMENTDATATYPE_PIXEL)
		return FALSE;
	const ICoord2D at = msg->getArgument( 0 )->pixel;
	Int hit = -1;
	if (s_newsOn == 1 && (UnsignedInt)timeGetTime() - s_newsDrawnMs < 300 && !modalUp())
		for (Int i = 0; i < s_newsHits && hit < 0; ++i)
			if (s_newsHit[i].r.contains( at.x, at.y ))
				hit = i;
	*out = DESTROY_MESSAGE;
	if (down)
	{
		s_newsPress = hit >= 0;
		return s_newsPress;
	}
	if (t == GameMessage::MSG_RAW_MOUSE_LEFT_DRAG)
		return s_newsPress;
	if (!s_newsPress)
		return FALSE;
	s_newsPress = FALSE;
	if (hit < 0)
		return TRUE;
	if (s_newsHit[hit].tab)
		s_newsOpen = !s_newsOpen;
	else if (TheTacticalView != nullptr)
	{
		Coord3D pos;
		pos.x = s_newsHit[hit].x;
		pos.y = s_newsHit[hit].y;
		pos.z = 0.0f;
		TheTacticalView->lookAt( &pos );
		GXRecorder::note( "news.jump", "x=%.0f y=%.0f", pos.x, pos.y );
	}
	return TRUE;
}

static void newsLine( const wchar_t *text, Bool coloured, UnsignedInt colour, UnsignedInt frame )
{
	if (text == nullptr || text[0] == 0 || !newsOn())
		return;
	// her own card tells it: not twice
	if (!coloured && GXNewsFeed::girlTells( text ) && girlSettings().on && girlHasCommander())
		return;
	const Int at = GXNewsFeed::add( s_news, text, GXNewsFeed::kindOfText( text, coloured ), coloured ? colour : 0, timeGetTime(), frame );
	fprintf( stderr, "[GXNEWS] kind=%d count=%d spot=%d %ls\n", (Int)s_news.rows[at].kind, s_news.rows[at].count,
			s_news.rows[at].hasSpot ? 1 : 0, s_news.rows[at].text );
}

static void newsSpot( Real x, Real y, Bool underAttack, UnsignedInt frame )
{
	if (newsOn())
		GXNewsFeed::spot( s_news, x, y, frame, underAttack, timeGetTime() );
}
