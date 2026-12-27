// GXPhotoMode.h
// GeneralsX @feature Photo mode (Ctrl+P): the interface goes, the camera flies free, the battle stands still until Space.
// Client only: the player's own camera, the orders and the match are as they were. Zero Hour only.
// A unit's eyes (Ctrl+E) is the same mode with the camera on a selected unit and the battle running: GXEyesRule.h.
// The mode itself is in GXPhotoMode.inl (InGameUI.cpp), the camera in W3DView.cpp, the key in MetaEvent.cpp.

#pragma once

class Drawable;
class GameMessageTranslator;
struct GXGunView;

extern Bool gxPhotoOn();
extern Bool gxPhotoStep();										///< once per drawn frame, before the camera: ends the mode when it must; is it on?
extern const char *gxPhotoToggle();						///< the key; returns what it did, for the key trace
extern void gxPhotoReset();										///< the match is over
extern void gxPhotoMoves( Int *ahead, Int *right, Int *up, Bool *fast, Bool *slow );	///< the keys held now
extern Real gxPhotoTakeSpin();								///< the wheel since the last call
extern void gxPhotoDraw( const AsciiString &fontName );	///< the help at the bottom, in place of the whole interface
extern Bool gxPhotoTakesShot( Int format );		///< the screenshot key: TRUE = photo mode takes it once its help is off the picture
extern GameMessageTranslator *gxNewPhotoTranslator();

extern const char *gxEyesToggle();						///< the other key: the camera on the selected unit
extern Bool gxEyesOn();
extern Bool gxEyesSeat( Coord3D *eye, Real *heading, Bool *other );	///< the unit as it is drawn now; other = not the one of the last call; FALSE = it is gone
extern Real gxEyesBack( Real spin );					///< the wheel in, how far behind the unit out
extern Bool gxEyesCloser();										///< the right button is held
extern const Drawable *gxEyesOver();					///< the vehicle whose own gun or cab may be in the way, nullptr = nothing to look past
extern const Drawable *gxEyesHidden();				///< the unit whose own model would be in the way, nullptr if none

// Play a soldier (GameLogic/GXPlaySoldier.h): E in a soldier's eyes, the keys walk it and the left button shoots.
extern Bool gxPlayOn();
extern Bool gxPlayAsks();											///< once per tick of the match: what is in the middle of the picture?
extern void gxPlayAim( const Drawable *hit, const Coord3D &spot, Real heading );	///< the answer; sends the tick's order
extern const Drawable *gxPlayOwn();						///< the played soldier, never what it points at itself

// The First Person page of the Options screen (GXFirstPersonRule.h), GXHud.ini's lines behind it.
extern Int gxFirstPerson( Int setting );
extern void gxFirstPersonSave( const Int *values );		///< all of them; they count from the next picture on
extern Real gxEyesLens( Bool closer );				///< radians across the picture
extern void gxEyesMouse( Real *right, Real *down );	///< the mouse's speed and its up and down

/// The gun in a soldier's hands (W3DSoldierGun.cpp draws it); FALSE = none to draw now.
extern Bool gxGunWanted( GXGunView *view );

extern Bool gxEyesKeyIs( Int key, Int state );			///< MetaEvent.cpp: the key of the unit's eyes
extern Bool gxPhotoKeyIs( Int key, Int state );			///< MetaEvent.cpp: the photo mode key itself
extern Bool gxPhotoShotKeyIs( Int key, Int state );	///< MetaEvent.cpp: a screenshot key
