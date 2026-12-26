// GXPhotoMode.h
// GeneralsX @feature Photo mode (Ctrl+P): the interface goes, the camera flies free, the battle stands still until Space.
// Client only: the player's own camera, the orders and the match are as they were. Zero Hour only.
// The mode itself is in GXPhotoMode.inl (InGameUI.cpp), the camera in W3DView.cpp, the key in MetaEvent.cpp.

#pragma once

class GameMessageTranslator;

extern Bool gxPhotoOn();
extern Bool gxPhotoStep();										///< once per drawn frame, before the camera: ends the mode when it must; is it on?
extern const char *gxPhotoToggle();						///< the key; returns what it did, for the key trace
extern void gxPhotoReset();										///< the match is over
extern void gxPhotoMoves( Int *ahead, Int *right, Int *up, Bool *fast, Bool *slow );	///< the keys held now
extern Real gxPhotoTakeSpin();								///< the wheel since the last call
extern void gxPhotoDraw( const AsciiString &fontName );	///< the help at the bottom, in place of the whole interface
extern Bool gxPhotoTakesShot( Int format );		///< the screenshot key: TRUE = photo mode takes it once its help is off the picture
extern GameMessageTranslator *gxNewPhotoTranslator();

extern Bool gxPhotoKeyIs( Int key, Int state );			///< MetaEvent.cpp: the photo mode key itself
extern Bool gxPhotoShotKeyIs( Int key, Int state );	///< MetaEvent.cpp: a screenshot key
