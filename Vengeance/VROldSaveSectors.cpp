// Old V:R saves (VROldSave.h): the files of the visited sectors packed into the save.
// docs/old-saves.md, "Sector files"; layout: docs/old-saves/layout-3-bullets-to-end-and-sector-files.md, section 33.

#include "VROldSave.h"
#include "Tactical Save.h"
#include "World Items.h"
#include "Campaign Types.h"
#include "Queen Command.h"
#include "FileMan.h"
#include "BufferMan.h"
#include "GameVersion.h"
#include <vector>

// An item lying in a sector, as the old game wrote it: 16 bytes, then the item itself.
struct VROldWorldItem
{
	BOOLEAN	fExists;
	INT32	sGridNo;
	UINT8	ubLevel;
	UINT16	usFlags;
	INT8	bRenderZHeightAboveLevel;
	INT8	bVisible;
	UINT8	ubNonExistChance;
	INT8	soldierID;
};
static_assert( sizeof( VROldWorldItem ) == 16, "old WORLDITEM" );

extern void SaveWorldItemsToTempFiles();	// Tactical/Tactical Save.cpp

// Reads an old item file into a buffer of its own; the buffer reads check their bounds against
// the globals of the save being loaded, which are pointed at it meanwhile.
static BOOLEAN VRReadOldWorldItems( std::vector<CHAR8>& data, std::vector<WORLDITEM>& items )
{
	CHAR8* const pSaveStart = gpLoadBufferStart;
	const INT32 iSaveSize = giLoadBufferSize;
	const BOOLEAN fSaveFailed = gfBufferLoadFailed;
	gpLoadBufferStart = &data[0];
	giLoadBufferSize = (INT32)data.size();
	gfBufferLoadFailed = FALSE;

	CHAR8* p = &data[0];
	UINT32 uiCount = 0;
	BOOLEAN fOK = LoadDataFromBuffer( &uiCount, p, sizeof( uiCount ), "old world items count" ) && uiCount < 100000;
	if ( fOK )
		items.resize( uiCount );
	for ( UINT32 i = 0; fOK && i < uiCount; ++i )
	{
		VROldWorldItem old;
		fOK = LoadDataFromBuffer( &old, p, sizeof( old ), "old WORLDITEM" );
		if ( !fOK )
			break;
		WORLDITEM& item = items[ i ];
		item.fExists = old.fExists;
		item.sGridNo = old.sGridNo;
		item.ubLevel = old.ubLevel;
		item.usFlags = old.usFlags;
		item.bRenderZHeightAboveLevel = old.bRenderZHeightAboveLevel;
		item.bVisible = old.bVisible;
		item.ubNonExistChance = old.ubNonExistChance;
		item.soldierID = ( old.soldierID < 0 ) ? NOBODY : VROldSoldierSlot( (UINT8)old.soldierID );
		fOK = VRLoadOldObject( &p, &item.object, TRUE );
	}
	fOK = fOK && !gfBufferLoadFailed;

	gpLoadBufferStart = pSaveStart;
	giLoadBufferSize = iSaveSize;
	gfBufferLoadFailed = fSaveFailed;
	return( fOK );
}

void VRLoadOldWorldItemsFromTempFile( INT16 sMapX, INT16 sMapY, INT8 bMapZ )
{
	CHAR8 zName[ 128 ];
	GetMapTempFileName( SF_ITEM_TEMP_FILE_EXISTS, zName, sMapX, sMapY, bMapZ );

	std::vector<CHAR8> data;
	HWFILE hFile = FileOpen( zName, FILE_ACCESS_READ | FILE_OPEN_EXISTING, FALSE );
	if ( hFile )
	{
		const UINT32 uiSize = FileGetSize( hFile );
		data.resize( uiSize + 1 );
		UINT32 uiRead = 0;
		if ( !FileRead( hFile, &data[0], uiSize, &uiRead ) || uiRead != uiSize )
			data.clear();
		else
			data.resize( uiSize );
		FileClose( hFile );
	}

	std::vector<WORLDITEM> items;
	if ( !data.empty() && VRReadOldWorldItems( data, items ) )
	{
		if ( !items.empty() )
			UpdateWorldItems( sMapX, sMapY, bMapZ, (UINT32)items.size(), items );
	}
	// An unreadable file is not left behind: the files are written again from what was read
	// (VRFinishOldSectorFiles), and this sector then has none.
}

// The kinds of sector file that are not carried over (docs/old-saves.md, "Sector files" and
// question 2): corpses, map changes, the door table, kept enemies and townspeople, smoke and
// light, and for now the doors' states. The items are written again in today's layout; the map
// seen stays as it is (its layout did not change).
static const UINT32 VR_OLD_SECTOR_FILES_DROPPED = SF_ROTTING_CORPSE_TEMP_FILE_EXISTS | SF_MAP_MODIFICATIONS_TEMP_FILE_EXISTS |
	SF_DOOR_TABLE_TEMP_FILES_EXISTS | SF_DOOR_STATUS_TEMP_FILE_EXISTS | SF_ENEMY_PRESERVED_TEMP_FILE_EXISTS |
	SF_CIV_PRESERVED_TEMP_FILE_EXISTS | SF_SMOKE_EFFECTS_TEMP_FILE_EXISTS | SF_LIGHTING_EFFECTS_TEMP_FILE_EXISTS;

static void VRDropOldSectorFiles( UINT32* puiFlags, INT16 sMapX, INT16 sMapY, INT8 bMapZ )
{
	for ( UINT32 uiBit = 1; uiBit; uiBit <<= 1 )
	{
		if ( ( VR_OLD_SECTOR_FILES_DROPPED & uiBit ) && ( *puiFlags & uiBit ) )
		{
			CHAR8 zName[ 128 ];
			GetMapTempFileName( uiBit, zName, sMapX, sMapY, bMapZ );
			FileDelete( zName );
			*puiFlags &= ~uiBit;
		}
	}

	// the item files: written again below from what was read, or none if nothing could be
	if ( *puiFlags & SF_ITEM_TEMP_FILE_EXISTS )
	{
		CHAR8 zName[ 128 ];
		GetMapTempFileName( SF_ITEM_TEMP_FILE_EXISTS, zName, sMapX, sMapY, bMapZ );
		FileDelete( zName );
		*puiFlags &= ~SF_ITEM_TEMP_FILE_EXISTS;
	}
}

void VRFinishOldSectorFiles( void )
{
	for ( INT16 sMapY = 1; sMapY < MAP_WORLD_Y - 1; ++sMapY )
	{
		for ( INT16 sMapX = 1; sMapX < MAP_WORLD_X - 1; ++sMapX )
			VRDropOldSectorFiles( &SectorInfo[ SECTOR( sMapX, sMapY ) ].uiFlags, sMapX, sMapY, 0 );
	}
	for ( UNDERGROUND_SECTORINFO* pNode = gpUndergroundSectorInfoHead; pNode; pNode = pNode->next )
		VRDropOldSectorFiles( &pNode->uiFlags, pNode->ubSectorX, pNode->ubSectorY, pNode->ubSectorZ );

	// what was read of the items goes back into item files in today's layout (and sets their flags)
	const UINT32 uiVersion = guiCurrentSaveGameVersion;
	guiCurrentSaveGameVersion = SAVE_GAME_VERSION;
	SaveWorldItemsToTempFiles();
	guiCurrentSaveGameVersion = uiVersion;
}
