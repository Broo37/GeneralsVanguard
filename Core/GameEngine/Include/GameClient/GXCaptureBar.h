// GXCaptureBar.h
// GeneralsX @feature The clock on a building that is being captured: a bar in the capturer's colour with the time left in it,
// like the one on a building that is being put up (GXBuildClock.h). For your captures and for captures of what is yours. The
// idea is Zero Hour Reforged's (GPL-3.0, olcayseygan), which shows it on the building's walls; this is own code.
//   CaptureBar = 1    in GXHud.ini, also without the line; 0 off.
// The capture tells what it does every tick (SpecialAbilityUpdate.cpp), the drawing asks (Drawable.cpp). Nothing of it is
// saved: a note a few ticks old is a capture that has stopped. Pure: no engine types.

#pragma once

namespace GXCaptureBar
{

struct Note
{
	unsigned int target;		///< the building, 0 = a free place
	unsigned int by;				///< who captures
	unsigned int left, total;		///< ticks
	unsigned int frame;			///< when it was told
};

const int PLACES = 64;
const unsigned int FRESH = 3;		///< ticks a note counts

struct Board { Note note[PLACES]; };

inline bool fresh( const Note &n, unsigned int now )
{
	return n.target != 0 && now >= n.frame && now - n.frame <= FRESH;
}

inline void clear( Board &b )
{
	for (int i = 0; i < PLACES; ++i)
		b.note[i] = Note();
}

/// One place a building. Of two who capture the same one, the one who is done first counts.
inline void tell( Board &b, unsigned int target, unsigned int by, unsigned int left, unsigned int total, unsigned int now )
{
	if (target == 0 || total == 0)
		return;
	Note *place = nullptr;
	for (int i = 0; i < PLACES; ++i)
	{
		Note &n = b.note[i];
		if (fresh( n, now ) && n.target == target)
		{
			if (n.by != by && n.left <= left)
				return;
			place = &n;
			break;
		}
		if (place == nullptr && !fresh( n, now ))
			place = &n;
	}
	if (place == nullptr)
		return;
	place->target = target;
	place->by = by;
	place->left = left < total ? left : total;
	place->total = total;
	place->frame = now;
}

inline const Note *find( const Board &b, unsigned int target, unsigned int now )
{
	for (int i = 0; i < PLACES; ++i)
		if (b.note[i].target == target && fresh( b.note[i], now ))
			return &b.note[i];
	return nullptr;
}

inline float done( const Note &n )
{
	return n.total == 0 ? 0.0f : (float)( n.total - n.left ) / (float)n.total;
}

/// Yours or against you; a capture between two others is none of your business.
inline bool shows( bool on, bool capturerIsYours, bool buildingIsYours )
{
	return on && ( capturerIsYours || buildingIsYours );
}

}	// namespace GXCaptureBar

extern GXCaptureBar::Board &gxCaptureBoard();
extern bool gxCaptureBarOn();
