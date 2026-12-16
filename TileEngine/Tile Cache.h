#ifndef __TILE_CACHE_H
#define __TILE_CACHE_H


#define	TILE_CACHE_START_INDEX		63900	// VR: was 36000. A tile number from here up is taken as a slot of the tile cache (CheckForAndDeleteTileCacheStructInfo), and 1.13 tells cached tiles from real ones by the number being past the tile list. The tile pool moved 1.13's special tiles up (the footprints of a shown path to about 39368), so erasing a path read gpTileCache far past its 50 slots. Now past the tile list (59645 tiles with NUM_P_ITEMS = 7) and, with the 50 slots, below NO_TILE (64000); VRTilePoolCheckDatabase complains when the list reaches it

typedef struct
{
	CHAR8					zName[ 128 ];			// Name of tile ( filename and directory here )
	CHAR8					zRootName[ 30 ];	// Root name
	TILE_IMAGERY	*pImagery;				// Tile imagery
	INT16					sHits;
	UINT8					ubNumFrames;
	INT16					sStructRefID;

} TILE_CACHE_ELEMENT;

typedef struct
{
	CHAR8										Filename[ 150 ];
	CHAR8										zRootName[ 30 ];	// Root name
	STRUCTURE_FILE_REF *		pStructureFileRef;

} TILE_CACHE_STRUCT;


extern TILE_CACHE_ELEMENT		*gpTileCache;



BOOLEAN InitTileCache( );
void DeleteTileCache( );


INT32 GetCachedTile( const STR8 cFilename );

BOOLEAN RemoveCachedTile( INT32 iCachedTile );

STRUCTURE_FILE_REF *GetCachedTileStructureRefFromFilename( const STR8 cFilename );

HVOBJECT						GetCachedTileVideoObject( INT32 iIndex );
STRUCTURE_FILE_REF *GetCachedTileStructureRef( INT32 iIndex );
void CheckForAndAddTileCacheStructInfo( LEVELNODE *pNode, INT32 sGridNo, INT8 bLevel, UINT16 usIndex, UINT16 usSubIndex );
void CheckForAndDeleteTileCacheStructInfo( LEVELNODE *pNode, UINT16 usIndex );

void GetRootName( STR8 pDestStr, const STR8 pSrcStr );

#endif
