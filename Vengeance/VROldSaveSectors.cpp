// Old V:R saves (VROldSave.h): the files of the visited sectors packed into the save.
// docs/old-saves.md, "Sector files"; layout: docs/old-saves/layout-3-bullets-to-end-and-sector-files.md, section 33.

#include "VROldSave.h"
#include "Tactical Save.h"
#include "World Items.h"
#include "Campaign Types.h"
#include "Queen Command.h"
#include "Keys.h"
#include "structure.h"
#include "Isometric Utils.h"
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
	if ( !fSaveFailed )
		gszBufferLoadFailedAt = NULL;	// a sector's file that cannot be read does not end the load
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
// light. The items are written again in today's layout; the map seen stays as it is (its layout
// did not change), and so do the doors' states, marked as the old map's (VRMarkOldDoorStates).
static const UINT32 VR_OLD_SECTOR_FILES_DROPPED = SF_ROTTING_CORPSE_TEMP_FILE_EXISTS | SF_MAP_MODIFICATIONS_TEMP_FILE_EXISTS |
	SF_DOOR_TABLE_TEMP_FILES_EXISTS | SF_ENEMY_PRESERVED_TEMP_FILE_EXISTS |
	SF_CIV_PRESERVED_TEMP_FILE_EXISTS | SF_SMOKE_EFFECTS_TEMP_FILE_EXISTS | SF_LIGHTING_EFFECTS_TEMP_FILE_EXISTS;

// A door's state (open, or how the player saw it) names a tile of the old map. Every state of an
// old save gets this mark, a bit 1.13 leaves unused; when the sector is loaded, a marked state
// whose tile has no door on today's map is dropped, and the marks go (VRDropOldDoorStates). The
// mark stays in the sector's file, so it also works for a sector entered long after the load.
#define VR_DOOR_STATE_OF_OLD_MAP	0x80
extern DOOR_STATUS* gpDoorStatus;	// Tactical/Keys.cpp
extern UINT8 gubNumDoorStatus;

static void VRMarkOldDoorStates( INT16 sMapX, INT16 sMapY, INT8 bMapZ )
{
	CHAR8 zName[ 128 ];
	GetMapTempFileName( SF_DOOR_STATUS_TEMP_FILE_EXISTS, zName, sMapX, sMapY, bMapZ );
	HWFILE hFile = FileOpen( zName, FILE_ACCESS_READ | FILE_OPEN_EXISTING, FALSE );
	if ( !hFile )
		return;
	std::vector<UINT8> data( FileGetSize( hFile ) );
	UINT32 uiRead = 0;
	const BOOLEAN fRead = !data.empty() && FileRead( hFile, &data[0], (UINT32)data.size(), &uiRead ) && uiRead == data.size();
	FileClose( hFile );
	if ( !fRead )
		return;

	const UINT32 uiCount = data[ 0 ];
	for ( UINT32 i = 0; i < uiCount && 1 + ( i + 1 ) * sizeof( DOOR_STATUS ) <= data.size(); ++i )
		( (DOOR_STATUS*)&data[ 1 + i * sizeof( DOOR_STATUS ) ] )->ubFlags |= VR_DOOR_STATE_OF_OLD_MAP;

	hFile = FileOpen( zName, FILE_ACCESS_WRITE | FILE_CREATE_ALWAYS, FALSE );
	if ( !hFile )
		return;
	UINT32 uiWritten = 0;
	FileWrite( hFile, &data[0], (UINT32)data.size(), &uiWritten );
	FileClose( hFile );
}

void VRDropOldDoorStates( void )
{
	UINT8 ubKept = 0;
	for ( UINT8 ub = 0; ub < gubNumDoorStatus; ++ub )
	{
		DOOR_STATUS& state = gpDoorStatus[ ub ];
		if ( state.ubFlags & VR_DOOR_STATE_OF_OLD_MAP )
		{
			state.ubFlags &= ~VR_DOOR_STATE_OF_OLD_MAP;
			if ( TileIsOutOfBounds( state.sGridNo ) || !FindStructure( state.sGridNo, STRUCTURE_ANYDOOR ) )
				continue;
		}
		if ( ubKept != ub )
			gpDoorStatus[ ubKept ] = state;
		++ubKept;
	}
	gubNumDoorStatus = ubKept;
}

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

	if ( *puiFlags & SF_DOOR_STATUS_TEMP_FILE_EXISTS )
		VRMarkOldDoorStates( sMapX, sMapY, bMapZ );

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
