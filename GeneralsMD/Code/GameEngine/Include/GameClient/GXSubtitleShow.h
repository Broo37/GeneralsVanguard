/*
**	GeneralsX: mission subtitles (Common/GXSubtitle.h). The script engine hands a spoken line's text to the screen
**	here; InGameUI.cpp keeps and draws the lines.
*/

#pragma once

class UnicodeString;

/// Is "Subtitles = 1" set in <user data>/GXHud.ini? Read once a match.
Bool GXSubtitlesOn( void );

/// Show what was just said. Does nothing when the switch is off or the line has no words.
void GXSubtitleShow( const UnicodeString &line );

class AsciiString;

/// EVA just began to say this speech (Eva::processPlayingMessages): its words, when the game's text has them and
/// "SubtitlesEva = 1" is set beside "Subtitles = 1".
void GXSubtitleShowEva( const AsciiString &speechName );
