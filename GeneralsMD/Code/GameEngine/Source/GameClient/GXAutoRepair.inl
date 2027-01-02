// ---------------------------------------------------------------------------------------------------------------------
// Auto repair (GameClient/GXAutoRepair.h; included once, inside GXSpectatorHud.inl's namespace, after GXRebuildLost.inl):
// once a second each idle builder of the player's is sent to the nearest damaged building of his within reach that
// nobody repairs yet and that was not hit for 5 s. The order is the player's own (MSG_DO_REPAIR), so a replay has it.
// GXHud.ini "AutoRepair = 0": builders wait for an order, as before.
// ---------------------------------------------------------------------------------------------------------------------
static Int s_repairOn = -1;						///< -1 = not read yet for this match
static UnsignedInt s_repairThought = 0, s_repairSeen = 0;
struct RepairClaim
{
	ObjectID target;
	UnsignedInt frame;
};
static std::vector<RepairClaim> s_repairClaims;

static Bool repairOn()
{
	if (s_repairOn < 0)
	{
		s_repairOn = gxHudSetting( "AutoRepair", 1 ) != 0 ? 1 : 0;
		fprintf( stderr, "[GXREPAIR] auto repair %d\n", s_repairOn );
	}
	return s_repairOn == 1 && TheNetwork == nullptr && !TheGameLogic->isInMultiplayerGame() && !TheGameLogic->isInReplayGame();
}

static void repairNewMatch()
{
	s_repairOn = -1;
	s_repairThought = 0;
	s_repairClaims.clear();
}

struct RepairLook
{
	std::vector<LostHand> hands;
	std::vector<Object *> hurt;
	UnsignedInt frame;
};

static void repairLook( Object *obj, void *userData )
{
	RepairLook *look = static_cast<RepairLook *>( userData );
	lostHandLook( obj, &look->hands );
	if (obj == nullptr || !obj->isKindOf( KINDOF_STRUCTURE ) || obj->isEffectivelyDead() || obj->isKindOf( KINDOF_REBUILD_HOLE )
			|| obj->getStatusBits().test( OBJECT_STATUS_UNDER_CONSTRUCTION ) || obj->getStatusBits().test( OBJECT_STATUS_SOLD ))
		return;
	const BodyModuleInterface *body = obj->getBodyModule();
	if (body == nullptr || !GXAutoRepairRule::hurt( body->getHealth(), body->getMaxHealth() ))
		return;
	const UnsignedInt *hit = body->getLastDamageTimestamp();
	if (GXAutoRepairRule::quiet( look->frame, hit != nullptr && *hit != 0xffffffffu, hit != nullptr ? *hit : 0 ))
		look->hurt.push_back( obj );
}

/// InGameUI::update's hook, after lostUpdate().
static void repairUpdate()
{
	if (!inMatch() || ThePlayerList == nullptr || TheMessageStream == nullptr || TheActionManager == nullptr || TheInGameUI == nullptr)
		return;
	const UnsignedInt frame = TheGameLogic->getFrame();
	if (frame < s_repairSeen)
		repairNewMatch();
	s_repairSeen = frame;
	if (frame - s_repairThought < (UnsignedInt)LOGICFRAMES_PER_SECOND)
		return;
	s_repairThought = frame;
	Player *local = ThePlayerList->getLocalPlayer();
	if (!repairOn() || local == nullptr || !local->isPlayerActive() || s_lostWorks)		// rebuilding needs the builders first
		return;
	RepairLook look;
	look.frame = frame;
	local->iterateObjects( repairLook, &look );
	if (look.hurt.empty() || look.hands.empty())
		return;

	std::vector<unsigned> claimed;
	for (size_t i = 0; i < s_repairClaims.size(); )
		if (frame - s_repairClaims[i].frame > GXAutoRepairRule::CLAIM_FRAMES)
			s_repairClaims.erase( s_repairClaims.begin() + i );
		else
			claimed.push_back( (unsigned)s_repairClaims[i++].target );
	for (LostHand &h : look.hands)
		if (h.dozer->isTaskPending( DOZER_TASK_REPAIR ))
			claimed.push_back( (unsigned)h.dozer->getTaskTarget( DOZER_TASK_REPAIR ) );
	std::vector<GXAutoRepairRule::Spot> spots;
	for (Object *o : look.hurt)
	{
		const GXAutoRepairRule::Spot s = { o->getPosition()->x, o->getPosition()->y, (unsigned)o->getID() };
		spots.push_back( s );
	}

	Int sent = 0;
	for (LostHand &h : look.hands)
	{
		if (sent >= GXAutoRepairRule::MOST_ORDERS)
			break;
		if (!h.ai->isIdle() || h.dozer->isAnyTaskPending())
			continue;
		const Drawable *draw = h.obj->getDrawable();
		if (draw != nullptr && draw->isSelected())
			continue;			// the player has it in hand
		const GXAutoRepairRule::Spot from = { h.obj->getPosition()->x, h.obj->getPosition()->y, (unsigned)h.obj->getID() };
		for (;;)
		{
			const Int i = GXAutoRepairRule::nearest( from, spots.data(), (Int)spots.size(), claimed.data(), (Int)claimed.size(), GXAutoRepairRule::RANGE );
			if (i < 0)
				break;
			claimed.push_back( spots[i].id );
			Object *target = look.hurt[i];
			if (!TheActionManager->canRepairObject( h.obj, target, CMD_FROM_PLAYER ))
				continue;			// not this one: the next nearest
			orderTo( h.obj->getID() );
			TheMessageStream->appendMessage( GameMessage::MSG_DO_REPAIR )->appendObjectIDArgument( target->getID() );
			orderBack();
			const RepairClaim c = { target->getID(), frame };
			s_repairClaims.push_back( c );
			++sent;
			fprintf( stderr, "[GXREPAIR] f=%u builder %u goes to repair %s %u\n", frame, (unsigned)h.obj->getID(),
				target->getTemplate()->getName().str(), (unsigned)target->getID() );
			GXRecorder::note( "repair.auto", "builder=%u target=%u", (unsigned)h.obj->getID(), (unsigned)target->getID() );
			break;
		}
	}
}
