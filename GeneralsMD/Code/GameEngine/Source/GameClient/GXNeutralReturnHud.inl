// ---------------------------------------------------------------------------------------------------------------------
// Destroyed neutral buildings that a builder can put up again (GameLogic/GXNeutralReturn.h), on the ground while a builder is
// selected: four corners round each spot, name and price at the one under the mouse. Included once, inside GXSpectatorHud.inl's
// namespace. Only reads the simulation's list.
// ---------------------------------------------------------------------------------------------------------------------
static Bool returnCorners( const GXReturnOffer &o, ICoord2D p[4] )
{
	const GeometryInfo &shape = o.thing->getTemplateGeometryInfo();
	const Real a = shape.getMajorRadius(), b = shape.getGeomType() == GEOMETRY_BOX ? shape.getMinorRadius() : a;
	const Real c = cosf( o.angle ), s = sinf( o.angle );
	static const Int sx[4] = { 1, -1, -1, 1 }, sy[4] = { 1, 1, -1, -1 };
	Bool inView = FALSE;
	for (Int i = 0; i < 4; ++i)
	{
		Coord3D w;
		w.x = o.at.x + sx[i] * a * c - sy[i] * b * s;
		w.y = o.at.y + sx[i] * a * s + sy[i] * b * c;
		w.z = TheTerrainLogic->getGroundHeight( w.x, w.y ) + 1.0f;
		const View::WorldToScreenReturn at = TheTacticalView->worldToScreenTriReturn( &w, &p[i] );
		if (at == View::WTS_INVALID)
			return FALSE;
		inView = inView || at == View::WTS_INSIDE_FRUSTUM;
	}
	return inView;
}

static void returnMark( const ICoord2D p[4], Color colour, Real wide )
{
	for (Int i = 0; i < 4; ++i)
		for (Int side = 1; side <= 3; side += 2)
		{
			const ICoord2D &to = p[(i + side) % 4];
			TheDisplay->drawLine( p[i].x, p[i].y, p[i].x + (to.x - p[i].x) / 4, p[i].y + (to.y - p[i].y) / 4, wide, colour );
		}
}

static void drawReturnMarks()
{
	if (TheTacticalView == nullptr || TheTerrainLogic == nullptr || TheInGameUI->isQuitMenuVisible() || gxPhotoOn() || girlFilm()
			|| TheInGameUI->getPendingPlaceType() != nullptr || !gxReturnBuilderSelected())
		return;
	static std::vector<GXReturnOffer> offers;
	gxReturnOffers( ThePlayerList->getLocalPlayer(), &offers );
	if (offers.empty())
		return;
	const MouseIO *mouse = TheMouse != nullptr ? TheMouse->getMouseStatus() : nullptr;
	Coord3D ground;
	GXReturnOffer hot;
	const Bool pointing = mouse != nullptr && !modalUp() && TheTacticalView->screenToTerrain( &mouse->pos, &ground )
		&& gxReturnPointed( nullptr, &ground, &hot );
	ICoord2D p[4];
	for (const GXReturnOffer &o : offers)
		if (returnCorners( o, p ))
		{
			const Bool on = pointing && o.at.x == hot.at.x && o.at.y == hot.at.y;
			returnMark( p, on ? GameMakeColor( 190, 235, 255, 235 ) : GameMakeColor( 130, 205, 235, 120 ), (Real)max( 1, S( on ? 2.0f : 1.5f ) ) );
		}
	if (!pointing)
		return;
	const ThingTemplate *thing = hot.thing;
	DisplayString *name = txt( "return.name", 0, 13, TRUE, (long long)(intptr_t)thing, [thing]() {
		// "Oil Derrick -- Capture to receive additional funds": what comes after the dashes is for who can capture it
		std::wstring own = thing->getDisplayName().str();
		static const wchar_t dashes[] = { L'-', 0x2013, 0x2014, 0 };
		for (size_t i = own.find( L' ' ); i != std::wstring::npos; i = own.find( L' ', i + 1 ))
		{
			const size_t after = own.find_first_not_of( dashes, i + 1 );
			if (i > 0 && after != std::wstring::npos && after > i + 1 && own[after] == L' ')
			{
				own.resize( i );
				break;
			}
		}
		return UnicodeString( own.empty() ? L"Building" : own.c_str() );
	} );
	DisplayString *price = number( "return.price", 0, 13, TRUE, hot.price, FALSE, TRUE );
	const Bool dear = ThePlayerList->getLocalPlayer()->getMoney()->countMoney() < (UnsignedInt)hot.price;
	const Int pad = S( 7 ), w = tw( name ) + S( 12 ) + tw( price ) + 2 * pad, h = th( 13 ) + 2 * S( 4 );
	Rect r = { mouse->pos.x - w / 2, mouse->pos.y - h - S( 22 ), w, h };
	r.x = max( S( 2 ), min( r.x, (Int)TheDisplay->getWidth() - w - S( 2 ) ) );
	r.y = max( S( 2 ), r.y );
	fill( r, GameMakeColor( 10, 22, 44, 224 ) );
	box( r, steelDim() );
	put( name, r.x + pad, r.y + S( 4 ), white() );
	putR( price, r.x + r.w - pad, r.y + S( 4 ), dear ? red() : amber() );
}
