// GXEmpSparks.h
// GeneralsX @bugfix The sparks of a unit an EMP has shut down. Every hit gave it a whole new set (15 emitters or more) on top of those
// it still wore, so a tank in front of a row of EMP Patriots carried hundreds. Now it keeps the set it has, and a hit
// lengthens it. The idea is Zero Hour Reforged's (GPL-3.0, olcayseygan); this is own code: theirs walks all emitters, here the
// simulation remembers the numbers of those it made.
// Only drawing: how long the unit is shut down is not touched, and nothing here is saved. The match after a load starts with an empty
// book, so a unit that is hit again then gets one more set.
// Pure (no engine types): ci/gxempsparks_test.cpp on the fork's main compiles it alone. The engine side is EMPUpdate.cpp.

#pragma once

#include <map>
#include <utility>
#include <vector>

namespace GXEmpSparks
{

struct Set
{
	unsigned int until = 0;						///< the frame its emitters end at, at the earliest
	std::vector<unsigned int> ids;		///< the emitters' numbers
};

class Book
{
public:
	/// The emitters this unit still wears of this effect; empty when they have gone out.  `epoch` changes when all effects were
	/// deleted (a new match, a load) and their numbers start again.
	Set &worn( unsigned int victim, const void *effect, unsigned int now, unsigned int epoch )
	{
		if (epoch != m_epoch)
		{
			m_sets.clear();
			m_epoch = epoch;
		}
		if (m_sets.size() >= m_tidyAt)
		{
			for (Sets::iterator it = m_sets.begin(); it != m_sets.end(); )
				it = it->second.until <= now ? m_sets.erase( it ) : ++it;
			m_tidyAt = m_sets.size() * 2 < TIDY ? TIDY : m_sets.size() * 2;
		}
		Set &set = m_sets[ Key( victim, effect ) ];
		if (set.until <= now)
			set.ids.clear();
		return set;
	}

	size_t size() const { return m_sets.size(); }

	static const size_t TIDY = 128;

private:
	typedef std::pair<unsigned int, const void *> Key;
	typedef std::map<Key, Set> Sets;
	Sets m_sets;
	unsigned int m_epoch = 0;
	size_t m_tidyAt = TIDY;
};

}	// namespace GXEmpSparks
