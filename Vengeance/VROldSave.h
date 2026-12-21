#ifndef VR_OLD_SAVE_H
#define VR_OLD_SAVE_H

// Campaigns saved in old V:R, the 2014 build, loaded in this one. The design is
// docs/old-saves.md; the byte layouts of an old save are in docs/old-saves/, and
// tools/oldsave_reader.py walks a save without the game.
//
// An old V:R save carries 1.13's save version 151 (SNITCH_TRAIT_EXTENDED) and no
// V:R save version (VRSaveGame.h: version 0). Plain 1.13 saves are version 0 too;
// only 151 is taken for old V:R.
//
// Built so far (docs/old-saves.md, "What is built"): stage 1, the header. Loading an
// old save is still refused, with a message that says so (VRWhyCannotLoad,
// VRSaveGame.h).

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

// 1.13's save version of every old V:R save.
#define VR_OLD_VR_SAVE_GAME_VERSION	151

// TRUE for the header of a game saved by old V:R, read as it is in the file or
// already turned into today's layout by VRReadOldSaveHeader.
BOOLEAN VRIsOldVRSaveHeader( const SAVED_GAME_HEADER* pHeader );

// The header of an old V:R save has the same size as today's, but its merc count
// was one byte, which moves every later field: the money, the screen, whether a
// sector was loaded, the load screen and the game options. Called right after a
// header is read from a file (LoadSavedGame, and LoadSavedGameHeader for the load
// screen): an old V:R header is turned into today's layout in place, anything else
// is left alone. Call it once per read.
void VRReadOldSaveHeader( SAVED_GAME_HEADER* pHeader );

// The game options of an old save (read twice: right after the header, and in the general
// information): corrected in place, and V:R's own options that the old layout kept there (Die
// Hard, the I.M.P. limit) taken into gVRGameOptions, which an old save has no block for.
void VRTakeOldGameOptions( GAME_OPTIONS* pOptions );

// The load of an old save: LoadSavedGame calls VRBeginOldSaveLoad right after the header
// (it starts nothing for any other save) and VREndOldSaveLoad when the load is over, whether it
// worked or not. In between, VRLoadingOldSave() is TRUE and the blocks whose layout differs are
// read by the readers below instead of 1.13's. An old save always opens on the strategic map:
// VRBeginOldSaveLoad clears the header's "sector loaded".
void VRBeginOldSaveLoad( SAVED_GAME_HEADER* pHeader );
void VREndOldSaveLoad( void );

// Each of V:R's readers notes where its block begins in the file; at the end of an old save the
// reader of V:R's own blocks (VRLoadOwnBlocks) checks that every byte was read, and the load
// fails if not (VROldSaveReadToItsEnd; the load screen then says part of the save cannot be read,
// VROldSaveWasUnreadable). VRReportOldBlocks: the notes, for the test step "oldsave report".
void VRNoteOldBlock( const CHAR8* szName, CHAR8** ppBuffer );
BOOLEAN VROldSaveReadToItsEnd( CHAR8** ppBuffer );
BOOLEAN VROldSaveWasUnreadable( void );
typedef void ( *VROldSaveReportLine )( const CHAR8* szBlock, INT32 iStart );
void VRReportOldBlocks( VROldSaveReportLine Line );
BOOLEAN VRLoadingOldSave( void );

// Today's numbers for old ones (also declared in VROldSaveStructs.h for its copies): a soldier
// slot (254 slots then, by team; the player's team keeps its slots), and a profile number
// (VRProfiles.h). VRSetOldProfileNumber corrects the map for one old number, where the save
// itself shows what it meant.
SoldierID VROldSoldierSlot( UINT32 uiOldSlot );
ProfileID VROldProfileNumber( UINT32 uiOldProfile );
void VRSetOldProfileNumber( UINT32 uiOldProfile, ProfileID usNew );

// A civilian group's number (VRCivGroups.h: V:R's own moved from 31 to 37 to 131 to 137).
UINT8 VROldCivGroup( UINT8 ubOldGroup );

// At the end of the load of an old save, just before it is over (LoadSavedGame): the story's
// numbers, the emails, the strategic events, the new squads' groups, where the mercs of the
// sector stand that the save was made in, and airspace control.
void VRResolveOldSave( void );

// The readers of old blocks, each in place of 1.13's for the same block. Each sets
// gfBufferLoadFailed when it fails, as 1.13's do.
BOOLEAN VRLoadOldTacticalStatus( CHAR8** ppBuffer );	// in place of LoadTacticalStatusFromSavedGame

// The laptop block reads the same, except: after the main structure, VRFixOldLaptopInfo
// clears what today's layout keeps in the old padding and renumbers the profiles of the
// personnel lists; the life insurance payouts were 8 bytes each, 12 today.
void VRFixOldLaptopInfo( void );
// An item as the old game wrote it (in a soldier's or a dealer's inventory, on the ground...).
class OBJECTTYPE;
// With fKeep FALSE the item is only read past (its pockets are not added to the list of carrying
// gear).
BOOLEAN VRLoadOldObject( CHAR8** ppBuffer, OBJECTTYPE* pObj, BOOLEAN fKeep = TRUE );

// In place of LoadSoldierStructure: 254 slots then. Only the player's team is kept, in its
// slots; everybody else is read past (docs/old-saves.md, question 1).
BOOLEAN VRLoadOldSoldiers( CHAR8** ppBuffer );

// In place of LoadSavedMercProfiles: 255 profiles then, each going to today's number of its
// character (VROldProfileNumber); profiles the old game did not have keep today's data.
BOOLEAN VRLoadOldMercProfiles( CHAR8** ppBuffer );

// The strategic layer (VROldSaveStrategic.cpp), each in place of 1.13's read of one record:
// a sector (116 bytes then), an underground sector (72), a travel group (84) and an enemy group
// (29); and the squads, 20 then (in place of LoadSquadInfoFromSavedGameFile). At the end of the
// load VRResolveOldSquads gives the squads the old game did not have their travel groups.
BOOLEAN VRLoadOldSectorInfo( CHAR8** ppBuffer, SECTORINFO* pSector );
BOOLEAN VRLoadOldUndergroundSector( CHAR8** ppBuffer, UNDERGROUND_SECTORINFO* pSector );
BOOLEAN VRLoadOldGroup( CHAR8** ppBuffer, GROUP* pGroup );
BOOLEAN VRLoadOldEnemyGroup( CHAR8** ppBuffer, ENEMYGROUP* pEnemyGroup );
BOOLEAN VRLoadOldSquads( CHAR8** ppBuffer );
// A vehicle of the vehicle list (132 bytes then too, the fields elsewhere), in place of 1.13's
// read of one; and after the mines are read, their head miners' profile numbers.
BOOLEAN VRLoadOldVehicle( CHAR8** ppBuffer, VEHICLETYPE* pVehicle );
void VRFixOldMines( void );
void VRResolveOldSquads( void );

// The sector files (VROldSaveSectors.cpp): an item file is read in its old layout in place of
// LoadWorldItemsFromTempFiles; at the end of the sector files, VRFinishOldSectorFiles writes
// the items back in today's layout and deletes the files not carried over, clearing their flags
// (docs/old-saves.md, "Sector files").
void VRLoadOldWorldItemsFromTempFile( INT16 sMapX, INT16 sMapY, INT8 bMapZ );
void VRFinishOldSectorFiles( void );
// When a sector is loaded, right after its doors' states are read (LoadDoorStatusArrayFromDoorStatusTempFile,
// Tactical/Keys.cpp): drops those of an old save whose tile has no door on today's map.
void VRDropOldDoorStates( void );

// The blocks after the vehicles (VROldSaveTail.cpp), in place of 1.13's readers of the same block:
// team turns, watched places, the item cursor, meanwhile scenes, the loaded sector's schedules,
// contract renewals (38 player slots then), M.E.R.C.'s availability of mercs (255 profiles), and
// the leave list (38 slots; its owners' profiles after it is read). VRSkipOldBlock reads past a
// block that is not kept.
#define VR_OLD_PLAYER_SLOTS	38		// 32 mercs and 6 vehicles, the most an old save has
BOOLEAN VRSkipOldBlock( CHAR8** ppBuffer, UINT32 uiBytes, const CHAR8* szLabel );
// TRUE when 1.13's reader may read the next block: always, except for an old save with bullets,
// thrown things or explosions under way, whose load fails (the count stands uiCountAt bytes on).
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

// The story's numbers (VROldSaveStory.cpp, VRStoryNumbers.h): V:R's own quests, facts and
// history lines moved, and those V:R's characters borrowed from 1.13's for the slot they sat in
// have copies of their own today.
UINT16 VROldQuestNumber( UINT16 usOld );
UINT16 VROldFactNumber( UINT16 usOld );
UINT16 VROldNPCAction( UINT16 usOld );
UINT8 VROldHistoryCode( UINT8 ubOld );
// After the quests and facts are read: each moved to today's number, 1.13's own started afresh.
void VRMoveOldQuestsAndFacts( void );
// After the finance and history logs are written out of the save: their records rewritten in
// today's layout, with today's numbers.
BOOLEAN VRRewriteOldFinancesAndHistory( void );
// In place of LoadNPCInfoFromSavedGameFile and LoadBackupNPCInfoFromSavedGame: today's
// converted script of each character, with the "already said" marks of the old records copied
// over by record number; the backups are read past (1.13 makes new ones when it needs them).
BOOLEAN VRLoadOldNPCInfo( CHAR8** ppBuffer );
BOOLEAN VRLoadOldBackedUpNPCInfo( CHAR8** ppBuffer );
// After the NPC quote file is written out of the save: written again for today's profiles, from
// today's scripts with the old "said" marks.
BOOLEAN VRRebuildOldNpcTempQuoteFile( void );
// In place of LoadOppListInfoFromSavedGame: read past, everybody's knowledge of the others
// started afresh.
BOOLEAN VRLoadOldOppList( CHAR8** ppBuffer );
// At the end of the load: email records, senders and the profiles emails name.
void VRResolveOldEmails( void );

BOOLEAN VRLoadOldLifeInsurancePayouts( CHAR8** ppBuffer, LIFE_INSURANCE_PAYOUT* pPayouts, UINT32 uiCount );

#endif
