// GeneralsX: the pictures over busy buildings (GXFactoryPicture.h has the rules, Drawable.cpp draws them).

#pragma once

/// On unless <user data>/GXHud.ini says "FactoryPictures = 0". Read once a match. In InGameUI.cpp, beside the file's reader.
Bool GXFactoryPicturesOn( void );

/// Gives the cached text back to the display string manager: at every match end and when the game closes.
void GXFactoryPicturesFreeStrings( void );

/// The bar with the time left on a building that is being put up (GXBuildClock.h), in place of "Building: 43%". On unless
/// <user data>/GXHud.ini says "BuildBar = 0". Read once a match, in InGameUI.cpp.
Bool GXBuildBarOn( void );

/// The time left on a building that is being put up, in frames, at the pace of this moment (power, handicap). *still = no
/// builder has it as his work now. Reads only.
class Object;
Int GXBuildFramesLeft( const Object *obj, Bool *still );
