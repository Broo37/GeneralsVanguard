// GXFirstPersonPanel.inl
// GeneralsX @feature Options > First Person: the settings of GXFirstPersonRule.h on a page of their own. Included by
// OptionsMenu.cpp (a new .cpp would have to be listed in GameEngine/CMakeLists.txt). Built like the Pro Rules panel: a modal
// root window over the Options screen, in the looks of that screen's own controls. Works in the main menu and in a match.

#include "GameClient/CodeGui.h"
#include "GameClient/GXFirstPersonRule.h"
#include "GameClient/GXPhotoMode.h"

namespace GXFirstPersonPanel
{

using namespace GXFirstPersonRule;

static GameWindow *s_open = nullptr;			///< the button on the Options screen
static GameWindow *s_panel = nullptr;
static GameWindow *s_rows[COUNT] = {};
static GameWindow *s_names[COUNT] = {};		///< the words over a slider
static GameWindow *s_defaults = nullptr, *s_accept = nullptr, *s_cancel = nullptr;
static Bool s_filling = FALSE;

static GameWindow *optionsWindow( const char *name )
{
	return TheWindowManager->winGetWindowFromId( nullptr, TheNameKeyGenerator->nameToKey( name ) );
}

static const char *idOf( const char *what, Int number )
{
	static AsciiString name;
	name.format( "OptionsMenu.wnd:GXFirstPerson%s%d", what, number );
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
	if (GameWindow *options = optionsWindow( "OptionsMenu.wnd:OptionsMenuParent" ))
		TheWindowManager->winSetFocus( options );
}

static void read( Int values[COUNT] )
{
	for (Int i = 0; i < COUNT; ++i)
	{
		values[i] = gxFirstPerson( i );
		if (s_rows[i] != nullptr)
			values[i] = inRange( i, isBox( i ) ? (GadgetCheckBoxIsChecked( s_rows[i] ) ? 1 : 0) : GadgetSliderGetPosition( s_rows[i] ) );
	}
}

/// The numbers beside the sliders, and grey what does nothing now.
static void refresh()
{
	Int values[COUNT];
	read( values );
	for (Int i = 0; i < COUNT; ++i)
	{
		const Bool on = counts( i, values );
		if (s_rows[i] != nullptr)
			s_rows[i]->winEnable( on );
		if (s_names[i] != nullptr)
		{
			UnicodeString text;
			text.format( i == VIEW_WIDTH ? L"%ls: %d" : L"%ls: %d%%", ROWS[i].label, values[i] );
			GadgetStaticTextSetText( s_names[i], text );
			s_names[i]->winEnable( on );
		}
	}
}

static void fill( Bool normal )
{
	s_filling = TRUE;
	for (Int i = 0; i < COUNT; ++i)
	{
		if (s_rows[i] == nullptr)
			continue;
		const Int value = normal ? ROWS[i].normal : inRange( i, gxFirstPerson( i ) );
		if (!isBox( i ))
			GadgetSliderSetPosition( s_rows[i], value );
		else if ((GadgetCheckBoxIsChecked( s_rows[i] ) != FALSE) != (value != 0))
			GadgetCheckBoxSetChecked( s_rows[i], value != 0 );
	}
	s_filling = FALSE;
	refresh();
}

static WindowMsgHandledType input( GameWindow *, UnsignedInt msg, WindowMsgData key, WindowMsgData state )
{
	if (msg != GWM_CHAR || key != KEY_ESC)
		return MSG_IGNORED;
	if (BitIsSet( state, KEY_STATE_UP ))		// the edge the Options screen's own Esc acts on: that one never arrives
		close();
	return MSG_HANDLED;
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
		case GSM_SLIDER_TRACK:
		case GSM_SLIDER_DONE:
			if (!s_filling)
				refresh();
			return MSG_HANDLED;
		case GBM_SELECTED:
		{
			const GameWindow *control = (const GameWindow *)mData1;
			if (control == nullptr || s_filling)
				return MSG_HANDLED;
			if (control == s_cancel)
				close();
			else if (control == s_defaults)
				fill( TRUE );
			else if (control == s_accept)
			{
				Int values[COUNT];
				read( values );
				gxFirstPersonSave( values );
				close();
			}
			else
				refresh();
			return MSG_HANDLED;
		}
		default:
			return MSG_IGNORED;
	}
}

/// A line of words in the letters and colours of another control.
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
	GameWindow *box = optionsWindow( "OptionsMenu.wnd:CheckAlternateMouse" );
	GameWindow *slider = optionsWindow( "OptionsMenu.wnd:SliderMusicVolume" );
	GameWindow *button = optionsWindow( "OptionsMenu.wnd:ButtonAccept" );
	if (s_panel != nullptr || box == nullptr || slider == nullptr || button == nullptr)
		return;

	// 800 x 600, as the screens of the game are drawn up: exactly over the Options screen, a page of its own
	enum { LEFT = 135, UP = 19, W = 515, H = 566, EDGE = 20, SPLIT = 268, FIRST = 62, HEADS = 134, TOP = 162, ROW = 30, TANKS = 440 };
	Int px = 0, py = 0, pw = 0, ph = 0;
	CodeGuiMapAuthoredRect( LEFT, UP, LEFT + W, UP + H, &px, &py, &pw, &ph );
	const auto sx = [pw]( Int v ) { return v * pw / W; };
	const auto sy = [ph]( Int v ) { return v * ph / H; };

	s_panel = CodeGuiPanel( nullptr, px, py, pw, ph, nullptr, "OptionsMenu.wnd:GXFirstPersonPanel", WIN_STATUS_ABOVE );
	if (s_panel == nullptr)
		return;
	s_panel->winSetSystemFunc( system );
	s_panel->winSetInputFunc( input );
	// not see-through: it lies over the screen's own rows. Its edge is in the colour of the screen's words.
	const Color back = GameMakeColor( 6, 6, 8, 255 );
	const Color edge = box->winGetEnabledTextColor() != WIN_COLOR_UNDEFINED ? box->winGetEnabledTextColor() : GameMakeColor( 49, 55, 168, 255 );
	s_panel->winSetEnabledColor( 0, back );
	s_panel->winSetEnabledBorderColor( 0, edge );
	s_panel->winSetHiliteColor( 0, back );
	s_panel->winSetHiliteBorderColor( 0, edge );
	s_panel->winSetDisabledColor( 0, back );
	s_panel->winSetDisabledBorderColor( 0, edge );

	words( button, idOf( "Title", 0 ), sx( EDGE ), sy( 8 ), sx( W - 2 * EDGE ), sy( 34 ), L"FIRST PERSON" );
	words( box, idOf( "How", 0 ), sx( EDGE ), sy( FIRST + 28 ), sx( W - 2 * EDGE ), sy( 22 ),
		L"Select a unit and press Ctrl+E: you see what it sees. Esc brings you back." );
	words( box, idOf( "Head", 0 ), sx( EDGE ), sy( HEADS ), sx( SPLIT - EDGE - 10 ), sy( 22 ), L"SOLDIER" );
	words( box, idOf( "Head", 1 ), sx( SPLIT ), sy( HEADS ), sx( W - EDGE - SPLIT ), sy( 22 ), L"PICTURE AND MOUSE" );
	words( box, idOf( "Head", 2 ), sx( EDGE ), sy( TANKS ), sx( SPLIT - EDGE - 10 ), sy( 22 ), L"TANKS AND CARS" );
	for (const Int y : { 46, (Int)HEADS - 8, (Int)HEADS + 23, (Int)TANKS - 4, (Int)TANKS + 23 })
		if (GameWindow *line = CodeGuiPanel( s_panel, 0, sy( y ), pw, 1, nullptr, idOf( "Line", y ) ))
		{
			line->winSetEnabledColor( 0, edge );
			line->winSetEnabledBorderColor( 0, edge );
		}
	Int boxW = 0, boxH = 0;
	box->winGetSize( &boxW, &boxH );
	const Int rowH = boxH < sy( ROW ) ? boxH : sy( ROW );
	Int line = 0;
	for (Int i = 0; i < COUNT; ++i)
	{
		if (i == RIGHT_COLUMN || i == ON + 1)
			line = 0;
		const Bool right = i >= RIGHT_COLUMN, tank = i >= TANK_LINE;
		const Int third = (W - 2 * EDGE) / 3;
		const Int x = sx( tank ? EDGE + (i - TANK_LINE) * third : right ? (Int)SPLIT : (Int)EDGE ), w = sx( tank ? third - 6 : W - SPLIT - EDGE );
		const Int y = sy( i == ON ? (Int)FIRST : tank ? TANKS + 27 : TOP + line * ROW );
		if (isBox( i ))
			s_rows[i] = CodeGuiCheckboxLikeUnder( box, s_panel, idOf( "Box", i ), x, y, i == ON ? sx( W - 2 * EDGE ) : w, rowH, ROWS[i].label, ROWS[i].tip );
		else
		{
			s_names[i] = words( box, idOf( "Name", i ), x, y + sy( 4 ), w, sy( ROW - 4 ), ROWS[i].label );
			++line;
			s_rows[i] = CodeGuiHSliderLike( slider, s_panel, idOf( "Slider", i ), x + sx( 6 ), sy( TOP + line * ROW + 6 ), w - sx( 12 ), sy( 14 ),
				ROWS[i].lowest, ROWS[i].highest );
			if (s_rows[i] != nullptr)
				s_rows[i]->winSetTooltip( UnicodeString( ROWS[i].tip ) );
		}
		++line;
	}
	const Int by = sy( H - 48 ), bw = sx( (W - 2 * EDGE - 20) / 3 ), bh = sy( 32 );
	s_defaults = CodeGuiButtonLike( button, s_panel, idOf( "Defaults", 0 ), sx( EDGE ), by, bw, bh, L"DEFAULTS", nullptr );
	s_accept = CodeGuiButtonLike( button, s_panel, idOf( "Accept", 0 ), sx( EDGE + 10 ) + bw, by, bw, bh, L"ACCEPT", nullptr );
	s_cancel = CodeGuiButtonLike( button, s_panel, idOf( "Cancel", 0 ), sx( EDGE + 20 ) + 2 * bw, by, bw, bh, L"CANCEL", nullptr );
	fill( FALSE );
	TheWindowManager->winSetFocus( s_panel );
	TheWindowManager->winSetModal( s_panel );
}

/// The button at the right end of the Options screen's title bar.
static void addButton()
{
	s_open = nullptr;
	GameWindow *options = optionsWindow( "OptionsMenu.wnd:OptionsMenuParent" );
	GameWindow *like = optionsWindow( "OptionsMenu.wnd:ButtonBack" );
	if (options == nullptr || like == nullptr || like->winGetParent() == nullptr)
		return;
	Int x = 0, y = 0, w = 0, h = 0, right = 0, lineY = 0, unused = 0, ox = 0, oy = 0;
	CodeGuiMapAuthoredRect( 0, 25, 150, 49, &unused, &y, &w, &h );
	like->winGetScreenPosition( &right, &lineY );
	Int lw = 0, lh = 0;
	like->winGetSize( &lw, &lh );
	options->winGetScreenPosition( &ox, &oy );
	x = right + lw - w;
	s_open = CodeGuiButtonLike( like, options, idOf( "Open", 0 ), x - ox, y - oy, w, h, L"FIRST PERSON",
		L"See through your units' eyes, play your soldiers, drive your tanks: all its settings." );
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

}  // namespace GXFirstPersonPanel
