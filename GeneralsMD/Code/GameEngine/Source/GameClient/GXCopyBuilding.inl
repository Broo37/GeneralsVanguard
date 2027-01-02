// ---------------------------------------------------------------------------------------------------------------------
// Copy a building (included once, inside GXSpectatorHud.inl's namespace, after GXBuildTabs.inl, which does the placing): the
// cheer key (Ctrl+C) on one of the player's own buildings, or with one selected, puts another of it on the cursor, facing the same
// way. A click places it and the nearest free builder goes, as from a build tab; what is selected stays selected. On anything else
// the key is the cheer, as it was. Only in a game against the computer. GXHud.ini "CopyBuilding = 0" switches it off.
// ---------------------------------------------------------------------------------------------------------------------
/// The building the key means: the one under the mouse, else the first selected one.
static Object *copyMeant( const Player *local )
{
	const ICoord2D mouse = TheMouse->getMouseStatus()->pos;
	Bool covered = FALSE;
	for (GameWindow *window = TheWindowManager->getWindowUnderCursor( mouse.x, mouse.y ); window != nullptr; window = window->winGetParent())
		covered = covered || !BitIsSet( window->winGetStatus(), WIN_STATUS_SEE_THRU );
	Drawable *over = covered ? nullptr : TheTacticalView->pickDrawable( &mouse, FALSE, PICK_TYPE_SELECTABLE );
	Object *obj = over != nullptr ? over->getObject() : nullptr;
	if (obj != nullptr && obj->isKindOf( KINDOF_STRUCTURE ) && obj->getControllingPlayer() == local)
		return obj;
	const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
	for (DrawableListCIt it = selected->begin(); it != selected->end(); ++it)
	{
		obj = *it != nullptr ? (*it)->getObject() : nullptr;
		if (obj != nullptr && obj->isKindOf( KINDOF_STRUCTURE ) && obj->getControllingPlayer() == local)
			return obj;
	}
	return nullptr;
}

/// TRUE = the key was for a building and is used up; FALSE = it is the cheer.
static Bool copyBuilding()
{
	static const Bool on = gxHudSetting( "CopyBuilding", 1 ) != 0;
	Player *local = ThePlayerList != nullptr ? ThePlayerList->getLocalPlayer() : nullptr;
	if (!on || local == nullptr || !local->isPlayerActive() || TheGameLogic->isInMultiplayerGame() || TheGameLogic->isInReplayGame()
		|| !TheInGameUI->getInputEnabled() || TheMouse == nullptr || TheTacticalView == nullptr || TheWindowManager == nullptr || modalUp())
		return FALSE;
	const Object *like = copyMeant( local );
	if (like == nullptr)
		return FALSE;

	// what the buildings tab would show, without opening it
	const Int tab = s_tab;
	const std::vector<TabCell> cells = s_tabCells;
	s_tab = GXBuildTabs::BUILDINGS;
	tabGather( local, TRUE );
	TabCell c;
	Bool found = FALSE;
	for (const TabCell &cell : s_tabCells)
		if (!found && ( cell.thing == like->getTemplate() || cell.thing->isEquivalentTo( like->getTemplate() ) ))
		{
			c = cell;
			found = TRUE;
		}
	s_tab = tab;
	s_tabCells = cells;
	s_tabsMs = 0;

	if (!found)
	{
		TheInGameUI->message( UnicodeString( L"None of your builders can build this" ) );
		return TRUE;
	}
	Object *builder = c.can || c.busy ? tabHand( c.makers, c.thing, like->getPosition(), c.busy ) : nullptr;
	if (builder == nullptr)
	{
		tabRefuse( c );
		return TRUE;
	}
	AudioEventRTS click( "GUIClick" );
	TheAudio->addAudioEvent( &click );
	TheInGameUI->setGUICommand( nullptr );
	TheInGameUI->placeBuildAvailable( c.thing, builder->getDrawable() );
	TheInGameUI->gxTurnPlacement( like->getOrientation() );
	s_tabPlace = c.thing;
	s_tabPlaceFrom = builder->getID();
	s_tabHands = c.makers;
	GXRecorder::note( "copy.place", "%s, %d builders", c.thing->getName().str(), (Int)c.makers.size() );
	return TRUE;
}
