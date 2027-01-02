// GXArmyKeys.inl
// GeneralsX @feature The three army keys, see GXArmyKeys.h. Included by InGameUI.cpp after GXSpectatorHud.inl, whose stance
// chip (GXStanceChip.inl) says whether stances are on.

namespace GXArmyKeys
{

static Int s_idleOn = -1, s_hurtOn = -1, s_stanceOn = -1;		///< GXHud.ini, -1 = not read yet for this match
static std::vector<ObjectID> s_seen;													///< the idle units the key has been at in this round

static bool on( Int *kept, const char *key )
{
	if (*kept < 0)
		*kept = gxHudSetting( key, 1 ) != 0 ? 1 : 0;
	return *kept == 1;
}

/// The selection becomes these units, as a click's does.
static void select( const std::vector<Object *> &units )
{
	TheInGameUI->deselectAllDrawables();
	GameMessage *group = TheMessageStream->appendMessage( GameMessage::MSG_CREATE_SELECTED_GROUP );
	group->appendBooleanArgument( TRUE );
	for (size_t i = 0; i < units.size(); ++i)
	{
		group->appendObjectIDArgument( units[i]->getID() );
		TheInGameUI->selectDrawable( units[i]->getDrawable() );
	}
}

/// A fighting unit on the ground that nobody gave anything to do. Aircraft have a key of their own (GXIdleJets.h). A unit
/// on guard has an order, and one that stands its ground or holds fire was put there.
static void findIdle( Object *obj, void *userData )
{
	if (obj == nullptr || obj->isEffectivelyDead() || obj->isDisabled() || obj->isContained() || !obj->isLocallyControlled()
		|| obj->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) || obj->getDrawable() == nullptr || !obj->getDrawable()->isSelectable())
		return;
	if (obj->isKindOf( KINDOF_STRUCTURE ) || obj->isKindOf( KINDOF_AIRCRAFT ) || obj->isKindOf( KINDOF_DRONE ) || obj->isKindOf( KINDOF_DOZER )
		|| obj->isKindOf( KINDOF_HARVESTER ) || !obj->isMobile() || !obj->isAbleToAttack())
		return;
	const AIUpdateInterface *ai = obj->getAIUpdateInterface();
	if (ai == nullptr || !ai->isIdle() || gxStanceOf( obj->getID() ) != GXStanceRule::FREE)
		return;
	static_cast<std::vector<Object *> *>( userData )->push_back( obj );
}

}  // namespace GXArmyKeys

bool gxIdleArmyOn() { return GXArmyKeys::on( &GXArmyKeys::s_idleOn, "IdleArmyKey" ); }
bool gxPickHurtOn() { return GXArmyKeys::on( &GXArmyKeys::s_hurtOn, "PickHurtKey" ); }
bool gxNextStanceOn() { return GXArmyKeys::on( &GXArmyKeys::s_stanceOn, "StanceKey" ) && GXSpecHud::stanceOn(); }

const char *gxIdleArmy()
{
	using namespace GXArmyKeys;
	const Player *local = ThePlayerList != nullptr ? ThePlayerList->getLocalPlayer() : nullptr;
	if (TheInGameUI == nullptr || TheMessageStream == nullptr || TheTacticalView == nullptr || local == nullptr || !local->isPlayerActive())
		return "no player";
	std::vector<Object *> idle;
	local->iterateObjects( findIdle, &idle );
	if (idle.empty())
	{
		s_seen.clear();
		TheInGameUI->messageNoFormat( UnicodeString( L"No idle army units" ) );
		return "nobody idle";
	}

	// who got an order since is not "seen" any more when he is idle the next time
	std::vector<GXArmyKeysRule::Unit> units;
	std::vector<ObjectID> still;
	for (size_t i = 0; i < idle.size(); ++i)
	{
		const Bool seen = std::find( s_seen.begin(), s_seen.end(), idle[i]->getID() ) != s_seen.end();
		if (seen)
			still.push_back( idle[i]->getID() );
		units.push_back( GXArmyKeysRule::Unit{ idle[i]->getPosition()->x, idle[i]->getPosition()->y, seen != FALSE } );
	}
	s_seen.swap( still );

	const std::vector<GXArmyKeysRule::Group> all = GXArmyKeysRule::groups( units );
	bool again = false;
	const Int pick = GXArmyKeysRule::next( all, units, &again );
	if (again)
		s_seen.clear();
	const GXArmyKeysRule::Group &group = all[(size_t)pick];
	std::vector<Object *> chosen;
	for (size_t i = 0; i < group.size(); ++i)
	{
		chosen.push_back( idle[group[i]] );
		if (std::find( s_seen.begin(), s_seen.end(), idle[group[i]]->getID() ) == s_seen.end())
			s_seen.push_back( idle[group[i]]->getID() );
	}
	select( chosen );
	TheTacticalView->userLookAt( idle[GXArmyKeysRule::middle( group, units )]->getPosition() );

	UnicodeString line;
	if (all.size() > 1)
		line.format( L"Idle army: %d here, %d in %d groups", (Int)chosen.size(), (Int)idle.size(), (Int)all.size() );
	else
		line.format( L"Idle army: %d", (Int)chosen.size() );
	TheInGameUI->messageNoFormat( line );
	fprintf( stderr, "[GXARMY] idle: %d of %d units, %d groups%s\n", (Int)chosen.size(), (Int)idle.size(), (Int)all.size(), again ? ", round again" : "" );
	return "IDLE_ARMY";
}

const char *gxPickHurt()
{
	using namespace GXArmyKeys;
	if (TheInGameUI == nullptr || TheMessageStream == nullptr || !TheInGameUI->areSelectedObjectsControllable())
		return "nothing selected";
	std::vector<Object *> units;
	std::vector<float> health;
	const DrawableList *picked = TheInGameUI->getAllSelectedDrawables();
	for (DrawableListCIt it = picked->begin(); it != picked->end(); ++it)
	{
		Object *unit = *it != nullptr ? (*it)->getObject() : nullptr;
		const BodyModuleInterface *body = unit != nullptr ? unit->getBodyModule() : nullptr;
		if (body == nullptr || body->getMaxHealth() <= 0.0f || unit->isEffectivelyDead() || unit->isKindOf( KINDOF_STRUCTURE ) || !unit->isLocallyControlled())
			continue;
		units.push_back( unit );
		health.push_back( body->getHealth() / body->getMaxHealth() );
	}
	if (units.empty())
		return "no unit selected";
	const std::vector<bool> keep = GXArmyKeysRule::hurt( health );
	std::vector<Object *> hurt;
	for (size_t i = 0; i < units.size(); ++i)
		if (keep[i])
			hurt.push_back( units[i] );
	fprintf( stderr, "[GXARMY] hurt: %d of %d selected\n", (Int)hurt.size(), (Int)units.size() );
	if (hurt.empty())
	{
		TheInGameUI->messageNoFormat( UnicodeString( L"None of these units is damaged" ) );
		return "nobody hurt";
	}
	select( hurt );
	UnicodeString line;
	line.format( L"Damaged: %d of %d", (Int)hurt.size(), (Int)units.size() );
	TheInGameUI->messageNoFormat( line );
	return "PICK_HURT";
}

const char *gxNextStance()
{
	if (TheInGameUI == nullptr || TheMessageStream == nullptr || TheGameLogic == nullptr || ThePlayerList == nullptr
		|| TheGameLogic->isInMultiplayerGame() || TheGameLogic->isInReplayGame())
		return "not here";
	const Player *me = ThePlayerList->getLocalPlayer();
	Int count[GXStanceRule::STANCES] = { 0, 0, 0 };
	const DrawableList *picked = TheInGameUI->getAllSelectedDrawables();
	for (DrawableListCIt it = picked->begin(); it != picked->end(); ++it)
	{
		const Object *unit = *it != nullptr ? (*it)->getObject() : nullptr;
		const Int stance = gxStanceCan( unit, me ) ? gxStanceOf( unit->getID() ) : -1;
		if (GXStanceRule::valid( stance ))
			++count[stance];
	}
	const Int shown = GXStanceRule::shown( count );
	if (shown == GXStanceRule::SHOW_NONE)
		return "no unit that takes a stance";
	const Int stance = GXArmyKeysRule::nextStance( shown, GXStanceRule::STANCES );
	TheMessageStream->appendMessage( GameMessage::MSG_GX_STANCE )->appendIntegerArgument( stance );
	UnicodeString line;
	line.format( L"Stance: %ls", GXStanceRule::name( stance ) );
	TheInGameUI->messageNoFormat( line );
	GXRecorder::note( "stance.key", "stance=%d", stance );
	return "STANCE";
}

void gxArmyKeysReset()
{
	GXArmyKeys::s_idleOn = GXArmyKeys::s_hurtOn = GXArmyKeys::s_stanceOn = -1;
	GXArmyKeys::s_seen.clear();
}
