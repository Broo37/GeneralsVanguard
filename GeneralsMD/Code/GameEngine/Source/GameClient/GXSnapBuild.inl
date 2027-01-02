// GXSnapBuild.inl - included by InGameUI.cpp, before handleBuildPlacements.
// GeneralsX: a building on the cursor slides flush beside one of the player's own, and off a blocked spot. The rules are in
// GameClient/GXSnapBuild.h; here the game is asked. The picture and the order both take the spot from here: gxSnapFind while the
// mouse moves, and what it found on the press is kept until the button is let go. "SnapBuild = 0" in GXHud.ini, or Alt held:
// the building stands where the mouse points, as before.

static Bool gxRowArmed();									// GXRowBuild.inl: the drag is a row's, it turns nothing
Real gxRowAngleBefore( Real angle );

struct GXSnap
{
	// the last search: what it was for, and what it found
	const ThingTemplate *what = nullptr;
	Coord3D ground;								///< under the mouse
	Real facing = 0.0f;						///< the building's own, before it took a neighbour's
	UnsignedInt ms = 0;
	Bool found = FALSE;
	Coord3D at;
	Real angle = 0.0f;
	Bool beside = FALSE;					///< flush beside a building, not just off a blocked spot
	// the button is down: that spot stays
	Bool anchored = FALSE;
	Coord3D anchorAt;
	Real anchorAngle = 0.0f;
	Bool anchorBeside = FALSE;
	ObjectID anchorBuilder = INVALID_ID;
	Coord3D turnedAt;							///< where it stands turned to `turnedTo`: its corners need room
	Real turnedTo = 0.0f;
	UnsignedInt turnedMs = 0;
	// the picture
	Bool shown = FALSE;						///< it stands at `shownAt`, not at the mouse
	Coord3D shownAt;
	Bool turned = FALSE;					///< it faces as a neighbour does; its own facing is `before`
	Real before = 0.0f;
};
static GXSnap s_snap;

/// The building left the cursor.
static void gxSnapForget()
{
	s_snap = GXSnap();
}

Real gxSnapAngleBefore( Real angle )
{
	return s_snap.turned ? s_snap.before : angle;
}

/// Where the picture stands, when that is not under the mouse (the range rings go along, GXRangeRings.h).
Bool gxSnapShown( Coord3D *at )
{
	if( s_snap.shown )
		*at = s_snap.shownAt;
	return s_snap.shown;
}

static Bool gxSnapMay( const ThingTemplate *build, Object *builder )
{
	static const Bool s_on = gxHudSetting( "SnapBuild", 1 ) != 0;
	if( !s_on || build == nullptr || builder == nullptr || builder->getControllingPlayer() == nullptr
			|| ( TheKeyboard != nullptr && TheKeyboard->isAlt() ) || TheInGameUI->gxIsPlacingFree()
			|| TheBuildAssistant->isLineBuildTemplate( build ) || build->isKindOf( KINDOF_MINE ) || build->isKindOf( KINDOF_DEMOTRAP ) )
		return FALSE;
	const ProductionUpdateInterface *production = builder->getProductionUpdateInterface();
	return production == nullptr || production->getSpecialPowerConstructionCommandButton() == nullptr;		// a sneak attack
}

/// The sizes as BuildAssistant::isLocationClearOfObjects takes them: to the sides a box gets the NEW building's bib.
static GXSnapBuild::Shape gxSnapShape( const ThingTemplate *thing, const GeometryInfo &geom, Real newBib )
{
	const Real bib = thing->getFactoryExtraBibWidth();
	GXSnapBuild::Shape shape;
	shape.edgeX = geom.getMajorRadius();
	shape.edgeY = geom.getGeomType() == GEOMETRY_BOX ? geom.getMinorRadius() : geom.getMajorRadius();
	shape.roomX = shape.edgeX + bib;
	shape.roomY = shape.edgeY + ( geom.getGeomType() == GEOMETRY_BOX ? newBib : bib );
	shape.door = thing->getFactoryExitWidth();
	return shape;
}

/// The game's word on a spot.
static GXSnapBuild::Answer gxSnapAsk( const ThingTemplate *build, Object *builder, const GXSnapBuild::Spot &spot )
{
	Coord3D at;
	at.x = spot.x;
	at.y = spot.y;
	at.z = TheTerrainLogic->getGroundHeight( at.x, at.y );
	const LegalBuildCode lbc = TheBuildAssistant->isLocationLegalToBuild( &at, build, spot.angle,
		BuildAssistant::USE_QUICK_PATHFIND | BuildAssistant::TERRAIN_RESTRICTIONS | BuildAssistant::CLEAR_PATH
			| BuildAssistant::NO_OBJECT_OVERLAP | BuildAssistant::SHROUD_REVEALED | BuildAssistant::IGNORE_STEALTHED, builder, nullptr );
	return lbc == LBC_OK ? GXSnapBuild::FITS : lbc == LBC_SHROUD ? GXSnapBuild::UNSEEN : GXSnapBuild::BLOCKED;
}

static void gxSnapSearch( const ThingTemplate *build, Object *builder )
{
	const Real bib = build->getFactoryExtraBibWidth();
	const GXSnapBuild::Shape me = gxSnapShape( build, build->getTemplateGeometryInfo(), bib );
	const GXSnapBuild::Spot mouse = { s_snap.ground.x, s_snap.ground.y, s_snap.facing, 0.0f, false };

	std::vector<GXSnapBuild::Standing> own;
	PartitionFilterAcceptByKindOf structures( MAKE_KINDOF_MASK( KINDOF_STRUCTURE ), KINDOFMASK_NONE );
	PartitionFilter *filters[] = { &structures, nullptr };
	const Real range = GXSnapBuild::reachOf( me ) + build->getTemplateGeometryInfo().getBoundingCircleRadius() + bib + me.door + 50.0f;
	ObjectIterator *iter = ThePartitionManager->iterateObjectsInRange( &s_snap.ground, range, FROM_BOUNDINGSPHERE_2D, filters );
	MemoryPoolObjectHolder hold( iter );
	for( Object *them = iter->first(); them != nullptr; them = iter->next() )
	{
		if( them->getControllingPlayer() != builder->getControllingPlayer() || them->isEffectivelyDead() || !them->isKindOf( KINDOF_IMMOBILE )
				|| them->isKindOf( KINDOF_MINE ) || them->isKindOf( KINDOF_DEMOTRAP ) || them->isKindOf( KINDOF_REBUILD_HOLE )
				|| them->testStatus( OBJECT_STATUS_SOLD ) )
			continue;
		GXSnapBuild::Standing him;
		him.x = them->getPosition()->x;
		him.y = them->getPosition()->y;
		him.angle = them->getOrientation();
		him.shape = gxSnapShape( them->getTemplate(), them->getGeometryInfo(), bib );
		own.push_back( him );
	}

	GXSnapBuild::Spot out;
	s_snap.found = GXSnapBuild::choose( own, me, mouse, [build, builder]( const GXSnapBuild::Spot &spot )
	{
		return gxSnapAsk( build, builder, spot );
	}, out );
	if( s_snap.found )
	{
		s_snap.at.x = out.x;
		s_snap.at.y = out.y;
		s_snap.at.z = TheTerrainLogic->getGroundHeight( out.x, out.y );
		s_snap.angle = out.angle;
		s_snap.beside = out.beside;
	}
	TheTerrainVisual->removeAllBibs();		// the spots that were only asked about left red marks
}

/// The one place that decides: the building with its own `facing` at the mouse's ground spot, where does it go? TRUE = to
/// s_snap.at with s_snap.angle. `now`, on a press, always searches. Otherwise it does so every other frame at most (the one that draws the marks anew), and for
/// an unmoved mouse twice a second, because units and buildings come and go.
static Bool gxSnapFind( const Coord3D &ground, Real facing, Object *builder, Bool now )
{
	const ThingTemplate *build = TheInGameUI->getPendingPlaceType();
	if( !gxSnapMay( build, builder ) )
	{
		s_snap.what = nullptr;
		s_snap.found = FALSE;
		return FALSE;
	}
	const UnsignedInt ms = timeGetTime();
	const Bool same = s_snap.what == build && s_snap.ground.x == ground.x && s_snap.ground.y == ground.y && s_snap.facing == facing;
	if( !now && ( ( same && ms - s_snap.ms < 500 ) || ( TheGameClient->getFrame() & 0x1 ) == 0 ) )
		return s_snap.found;
	s_snap.what = build;
	s_snap.ground = ground;
	s_snap.facing = facing;
	s_snap.ms = ms;
	gxSnapSearch( build, builder );
	return s_snap.found;
}

/// The anchor is gone, or a new one comes.
static void gxSnapRelease()
{
	s_snap.anchored = FALSE;
}

/// The button went down: the spot stays until it is let go; turned, the building gives way no more than it must.
void gxSnapPress( const Coord3D *ground, Object *builder )
{
	s_snap.anchored = gxSnapFind( *ground, gxRowAngleBefore( gxSnapAngleBefore( TheInGameUI->getPlacementAngle() ) ), builder, TRUE );
	s_snap.anchorAt = s_snap.at;
	s_snap.anchorAngle = s_snap.angle;
	s_snap.anchorBeside = s_snap.anchored && s_snap.beside;
	s_snap.anchorBuilder = builder != nullptr ? builder->getID() : INVALID_ID;
	s_snap.turnedAt = s_snap.at;
	s_snap.turnedTo = s_snap.angle;
	s_snap.turnedMs = timeGetTime();
}

/// The player turns it on the spot of the press: where does it fit with that facing? As gxSnapFind, the picture (`now` FALSE)
/// asks in the frames that draw the marks anew; the order always has the answer for its own facing.
static void gxSnapTurn( Coord3D *at, Real angle, Bool now )
{
	const UnsignedInt ms = timeGetTime();
	const Bool same = s_snap.turnedTo == angle;
	const ThingTemplate *build = TheInGameUI->getPendingPlaceType();
	Object *builder = TheGameLogic->findObjectByID( s_snap.anchorBuilder );
	if( build != nullptr && builder != nullptr
			&& ( now ? !same : ( !same || ms - s_snap.turnedMs >= 500 ) && ( TheGameClient->getFrame() & 0x1 ) != 0 ) )
	{
		GXSnapBuild::Spot press = GXSnapBuild::Spot(), out;
		press.x = s_snap.anchorAt.x;
		press.y = s_snap.anchorAt.y;
		press.angle = s_snap.anchorAngle;
		GXSnapBuild::turned( press, gxSnapShape( build, build->getTemplateGeometryInfo(), build->getFactoryExtraBibWidth() ), angle,
			[build, builder]( const GXSnapBuild::Spot &spot ) { return gxSnapAsk( build, builder, spot ); }, out );
		s_snap.turnedAt.x = out.x;
		s_snap.turnedAt.y = out.y;
		s_snap.turnedAt.z = TheTerrainLogic->getGroundHeight( out.x, out.y );
		s_snap.turnedTo = angle;
		s_snap.turnedMs = ms;
		TheTerrainVisual->removeAllBibs();
	}
	*at = s_snap.turnedAt;
}

/// While the button is down: the spot of the press, and the neighbour's facing unless the player turns it.
static Bool gxSnapHeld( Coord3D *at, Real *angle, Bool now )
{
	if( !s_snap.anchored )
		return FALSE;
	ICoord2D from, to;
	TheInGameUI->getPlacementPoints( &from, &to );
	*at = s_snap.anchorAt;
	if( gxRowArmed() || ( from.x == to.x && from.y == to.y ) )
		*angle = s_snap.anchorAngle;
	else
		gxSnapTurn( at, *angle, now );
	return TRUE;
}

/// For the order, and for what starts at the spot of the press.
Bool gxSnapAnchor( Coord3D *at, Real *angle )
{
	return gxSnapHeld( at, angle, TRUE );
}

/// The picture at the cursor: `at` and `angle` come in as the mouse has them.
static void gxSnapPicture( Coord3D *at, Real *angle )
{
	const Real before = *angle;
	if( TheInGameUI->isPlacementAnchored() )
		s_snap.shown = gxSnapHeld( at, angle, FALSE );
	else
	{
		s_snap.shown = gxSnapFind( *at, before, TheGameLogic->findObjectByID( TheInGameUI->getPendingPlaceSourceObjectID() ), FALSE );
		if( s_snap.shown )
		{
			*at = s_snap.at;
			*angle = s_snap.angle;
		}
	}
	s_snap.shownAt = *at;
	s_snap.turned = *angle != before;
	s_snap.before = before;
}
