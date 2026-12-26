// GeneralsX: the pictures over busy buildings (GXFactoryPicture.h has the rules, Drawable.cpp draws them).

#pragma once

/// On unless <user data>/GXHud.ini says "FactoryPictures = 0". Read once a match. In InGameUI.cpp, beside the file's reader.
Bool GXFactoryPicturesOn( void );

/// Gives the cached text back to the display string manager: at every match end and when the game closes.
void GXFactoryPicturesFreeStrings( void );
