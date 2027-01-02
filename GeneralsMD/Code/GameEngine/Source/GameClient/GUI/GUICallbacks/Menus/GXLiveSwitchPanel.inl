// GXLiveSwitchPanel.inl
// GeneralsX @feature Options > Battle looks: the switches of GXLiveSwitch.h on a page of their own. Included by
// OptionsMenu.cpp after the First Person page (GXFirstPersonPanel.inl) and built the same way: a modal root window over the
// Options screen, in the looks of that screen's own controls. Works in the main menu and in a match.

#include "GameClient/GXLiveSwitch.h"
#include "GameClient/GXLiveSwitchShow.h"

namespace GXLiveSwitchPanel
{

using namespace GXLiveSwitch;

static GameWindow *s_open = nullptr;			///< the button on the Options screen
static GameWindow *s_panel = nullptr;
static GameWindow *s_rows[COUNT] = {};		///< the box to tick, or the button with the choice on it
static GameWindow *s_names[COUNT] = {};		///< the words left of such a button
static GameWindow *s_defaults = nullptr, *s_accept = nullptr, *s_cancel = nullptr;
static Int s_picked[COUNT] = {};
static Bool s_filling = FALSE;

static const char *idOf( const char *what, Int number )
{
	static AsciiString name;
	name.format( "OptionsMenu.wnd:GXLiveSwitch%s%d", what, number );
	return name.str();
}

static void forget()
{
	s_panel = s_defaults = s_accept = s_cancel = nullptr;
	for (Int i = 0; i < COUNT; ++i)
		s_rows[i] = s_names[i] = nullptr;
}

static void close()
{
	if (s_panel == nullptr)
		return;
	TheWindowManager->winDestroy( s_panel );		// deferred: safe from inside its own click
	forget();
	if (GameWindow *options = GXFirstPersonPanel::optionsWindow( "OptionsMenu.wnd:OptionsMenuParent" ))
		TheWindowManager->winSetFocus( options );
}

/// The picks on the controls, and grey what does nothing now.
static void show()
{
	s_filling = TRUE;
	for (Int i = 0; i < COUNT; ++i)
	{
		if (s_rows[i] == nullptr)
			continue;
		if (!isBox( i ))
			GadgetButtonSetText( s_rows[i], UnicodeString( ROWS[i].choice[s_picked[i]].name ) );
		else if ((GadgetCheckBoxIsChecked( s_rows[i] ) != FALSE) != (s_picked[i] != 0))
			GadgetCheckBoxSetChecked( s_rows[i], s_picked[i] != 0 );
		const Bool on = counts( i, s_picked );
		s_rows[i]->winEnable( on );
		if (s_names[i] != nullptr)
			s_names[i]->winEnable( on );
	}
	s_filling = FALSE;
}

static WindowMsgHandledType input( GameWindow *, UnsignedInt msg, WindowMsgData key, WindowMsgData state )
{
	if (msg != GWM_CHAR || key != KEY_ESC)
		return MSG_IGNORED;
	if (BitIsSet( state, KEY_STATE_UP ))		// the edge the Options screen's own Esc acts on: that one never arrives
		close();
	return MSG_HANDLED;
}

static void clicked( const GameWindow *control )
{
	if (control == s_cancel)
		close();
	else if (control == s_accept)
	{
		gxLiveSwitchSave( s_picked );
		close();
	}
	else if (control == s_defaults)
	{
		for (Int i = 0; i < COUNT; ++i)
			s_picked[i] = pickOf( i, ROWS[i].normal );
		show();
	}
	else
		for (Int i = 0; i < COUNT; ++i)
			if (control == s_rows[i])
			{
				s_picked[i] = isBox( i ) ? (GadgetCheckBoxIsChecked( s_rows[i] ) ? 1 : 0) : nextPick( i, s_picked[i] );
				show();
				break;
			}
}

static WindowMsgHandledType system( GameWindow *window, UnsignedInt msg, WindowMsgData mData1, WindowMsgData mData2 )
{
	switch (msg)
	{
		case GWM_INPUT_FOCUS:
			*(Bool *)mData2 = mData1 != 0;
			return MSG_HANDLED;
		case GWM_DESTROY:
			if (window == s_panel)
				forget();		// the match took every window at once
			return MSG_HANDLED;
		case GBM_SELECTED:
			if (mData1 != 0 && !s_filling)
				clicked( (const GameWindow *)mData1 );
			return MSG_HANDLED;
		default:
			return MSG_IGNORED;
	}
}

static GameWindow *words( GameWindow *like, const char *id, Int x, Int y, Int w, Int h, const WideChar *text )
{
	GameWindow *label = CodeGuiLabel( s_panel, x, y, w, h, id, text );
	if (label == nullptr || like == nullptr)
		return label;
	if (like->winGetFont() != nullptr)
		label->winSetFont( like->winGetFont() );
	label->winSetEnabledTextColors( like->winGetEnabledTextColor(), like->winGetEnabledTextBorderColor() );
	label->winSetDisabledTextColors( like->winGetDisabledTextColor(), like->winGetDisabledTextBorderColor() );
	return label;
}

static void open()
{
	GameWindow *box = GXFirstPersonPanel::optionsWindow( "OptionsMenu.wnd:CheckAlternateMouse" );
	GameWindow *button = GXFirstPersonPanel::optionsWindow( "OptionsMenu.wnd:ButtonAccept" );
	if (s_panel != nullptr || box == nullptr || button == nullptr)
		return;

	// 800 x 600, as the screens of the game are drawn up: exactly over the Options screen, as the First Person page
	enum { LEFT = 135, UP = 19, W = 515, H = 566, EDGE = 18, WIDE = 153, STEP = 164, HOW = 50, TOP = 104, ROW = 26, CHOICE = 62, BOX = 20 };
	Int px = 0, py = 0, pw = 0, ph = 0;
	CodeGuiMapAuthoredRect( LEFT, UP, LEFT + W, UP + H, &px, &py, &pw, &ph );
	const auto sx = [pw]( Int v ) { return v * pw / W; };
	const auto sy = [ph]( Int v ) { return v * ph / H; };

	s_panel = CodeGuiPanel( nullptr, px, py, pw, ph, nullptr, "OptionsMenu.wnd:GXLiveSwitchPanel", WIN_STATUS_ABOVE );
	if (s_panel == nullptr)
		return;
	s_panel->winSetSystemFunc( system );
	s_panel->winSetInputFunc( input );
	const Color back = GameMakeColor( 6, 6, 8, 255 );		// not see-through: it lies over the screen's own rows
	const Color edge = box->winGetEnabledTextColor() != WIN_COLOR_UNDEFINED ? box->winGetEnabledTextColor() : GameMakeColor( 49, 55, 168, 255 );
	s_panel->winSetEnabledColor( 0, back );
	s_panel->winSetEnabledBorderColor( 0, edge );
	s_panel->winSetHiliteColor( 0, back );
	s_panel->winSetHiliteBorderColor( 0, edge );
	s_panel->winSetDisabledColor( 0, back );
	s_panel->winSetDisabledBorderColor( 0, edge );

	words( button, idOf( "Title", 0 ), sx( EDGE ), sy( 8 ), sx( W - 2 * EDGE ), sy( 34 ), L"BATTLE LOOKS" );
	words( box, idOf( "How", 0 ), sx( EDGE ), sy( HOW ), sx( W - 2 * EDGE ), sy( 22 ), L"These count as soon as you press Accept. Big fight too slow? Switch some off." );
	for (const Int y : { 46, (Int)TOP - 30, (Int)TOP - 4, (Int)TOP + (SCREEN_LINE - 1) * ROW, (Int)TOP + SCREEN_LINE * ROW - 4 })
		if (GameWindow *line = CodeGuiPanel( s_panel, 0, sy( y ), pw, 1, nullptr, idOf( "Line", y ) ))
		{
			line->winSetEnabledColor( 0, edge );
			line->winSetEnabledBorderColor( 0, edge );
		}

	Int boxW = 0, boxH = 0;
	box->winGetSize( &boxW, &boxH );
	const Int rowH = boxH < sy( ROW ) ? boxH : sy( ROW );
	for (Int p = 0; p < PART_COUNT; ++p)
	{
		const Part &part = PARTS[p];
		const Int left = EDGE + part.column * STEP, end = p + 1 < PART_COUNT ? (Int)PARTS[p + 1].first : (Int)COUNT;
		if (part.head != nullptr)
			words( box, idOf( "Head", p ), sx( left ), sy( TOP + part.line * ROW - 26 ), sx( WIDE ), sy( 22 ), part.head );
		for (Int i = part.first; i < end; ++i)
		{
			const Int y = sy( TOP + (part.line + i - part.first) * ROW );
			if (isBox( i ))
				s_rows[i] = CodeGuiCheckboxLikeUnder( box, s_panel, idOf( "Box", i ), sx( left ), y, sx( WIDE ), rowH, ROWS[i].label, ROWS[i].tip );
			else
			{
				// in line with the names beside the boxes
				s_names[i] = words( box, idOf( "Name", i ), sx( left + BOX ), y + sy( 4 ), sx( WIDE - BOX - CHOICE - 2 ), rowH, ROWS[i].label );
				s_rows[i] = CodeGuiButtonLike( button, s_panel, idOf( "Choice", i ), sx( left + WIDE - CHOICE ), y + sy( 1 ), sx( CHOICE ), sy( ROW - 4 ), L"", ROWS[i].tip );
				if (s_rows[i] != nullptr && box->winGetFont() != nullptr)
					s_rows[i]->winSetFont( box->winGetFont() );
			}
			for (GameWindow *win : { s_rows[i], s_names[i] })		// the screen's own boxes never get grey: their colour for it is white
				if (win != nullptr)
					win->winSetDisabledTextColors( GameMakeColor( 105, 92, 84, 255 ), GameMakeColor( 0, 0, 0, 255 ) );
		}
	}
	const Int by = sy( H - 48 ), bw = sx( (W - 2 * EDGE - 20) / 3 ), bh = sy( 32 );
	s_defaults = CodeGuiButtonLike( button, s_panel, idOf( "Defaults", 0 ), sx( EDGE ), by, bw, bh, L"DEFAULTS", nullptr );
	s_accept = CodeGuiButtonLike( button, s_panel, idOf( "Accept", 0 ), sx( EDGE + 10 ) + bw, by, bw, bh, L"ACCEPT", nullptr );
	s_cancel = CodeGuiButtonLike( button, s_panel, idOf( "Cancel", 0 ), sx( EDGE + 20 ) + 2 * bw, by, bw, bh, L"CANCEL", nullptr );
	gxLiveSwitchRead( s_picked );
	show();
	TheWindowManager->winSetFocus( s_panel );
	TheWindowManager->winSetModal( s_panel );
}

/// The button left of the First Person one, in the Options screen's title bar.
static void addButton()
{
	s_open = nullptr;
	GameWindow *options = GXFirstPersonPanel::optionsWindow( "OptionsMenu.wnd:OptionsMenuParent" );
	GameWindow *like = GXFirstPersonPanel::optionsWindow( "OptionsMenu.wnd:ButtonBack" );
	GameWindow *beside = GXFirstPersonPanel::s_open;
	if (!gxLiveSwitchesOn() || options == nullptr || like == nullptr || beside == nullptr)
		return;
	Int x = 0, y = 0, w = 0, h = 0, ox = 0, oy = 0;
	beside->winGetScreenPosition( &x, &y );
	beside->winGetSize( &w, &h );
	options->winGetScreenPosition( &ox, &oy );
	s_open = CodeGuiButtonLike( like, options, idOf( "Open", 0 ), x - ox - w - w / 20, y - oy, w, h, L"BATTLE LOOKS",
		L"Fire, wrecks, wind, fog, rain and what stands on your screen: switch it on or off while you play." );
	if (s_open != nullptr)
		CodeGuiFitTextWidth( s_open, w - w / 8 );
}

/// A click on the Options screen: TRUE = it was the button.
static Bool selected( const GameWindow *control )
{
	if (control == nullptr || control != s_open)
		return FALSE;
	open();
	return TRUE;
}

}  // namespace GXLiveSwitchPanel
