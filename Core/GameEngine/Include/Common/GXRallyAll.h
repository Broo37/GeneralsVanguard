// GXRallyAll.h
// GeneralsX @feature One rally point for all factories. The game selects only one building, so six factories took six trips.
// With one factory selected, hold Shift while giving its rally point (the order click on the ground, or the Set Rally Point
// button and then the click): every building of the player that trains soldiers, tanks or aircraft gets it. Not the supply and
// command centres: their trucks and dozers must not drive to the front. If one of those is selected, Shift changes nothing.
// In Chaos many factories (GLA airpads, China's bunkers, the Advanced War Factory) carry only FS_FACTORY, and the command
// centres carry it too, so a command centre is kept out by its own kind.
// It sends one retail MSG_SET_RALLY_POINT per building, as if each was clicked; no new message type and no extra number. This
// machine remembers which orders belong together (Lots) and tells once, after the last one: one line, one sound.
// The click may also be on a bunker, tunnel or transport (GXRallyInside.h): then all of them send their units there. A building
// that is itself the thing clicked (Chaos's bunkers train soldiers) is left out: its units are not to walk back in.
// A mission or an offline skirmish only; a network match and a replay stay as they were.
// `RallyAll = 1` in GXHud.ini (on without the line): 0 = off, only the selected building gets the point.
// The clicks are in CommandXlat.cpp and GUICommandTranslator.cpp, the engine side in GXRallyAll.cpp.

#pragma once

#include <algorithm>
#include <string>
#include <vector>

namespace GXRallyAll
{

struct Building
{
	bool own = false;					///< the local player's
	bool underConstruction = false;
	bool sold = false;
	bool dead = false;
	bool autoRally = false;		///< KINDOF_AUTO_RALLYPOINT
	bool hasExit = false;			///< has an ExitInterface
	bool factory = false;			///< KINDOF_FS_FACTORY
	bool barracks = false;
	bool warFactory = false;
	bool airfield = false;
	bool commandCenter = false;
	bool target = false;			///< the rally point means this very building
};

inline bool isFactory( const Building &b )
{
	return b.own && !b.underConstruction && !b.sold && !b.dead && b.autoRally && b.hasExit && !b.commandCenter && !b.target
		&& ( b.factory || b.barracks || b.warFactory || b.airfield );
}

/// Does this rally point go to all? `factories` counts the selected one too; with only that one the game's own order does it.
inline bool forAll( bool switchOn, bool shift, bool networkMatch, bool replay, bool selectedIsFactory, int factories )
{
	return switchOn && shift && !networkMatch && !replay && selectedIsFactory && factories >= 2;
}

constexpr unsigned KEEP_FRAMES = 60;		///< an order runs on the next logic frame; one that did not by now never will

/// The orders sent together, until logic has run them. More than one lot can wait: in a paused game logic runs none.
class Lots
{
public:
	void sent( const std::vector<unsigned> &buildings, float x, float y, unsigned frame )
	{
		m_lots.erase( std::remove_if( m_lots.begin(), m_lots.end(), [frame]( const Lot &l ) { return old( l, frame ); } ), m_lots.end() );
		m_lots.push_back( Lot{ buildings, x, y, frame, 0, 0 } );
	}

	/// An order found a path or not. True: it is one of a lot, so it must not tell the player itself.
	bool result( unsigned building, float x, float y, unsigned frame, bool pathFound )
	{
		const size_t i = find( building, x, y, frame );
		if( i == m_lots.size() )
			return false;
		++( pathFound ? m_lots[i].set : m_lots[i].noPath );
		return true;
	}

	/// An order is done, also one whose building was gone. True: it was the last of its lot, here are the numbers to tell.
	bool ran( unsigned building, float x, float y, unsigned frame, int *set, int *noPath )
	{
		const size_t i = find( building, x, y, frame );
		if( i == m_lots.size() )
			return false;
		std::vector<unsigned> &waiting = m_lots[i].waiting;
		waiting.erase( std::find( waiting.begin(), waiting.end(), building ) );
		if( !waiting.empty() )
			return false;
		*set = m_lots[i].set;
		*noPath = m_lots[i].noPath;
		m_lots.erase( m_lots.begin() + i );
		return true;
	}

private:
	struct Lot
	{
		std::vector<unsigned> waiting;
		float x, y;
		unsigned frame;
		int set, noPath;
	};

	/// Also true when the frame count went back (another match, an older save): the difference wraps round to a huge number.
	static bool old( const Lot &l, unsigned frame ) { return frame - l.frame > KEEP_FRAMES; }

	size_t find( unsigned building, float x, float y, unsigned frame ) const
	{
		size_t i = 0;
		while( i < m_lots.size() && ( old( m_lots[i], frame ) || m_lots[i].x != x || m_lots[i].y != y
				|| std::find( m_lots[i].waiting.begin(), m_lots[i].waiting.end(), building ) == m_lots[i].waiting.end() ) )
			++i;
		return i;
	}

	std::vector<Lot> m_lots;
};

/// The one line for the whole lot. Empty when no factory can reach the spot: the game has its own line for that.
inline std::wstring line( int set, int noPath )
{
	if( set <= 0 )
		return std::wstring();
	std::wstring s = L"Rally point set for " + std::to_wstring( set ) + ( set == 1 ? L" factory" : L" factories" );
	if( noPath > 0 )
		s += L", " + std::to_wstring( noPath ) + L" cannot reach it";
	return s;
}

}  // namespace GXRallyAll
