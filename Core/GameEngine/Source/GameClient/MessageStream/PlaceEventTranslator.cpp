/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////

// FILE: PlaceEventTranslator.cpp ///////////////////////////////////////////////////////////
// Author: Steven Johnson, Dec 2001

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/BuildAssistant.h"
#include "Common/GXProRules.h"	// GeneralsX: SHIFT_PLACE_BUILDINGS
#include "Common/GXShiftBuild.h"	// GeneralsX: letting go of Shift ends the placing
#include "Common/GameAudio.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/SpecialPower.h"
#include "Common/ThingTemplate.h"

#include "GameClient/CommandXlat.h"
#include "GameClient/ControlBar.h"
#include "GameClient/Drawable.h"
#include "GameClient/Eva.h"
#include "GameClient/GXBuildTabsHooks.h"	// GeneralsX: a building placed from a build tab
#include "GameClient/Keyboard.h"	// GeneralsX: SHIFT_PLACE_BUILDINGS, is Shift held
#include "GameClient/PlaceEventTranslator.h"

#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"

#include "GameLogic/Module/ProductionUpdate.h"



// GeneralsX: SHIFT_PLACE_BUILDINGS - the building is still on the cursor because Shift was held when the last one was placed; and
// whether Shift was held when the button went down (let go before the button, it still is a Shift placement).
static Bool s_gxKept = FALSE;
static Bool s_gxShiftPress = FALSE;

static Bool gxShiftHeld()
{
	return TheKeyboard != nullptr && TheKeyboard->isShift();
}

#if RTS_ZEROHOUR
// GeneralsX: a building slides flush beside another (GXSnapBuild.inl, in InGameUI.cpp)
void gxSnapPress( const Coord3D *ground, Object *builder );		///< the button went down: where it stands then is kept
Bool gxSnapAnchor( Coord3D *at, Real *angle );								///< that spot and facing, for the picture and the order
Real gxSnapAngleBefore( Real angle );													///< without the facing it took from a neighbour

// GeneralsX: a row of base defences in one drag (GXRowBuild.inl, in InGameUI.cpp)
void gxRowPress( const Coord3D *at, const Object *builder );																						///< Shift + press: a drag from here is a row
Bool gxRowStart( Coord3D *at );																																					///< a drag for a row is on: its first spot
Real gxRowAngleBefore( Real angle );																																		///< without the turn a row gave the picture
Bool gxRowWheel( Real spin );																																						///< the wheel sets the gap; FALSE = it is the camera's
Bool gxRowOrders( const Object *builder, std::vector<Coord3D> &spots, Real &angle, LegalBuildCode &why );	///< let go: FALSE = no row

/// The row's orders, one Shift placement for each spot, all to the one builder.
static void gxSendRow( const ThingTemplate *build, const Object *builder, Bool fromTab, const std::vector<Coord3D> &spots, Real angle )
{
	if( fromTab )
		gxTabOrderTo( builder );
	for( const Coord3D &spot : spots )
	{
		GameMessage *order = TheMessageStream->appendMessage( GameMessage::MSG_DOZER_CONSTRUCT );
		order->appendIntegerArgument( build->getTemplateID() );
		order->appendLocationArgument( spot );
		order->appendRealArgument( angle );
		order->appendBooleanArgument( TRUE );
	}
	if( fromTab )
	{
		gxTabOrderBack();
		DrawableList voice;
		voice.push_back( builder->getDrawable() );
		pickAndPlayUnitVoiceResponse( &voice, GameMessage::MSG_DOZER_CONSTRUCT );
	}
	else
		pickAndPlayUnitVoiceResponse( TheInGameUI->getAllSelectedDrawables(), GameMessage::MSG_DOZER_CONSTRUCT );
}
#endif

//-------------------------------------------------------------------------------------------------
PlaceEventTranslator::PlaceEventTranslator() : m_frameOfUpButton(-1)
{
}

//-------------------------------------------------------------------------------------------------
PlaceEventTranslator::~PlaceEventTranslator()
{
}

//-------------------------------------------------------------------------------------------------
/** Translator to process raw input messages into the "place something" message(s) */
//-------------------------------------------------------------------------------------------------
GameMessageDisposition PlaceEventTranslator::translateGameMessage(const GameMessage *msg)
{
	GameMessageDisposition disp = KEEP_MESSAGE;

#if RTS_ZEROHOUR
	// GeneralsX: SHIFT_PLACE_BUILDINGS - with Shift let go the building leaves the cursor: the next click would place one more without
	// Shift, and that ends the builder's list.
	if( s_gxKept )
	{
		const Bool pending = TheInGameUI->getPendingPlaceType() != nullptr;
		if( GXShiftBuild::placingEnds( pending != FALSE, gxShiftHeld() != FALSE, TheInGameUI->isPlacementAnchored() != FALSE ) )
			TheInGameUI->placeBuildAvailable( nullptr, nullptr );
		if( TheInGameUI->getPendingPlaceType() == nullptr )
			s_gxKept = FALSE;
	}
#endif

	switch(msg->getType())
	{

		//---------------------------------------------------------------------------------------------
		// TheSuperHackers @bugfix Prevent double-clicks from falling through to other translators during building placement
		case GameMessage::MSG_RAW_MOUSE_LEFT_DOUBLE_CLICK:
		case GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_DOWN:
		{
			// if we're in a building placement mode, do the place and send to all players
			const ThingTemplate *build = TheInGameUI->getPendingPlaceType();
			if( build && TheInGameUI->isPlacementAnchored() == FALSE )
			{
				ICoord2D mouse = msg->getArgument(0)->pixel;
				Coord3D world;

				// translate mouse position to world position
				if( !TheTacticalView->screenToTerrain( &mouse, &world ) )
				{
					TheInGameUI->placeBuildAvailable( nullptr, nullptr );
					break;
				}

				//
				// placing things causes a dozer to go over and build it ... get the dozer in question
				// from the in game UI
				//
				Object *builderObject = TheGameLogic->findObjectByID( TheInGameUI->getPendingPlaceSourceObjectID() );

				// GeneralsX: placed from a build tab, the builder is chosen for the spot: another can take over
				if( builderObject == nullptr )
					builderObject = gxTabBuilder( &world, FALSE );

				// if our source object is gone cancel this whole placement process
				if( builderObject == nullptr )
				{

					TheInGameUI->placeBuildAvailable( nullptr, nullptr );
					break;

				}

				// set this location as the placement anchor
				TheInGameUI->setPlacementStart( &mouse );
				s_gxShiftPress = gxShiftHeld();	// GeneralsX: SHIFT_PLACE_BUILDINGS
#if RTS_ZEROHOUR
				gxSnapPress( &world, builderObject );
				if( s_gxShiftPress && TheGameLogic->isGxProRule( GXProRules::SHIFT_PLACE_BUILDINGS ) )
				{
					Real gxFacing = 0.0f;
					gxSnapAnchor( &world, &gxFacing );	// a row starts where its first one slid to
					gxRowPress( &world, builderObject );
				}
#endif

/*
//
// This block of code checks for valid placement on a down mouse click, but since we can
// rotate a building into a valid location, this check prevents us from placing things
// down in some legal locations
//
				// get the type of thing we want to build
				const ThingTemplate *whatToBuild = TheInGameUI->getPendingPlaceType();

				//
				// if the spot at which they choose to place this thing is illegal we won't start
				// the placement anchor, instead we play a "can't do that" sound
				//
				LegalBuildCode lbc;
				lbc = TheBuildAssistant->isLocationLegalToBuild( &world,
																												 whatToBuild,
																												 TheInGameUI->getPlacementAngle(),
																												 BuildAssistant::USE_QUICK_PATHFIND |
																												 BuildAssistant::TERRAIN_RESTRICTIONS |
																												 BuildAssistant::CLEAR_PATH |
																												 BuildAssistant::NO_OBJECT_OVERLAP,
																												 builderObject );
				if( lbc != LBC_OK )
				{
					static const Sound *noCanDoSound = TheAudio->Sounds->getSound( "NoCanDoSound" );

					// play a can't do that sound
					TheAudio->Sounds->playSound( noCanDoSound );

					// display a message to the user as to why you can't build there
					TheInGameUI->displayCantBuildMessage( lbc );

				}
				else
				{

					// start placement anchor
					TheInGameUI->setPlacementStart(&mouse);

				}
*/

				// used the input
				disp = DESTROY_MESSAGE;

			}
			break;
		}

		//---------------------------------------------------------------------------------------------
		case GameMessage::MSG_MOUSE_LEFT_DOUBLE_CLICK:
		case GameMessage::MSG_MOUSE_LEFT_CLICK:
		{
			// if we're in a building placement mode, do the place and send to all players
			const ThingTemplate *build = TheInGameUI->getPendingPlaceType();

			// ... and also remove any radius cursor that is active.
			// (srj sez: not sure if this is always necessary... more of a failsafe to make it go away.)
			TheInGameUI->setRadiusCursorNone();

			if (build && TheInGameUI->isPlacementAnchored())
			{
				GameMessage *placeMsg;
				Coord3D worldStart, worldEnd;
				Real angle;
				ICoord2D anchorStart, anchorEnd;
				Bool isLineBuild = TheBuildAssistant->isLineBuildTemplate( build );

				// get the angle of the drawable at the cursor to use as the initial angle
				angle = TheInGameUI->getPlacementAngle();

				// get start point from the anchor arrow used to place and select angles
				TheInGameUI->getPlacementPoints( &anchorStart, &anchorEnd );

				// translate the screen position of start to world target location
				if( !TheTacticalView->screenToTerrain( &anchorStart, &worldStart ) )
					break;

				if( isLineBuild && !TheTacticalView->screenToTerrain( &anchorEnd, &worldEnd ) )
					break;

#if RTS_ZEROHOUR
				angle = gxRowAngleBefore( gxSnapAngleBefore( angle ) );
				gxSnapAnchor( &worldStart, &angle );
				gxRowStart( &worldStart );
#endif

				Object *builderObj = TheGameLogic->findObjectByID( TheInGameUI->getPendingPlaceSourceObjectID() );

				// GeneralsX: SHIFT_PLACE_BUILDINGS (Common/GXProRules.h) - with the match's rule on and Shift held (not a wall line), the
				// order says so (a busy builder puts it up after the one it is on, GameLogic::onDozerConstruct) and the building stays
				// on the cursor for the next spot. Otherwise the retail 3-argument order and the cursor ends.
#if RTS_ZEROHOUR
				const Bool gxKeepPlacing = !isLineBuild && TheGameLogic->isGxProRule( GXProRules::SHIFT_PLACE_BUILDINGS )
					&& ( gxShiftHeld() || s_gxShiftPress );
#else
				const Bool gxKeepPlacing = FALSE;
#endif

				// GeneralsX: placed from a build tab: the free builder nearest to the spot goes. None: say so, and the building stays on
				// the cursor for when one is free.
				const Bool gxFromTab = gxTabPlacing();
				if( gxFromTab )
				{
					builderObj = gxTabBuilder( &worldStart, gxKeepPlacing );
					if( builderObj == nullptr )
					{
						TheInGameUI->message( UnicodeString( L"Every builder is putting something up" ) );
						TheInGameUI->setPlacementStart( nullptr );
						disp = DESTROY_MESSAGE;
						m_frameOfUpButton = TheGameLogic->getFrame();
						break;
					}
				}

				//Kris: September 27, 2002
				//Make sure we have enough CASH to build it! It's possible that between the
				//time we initiated it and the time we confirm it, a hacker has stolen some of
				//our cash!
				CanMakeType cmt = TheBuildAssistant->canMakeUnit( builderObj, build );
				if( cmt != CANMAKE_OK )
				{
					if( gxKeepPlacing )
						TheInGameUI->setPlacementStart( nullptr );	// GeneralsX: a refused Shift click starts the next afresh
					if (cmt == CANMAKE_NO_MONEY)
					{
						TheEva->setShouldPlay(EVA_InsufficientFunds);
						TheInGameUI->message( "GUI:NotEnoughMoneyToBuild" );
						break;
					}
					else if (cmt == CANMAKE_QUEUE_FULL)
					{
						TheInGameUI->message( "GUI:ProductionQueueFull" );
						break;
					}
					else if (cmt == CANMAKE_PARKING_PLACES_FULL)
					{
						TheInGameUI->message( "GUI:ParkingPlacesFull" );
						break;
					}
					else if( cmt == CANMAKE_MAXED_OUT_FOR_PLAYER )
					{
						TheInGameUI->message( "GUI:UnitMaxedOut" );
						break;
					}
					// get out of pending placement mode, this will also clear the arrow anchor status
					TheInGameUI->placeBuildAvailable( nullptr, nullptr );
					break;
				}

				DEBUG_ASSERTCRASH(builderObj != nullptr, ("builderObj is null"));

#if RTS_ZEROHOUR
				// GeneralsX: a row of base defences
				std::vector<Coord3D> gxSpots;
				LegalBuildCode gxWhy;
				if( gxKeepPlacing && gxRowOrders( builderObj, gxSpots, angle, gxWhy ) )
				{
					if( !gxSpots.empty() )
					{
						gxSendRow( build, builderObj, gxFromTab, gxSpots, angle );
						s_gxKept = TRUE;
					}
					else
					{
						// every one is red: say why, as for a single one
						if( gxWhy != LBC_OK )
							TheInGameUI->displayCantBuildMessage( gxWhy );
						AudioEventRTS gxNo = *builderObj->getTemplate()->getPerUnitSound( "VoiceNoBuild" );
						gxNo.setObjectID( builderObj->getID() );
						TheAudio->addAudioEvent( &gxNo );
						static AudioEventRTS gxNoCanDo( "NoCanDoSound" );
						TheAudio->addAudioEvent( &gxNoCanDo );
					}
					TheInGameUI->setPlacementStart( nullptr );
					TheInGameUI->clearAttackMoveToMode();
					disp = DESTROY_MESSAGE;
					m_frameOfUpButton = TheGameLogic->getFrame();
					break;
				}
#endif

				// check to see if this is a legal location to build something at
				LegalBuildCode lbc;
				lbc = TheBuildAssistant->isLocationLegalToBuild( &worldStart,
																												 build,
																												 angle,
																												 BuildAssistant::USE_QUICK_PATHFIND |
																												 BuildAssistant::TERRAIN_RESTRICTIONS |
																												 BuildAssistant::CLEAR_PATH |
																												 BuildAssistant::NO_OBJECT_OVERLAP |
																												 BuildAssistant::SHROUD_REVEALED |
																												 BuildAssistant::IGNORE_STEALTHED |
																												 BuildAssistant::FAIL_STEALTHED_WITHOUT_FEEDBACK,
																												 builderObj, nullptr );
				if( lbc == LBC_OK )
				{
					//Are we building this structure via the special power system? (special case for sneak attack)
					if( builderObj )
					{
						ProductionUpdateInterface *puInterface = builderObj->getProductionUpdateInterface();
						if( puInterface )
						{
							const CommandButton *commandButton = puInterface->getSpecialPowerConstructionCommandButton();
							if( commandButton )
							{
								//If we get this far, then we aren't going to really build the object using the production update
								//interface. Instead, we're going to trigger the special power to create it magically without a
								//dozer/worker.
								placeMsg = TheMessageStream->appendMessage( GameMessage::MSG_DO_SPECIAL_POWER_AT_LOCATION );
								placeMsg->appendIntegerArgument( commandButton->getSpecialPowerTemplate()->getID() ); //The ID of the special power template.
								placeMsg->appendLocationArgument( worldStart ); //Position of special to be fired.
								placeMsg->appendRealArgument( angle ); //Angle of special to be fired.
								placeMsg->appendObjectIDArgument( INVALID_ID ); //There is no object in the way.
								placeMsg->appendIntegerArgument( commandButton->getOptions() ); //Command button options.
								placeMsg->appendObjectIDArgument( builderObj->getID() ); //The source object responsible for firing the special.

								// get out of pending placement mode, this will also clear the arrow anchor status
								TheInGameUI->placeBuildAvailable( nullptr, nullptr );

								// used the input
								disp = DESTROY_MESSAGE;
								m_frameOfUpButton = TheGameLogic->getFrame();
								break;
							}
						}
					}

					// GeneralsX: from a build tab the order is that builder's, whatever is selected
					if( gxFromTab )
						gxTabOrderTo( builderObj );

					// create the right kind of message
					if( isLineBuild )
						placeMsg = TheMessageStream->appendMessage( GameMessage::MSG_DOZER_CONSTRUCT_LINE );
					else
						placeMsg = TheMessageStream->appendMessage( GameMessage::MSG_DOZER_CONSTRUCT );

					placeMsg->appendIntegerArgument(build->getTemplateID());
					placeMsg->appendLocationArgument(worldStart);
					placeMsg->appendRealArgument(angle);
					if( isLineBuild )
					{
						placeMsg->appendLocationArgument( worldEnd );
					}

					if( gxKeepPlacing )
						placeMsg->appendBooleanArgument( TRUE );

					if( gxFromTab )
					{
						gxTabOrderBack();
						DrawableList gxVoice;
						gxVoice.push_back( builderObj->getDrawable() );
						pickAndPlayUnitVoiceResponse( &gxVoice, placeMsg->getType() );
					}
					else
						pickAndPlayUnitVoiceResponse( TheInGameUI->getAllSelectedDrawables(), placeMsg->getType() );

					// get out of pending placement mode, this will also clear the arrow anchor status
					if( gxKeepPlacing )
					{
						TheInGameUI->setPlacementStart( nullptr );	// GeneralsX: only unhook the anchor, as a refused spot below does
						s_gxKept = TRUE;
					}
					else
						TheInGameUI->placeBuildAvailable( nullptr, nullptr );

				}
				else
				{
					// can't place, display why
					TheInGameUI->displayCantBuildMessage( lbc );

					//Cannot build here -- play the voice sound from the dozer
					AudioEventRTS sound = *builderObj->getTemplate()->getPerUnitSound( "VoiceNoBuild" );
					sound.setObjectID( builderObj->getID() );
					TheAudio->addAudioEvent( &sound );

					// play a can't do that sound (UI beep type sound)
					static AudioEventRTS noCanDoSound( "NoCanDoSound" );
					TheAudio->addAudioEvent( &noCanDoSound );

					// unhook the anchor so they can try again
					TheInGameUI->setPlacementStart( nullptr );

				}

				// used the input
				disp = DESTROY_MESSAGE;
				m_frameOfUpButton = TheGameLogic->getFrame();

			}

			if (disp == DESTROY_MESSAGE)
				TheInGameUI->clearAttackMoveToMode();

			break;

		}

#if RTS_ZEROHOUR
		//---------------------------------------------------------------------------------------------
		case GameMessage::MSG_RAW_MOUSE_WHEEL:
		{
			// GeneralsX: during a row's drag the wheel sets the gap and does not zoom
			if( TheInGameUI->isPlacementAnchored() && gxRowWheel( msg->getArgument( 1 )->real ) )
				disp = DESTROY_MESSAGE;
			break;
		}
#endif

		//---------------------------------------------------------------------------------------------
		case GameMessage::MSG_RAW_MOUSE_POSITION:
		{
			// if a building placement is in progress update the destination position
			if (TheInGameUI->isPlacementAnchored())
			{
				const Int PLACEMENT_DRAG_THRESHOLD_DIST = 5;  // in pixels away from anchor point
				ICoord2D mouse = msg->getArgument(0)->pixel;

				//
				// we will only process placement end point sets (clicking, and dragging to set angles)
				// if we have moved far enough away from the start point
				//
				ICoord2D start;
				TheInGameUI->getPlacementPoints( &start, nullptr );

				Int x, y;
				x = mouse.x - start.x;
				y = mouse.y - start.y;
				if( sqrt( (x * x) + (y * y) ) >= PLACEMENT_DRAG_THRESHOLD_DIST )
				{

					TheInGameUI->setPlacementEnd(&mouse);
					disp = DESTROY_MESSAGE;

				}

			}
			break;
		}
	}

	return disp;
}


