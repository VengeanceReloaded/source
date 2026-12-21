#ifndef VR_OLD_SAVE_H
#define VR_OLD_SAVE_H

// Loads campaigns saved in old V:R (the 2014 build): 1.13 save version 151, no V:R version.
// Plain 1.13 saves have no V:R version either; only 151 is taken for old V:R.
// Byte layouts: docs/old-saves/; tools/oldsave_reader.py walks a save.

#include "types.h"
#include "SaveLoadGame.h"
#include "Overhead Types.h"
#include "VRProfileID.h"
#include "laptopsave.h"
#include "Campaign Types.h"
#include "Strategic Movement.h"
#include "Vehicles.h"
#include "Merc Contract.h"
#include "mercs.h"

// SNITCH_TRAIT_EXTENDED
#define VR_OLD_VR_SAVE_GAME_VERSION	151

// before or after VRReadOldSaveHeader
BOOLEAN VRIsOldVRSaveHeader( const SAVED_GAME_HEADER* pHeader );

// Turns an old header into today's layout in place, leaves others alone. Call once per read. Same
// size, but the merc count was one byte, which moves every later field.
void VRReadOldSaveHeader( SAVED_GAME_HEADER* pHeader );

// Corrects them in place and takes V:R's own (Die Hard, the I.M.P. limit) into gVRGameOptions.
// Read twice: after the header and in the general information.
void VRTakeOldGameOptions( GAME_OPTIONS* pOptions );

// Bracket every load; VREndOldSaveLoad also after a failure. In between VRLoadingOldSave() is TRUE for an
// old save and the readers below replace 1.13's. Clears the header's "sector loaded".
void VRBeginOldSaveLoad( SAVED_GAME_HEADER* pHeader );
void VREndOldSaveLoad( void );

// Readers note where their block begins. The load fails if not every byte was read
// (VROldSaveReadToItsEnd). VRReportOldBlocks: test step "oldsave report".
void VRNoteOldBlock( const CHAR8* szName, CHAR8** ppBuffer );
BOOLEAN VROldSaveReadToItsEnd( CHAR8** ppBuffer );
BOOLEAN VROldSaveWasUnreadable( void );
typedef void ( *VROldSaveReportLine )( const CHAR8* szBlock, INT32 iStart );
void VRReportOldBlocks( VROldSaveReportLine Line );
BOOLEAN VRLoadingOldSave( void );

// Today's numbers for old ones. VRSetOldProfileNumber corrects one where the save shows what it meant.
SoldierID VROldSoldierSlot( UINT32 uiOldSlot );
ProfileID VROldProfileNumber( UINT32 uiOldProfile );
void VRSetOldProfileNumber( UINT32 uiOldProfile, ProfileID usNew );

// V:R's own moved from 31-37 to 131-137
UINT8 VROldCivGroup( UINT8 ubOldGroup );

// Just before the load is over: what could not be translated while reading.
void VRResolveOldSave( void );

// Each replaces 1.13's reader of the same block and sets gfBufferLoadFailed on failure.
BOOLEAN VRLoadOldTacticalStatus( CHAR8** ppBuffer );	// LoadTacticalStatusFromSavedGame

// After the main laptop structure: clears old padding, renumbers personnel lists. Insurance payouts
// were 8 bytes, 12 today.
void VRFixOldLaptopInfo( void );
class OBJECTTYPE;
// fKeep FALSE: only read past
BOOLEAN VRLoadOldObject( CHAR8** ppBuffer, OBJECTTYPE* pObj, BOOLEAN fKeep = TRUE );

// 254 slots then; only the player's team is kept
BOOLEAN VRLoadOldSoldiers( CHAR8** ppBuffer );

// 255 profiles then; those the old game lacked keep today's data
BOOLEAN VRLoadOldMercProfiles( CHAR8** ppBuffer );

// One record each: sector (116 bytes then), underground sector (72), travel group (84), enemy group (29);
// and the squads, 20 then. VRResolveOldSquads, at the end, gives the new squads their groups.
BOOLEAN VRLoadOldSectorInfo( CHAR8** ppBuffer, SECTORINFO* pSector );
BOOLEAN VRLoadOldUndergroundSector( CHAR8** ppBuffer, UNDERGROUND_SECTORINFO* pSector );
BOOLEAN VRLoadOldGroup( CHAR8** ppBuffer, GROUP* pGroup );
BOOLEAN VRLoadOldEnemyGroup( CHAR8** ppBuffer, ENEMYGROUP* pEnemyGroup );
BOOLEAN VRLoadOldSquads( CHAR8** ppBuffer );
// 132 bytes then too, fields elsewhere. After the mines: head miners' profile numbers.
BOOLEAN VRLoadOldVehicle( CHAR8** ppBuffer, VEHICLETYPE* pVehicle );
void VRFixOldMines( void );
void VRResolveOldSquads( void );

// Item files are read in the old layout; VRFinishOldSectorFiles writes them back in today's and
// deletes the kinds not carried over.
void VRLoadOldWorldItemsFromTempFile( INT16 sMapX, INT16 sMapY, INT8 bMapZ );
void VRFinishOldSectorFiles( void );
// After a sector's door states are read: drops old ones whose tile has no door on today's map.
void VRDropOldDoorStates( void );

// Blocks after the vehicles (VROldSaveTail.cpp). VRSkipOldBlock reads past one that is not kept.
#define VR_OLD_PLAYER_SLOTS	38		// 32 mercs and 6 vehicles
BOOLEAN VRSkipOldBlock( CHAR8** ppBuffer, UINT32 uiBytes, const CHAR8* szLabel );
// FALSE for an old save with bullets, thrown things or explosions under way: its load fails.
// The count stands uiCountAt bytes on.
BOOLEAN VRNothingInFlight( CHAR8** ppBuffer, UINT32 uiCountAt );
BOOLEAN VRLoadOldTeamTurns( CHAR8** ppBuffer );
BOOLEAN VRLoadOldWatchedLocs( CHAR8** ppBuffer );
BOOLEAN VRLoadOldItemCursor( CHAR8** ppBuffer, class ITEM_CURSOR_SAVE_INFO* pInfo );
BOOLEAN VRLoadOldMeanwhileDefs( CHAR8** ppBuffer );
BOOLEAN VRLoadOldSchedules( CHAR8** ppBuffer );
BOOLEAN VRLoadOldContractRenewals( CHAR8** ppBuffer, CONTRACT_NEWAL_LIST_NODE* pList, UINT32 uiSlots, UINT8* pubCount );
BOOLEAN VRLoadOldMercAvailability( CHAR8** ppBuffer, CONTITION_FOR_MERC_AVAILABLE* pList, UINT32 uiEntries );
UINT32 VRLeaveListSlotsInSave( UINT32 uiSlots );
void VRFixOldLeaveListOwners( void );

// V:R's own story numbers moved; those borrowed from 1.13's characters have copies today
// (VRStoryNumbers.h).
UINT16 VROldQuestNumber( UINT16 usOld );
UINT16 VROldFactNumber( UINT16 usOld );
UINT16 VROldNPCAction( UINT16 usOld );
UINT8 VROldHistoryCode( UINT8 ubOld );
// after they are read; 1.13's own start afresh
void VRMoveOldQuestsAndFacts( void );
// after the logs are written out of the save
BOOLEAN VRRewriteOldFinancesAndHistory( void );
// Today's scripts with the old "already said" marks, by record number; backups are read past.
BOOLEAN VRLoadOldNPCInfo( CHAR8** ppBuffer );
BOOLEAN VRLoadOldBackedUpNPCInfo( CHAR8** ppBuffer );
// after the file is written out of the save
BOOLEAN VRRebuildOldNpcTempQuoteFile( void );
// read past: who saw whom starts afresh
BOOLEAN VRLoadOldOppList( CHAR8** ppBuffer );
// records, senders and the profiles emails name
void VRResolveOldEmails( void );

BOOLEAN VRLoadOldLifeInsurancePayouts( CHAR8** ppBuffer, LIFE_INSURANCE_PAYOUT* pPayouts, UINT32 uiCount );

#endif
