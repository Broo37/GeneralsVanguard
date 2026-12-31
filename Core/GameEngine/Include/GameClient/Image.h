/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////

// FILE: Image.h //////////////////////////////////////////////////////////////////////////////////
// Created:    Colin Day, June 2001
// Desc:       High level representation of images, this is currently being
//						 written so we have a way to refer to images in the windows GUI.
///////////////////////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "Common/AsciiString.h"
#include "Common/GameMemory.h"
#include "Common/SubsystemInterface.h"
#include <map>
#include <string>
#include <vector>

struct FieldParse;
class INI;
class GameWindow;

//-------------------------------------------------------------------------------------------------
/** Image status bits.  Keep in sync with imageStatusNames[] */
//-------------------------------------------------------------------------------------------------
typedef enum
{
	IMAGE_STATUS_NONE									= 0x00000000,
	IMAGE_STATUS_ROTATED_90_CLOCKWISE	= 0x00000001,  // image should be treated as rotated
	IMAGE_STATUS_RAW_TEXTURE					= 0x00000002,  // image struct contains raw texture data

} ImageStatus;
#ifdef DEFINE_IMAGE_STATUS_NAMES
static const char *const imageStatusNames[] =
{
	"ROTATED_90_CLOCKWISE",
	"RAW_TEXTURE",
	nullptr
};
#endif  // end DEFINE_IMAGE_STATUS_NAMES

//-------------------------------------------------------------------------------------------------
/** Image bitmap information */
//-------------------------------------------------------------------------------------------------
class Image : public MemoryPoolObject
{

MEMORY_POOL_GLUE_WITH_USERLOOKUP_CREATE( Image, "Image" );

public:

	Image();
	// virtual destructor defined by memory pool object

	void setName( AsciiString name );							///< set image name
	AsciiString getName() const;									///< return name
	void setFilename( AsciiString filename );			///< set filename
	AsciiString getFilename() const;							///< return filename
	void setUV( Region2D *uv );										///< set UV coord range
	const Region2D *getUV() const;											///< get UV coords
	void setTextureWidth( Int width );						///< set width of texture page this image is on
	void setTextureHeight( Int height );					///< set height of texture page this image is on
	const ICoord2D *getTextureSize() const;							///< return the texture size defined
	void setImageSize( ICoord2D *size );					///< set image width and height
	const ICoord2D *getImageSize() const;								///< get size
	Int getImageWidth() const;										///< get width
	Int getImageHeight() const;										///< get height
	void setRawTextureData( void *data );					///< set raw texture data
	const void *getRawTextureData() const;							///< get raw texture data
	UnsignedInt setStatus( UnsignedInt bit );			///< set status bit
	UnsignedInt clearStatus( UnsignedInt bit );		///< clear status bit
	UnsignedInt getStatus() const;								///< get status bits


	// for parsing from INI
	const FieldParse *getFieldParse() const { return m_imageFieldParseTable; }
	static void parseImageCoords( INI* ini, void *instance, void *store, const void* /*userData*/ );
	static void parseImageStatus( INI* ini, void *instance, void *store, const void* /*userData*/ );
	static void parseImageTexture( INI* ini, void *instance, void *store, const void* userData );	///< GeneralsX: INI::parseAsciiString + gxNoteRedefined
	static void parseImageInt( INI* ini, void *instance, void *store, const void* userData );			///< GeneralsX: INI::parseInt + gxNoteRedefined

protected:

friend class ImageCollection;

	AsciiString m_name;				///< name for this image
	AsciiString m_filename;		///< texture filename this image is in
	ICoord2D m_textureSize;		///< size of the texture this image is a part of
	Region2D m_UVCoords;			///< texture UV coords for image
	ICoord2D m_imageSize;			///< dimensions of image
	void *m_rawTextureData;		///< raw texture data
	UnsignedInt m_status;			///< status bits from ImageStatus

	static const FieldParse m_imageFieldParseTable[];		///< the parse table for INI definition

};

//-------------------------------------------------------------------------------------------------
/** A collection of images */
//-------------------------------------------------------------------------------------------------
class ImageCollection : public SubsystemInterface
{
	typedef std::map<NameKeyType, Image *> ImageMap;

public:

	ImageCollection();
	virtual ~ImageCollection() override;

	virtual void init() override { };				///< initialize system
	virtual void reset() override { };				///< reset system
	virtual void update() override { };			///< update system

	void load( Int textureSize );												 ///< load images

	const Image *findImage( NameKeyType namekey ) const; ///< find image based on name key
	const Image *findImageByName( const AsciiString& name ) const; ///< find image based on name
	const Image *findImageByName( const char* name ) const; ///< find image based on name
	const Image *findImageByNameNoMint( const char* name ) const; ///< GeneralsX: the same, never creating a NameKey (linear)

  /// adds the given image to the collection, transfers ownership to this object
  void addImage(Image *image);

  /// enumerates the list of existing images
  Image *Enum(unsigned index)
  {
    for (ImageMap::iterator i=m_imageMap.begin();i!=m_imageMap.end();++i)
      if (!index--)
        return i->second;
    return nullptr;
  }

	/// GeneralsX: show the GeneralsX look layers' art (TRUE, as loaded) or every image they redefined as it was before them
	/// (FALSE, the legacy look). Changes only what those images draw; call it every frame. An image anything redefined after
	/// start-up is left alone for good. See gxKeepOriginals.
	void gxShowGeneralsXLook( Bool on );
	Int gxLookImageCount() const { return (Int)m_gxLook.size(); }
	/// GeneralsX: a MappedImage definition parsed after start-up (a map's map.ini / solo.ini) wrote a field of this image - it
	/// is the definer's from now on, in every look. Called by the image field parsers.
	void gxNoteRedefined( const Image *image );

protected:
	void gxKeepOriginals( Int textureSize );
	void gxLogoLook();		///< GeneralsX: the faction logos, generals' icons, medals and portraits a launcher put in the user's Textures folder (GXHud.ini PlayerLogoLook, PlayerGeneralLook, PlayerMedalLook, PlayerPortraitLook)
	struct GxUserImage { const char *image; const char *file; Int side; Int edge; };		///< a mapped image, the user's TGA for it, its texture side, the empty edge around the picture
	Int gxUserImages( const GxUserImage *list, size_t count );		///< points the images at the user's files that exist; returns how many

	struct GxImageDef
	{
		AsciiString filename;
		ICoord2D textureSize;
		Region2D uv;
		ICoord2D imageSize;
		UnsignedInt status;
	};
	struct GxLookSwap
	{
		Image *image;
		GxImageDef original, generalsx;
		Bool showsGeneralsX;		///< which of the two this image was last given
		Bool foreign;						///< redefined since by someone else (a map): never touched again
	};

  ImageMap m_imageMap;  ///< maps named keys to images
	std::vector<GxLookSwap> m_gxLook;	///< GeneralsX: the images a look layer redefined, both definitions
};

// INLINING ///////////////////////////////////////////////////////////////////////////////////////
inline void Image::setName( AsciiString name ) { m_name = name; }
inline AsciiString Image::getName() const { return m_name; }
inline void Image::setFilename( AsciiString name ) { m_filename = name; }
inline AsciiString Image::getFilename() const { return m_filename; }
inline void Image::setUV( Region2D *uv ) { if( uv ) m_UVCoords = *uv; }
inline const Region2D *Image::getUV() const { return &m_UVCoords; }
inline void Image::setTextureWidth( Int width ) { m_textureSize.x = width; }
inline void Image::setTextureHeight( Int height ) { m_textureSize.y = height; }
inline void Image::setImageSize( ICoord2D *size ) { m_imageSize = *size; }
inline const ICoord2D *Image::getImageSize() const { return &m_imageSize; }
inline const ICoord2D *Image::getTextureSize() const { return &m_textureSize; }
inline Int Image::getImageWidth() const { return m_imageSize.x; }
inline Int Image::getImageHeight() const { return m_imageSize.y; }
inline void Image::setRawTextureData( void *data ) { m_rawTextureData = data; }
inline const void *Image::getRawTextureData() const { return m_rawTextureData; }
inline UnsignedInt Image::getStatus() const { return m_status; }

// EXTERNALS //////////////////////////////////////////////////////////////////////////////////////
extern ImageCollection *TheMappedImageCollection;  ///< mapped images

/// GeneralsX: the windows that show a general's portrait. Each keeps its own image, so the two sides of the versus screen can
/// show the same general.
enum GxPortraitPlace CPP_11(: Int)
{
	GX_PORTRAIT_LOADING,		///< the match loading screen
	GX_PORTRAIT_LEFT,				///< the Challenge versus screen, the player's general
	GX_PORTRAIT_RIGHT,			///< and the other general
	GX_PORTRAIT_MENU,				///< the Challenge menu
	GX_PORTRAIT_LOST,				///< the Challenge score screen, a general the player has beaten
	GX_PORTRAIT_WON,				///< and one who has beaten the player
	GX_PORTRAIT_PLACES
};
/// GeneralsX: is this a portrait from the user's Textures folder (GXHud.ini PlayerPortraitLook)?
extern Bool gxIsUserPortrait( const Image *image );
/// GeneralsX: the image to put in the window for a general's portrait. One from the user's folder keeps its shape in any
/// window (GXPortrait.h), and shows the general's own pose for a loss or a win if there is a picture of it, also where the mod
/// has the front picture there; the game's own comes back as it is and fills the window as ever, only turned around for the
/// places of the score screen when asked.
extern const Image *gxPortraitFor( const Image *image, GxPortraitPlace place, GameWindow *win, Bool turned );
/// GeneralsX: the "VS" between two of the user's portraits (GXPortrait_versus.tga, 512 square), or nullptr: the game's own is
/// a movie, and a build without a movie player shows nothing there.
extern const Image *gxPortraitVersus();
/// GeneralsX: the text of GXHud.ini in the user's folder, for GXSpectatorHud::parseSettings.
extern std::string gxHudIniText();
