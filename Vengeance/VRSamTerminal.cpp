#include "types.h"
#include "VRSamTerminal.h"
#include "VRTilePool.h"
#include "TileDat.h"
#include "tiledef.h"
#include "worlddef.h"
#include "WorldDat.h"
#include "worldman.h"
#include "structure.h"
#include "Structure Internals.h"
#include "Render Fun.h"
#include "renderworld.h"
#include "FileMan.h"
#include "Map Information.h"
#include "strategicmap.h"
#include "strategic.h"
#include "Campaign Types.h"
#include "Overhead.h"
#include "Isometric Utils.h"
#include "Explosion Control.h"
#include "Handle Items.h"
#include "Structure Wrap.h"
#include "LuaInitNPCs.h"
#include "Soldier Control.h"
#include <string.h>
#include <stdio.h>

extern INT8 gbSAMGraphicList[ MAX_NUMBER_OF_SAMS ];

static const char* TERMINAL_FILE = "control.sti";

// The loaded tileset, or the one the sector's map file names; -1: not found.
static INT32 TilesetOfSector( INT16 sSectorX, INT16 sSectorY )
{
	if ( gfWorldLoaded && sSectorX == gWorldSectorX && sSectorY == gWorldSectorY && gbWorldSectorZ == 0 )
		return( giCurrentTilesetID );

	CHAR8 szMap[ 64 ], szPath[ 128 ];
	GetMapFileName( sSectorX, sSectorY, 0, szMap, TRUE, TRUE );
	sprintf( szPath, "MAPS\\%s", szMap );
	if ( !FileExists( szPath ) )
		return( -1 );
	HWFILE hFile = FileOpen( szPath, FILE_ACCESS_READ, FALSE );
	if ( !hFile )
		return( -1 );
	// head of a map file: version, rows and columns (from 7.0), flags, tileset
	UINT8 ubHead[ 21 ];
	UINT32 uiRead = 0;
	INT32 iSet = -1;
	if ( FileRead( hFile, ubHead, sizeof( ubHead ), &uiRead ) && uiRead == sizeof( ubHead ) )
	{
		FLOAT dMajor = 0;
		memcpy( &dMajor, ubHead, sizeof( FLOAT ) );
		memcpy( &iSet, ubHead + ( dMajor >= 7.0f ? 17 : 9 ), sizeof( INT32 ) );
	}
	FileClose( hFile );
	return( iSet );
}

UINT32 VRSamTerminalType( INT16 sSectorX, INT16 sSectorY )
{
	const INT32 iSet = TilesetOfSector( sSectorX, sSectorY );
	if ( iSet >= 0 && iSet < MAX_TILESETS )
	{
		const char* szOwn = gTilesets[ iSet ].TileSurfaceFilenames[ EIGHTISTRUCT ];
		if ( !szOwn[ 0 ] )
			szOwn = gTilesets[ 0 ].TileSurfaceFilenames[ EIGHTISTRUCT ];
		if ( _stricmp( szOwn, TERMINAL_FILE ) != 0 )
		{
			const INT32 iPool = VRTilePoolTypeByFile( iSet, TERMINAL_FILE );
			if ( iPool >= 0 )
				return( (UINT32)iPool );
		}
	}
	return( EIGHTISTRUCT );
}

// --- for tests

static void DescribeTile( INT32 sGridNo, UINT16 usGood, UINT16 usDamaged, VRSamTerminalLog Log )
{
	INT32 iNodes = 0;
	for ( LEVELNODE* pNode = gpWorldLevelData[ sGridNo ].pStructHead; pNode; pNode = pNode->pNext )
	{
		UINT32 uiType = 0;
		UINT16 usSub = 0;
		GetTileType( pNode->usIndex, &uiType );
		GetSubIndexFromTileIndex( pNode->usIndex, &usSub );
		INT32 iNumber = 0;
		const BOOLEAN fPool = VRTilePoolDescribe( uiType, &iNumber, NULL, NULL );
		Log( "    tile %d: graphic %u (type %u%s, picture %u, file %s)%s", sGridNo, (UINT32)pNode->usIndex, uiType,
			fPool ? ", a pool type" : "", (UINT32)usSub, VRTilePoolFileName( uiType, giCurrentTilesetID ),
			pNode->usIndex == usGood ? ": THE WORKING TERMINAL" : pNode->usIndex == usDamaged ? ": THE DAMAGED TERMINAL" : "" );
		++iNodes;
	}
	if ( !iNodes )
		Log( "    tile %d: nothing in the structure layer", sGridNo );
	INT32 iStructures = 0;
	for ( STRUCTURE* pStructure = gpWorldLevelData[ sGridNo ].pStructureHead; pStructure; pStructure = pStructure->pNext )
	{
		const BOOLEAN fGood = ( pStructure->pDBStructureRef == gTileDatabase[ usGood ].pDBStructureRef );
		const BOOLEAN fDamaged = ( pStructure->pDBStructureRef == gTileDatabase[ usDamaged ].pDBStructureRef );
		Log( "    tile %d: structure %u, flags 0x%08X, hit points %u, %s%s", sGridNo, (UINT32)pStructure->usStructureID,
			(UINT32)pStructure->fFlags, (UINT32)pStructure->ubHitPoints,
			( pStructure->fFlags & STRUCTURE_BASE_TILE ) ? "its base tile" : "not its base tile",
			fGood ? ", the working terminal's" : fDamaged ? ", the damaged terminal's" : "" );
		++iStructures;
	}
	if ( !iStructures )
		Log( "    tile %d: no structure", sGridNo );
}

void VRSamTerminalTest( const char* szWhat, INT32 iItem, VRSamTerminalLog Log )
{
	INT32 iHere = -1;
	for ( INT32 cnt = 0; cnt < NUMBER_OF_SAMS; ++cnt )
	{
		const INT16 sX = SECTORX( pSamList[ cnt ] ), sY = SECTORY( pSamList[ cnt ] );
		if ( gfWorldLoaded && sX == gWorldSectorX && sY == gWorldSectorY && gbWorldSectorZ == 0 )
			iHere = cnt;
	}

	if ( !szWhat || !szWhat[ 0 ] )
	{
		for ( INT32 cnt = 0; cnt < NUMBER_OF_SAMS; ++cnt )
		{
			const INT16 sX = SECTORX( pSamList[ cnt ] ), sY = SECTORY( pSamList[ cnt ] );
			const UINT32 uiType = VRSamTerminalType( sX, sY );
			INT32 iNumber = 0, iFrom = 0;
			const BOOLEAN fPool = VRTilePoolDescribe( uiType, &iNumber, &iFrom, NULL );
			CHAR8 szType[ 96 ];
			if ( fPool )
				sprintf( szType, "pool type %d (%s of tileset %d)", iNumber, TERMINAL_FILE, iFrom );
			else
				sprintf( szType, "the tileset's own slot" );
			Log( "SAMTERMINAL SAM %d in %c%d%s: tileset %d, terminal picture %d on tiles %d and %d, its type %u: %s", cnt + 1,
				'A' + sY - 1, (INT32)sX, cnt == iHere ? " (loaded)" : "", TilesetOfSector( sX, sY ), (INT32)gbSAMGraphicList[ cnt ],
				pSamGridNoAList[ cnt ], pSamGridNoBList[ cnt ], uiType, szType );
		}
	}
	if ( iHere < 0 )
	{
		Log( "SAMTERMINAL the loaded sector has no SAM" );
		return;
	}

	const INT16 sX = SECTORX( pSamList[ iHere ] ), sY = SECTORY( pSamList[ iHere ] );
	const INT32 sA = pSamGridNoAList[ iHere ], sB = pSamGridNoBList[ iHere ];
	UINT16 usGood = 0;
	GetTileIndexFromTypeSubIndex( VRSamTerminalType( sX, sY ), (UINT16)gbSAMGraphicList[ iHere ], &usGood );
	const UINT16 usDamaged = (UINT16)( usGood - 2 );	// as in UpdateSAMDoneRepair
	const INT32 iStrategic = CALCULATE_STRATEGIC_INDEX( sX, sY );

	if ( szWhat && !_stricmp( szWhat, "look" ) )
	{
		if ( gusWorldRoomInfo[ sA ] )
			RemoveRoomRoof( sA, gusWorldRoomInfo[ sA ], NULL );
		LocateGridNo( sA );
		SetRenderFlags( RENDER_FLAG_FULL );
		Log( "SAMTERMINAL the view goes to tile %d, room %u is shown without its roof", sA, (UINT32)gusWorldRoomInfo[ sA ] );
		return;
	}
	if ( szWhat && !_stricmp( szWhat, "blast" ) )
	{
		INT16 sCellX = 0, sCellY = 0;
		ConvertGridNoToCenterCellXY( sA, &sCellX, &sCellY );
		Log( "SAMTERMINAL item %d goes off on tile %d; the SAM's condition before: %d", iItem, sA, (INT32)StrategicMap[ iStrategic ].bSAMCondition );
		IgniteExplosion( NOBODY, sCellX, sCellY, 0, sA, (UINT16)iItem, 0 );
		return;
	}
	if ( szWhat && !_stricmp( szWhat, "damage" ) )
	{
		// a blast's damage to the tile without its roll (Explosion Control.cpp: damage times 1 + 0..99 per cent)
		BOOLEAN fRecompile = FALSE;
		Log( "SAMTERMINAL %d points of blast damage on tile %d; the SAM's condition before: %d", iItem, sA, (INT32)StrategicMap[ iStrategic ].bSAMCondition );
		ExplosiveDamageGridNo( sA, (INT16)iItem, 0, &fRecompile, FALSE, -1, 0, NOBODY, 0, STRUCTURE_DAMAGE_EXPLOSION );
		if ( fRecompile )
			RecompileLocalMovementCostsFromRadius( sA, 2 );
		return;
	}
	if ( szWhat && !_stricmp( szWhat, "hack" ) )
	{
		// what a click on each tile finds (InteractiveActions.xml)
		UINT16 usAction = INTERACTIVE_STRUCTURE_NO_ACTION, usRow = 0;
		const INT32 sTiles[ 2 ] = { sA, sB };
		for ( INT32 i = 0; i < 2; ++i )
		{
			UINT16 usIndex = 0;
			const UINT16 usFound = InteractiveActionPossibleAtGridNo( sTiles[ i ], 0, usIndex );
			if ( usFound == INTERACTIVE_STRUCTURE_NO_ACTION )
				Log( "SAMTERMINAL hack: tile %d offers NO ACTION", sTiles[ i ] );
			else
				Log( "SAMTERMINAL hack: tile %d offers action %u (%s) by row %u of the table: sector %d level %d, file %s, %u tiles listed, difficulty %d, script action %d",
					sTiles[ i ], (UINT32)usFound, usFound == INTERACTIVE_STRUCTURE_HACKABLE ? "hacking" : "not hacking", (UINT32)usIndex,
					(INT32)gInteractiveStructure[ usIndex ].sector, (INT32)gInteractiveStructure[ usIndex ].sectorlevel,
					gInteractiveStructure[ usIndex ].szTileSetName, (UINT32)gInteractiveStructure[ usIndex ].gridnovector.size(),
					gInteractiveStructure[ usIndex ].difficulty, gInteractiveStructure[ usIndex ].luaactionid );
			if ( i == 0 )
			{
				usAction = usFound;
				usRow = usIndex;
			}
		}
		if ( usAction != INTERACTIVE_STRUCTURE_HACKABLE || gInteractiveStructure[ usRow ].luaactionid < 0 )
		{
			Log( "SAMTERMINAL hack: the base tile has no hacking row with a script action; nothing is run" );
			return;
		}
		// end of a finished hack (MTA_HACK) with the script's skill; a merc needs a hacker's background
		SOLDIERTYPE* pMerc = NULL;
		for ( SoldierID id = gTacticalStatus.Team[ gbPlayerNum ].bFirstID; id <= gTacticalStatus.Team[ gbPlayerNum ].bLastID && !pMerc; ++id )
		{
			SOLDIERTYPE* pSoldier = id;
			if ( pSoldier && pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife >= OKLIFE )
				pMerc = pSoldier;
		}
		if ( !pMerc )
		{
			Log( "SAMTERMINAL hack: no merc in the sector" );
			return;
		}
		Log( "SAMTERMINAL hack: a merc's own hacking skill here is %u; the script is run with skill %d against difficulty %d; the SAM's hack status before: %d",
			(UINT32)pMerc->GetInteractiveActionSkill( sA, 0, INTERACTIVE_STRUCTURE_HACKABLE ), iItem, gInteractiveStructure[ usRow ].difficulty,
			(INT32)StrategicMap[ iStrategic ].sSamHackStatus );
		LuaHandleInteractiveActionResult( sX, sY, 0, sA, 0, pMerc->ubID, usAction, gInteractiveStructure[ usRow ].luaactionid,
			gInteractiveStructure[ usRow ].difficulty, (UINT16)iItem );
		Log( "SAMTERMINAL hack: the SAM's hack status after: %d", (INT32)StrategicMap[ iStrategic ].sSamHackStatus );
		return;
	}
	if ( szWhat && !_stricmp( szWhat, "repair" ) )
	{
		Log( "SAMTERMINAL repair: the SAM's condition %d is set to 100 and UpdateSAMDoneRepair is called", (INT32)StrategicMap[ iStrategic ].bSAMCondition );
		StrategicMap[ iStrategic ].bSAMCondition = 100;
		UpdateSAMDoneRepair( sX, sY, 0 );
	}

	BOOLEAN fGoodHere = FALSE, fDamagedHere = FALSE;
	for ( LEVELNODE* pNode = gpWorldLevelData[ sA ].pStructHead; pNode; pNode = pNode->pNext )
	{
		fGoodHere = fGoodHere || pNode->usIndex == usGood;
		fDamagedHere = fDamagedHere || pNode->usIndex == usDamaged;
	}
	Log( "SAMTERMINAL %c%d: condition %d; on tile %d stands %s (working graphic %u, damaged graphic %u)", 'A' + sY - 1, (INT32)sX,
		(INT32)StrategicMap[ iStrategic ].bSAMCondition, sA,
		fGoodHere && fDamagedHere ? "BOTH the working and the damaged terminal" : fGoodHere ? "the working terminal" :
		fDamagedHere ? "the damaged terminal" : "NO TERMINAL", (UINT32)usGood, (UINT32)usDamaged );
	DescribeTile( sA, usGood, usDamaged, Log );
	if ( sB != sA )
		DescribeTile( sB, usGood, usDamaged, Log );
}
