// GXRowBuild.inl - included by InGameUI.cpp, before handleBuildPlacements.
// GeneralsX: a row of base defences in one drag. The rules are in GameClient/GXRowBuild.h; here the game is asked and the
// pictures are drawn; PlaceEventTranslator.cpp calls the functions that are not static. The pictures and the orders come from
// the same gxRowLayout and gxRowJudge. "RowBuild = 0" in GXHud.ini: Shift + drag turns the building, as before.

struct GXRowDrag
{
	Bool armed = FALSE;			///< the button went down with Shift on a base defence
	Coord3D start;					///< the first one stands here, also when the camera moves on
	Bool hasBase = FALSE;
	Coord2D base;						///< the middle of the player's other buildings round here
	Real before = 0.0f;			///< how the building stood before the row turned it
	Bool turned = FALSE;		///< the picture at the cursor stands as the row does
	Real wheel = 0.0f;			///< a touchpad's fractions wait until they make a notch
};
static GXRowDrag s_row;
static Real s_rowGap = GXRowBuild::GAP_START;		// as the wheel left it, until the game closes

/// The anchor is gone, or a new one comes.
static void gxRowForget()
{
	s_row.armed = FALSE;
}

static Bool gxRowArmed()
{
	return s_row.armed;
}

Real gxRowAngleBefore( Real angle )
{
	return s_row.turned ? s_row.before : angle;
}

Bool gxRowStart( Coord3D *at )
{
	if( s_row.armed )
		*at = s_row.start;
	return s_row.armed;
}

struct GXRowBase
{
	Coord3D near_;
	Coord2D sum;
	Int count;
};

static void gxRowAddBase( Object *obj, void *userData )
{
	const Real REACH = 1000.0f;		// a second base far off does not turn this one's defences
	GXRowBase *base = static_cast<GXRowBase *>( userData );
	if( !obj->isKindOf( KINDOF_STRUCTURE ) || obj->isKindOf( KINDOF_FS_BASE_DEFENSE ) || obj->isKindOf( KINDOF_MINE )
			|| obj->isEffectivelyDead() )
		return;
	const Coord3D *at = obj->getPosition();
	const Real dx = at->x - base->near_.x, dy = at->y - base->near_.y;
	if( dx * dx + dy * dy > REACH * REACH )
		return;
	base->sum.x += at->x;
	base->sum.y += at->y;
	++base->count;
}

/// The button went down with Shift held and the rule in force. `builder`: who would build.
void gxRowPress( const Coord3D *at, const Object *builder )
{
	static const Bool s_on = gxHudSetting( "RowBuild", 1 ) != 0;
	const ThingTemplate *build = TheInGameUI->getPendingPlaceType();
	if( !s_on || build == nullptr || builder == nullptr || builder->getControllingPlayer() == nullptr
			|| !build->isKindOf( KINDOF_FS_BASE_DEFENSE ) || TheBuildAssistant->isLineBuildTemplate( build ) || TheInGameUI->gxIsPlacingFree() )
		return;
	// a tunnel that a power puts down is a single thing
	const ProductionUpdateInterface *production = const_cast<Object *>( builder )->getProductionUpdateInterface();
	if( production != nullptr && production->getSpecialPowerConstructionCommandButton() != nullptr )
		return;

	GXRowBase base;
	base.near_ = *at;
	base.sum.x = base.sum.y = 0.0f;
	base.count = 0;
	builder->getControllingPlayer()->iterateObjects( gxRowAddBase, &base );
	s_row.before = gxRowAngleBefore( gxSnapAngleBefore( TheInGameUI->getPlacementAngle() ) );
	s_row.armed = TRUE;
	s_row.start = *at;
	s_row.wheel = 0.0f;
	s_row.hasBase = base.count > 0;
	if( s_row.hasBase )
	{
		s_row.base.x = base.sum.x / base.count;
		s_row.base.y = base.sum.y / base.count;
	}
}

/// The wheel during the drag sets the gap. FALSE = not ours, the camera's.
Bool gxRowWheel( Real spin )
{
	if( !s_row.armed )
		return FALSE;
	s_row.wheel += spin;
	const Int notches = (Int)s_row.wheel;
	s_row.wheel -= (Real)notches;
	s_rowGap = GXRowBuild::gapTurned( s_rowGap, notches );
	return TRUE;
}

/// Where the row's buildings stand now and how they face. FALSE = no row: no drag, or too short for a second one.
static Bool gxRowLayout( std::vector<Coord3D> &spots, Real &angle )
{
	const ThingTemplate *build = TheInGameUI->getPendingPlaceType();
	if( !s_row.armed || build == nullptr || !TheInGameUI->isPlacementAnchored() )
		return FALSE;
	ICoord2D from, to;
	Coord3D mouse;
	TheInGameUI->getPlacementPoints( &from, &to );
	if( ( from.x == to.x && from.y == to.y ) || !TheTacticalView->screenToTerrain( &to, &mouse ) )
		return FALSE;

	const Coord3D &start = s_row.start;
	const Real dx = mouse.x - start.x, dy = mouse.y - start.y;
	const Real length = sqrtf( dx * dx + dy * dy );
	if( length < 1.0f )
		return FALSE;
	Real row = atan2f( dy, dx );
	if( s_snap.anchorBeside && s_snap.anchored )
		row = GXRowBuild::aligned( row, s_snap.anchorAngle );		// its first one stands flush: turned a little it would not
	angle = s_row.hasBase ? GXRowBuild::facing( row, ( start.x + mouse.x ) * 0.5f - s_row.base.x,
		( start.y + mouse.y ) * 0.5f - s_row.base.y, s_row.before ) : s_row.before;

	// the room the game itself asks for: BuildAssistant::isLocationClearOfObjects
	const GeometryInfo &geom = build->getTemplateGeometryInfo();
	const Real bib = build->getFactoryExtraBibWidth();
	const Real halfX = geom.getMajorRadius() + max( bib, build->getFactoryExitWidth() );
	const Real halfY = ( geom.getGeomType() == GEOMETRY_BOX ? geom.getMinorRadius() : geom.getMajorRadius() ) + bib;
	const Real step = GXRowBuild::step( halfX, halfY, angle, row, s_rowGap );
	const Int count = min( GXRowBuild::count( length, step ), TheGlobalData->m_maxLineBuildObjects );
	if( count < 2 )
		return FALSE;
	spots.clear();
	for( Int i = 0; i < count; ++i )
	{
		Coord3D at;
		at.x = start.x + cosf( row ) * step * (Real)i;
		at.y = start.y + sinf( row ) * step * (Real)i;
		at.z = TheTerrainLogic->getGroundHeight( at.x, at.y );
		spots.push_back( at );
	}
	return TRUE;
}

/// Which of the spots get an order: allowed there, and paid for. `why`: what is wrong with the first bad one.
static std::vector<bool> gxRowJudge( const Object *builder, const std::vector<Coord3D> &spots, Real angle, UnsignedInt options, LegalBuildCode *why )
{
	const ThingTemplate *build = TheInGameUI->getPendingPlaceType();
	std::vector<bool> legal( spots.size(), false );
	const Player *player = builder != nullptr ? builder->getControllingPlayer() : nullptr;
	if( player == nullptr )
		return legal;
	for( size_t i = 0; i < spots.size(); ++i )
	{
		const LegalBuildCode lbc = TheBuildAssistant->isLocationLegalToBuild( &spots[i], build, angle,
			BuildAssistant::USE_QUICK_PATHFIND | BuildAssistant::TERRAIN_RESTRICTIONS | BuildAssistant::CLEAR_PATH
				| BuildAssistant::NO_OBJECT_OVERLAP | BuildAssistant::SHROUD_REVEALED | BuildAssistant::IGNORE_STEALTHED | options,
			builder, nullptr );
		legal[i] = lbc == LBC_OK;
		if( lbc != LBC_OK && why != nullptr && *why == LBC_OK )
			*why = lbc;
	}
	const UnsignedInt most = build->getMaxSimultaneousOfType();
	Int standing = 0;
	if( most != 0 )
		player->countObjectsByThingTemplate( 1, &build, TRUE, &standing, FALSE );
	return GXRowBuild::ordered( legal, GXRowBuild::allowed( player->getMoney()->countMoney(), build->calcCostToBuild( player ), most, standing ) );
}

/// The button was let go: FALSE = no row, place the one as always. Else `spots` has those that get an order, in the row's order.
Bool gxRowOrders( const Object *builder, std::vector<Coord3D> &spots, Real &angle, LegalBuildCode &why )
{
	std::vector<Coord3D> all;
	why = LBC_OK;
	if( !gxRowLayout( all, angle ) )
		return FALSE;
	const std::vector<bool> good = gxRowJudge( builder, all, angle, BuildAssistant::FAIL_STEALTHED_WITHOUT_FEEDBACK, &why );
	spots.clear();
	for( size_t i = 0; i < all.size(); ++i )
		if( good[i] )
			spots.push_back( all[i] );
	return TRUE;
}

/// The pictures from number `first` on go.
static void gxRowPicturesGo( Drawable **icons, Int first )
{
	const Int most = min( GXRowBuild::MOST, TheGlobalData->m_maxLineBuildObjects );
	for( Int i = first; i < most; ++i )
		if( icons[i] != nullptr )
		{
			TheTerrainVisual->removeFactionBibDrawable( icons[i] );
			TheGameClient->destroyDrawable( icons[i] );
			icons[i] = nullptr;
		}
}

/// Draws the row, if there is one; the picture at the cursor (number 0) is its first. FALSE = no row.
static Bool gxRowShow( Drawable **icons )
{
	std::vector<Coord3D> spots;
	Real angle;
	const ThingTemplate *build = TheInGameUI->getPendingPlaceType();
	if( !gxRowLayout( spots, angle ) )
	{
		if( !TheBuildAssistant->isLineBuildTemplate( build ) )
			gxRowPicturesGo( icons, 1 );
		return FALSE;
	}
	const Object *source = TheGameLogic->findObjectByID( TheInGameUI->getPendingPlaceSourceObjectID() );
	gxRowPicturesGo( icons, (Int)spots.size() );
	for( size_t i = 0; i < spots.size(); ++i )
	{
		if( icons[i] == nullptr )
		{
			icons[i] = TheThingFactory->newDrawable( build, DRAWABLE_STATUS_NO_STATE_PARTICLES );
			if( source != nullptr )
				icons[i]->setIndicatorColor( TheGlobalData->m_timeOfDay == TIME_OF_DAY_NIGHT ? source->getControllingPlayer()->getPlayerNightColor()
					: source->getControllingPlayer()->getPlayerColor() );
			icons[i]->setDrawableOpacity( TheGlobalData->m_objectPlacementOpacity );
		}
		icons[i]->setPosition( &spots[i] );
		icons[i]->setOrientation( angle );
	}
	s_row.turned = TRUE;
	s_snap.shown = FALSE;		// the range rings go with the mouse, to the row's end

	if( ( TheGameClient->getFrame() & 0x1 ) == 0 )		// every other frame, as for a single building
		return TRUE;
	TheTerrainVisual->removeAllBibs();
	const Object *builder = gxTabPlacing() ? gxTabBuilder( &spots[0], TRUE ) : source;
	const std::vector<bool> good = gxRowJudge( builder != nullptr ? builder : source, spots, angle, 0, nullptr );
	for( size_t i = 0; i < spots.size(); ++i )
	{
		icons[i]->colorTint( good[i] ? nullptr : &IllegalBuildColor );
		if( good[i] )
			TheTerrainVisual->removeFactionBibDrawable( icons[i] );
		else
			TheTerrainVisual->addFactionBibDrawable( icons[i], TRUE );
	}
	return TRUE;
}
