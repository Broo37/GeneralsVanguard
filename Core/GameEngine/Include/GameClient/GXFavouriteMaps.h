/*
**	GeneralsX: favourite maps. The rules behind the star in the map lists. One switch in <user data>/GXHud.ini:
**
**	  FavouriteMaps = 1      a star at the right end of every map's row; starred maps come first. 0, or no line, is the
**	                         list as it was.
**
**	The starred maps are kept in <user data>/FavouriteMaps.txt, one a line: "my:<folder>" for a map of the player's own
**	Maps folder, "game:<path>" for a map that came with the game. A line whose map is not there (moved to a backup
**	folder, say) is kept: the star is back when the map is.
**
**	This header is pure (no engine types): tests/gx/favourite_maps_test.cpp compiles it alone. The engine side is
**	CodeGuiMapFilters in CodeGuiSearchField.cpp.
*/

#pragma once

#include <cmath>
#include <set>
#include <string>
#include <vector>

namespace GXFavouriteMaps
{

typedef std::set<std::string> Names;

/// The name a map is kept under. `folder` is its folder in the player's Maps folder, empty for one of the game's own.
inline std::string nameOf( const std::string &lowerPath, const std::string &folder )
{
	return folder.empty() ? "game:" + lowerPath : "my:" + folder;
}

/// Read the file's text. Unknown lines (a comment, an empty line) are left out.
inline Names parse( const std::string &text )
{
	Names names;
	size_t at = 0;
	while (at < text.size())
	{
		size_t end = text.find_first_of( "\r\n", at );
		if (end == std::string::npos)
			end = text.size();
		const std::string line = text.substr( at, end - at );
		if ((line.compare( 0, 3, "my:" ) == 0 && line.size() > 3) || (line.compare( 0, 5, "game:" ) == 0 && line.size() > 5))
			names.insert( line );
		at = end + 1;
	}
	return names;
}

inline std::string format( const Names &names )
{
	std::string text;
	for (Names::const_iterator it = names.begin(); it != names.end(); ++it)
		text += *it + "\r\n";
	return text;
}

/// Star or unstar; true when the map is a favourite now.
inline bool toggle( Names &names, const std::string &name )
{
	if (names.erase( name ) != 0)
		return false;
	names.insert( name );
	return true;
}

/** The first row to show after a star moved a row up to the favourites or back down among the others. At the top of
	* the list it stays the top, so the player sees the map arrive there; further down the rows under the mouse stay put. */
inline int topRowAfter( int topRow, int oldRow, int newRow )
{
	if (topRow <= 0)
		return 0;
	if (newRow < topRow && oldRow >= topRow)
		return topRow + 1;
	if (oldRow < topRow && newRow >= topRow)
		return topRow - 1;
	return topRow;
}

/// A piece of the star: `w` pixels in one row, all equally strong (alpha 1 to 255).
struct Run
{
	int x, y, w, alpha;
};

/** A five-pointed star, `size` pixels wide, with smooth edges. `line` 0 fills it, else only an outline that thick. */
inline std::vector<Run> starRuns( int size, double line )
{
	std::vector<Run> runs;
	if (size < 4)
		return runs;
	const double pi = 3.14159265358979;
	const double outer = size * 0.5, inner = outer * 0.47;
	const double fold = pi / 5.0;
	// one edge, from the tip (on the x axis) to the notch; a point is folded onto it
	const double ex = inner * std::cos( fold ) - outer, ey = inner * std::sin( fold );
	const double len = std::sqrt( ex * ex + ey * ey );
	const double cx = size * 0.5, cy = size * 0.5 + size * 0.03;
	const int steps = 6;
	for (int y = 0; y < size; ++y)
	{
		for (int x = 0; x < size; ++x)
		{
			int hits = 0;
			for (int sy = 0; sy < steps; ++sy)
			{
				for (int sx = 0; sx < steps; ++sx)
				{
					const double px = x + (sx + 0.5) / steps - cx, py = y + (sy + 0.5) / steps - cy;
					double angle = std::fmod( std::fabs( std::atan2( px, -py ) ), 2.0 * fold );		// 0 = straight up
					if (angle > fold)
						angle = 2.0 * fold - angle;
					const double reach = std::sqrt( px * px + py * py );
					const double inside = (ex * reach * std::sin( angle ) - ey * (reach * std::cos( angle ) - outer)) / len;
					if (inside >= 0.0 && (line <= 0.0 || inside < line))
						++hits;
				}
			}
			const int alpha = (hits * 255 + steps * steps / 2) / (steps * steps);
			if (alpha == 0)
				continue;
			if (!runs.empty() && runs.back().y == y && runs.back().x + runs.back().w == x && runs.back().alpha == alpha)
				++runs.back().w;
			else
			{
				const Run run = { x, y, 1, alpha };
				runs.push_back( run );
			}
		}
	}
	return runs;
}

}	// namespace GXFavouriteMaps
