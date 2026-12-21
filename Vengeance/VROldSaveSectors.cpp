// Old V:R saves: files of the visited sectors packed into the save.
// Layout: docs/old-saves/layout-3-bullets-to-end-and-sector-files.md, section 33.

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

// 16 bytes, then the item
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

extern void SaveWorldItemsToTempFiles();

// The buffer reads check bounds against the loaded save's globals, so these point here meanwhile.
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
		gszBufferLoadFailedAt = NULL;	// an unreadable sector file does not end the load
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
	// VRFinishOldSectorFiles writes only what was read, so an unreadable file is gone afterwards.
}

// Not carried over: they belong to the old map or its people. Items are rewritten; map seen and door
// states stay, the latter marked (VRMarkOldDoorStates).
static const UINT32 VR_OLD_SECTOR_FILES_DROPPED = SF_ROTTING_CORPSE_TEMP_FILE_EXISTS | SF_MAP_MODIFICATIONS_TEMP_FILE_EXISTS |
	SF_DOOR_TABLE_TEMP_FILES_EXISTS | SF_ENEMY_PRESERVED_TEMP_FILE_EXISTS |
	SF_CIV_PRESERVED_TEMP_FILE_EXISTS | SF_SMOKE_EFFECTS_TEMP_FILE_EXISTS | SF_LIGHTING_EFFECTS_TEMP_FILE_EXISTS;

// Bit unused by 1.13. Marks door states of an old save in the sector file, so that VRDropOldDoorStates
// can drop those without a door on today's map, however late the sector is entered.
#define VR_DOOR_STATE_OF_OLD_MAP	0x80
extern DOOR_STATUS* gpDoorStatus;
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

	// written again below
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

	// back into item files in today's layout, which sets their flags
	const UINT32 uiVersion = guiCurrentSaveGameVersion;
	guiCurrentSaveGameVersion = SAVE_GAME_VERSION;
	SaveWorldItemsToTempFiles();
	guiCurrentSaveGameVersion = uiVersion;
}
