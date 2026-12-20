#include "VRSweepTest.h"
#include "VRGameOptions.h"
#include "VRStoryNumbers.h"
#include "VRStory.h"
#include "VRMusic.h"
#include "VRFaces.h"
#include "VRRoles.h"
#include "VRText.h"
#include "VRUnjam.h"
#include "Music Control.h"
#include "FileMan.h"
#include "Game Clock.h"
#include "Soldier Profile.h"
#include "Soldier Control.h"
#include "Soldier Add.h"
#include "Overhead.h"
#include "Item Types.h"
#include "Items.h"
#include "Merc Hiring.h"
#include "Merc Contract.h"
#include "mercs.h"
#include "LaptopSave.h"
#include "finances.h"
#include "history.h"
#include "email.h"
#include "CharProfile.h"
#include "IMP Confirm.h"
#include "IMP MainPage.h"
#include "IMP Compile Character.h"
#include "IMP Voices.h"
#include "IMP Portraits.h"
#include "Interface Dialogue.h"
#include "Render Fun.h"
#include "Quests.h"
#include "strategic.h"
#include "VRInventory.h"
#include "GameSettings.h"
#include "Points.h"
#include "Arms Dealer Init.h"
#include "ArmsDealerInvInit.h"
#include "Store Inventory.h"
#include "Faces.h"
#include "Interface.h"
#include "Handle Items.h"
#include "worlddef.h"
#include "worldman.h"
#include "Isometric Utils.h"
#include "PATHAI.H"
#include "soldier tile.h"
#include "ai.h"
#include "Tile Animation.h"
#include "TileDat.h"
#include "tiledef.h"
#include "structure.h"
#include "Structure Internals.h"
#include "Weapons.h"
#include "Vehicles.h"
#include "Assignments.h"
#include "Animation Data.h"
#include "Animation Control.h"
#include "VRArrival.h"
#include "LogicalBodyTypes/BodyTypeDB.h"
#include <string>
#include <vector>
#include <sstream>
#include <stdlib.h>
#include <string.h>

// 1.13's own, declared in its .cpp files only
extern CHAR16 pPlayerActivationString[32];
void ProcessPlayerInputActivationString( void );
BOOLEAN CanMercBeAvailableYet( ProfileID ubMercToCheck );
BOOLEAN IsAnyMercMercsHired( );
UINT8 CountNumberOfMercMercsHired();
INT32 GetNumberOfHiredMercs();
extern INT32 giMercTotalContractCharge;

static std::vector<std::string> Words( const char* szLine )
{
	std::vector<std::string> words;
	std::istringstream in( szLine ? szLine : "" );
	std::string word;
	while ( in >> word )
		words.push_back( word );
	return( words );
}

static int Number( const std::vector<std::string>& words, size_t i, int iDefault = 0 )
{
	return( i < words.size() ? atoi( words[ i ].c_str() ) : iDefault );
}

static BOOLEAN ValidProfile( int iProfile )
{
	return( iProfile >= 0 && iProfile < NUM_PROFILES );
}

// music [<label>] [lists]: the mode the game is in, whether a song plays, creature music; with "lists" every
// list's songs as 1.13 has found them, and one of V:R's credits songs
static void Music( const std::vector<std::string>& words, VRSweepLog Log )
{
	const char* szLabel = words.size() > 1 ? words[1].c_str() : "";
	Log( "SWEEP music %s: mode=%d playing=%d creature_music=%d (modes: 0 none, 1 restore, 2 main menu, 3 tactical nothing, "
		"4 enemy present, 5 battle, 6 victory, 7 death, 8 laptop, %d V:R's credits)", szLabel, (INT32)GetMusicMode(), (INT32)IsMusicPlaying(),
		(INT32)UsingCreatureMusic(), VR_MUSIC_CREDITS );

	BOOLEAN fLists = FALSE;
	for ( size_t i = 1; i < words.size(); ++i )
		if ( words[i] == "lists" )
			fLists = TRUE;
	if ( !fLists )
		return;

	for ( INT32 iList = 0; iList < MAX_MUSIC; ++iList )
	{
		std::string names;
		for ( size_t uiSong = 0; uiSong < MusicLists[ iList ].size(); ++uiSong )
		{
			if ( uiSong )
				names += ", ";
			names += MusicLists[ iList ][ uiSong ] ? MusicLists[ iList ][ uiSong ] : "?";
		}
		Log( "  list %d: %d songs: %s", iList, (INT32)MusicLists[ iList ].size(), names.c_str() );
	}
	STR zCredits = VRSongForMusicMode( VR_MUSIC_CREDITS );
	Log( "  credits: one of V:R's songs: %s", zCredits ? zCredits : "(none found)" );
}

// impcode <text>: the text typed on the I.M.P. home page and confirmed, as the page's own function takes it
static void ImpCode( const std::vector<std::string>& words, VRSweepLog Log )
{
	if ( words.size() < 2 )
	{
		Log( "SWEEP impcode: no code given" );
		return;
	}
	memset( pPlayerActivationString, 0, sizeof( pPlayerActivationString ) );
	for ( size_t i = 0; i < words[1].size() && i < 31; ++i )
		pPlayerActivationString[ i ] = (CHAR16)(unsigned char)words[1][ i ];

	const INT32 iPageBefore = iCurrentImpPage;
	ProcessPlayerInputActivationString();
	Log( "SWEEP impcode %s: V:R's check says %s; I.M.P. page %d -> %d (main page %d); free I.M.P. slots %d; a refusal opens a "
		"message box (see the next screen line)", words[1].c_str(), VRIsImpActivationCode( pPlayerActivationString ) ? "valid" : "not valid",
		iPageBefore, iCurrentImpPage, (INT32)IMP_MAIN_PAGE, CountEmptyIMPSlots() );
}

// impcap <count>: for this run, the game's cap on I.M.P. characters (0: none)
static void ImpCap( const std::vector<std::string>& words, VRSweepLog Log )
{
	gVRGameOptions.ubMaxIMPCharacters = (UINT8)Number( words, 1 );
	Log( "SWEEP impcap: cap %d, free I.M.P. slots now %d", (INT32)gVRGameOptions.ubMaxIMPCharacters, CountEmptyIMPSlots() );
}

// impmake <nickname>: an I.M.P. character made with the pages' starting values, as the confirm page's "Yes" makes
// and hires one (IMP Confirm.cpp, BtnIMPConfirmYes): the price charged, the character, his hiring
static void ImpMake( const std::vector<std::string>& words, VRSweepLog Log )
{
	const std::string nick = words.size() > 1 ? words[1] : "Tester";
	const INT32 iFree = CountEmptyIMPSlots();
	if ( iFree <= 0 )
	{
		Log( "SWEEP impmake %s: no free I.M.P. slot (the site shows its refusal); cap %d", nick.c_str(), (INT32)gVRGameOptions.ubMaxIMPCharacters );
		return;
	}

	ResetSkillsAttributesAndPersonality();
	ClearAllSkillsList();
	ResetCharacterStats();
	memset( pFullName, 0, sizeof( CHAR16 ) * 32 );
	memset( pNickName, 0, sizeof( CHAR16 ) * 32 );
	for ( size_t i = 0; i < nick.size() && i < 9; ++i )
	{
		pFullName[ i ] = (CHAR16)(unsigned char)nick[ i ];
		pNickName[ i ] = (CHAR16)(unsigned char)nick[ i ];
	}
	fCharacterIsMale = TRUE;
	if ( !gIMPVoice.empty() )
		iSelectedIMPVoiceSet = gIMPVoice[ 0 ].voiceset;

	const INT32 iCost = GetProfileCost( TRUE, FALSE );
	const INT32 iBalanceBefore = LaptopSaveInfo.iCurrentBalance;
	if ( iBalanceBefore < iCost )
	{
		Log( "SWEEP impmake %s: price %d, balance %d: not enough", nick.c_str(), iCost, iBalanceBefore );
		return;
	}

	CreateACharacterFromPlayerEnteredStats();
	LaptopSaveInfo.fIMPCompletedFlag = TRUE;
	AddTransactionToPlayersBook( IMP_PROFILE, (ProfileID)LaptopSaveInfo.iIMPIndex, GetWorldTotalMin(), -iCost );
	AddHistoryToPlayersLog( HISTORY_CHARACTER_GENERATED, 0, GetWorldTotalMin(), -1, -1 );
	const BOOLEAN fHired = AddCharacterToPlayersTeam();
	AddEmail( IMP_EMAIL_PROFILE_RESULTS, IMP_EMAIL_PROFILE_RESULTS_LENGTH, IMP_PROFILE_RESULTS, GetWorldTotalMin(), LaptopSaveInfo.iIMPIndex, -1, TYPE_EMAIL_EMAIL_EDT );
	ResetCharacterStats();
	LaptopSaveInfo.sLastHiredMerc.iIdOfMerc = -1;

	const INT32 iProfile = LaptopSaveInfo.iIMPIndex;
	Log( "SWEEP impmake %s: profile %d \"%ls\", hired=%d, price %d, balance %d -> %d, face %d, voice set %d, team %d, free I.M.P. slots %d, "
		"price of the next %d", nick.c_str(), iProfile, ValidProfile( iProfile ) ? gMercProfiles[ iProfile ].zNickname : L"?", (INT32)fHired, iCost,
		iBalanceBefore, LaptopSaveInfo.iCurrentBalance, ValidProfile( iProfile ) ? (INT32)gMercProfiles[ iProfile ].ubFaceIndex : -1,
		ValidProfile( iProfile ) ? (INT32)gMercProfiles[ iProfile ].usVoiceIndex : -1, (INT32)NumberOfMercsOnPlayerTeam(), CountEmptyIMPSlots(),
		GetProfileCost( FALSE, FALSE ) );
}

// hire <profile>|first|first254 [<days>]: the merc is hired as A.I.M.'s contract page hires him (AimMemberHireMerc),
// with his kit; "first" is the first A.I.M. merc who can be hired, "first254" the first numbered above 254
static void Hire( const std::vector<std::string>& words, VRSweepLog Log )
{
	if ( words.size() < 2 )
	{
		Log( "SWEEP hire: whom?" );
		return;
	}
	INT32 iProfile = -1;
	if ( words[1] == "first" || words[1] == "first254" )
	{
		const INT32 iFrom = ( words[1] == "first254" ) ? 255 : 0;
		for ( INT32 i = iFrom; i < NUM_PROFILES && iProfile < 0; ++i )
		{
			if ( gMercProfiles[ i ].Type == PROFILETYPE_AIM && gMercProfiles[ i ].bMercStatus == MERC_OK && !IsMercOnTeam( (ProfileID)i, FALSE, FALSE ) &&
				!IsMercDead( (ProfileID)i ) && gMercProfiles[ i ].zNickname[ 0 ] != 0 )
				iProfile = i;
		}
	}
	else
		iProfile = Number( words, 1, -1 );
	if ( !ValidProfile( iProfile ) )
	{
		Log( "SWEEP hire %s: nobody to hire", words[1].c_str() );
		return;
	}

	const INT32 iDays = Number( words, 2, 7 );
	MERC_HIRE_STRUCT HireMercStruct;
	memset( &HireMercStruct, 0, sizeof( MERC_HIRE_STRUCT ) );
	HireMercStruct.ubProfileID = (ProfileID)iProfile;
	HireMercStruct.sSectorX = gsMercArriveSectorX;
	HireMercStruct.sSectorY = gsMercArriveSectorY;
	HireMercStruct.fUseLandingZoneForArrival = TRUE;
	HireMercStruct.ubInsertionCode = INSERTION_CODE_ARRIVING_GAME;
	HireMercStruct.fCopyProfileItemsOver = TRUE;
	gMercProfiles[ iProfile ].usOptionalGearCost = 0;
	gMercProfiles[ iProfile ].ubMiscFlags |= PROFILE_MISC_FLAG_ALREADY_USED_ITEMS;
	HireMercStruct.iTotalContractLength = (INT16)( iDays >= 14 ? 14 : ( iDays >= 7 ? 7 : 1 ) );
	HireMercStruct.uiTimeTillMercArrives = GetMercArrivalTimeOfDay();

	const INT32 iSalary = ( iDays >= 14 ) ? (INT32)gMercProfiles[ iProfile ].uiBiWeeklySalary :
		( ( iDays >= 7 ) ? (INT32)gMercProfiles[ iProfile ].uiWeeklySalary : (INT32)gMercProfiles[ iProfile ].sSalary );
	const INT32 iBalanceBefore = LaptopSaveInfo.iCurrentBalance;
	const INT8 bResult = HireMerc( &HireMercStruct );
	if ( bResult == MERC_HIRE_OK )
	{
		SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)iProfile, TRUE );
		if ( pSoldier )
			pSoldier->bTypeOfLastContract = (INT8)( iDays >= 14 ? CONTRACT_EXTEND_2_WEEK : ( iDays >= 7 ? CONTRACT_EXTEND_1_WEEK : CONTRACT_EXTEND_1_DAY ) );
		AddTransactionToPlayersBook( HIRED_MERC, (ProfileID)iProfile, GetWorldTotalMin(), -iSalary );
		if ( gMercProfiles[ iProfile ].bMedicalDeposit )
			AddTransactionToPlayersBook( MEDICAL_DEPOSIT, (ProfileID)iProfile, GetWorldTotalMin(), -(INT32)gMercProfiles[ iProfile ].sMedicalDepositAmount );
		AddHistoryToPlayersLog( HISTORY_HIRED_MERC_FROM_AIM, (ProfileID)iProfile, GetWorldTotalMin(), -1, -1 );
	}
	Log( "SWEEP hire %d %ls for %d days: result %d (1 hired, 0 failed, -1 team full), salary %d, balance %d -> %d, arrives at minute %u "
		"(now %u), team %d", iProfile, gMercProfiles[ iProfile ].zNickname, iDays, (INT32)bResult, iSalary, iBalanceBefore,
		LaptopSaveInfo.iCurrentBalance, HireMercStruct.uiTimeTillMercArrives, GetWorldTotalMin(), (INT32)NumberOfMercsOnPlayerTeam() );
}

// inv <profile>: what the merc carries, slot by slot, and whether V:R's Mission Briefing and a used parachute are
// among it
static void InventoryOf( SOLDIERTYPE* pSoldier, INT32 iProfile, VRSweepLog Log );

// the attachments an object carries, as "+item" each
static std::string Attachments( OBJECTTYPE& object )
{
	std::string text;
	char szItem[ 16 ];
	if ( object.ubNumberOfObjects == 0 )
		return( text );
	for ( attachmentList::iterator iter = object[ 0 ]->attachments.begin(); iter != object[ 0 ]->attachments.end(); ++iter )
	{
		if ( !iter->exists() )
			continue;
		sprintf( szItem, "+%d", (INT32)iter->usItem );
		text += szItem;
	}
	return( text );
}

// create <item>: the item made as the game makes any (CreateItem), with the attachments it comes with
static void Create( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iItem = Number( words, 1, 0 );
	if ( iItem <= 0 || iItem >= MAXITEMS )
	{
		Log( "SWEEP create: no such item" );
		return;
	}
	OBJECTTYPE object;
	CreateItem( (UINT16)iItem, 100, &object );
	Log( "SWEEP create %d: attachments [%s] (inventory system %d, attachment system %d: 0 old)", iItem, Attachments( object ).c_str(),
		(INT32)gGameOptions.ubInventorySystem, (INT32)gGameOptions.ubAttachmentSystem );
}

// tohit <item>...: each gun as the game creates it, its own to-hit bonus and that of every part it comes with
// mounted, and their sum (the conversion set the gun's own value so that the sum is V:R's old one: Andrzej,
// 15 December 2026, "Keep V:R's accuracy")
static void ToHit( const std::vector<std::string>& words, VRSweepLog Log )
{
	for ( size_t i = 1; i < words.size(); ++i )
	{
		const INT32 iItem = Number( words, i, 0 );
		if ( iItem <= 0 || iItem >= MAXITEMS )
		{
			Log( "SWEEP tohit %s: no such item", words[i].c_str() );
			continue;
		}
		OBJECTTYPE object;
		CreateItem( (UINT16)iItem, 100, &object );
		INT32 iSum = Item[ iItem ].tohitbonus;
		std::string parts;
		char szPart[64];
		if ( object.exists() )
		{
			for ( attachmentList::iterator iter = object[0]->attachments.begin(); iter != object[0]->attachments.end(); ++iter )
			{
				if ( !iter->exists() )
					continue;
				iSum += Item[ iter->usItem ].tohitbonus;
				sprintf( szPart, " +%d (%d)", (INT32)iter->usItem, (INT32)Item[ iter->usItem ].tohitbonus );
				parts += szPart;
			}
		}
		Log( "SWEEP tohit %d %ls: own %d; mounted%s; sum %d", iItem, Item[ iItem ].szLongItemName, (INT32)Item[ iItem ].tohitbonus,
			parts.empty() ? " nothing" : parts.c_str(), iSum );
	}
}

// stock <dealer profile> <item>...: what the shop of the dealer with that profile may hold of each item (its
// inventory table) and holds now
static void Stock( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iProfile = Number( words, 1, -1 );
	const INT8 bDealer = ValidProfile( iProfile ) ? GetArmsDealerIDFromMercID( (ProfileID)iProfile ) : -1;
	if ( bDealer < 0 || (size_t)bDealer >= gArmsDealersInventory.size() )
	{
		Log( "SWEEP stock: profile %d is no arms dealer", iProfile );
		return;
	}
	for ( size_t i = 2; i < words.size(); ++i )
	{
		const INT32 iItem = Number( words, i, 0 );
		if ( iItem <= 0 || iItem >= MAXITEMS )
			continue;
		INT32 iHeld = 0;
		INT32 iOnOrder = 0;
		for ( DealerItemList::iterator iter = gArmsDealersInventory[ bDealer ].begin(); iter != gArmsDealersInventory[ bDealer ].end(); ++iter )
		{
			if ( iter->object.usItem != iItem )
				continue;
			if ( iter->ItemIsInInventory() )
				iHeld += iter->object.ubNumberOfObjects;
			iOnOrder += iter->ubQtyOnOrder;
		}
		Log( "SWEEP stock %d (dealer %d) item %d %ls: may hold %d, holds %d, on order %d", iProfile, (INT32)bDealer, iItem,
			Item[ iItem ].szLongItemName, (INT32)GetDealersMaxItemAmount( (UINT8)bDealer, (UINT16)iItem ), iHeld, iOnOrder );
	}
}

// bobbyray <item>...: how many of each item Bobby Ray's new and used lists may hold, and hold now
static void BobbyRay( const std::vector<std::string>& words, VRSweepLog Log )
{
	for ( size_t i = 1; i < words.size(); ++i )
	{
		const INT32 iItem = Number( words, i, 0 );
		if ( iItem <= 0 || iItem >= MAXITEMS )
			continue;
		INT32 iNew = -1, iUsed = -1;
		for ( INT32 j = 0; j < MAXITEMS; ++j )
		{
			if ( LaptopSaveInfo.BobbyRayInventory[ j ].usItemIndex == iItem && iNew < 0 )
				iNew = LaptopSaveInfo.BobbyRayInventory[ j ].ubQtyOnHand;
			if ( LaptopSaveInfo.BobbyRayUsedInventory[ j ].usItemIndex == iItem && iUsed < 0 )
				iUsed = LaptopSaveInfo.BobbyRayUsedInventory[ j ].ubQtyOnHand;
		}
		Log( "SWEEP bobbyray %d %ls: new list may hold %d, holds %d; used list may hold %d, holds %d (-1: not on the list); coolness %d",
			iItem, Item[ iItem ].szLongItemName, (INT32)StoreInventory[ iItem ][ BOBBY_RAY_NEW ], iNew,
			(INT32)StoreInventory[ iItem ][ BOBBY_RAY_USED ], iUsed, (INT32)Item[ iItem ].ubCoolness );
	}
}

// paint <profile> <jungle> <urban> <desert> <snow>: the merc's face paint set to these, and his face made again as
// putting on a camouflage kit does (Soldier Control.cpp), so the panel draws the face that paint picks
static void Paint( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iProfile = Number( words, 1, -1 );
	SOLDIERTYPE* pSoldier = ValidProfile( iProfile ) ? FindSoldierByProfileID( (ProfileID)iProfile, FALSE ) : NULL;
	if ( !pSoldier )
	{
		Log( "SWEEP paint: profile %d has no soldier", iProfile );
		return;
	}
	pSoldier->bCamo = (INT8)Number( words, 2, 0 );
	pSoldier->urbanCamo = (INT8)Number( words, 3, 0 );
	pSoldier->desertCamo = (INT8)Number( words, 4, 0 );
	pSoldier->snowCamo = (INT8)Number( words, 5, 0 );
	const BOOLEAN fCamoFace = SetCamoFace( pSoldier );
	if ( gGameExternalOptions.fShowCamouflageFaces )
	{
		DeleteSoldierFace( pSoldier );
		pSoldier->iFaceIndex = InitSoldierFace( pSoldier );
	}
	if ( pSoldier->bInSector )
		pSoldier->CreateSoldierPalettes();
	fInterfacePanelDirty = DIRTYLEVEL2;
	const CAMO_FACE& camo = gCamoFace[ pSoldier->ubProfile ];
	Log( "SWEEP paint %d %ls: paint %d %d %d %d; camouflage faces shown %d; a camouflaged face %d (jungle %d urban %d desert %d snow %d); face index %d, face file number %d",
		iProfile, gMercProfiles[ iProfile ].zNickname, (INT32)pSoldier->bCamo, (INT32)pSoldier->urbanCamo, (INT32)pSoldier->desertCamo,
		(INT32)pSoldier->snowCamo, (INT32)gGameExternalOptions.fShowCamouflageFaces, (INT32)fCamoFace, (INT32)camo.gCamoface,
		(INT32)camo.gUrbanCamoface, (INT32)camo.gDesertCamoface, (INT32)camo.gSnowCamoface, (INT32)pSoldier->iFaceIndex,
		(INT32)gMercProfiles[ iProfile ].ubFaceIndex );
}

// build <profile> <item>: the merc gets the item in his hand and builds what StructureConstruct.xml builds with it
// on a free dry tile a few steps east of him, through the game's own building (BuildFortification)
static void Build( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iProfile = Number( words, 1, -1 );
	const INT32 iItem = Number( words, 2, 0 );
	SOLDIERTYPE* pSoldier = ValidProfile( iProfile ) ? FindSoldierByProfileID( (ProfileID)iProfile, FALSE ) : NULL;
	if ( !pSoldier || !pSoldier->bInSector || iItem <= 0 || iItem >= MAXITEMS )
	{
		Log( "SWEEP build: profile %d is not in the loaded sector, or item %d is none", iProfile, iItem );
		return;
	}
	INT32 iConstruct = -1;
	for ( INT32 i = 0; i < STRUCTURE_CONSTRUCT_MAX && iConstruct < 0; ++i )
		if ( gStructureConstruct[ i ].usCreationItem == iItem )
			iConstruct = i;
	if ( iConstruct < 0 )
	{
		Log( "SWEEP build: nothing in StructureConstruct.xml is built with item %d", iItem );
		return;
	}
	INT32 sTile = NOWHERE;
	for ( INT32 iPlace = 0; iPlace < 400 && sTile == NOWHERE; ++iPlace )
	{
		const INT32 sTry = pSoldier->sGridNo + 3 + ( iPlace % 20 ) * 2 + ( ( iPlace / 20 + 10 ) % 20 - 10 ) * 2 * WORLD_COLS;
		if ( TileIsOutOfBounds( sTry ) || !GridNoOnVisibleWorldTile( sTry ) || gpWorldLevelData[ sTry ].pStructureHead || gpWorldLevelData[ sTry ].pStructHead
			 || WhoIsThere2( sTry, 0 ) != NOBODY || gubWorldMovementCosts[ sTry ][ EAST ][ 0 ] >= TRAVELCOST_BLOCKED || TERRAIN_IS_WATER( GetTerrainType( sTry ) ) )
			continue;
		sTile = sTry;
	}
	if ( sTile == NOWHERE )
	{
		Log( "SWEEP build: no free tile near tile %d", pSoldier->sGridNo );
		return;
	}
	const UINT8 ubCostBefore = gubWorldMovementCosts[ sTile ][ EAST ][ 0 ];
	DeleteObj( &pSoldier->inv[ HANDPOS ] );
	CreateItem( (UINT16)iItem, 100, &pSoldier->inv[ HANDPOS ] );
	const BOOLEAN fBuilt = BuildFortification( sTile, pSoldier, &pSoldier->inv[ HANDPOS ] );
	INT32 iStructures = 0;
	for ( STRUCTURE* pStructure = gpWorldLevelData[ sTile ].pStructureHead; pStructure; pStructure = pStructure->pNext )
		++iStructures;
	Log( "SWEEP build: profile %d at tile %d builds \"%s\" (%s) with item %d %ls on tile %d: %s; structures there now %d; a step onto it from the west cost %u, now %u (%u and up: no way); in his hand now item %d",
		iProfile, pSoldier->sGridNo, gStructureConstruct[ iConstruct ].szTileSetDisplayName, gStructureConstruct[ iConstruct ].szTileSetName, iItem,
		Item[ iItem ].szLongItemName, sTile, fBuilt ? "built" : "NOT BUILT", iStructures, (UINT32)ubCostBefore, (UINT32)gubWorldMovementCosts[ sTile ][ EAST ][ 0 ],
		(UINT32)TRAVELCOST_BLOCKED, (INT32)pSoldier->inv[ HANDPOS ].usItem );
}

// misstiles: the animated tiles a bullet plays (a miss on the ground, a miss in water and its ripple, the four
// window shatters), with their numbers, whether the tile table gave them animation data, and each started once as
// an animation beside the first merc, as a missed bullet starts it (Weapons.cpp, StructureHit). The tile pool put
// these tiles above 32767, which 1.13 held in signed 16 bits (crash of 15 December, fixed in vr 19ff96f91)
static void MissTiles( VRSweepLog Log )
{
	SOLDIERTYPE* pSoldier = NULL;
	for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID && !pSoldier; ++id )
	{
		SOLDIERTYPE* pTry = id;
		if ( pTry->bActive && pTry->bInSector && pTry->stats.bLife > 0 )
			pSoldier = pTry;
	}
	struct { UINT16 usType; UINT16 usTile; const char* szName; } tiles[] = {
		{ FIRSTMISS, FIRSTMISS1, "FIRSTMISS1 (a miss on the ground)" }, { SECONDMISS, SECONDMISS1, "SECONDMISS1 (a miss in water)" },
		{ THIRDMISS, THIRDMISS1, "THIRDMISS1 (the ripple)" }, { WINDOWSHATTER, WINDOWSHATTER1, "WINDOWSHATTER1" },
		{ WINDOWSHATTER, WINDOWSHATTER6, "WINDOWSHATTER6" }, { WINDOWSHATTER, WINDOWSHATTER11, "WINDOWSHATTER11" },
		{ WINDOWSHATTER, WINDOWSHATTER16, "WINDOWSHATTER16" } };
	for ( size_t t = 0; t < sizeof( tiles ) / sizeof( tiles[0] ); ++t )
	{
		const UINT32 uiTile = tiles[t].usTile;
		const BOOLEAN fInTable = uiTile < (UINT32)giNumberOfTiles;
		const TILE_ANIMATION_DATA* pAnim = fInTable ? gTileDatabase[ uiTile ].pAnimData : NULL;
		BOOLEAN fStarted = FALSE;
		if ( pSoldier && pAnim )
		{
			ANITILE_PARAMS AniParams;
			memset( &AniParams, 0, sizeof( ANITILE_PARAMS ) );
			AniParams.sGridNo = pSoldier->sGridNo + 2;
			AniParams.ubLevelID = ANI_STRUCT_LEVEL;
			AniParams.usTileType = tiles[t].usType;
			AniParams.usTileIndex = tiles[t].usTile;
			AniParams.sDelay = 80;
			AniParams.sStartFrame = 0;
			AniParams.uiFlags = ANITILE_FORWARD;
			ANITILE* pNode = CreateAnimationTile( &AniParams );
			fStarted = ( pNode != NULL );
		}
		Log( "SWEEP misstiles %s: tile %u (above 32767: %d), in the table %d, animation data %s, frames %d; started beside the first merc: %s",
			tiles[t].szName, uiTile, (INT32)( uiTile > 32767 ), (INT32)fInTable, pAnim ? "yes" : "NONE", pAnim ? (INT32)pAnim->ubNumFrames : 0,
			!pSoldier ? "no merc in the sector" : ( !pAnim ? "not tried" : ( fStarted ? "yes" : "NO" ) ) );
	}
}

// window: the intact window nearest the first merc is hit as a bullet hits it (WindowHit with large force: cracked,
// then shattered, and the shatter animation); the log names the place, and the step after it can take a picture
static void Window( VRSweepLog Log )
{
	SOLDIERTYPE* pSoldier = NULL;
	for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID && !pSoldier; ++id )
	{
		SOLDIERTYPE* pTry = id;
		if ( pTry->bActive && pTry->bInSector && pTry->stats.bLife > 0 )
			pSoldier = pTry;
	}
	if ( !pSoldier )
	{
		Log( "SWEEP window: no merc in the sector" );
		return;
	}
	INT32 sBest = NOWHERE, iBestDistance = 1000000, iWindows = 0;
	UINT16 usBestID = 0;
	for ( INT32 sGrid = 0; sGrid < WORLD_MAX; ++sGrid )
		for ( STRUCTURE* pStructure = gpWorldLevelData[ sGrid ].pStructureHead; pStructure; pStructure = pStructure->pNext )
		{
			if ( !( pStructure->fFlags & STRUCTURE_WALLNWINDOW ) || !( pStructure->fFlags & STRUCTURE_BASE_TILE ) )
				continue;
			const DB_STRUCTURE* pDB = pStructure->pDBStructureRef->pDBStructure;
			if ( pDB->bPartnerDelta == NO_PARTNER_STRUCTURE || pDB->ubArmour == MATERIAL_THICKER_METAL_WITH_SCREEN_WINDOWS )
				continue;	// already broken, or a screened window that plays nothing
			++iWindows;
			const INT32 iDistance = PythSpacesAway( pSoldier->sGridNo, sGrid );
			if ( iDistance < iBestDistance )
			{
				iBestDistance = iDistance;
				sBest = sGrid;
				usBestID = pStructure->usStructureID;
			}
		}
	if ( sBest == NOWHERE )
	{
		Log( "SWEEP window: no intact window on this map" );
		return;
	}
	WindowHit( sBest, usBestID, FALSE, TRUE );
	BOOLEAN fStillIntact = FALSE;
	for ( STRUCTURE* pStructure = gpWorldLevelData[ sBest ].pStructureHead; pStructure; pStructure = pStructure->pNext )
		if ( ( pStructure->fFlags & STRUCTURE_WALLNWINDOW ) && ( pStructure->fFlags & STRUCTURE_BASE_TILE )
			&& pStructure->pDBStructureRef->pDBStructure->bPartnerDelta != NO_PARTNER_STRUCTURE )
			fStillIntact = TRUE;
	Log( "SWEEP window: %d intact windows on the map; the nearest, tile %d, %d tiles from the first merc (tile %d), is hit with large force: %s",
		iWindows, sBest, iBestDistance, pSoldier->sGridNo, fStillIntact ? "STILL INTACT" : "broken, the shatter animation started" );
}

// the vehicle of this type (a profile number) in the vehicle list, or -1
static INT32 VehicleOfType( INT32 iType )
{
	for ( INT32 i = 0; i < ubNumberOfVehicles; ++i )
		if ( pVehicleList[ i ].fValid && (INT32)pVehicleList[ i ].ubVehicleType == iType )
			return( i );
	return( -1 );
}

// seats <vehicle profile>: the vehicle's seats as the game read them from Vehicles.xml (name, driver, view and shots
// blocked, rotation, offsets, compartment), and, if the vehicle is in the list, who sits on each seat, on which
// tile and facing where
static void Seats( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iType = Number( words, 1, -1 );
	if ( !ValidProfile( iType ) )
	{
		Log( "SWEEP seats: no such vehicle profile" );
		return;
	}
	const NEW_CAR& car = gNewVehicle[ iType ];
	const INT32 iVehicle = VehicleOfType( iType );
	SOLDIERTYPE* pVehicle = ( iVehicle >= 0 ) ? GetSoldierStructureForVehicle( iVehicle ) : NULL;
	Log( "SWEEP seats %d %ls: seats %d; vehicle number %d, on tile %d facing %d", iType, car.NewVehicleName, car.iNewSeatingCapacities, iVehicle,
		pVehicle ? pVehicle->sGridNo : -1, pVehicle ? (INT32)pVehicle->ubDirection : -1 );
	for ( INT32 s = 0; s < car.iNewSeatingCapacities && s < 10; ++s )
	{
		const VEHICLE_SEAT& seat = car.VehicleSeats[ s ];
		SOLDIERTYPE* pRider = ( iVehicle >= 0 && s < MAXPASSENGERS ) ? pVehicleList[ iVehicle ].pPassengers[ s ] : NULL;
		Log( "SWEEP seats %d seat %d \"%ls\": driver %d, view blocked %d, shots blocked %d, hidden %d, rotation %d, offset %d %d, compartment %d; %s%ls on tile %d facing %d",
			iType, s, seat.zSeatName, (INT32)seat.fDriver, (INT32)seat.fBlockedView, (INT32)seat.fBlockedShots, (INT32)seat.fHidden, (INT32)seat.ubRotation,
			(INT32)seat.bOffsetX, (INT32)seat.bOffsetY, (INT32)seat.ubCompartment, pRider ? "taken by " : "free", pRider ? pRider->name : L"",
			pRider ? pRider->sGridNo : -1, pRider ? (INT32)pRider->ubDirection : -1 );
	}
}

// seatboard <profile> <vehicle profile> <seat>: the merc gets into that seat of the vehicle (AddSoldierToVehicle)
static void SeatBoard( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iProfile = Number( words, 1, -1 ), iType = Number( words, 2, -1 ), iSeat = Number( words, 3, -1 );
	SOLDIERTYPE* pSoldier = ValidProfile( iProfile ) ? FindSoldierByProfileID( (ProfileID)iProfile, TRUE ) : NULL;
	const INT32 iVehicle = ValidProfile( iType ) ? VehicleOfType( iType ) : -1;
	if ( !pSoldier || iVehicle < 0 || iSeat < 0 || iSeat >= MAXPASSENGERS )
	{
		Log( "SWEEP seatboard: profile %d not on the team, vehicle %d not in the list, or seat %d out of range", iProfile, iType, iSeat );
		return;
	}
	const BOOLEAN fIn = AddSoldierToVehicle( pSoldier, iVehicle, (UINT8)iSeat );
	Log( "SWEEP seatboard %d %ls into %d (vehicle number %d) seat %d: %s; he sits on seat %d", iProfile, pSoldier->name, iType, iVehicle, iSeat,
		fIn ? "in" : "REFUSED", (INT32)GetSeatIndexFromSoldier( pSoldier ) );
}

// seat <profile> <seat> [combat]: the merc in a vehicle changes to that seat as the vehicle menu does it
// (ChangeVehicleSeat); with "combat" the game counts as in combat for the change (INCOMBAT set for this call only),
// where 1.13 refuses a seat in another compartment and charges action points
static void Seat( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iProfile = Number( words, 1, -1 ), iSeat = Number( words, 2, -1 );
	const BOOLEAN fCombat = ( words.size() > 3 && words[3] == "combat" );
	SOLDIERTYPE* pSoldier = ValidProfile( iProfile ) ? FindSoldierByProfileID( (ProfileID)iProfile, TRUE ) : NULL;
	if ( !pSoldier || pSoldier->bAssignment != VEHICLE || iSeat < 0 || iSeat >= MAXPASSENGERS )
	{
		Log( "SWEEP seat: profile %d is not in a vehicle, or seat %d is out of range", iProfile, iSeat );
		return;
	}
	SOLDIERTYPE* pVehicle = GetSoldierStructureForVehicle( pSoldier->iVehicleId );
	if ( !pVehicle )
	{
		Log( "SWEEP seat: vehicle %d of profile %d has no soldier on this map", pSoldier->iVehicleId, iProfile );
		return;
	}
	const INT32 iFrom = GetSeatIndexFromSoldier( pSoldier );
	const INT32 iPointsBefore = pSoldier->bActionPoints;
	const UINT32 uiFlags = gTacticalStatus.uiFlags;
	if ( fCombat )
		gTacticalStatus.uiFlags |= INCOMBAT;
	const BOOLEAN fDone = ChangeVehicleSeat( pVehicle, pSoldier, (UINT8)iSeat );
	gTacticalStatus.uiFlags = uiFlags;
	Log( "SWEEP seat %d %ls from seat %d to seat %d%s: %s; now on seat %d, tile %d facing %d; action points %d -> %d", iProfile, pSoldier->name, iFrom, iSeat,
		fCombat ? " in combat" : "", fDone ? "changed" : "REFUSED", (INT32)GetSeatIndexFromSoldier( pSoldier ), pSoldier->sGridNo,
		(INT32)pSoldier->ubDirection, iPointsBefore, (INT32)pSoldier->bActionPoints );
}

// systems: the inventory and attachment systems of this game, and V:R's rules for them (VRInventory.h)
static void Systems( VRSweepLog Log )
{
	Log( "SWEEP systems: inventory %d, attachments %d (0 old, 1 new); A.I.M. offers kits %d; default attachments under the old system %d",
		(INT32)gGameOptions.ubInventorySystem, (INT32)gGameOptions.ubAttachmentSystem, (INT32)VRKitsOffered(), (INT32)VRDefaultAttachmentsUnderOldSystem() );
}

// inv <profile>|imp|team: "imp" is the last I.M.P. character made, "team" every merc on the team
static void Inventory( const std::vector<std::string>& words, VRSweepLog Log )
{
	if ( words.size() > 1 && words[1] == "team" )
	{
		for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++id )
		{
			SOLDIERTYPE* pSoldier = id;
			if ( pSoldier->bActive && ValidProfile( pSoldier->ubProfile ) )
				InventoryOf( pSoldier, pSoldier->ubProfile, Log );
		}
		return;
	}
	const INT32 iProfile = ( words.size() > 1 && words[1] == "imp" ) ? LaptopSaveInfo.iIMPIndex : Number( words, 1, -1 );
	if ( !ValidProfile( iProfile ) )
	{
		Log( "SWEEP inv: no such profile" );
		return;
	}
	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)iProfile, FALSE );
	if ( !pSoldier )
	{
		Log( "SWEEP inv %d: no soldier with that profile", iProfile );
		return;
	}
	InventoryOf( pSoldier, iProfile, Log );
}

static void InventoryOf( SOLDIERTYPE* pSoldier, INT32 iProfile, VRSweepLog Log )
{
	std::string items;
	INT32 iBriefing = 0, iParachutes = 0, iLBE = 0;
	char szItem[ 48 ];
	for ( UINT32 uiSlot = 0; uiSlot < pSoldier->inv.size(); ++uiSlot )
	{
		OBJECTTYPE& object = pSoldier->inv[ uiSlot ];
		if ( !object.exists() )
			continue;
		sprintf( szItem, " %u:%d", uiSlot, (INT32)object.usItem );
		items += szItem;
		if ( object.ubNumberOfObjects > 1 )
		{
			sprintf( szItem, "x%d", (INT32)object.ubNumberOfObjects );
			items += szItem;
		}
		if ( Item[ object.usItem ].usItemClass & IC_LBEGEAR )
		{
			items += "(LBE)";
			++iLBE;
		}
		items += Attachments( object );
		if ( object.usItem == VR_ITEM_MISSION_BRIEFING )
			iBriefing += object.ubNumberOfObjects;
		if ( object.usItem == 3001 )
			iParachutes += object.ubNumberOfObjects;
	}
	Log( "SWEEP inv %d %ls (soldier %d): Mission Briefing (%d) %d, used parachutes (3001) %d, load-bearing items %d; slot:item[+attachment]%s",
		iProfile, gMercProfiles[ iProfile ].zNickname, (INT32)(UINT16)pSoldier->ubID, (INT32)VR_ITEM_MISSION_BRIEFING, iBriefing, iParachutes, iLBE,
		items.c_str() );
}

// kit <profile> [<kit 1 to 5>]: the starting kits as the game holds them after reading the data (gMercProfileGear).
// One line per item: slot, item, number, condition; an item at 0% is marked. The price is worked out as A.I.M.'s
// page does (WeaponKitSelectionUpdate in Laptop/AimMembers.cpp): the kit's own price if it has one, else the
// items' prices by number, changed by the kit's price modifier.
static void Kit( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iProfile = Number( words, 1, -1 );
	const INT32 iOnly = Number( words, 2, 0 );
	if ( !ValidProfile( iProfile ) || ( words.size() > 2 && ( iOnly < 1 || iOnly > NUM_MERCSTARTINGGEAR_KITS ) ) )
	{
		Log( "SWEEP kit: no such profile, or a kit number that is not 1 to %d", (INT32)NUM_MERCSTARTINGGEAR_KITS );
		return;
	}
	for ( INT32 iKit = 1; iKit <= NUM_MERCSTARTINGGEAR_KITS; ++iKit )
	{
		if ( iOnly > 0 && iKit != iOnly )
			continue;
		const MERCPROFILEGEAR& gear = gMercProfileGear[ iProfile ][ iKit - 1 ];
		INT32 iItems = 0, iZero = 0, iUnknown = 0;
		UINT32 uiCost = 0;
		// the load-bearing gear has a list of its own; the game puts it into the slots from VESTPOCKPOS on
		for ( size_t uiEntry = 0; uiEntry < gear.inv.size() + gear.lbe.size(); ++uiEntry )
		{
			const BOOLEAN fLBE = ( uiEntry >= gear.inv.size() );
			const size_t uiPlace = fLBE ? uiEntry - gear.inv.size() : uiEntry;
			const INT32 iItem = fLBE ? gear.lbe[ uiPlace ] : gear.inv[ uiPlace ];
			if ( iItem == NOTHING )
				continue;
			const std::vector<int>& status = fLBE ? gear.lStatus : gear.iStatus;
			const INT32 iStatus = ( uiPlace < status.size() ) ? status[ uiPlace ] : 0;
			const INT32 iNumber = fLBE ? 1 : ( ( uiPlace < gear.iNumber.size() ) ? gear.iNumber[ uiPlace ] : 0 );
			const BOOLEAN fKnown = ( iItem > 0 && iItem < MAXITEMS );
			const BOOLEAN fTaken = fKnown && ( fLBE ? UsingNewInventorySystem() : VRKitItemTaken( (UINT16)iItem ) );
			++iItems;
			if ( iStatus <= 0 )
				++iZero;
			if ( !fKnown )
				++iUnknown;
			if ( fTaken )
				uiCost += (UINT32)__max( 1, iNumber ) * Item[ iItem ].usPrice;
			Log( "SWEEP kit %d.%d slot %u: item %d \"%ls\", number %d, condition %d%%%s%s%s", iProfile, iKit,
				(UINT32)( fLBE ? VESTPOCKPOS + uiPlace : uiPlace ), iItem, fKnown ? Item[ iItem ].szItemName : L"NO SUCH ITEM", iNumber, iStatus,
				fLBE ? " (load-bearing)" : "", ( iStatus <= 0 ) ? " ZERO" : "", fTaken ? "" : " NOT TAKEN under this inventory" );
		}
		const BOOLEAN fOwnPrice = ( gear.AbsolutePrice >= 0 && gear.AbsolutePrice <= 32000 );
		const BOOLEAN fModified = ( gear.PriceModifier != 0 && gear.PriceModifier <= 200 && gear.PriceModifier >= -100 );
		const UINT32 uiPrice = fOwnPrice ? (UINT32)gear.AbsolutePrice : ( fModified ? (UINT32)( uiCost * ( gear.PriceModifier + 100 ) / 100 ) : uiCost );
		Log( "SWEEP kit %d.%d %ls \"%ls\": %d items, %d at 0%% condition, %d unknown; price %u (own price %d, modifier %d, the items together %u)%s",
			iProfile, iKit, gMercProfiles[ iProfile ].zNickname, gear.mGearKitName, iItems, iZero, iUnknown, uiPrice, (INT32)gear.AbsolutePrice,
			(INT32)gear.PriceModifier, uiCost, ( !fOwnPrice && uiCost > 65535 ) ? "; OVER 65535: the game's own sum wraps round" : "" );
	}
}

// wear <profile> <item>...|none: a new item of each number in the first slot the game lets it be worn in, in the order
// below (a thigh pack goes to the right thigh first). What was worn there is gone; a slot filled by the same line is
// not filled again, so two face items go side by side. "none" empties all these slots and both hands.
static void Wear( const std::vector<std::string>& words, VRSweepLog Log )
{
	static const struct { INT8 bSlot; const char* szName; } slots[] =
	{
		{ HELMETPOS, "helmet" }, { VESTPOS, "vest" }, { LEGPOS, "leggings" }, { HEAD1POS, "face 1" }, { HEAD2POS, "face 2" },
		{ VESTPOCKPOS, "load-bearing vest" }, { RTHIGHPOCKPOS, "right thigh" }, { LTHIGHPOCKPOS, "left thigh" },
		{ CPACKPOCKPOS, "combat pack" }, { BPACKPOCKPOS, "backpack" },
	};
	const UINT32 uiSlots = sizeof( slots ) / sizeof( slots[ 0 ] );
	const INT32 iProfile = Number( words, 1, -1 );
	SOLDIERTYPE* pSoldier = ValidProfile( iProfile ) ? FindSoldierByProfileID( (ProfileID)iProfile, FALSE ) : NULL;
	if ( !pSoldier || words.size() < 3 )
	{
		Log( "SWEEP wear %d: FAULT, no soldier with that profile, or no item named", iProfile );
		return;
	}
	if ( words[ 2 ] == "none" )
	{
		for ( UINT32 uiSlot = 0; uiSlot < uiSlots; ++uiSlot )
			if ( pSoldier->inv[ slots[ uiSlot ].bSlot ].exists() )
				DeleteObj( &pSoldier->inv[ slots[ uiSlot ].bSlot ] );
		const UINT16 usHeld = pSoldier->inv[ HANDPOS ].exists() ? pSoldier->inv[ HANDPOS ].usItem : (UINT16)NOTHING;
		const UINT16 usSecond = pSoldier->inv[ SECONDHANDPOS ].exists() ? pSoldier->inv[ SECONDHANDPOS ].usItem : (UINT16)NOTHING;
		if ( usHeld != NOTHING )
			DeleteObj( &pSoldier->inv[ HANDPOS ] );
		if ( usSecond != NOTHING )
			DeleteObj( &pSoldier->inv[ SECONDHANDPOS ] );
		if ( pSoldier->bInSector && ( usHeld != NOTHING || usSecond != NOTHING ) )
			pSoldier->ReLoadSoldierAnimationDueToHandItemChange( usHeld, NOTHING );
		Log( "SWEEP wear %d %ls: nothing worn now, both hands empty (he held items %d and %d)", iProfile, gMercProfiles[ iProfile ].zNickname,
			(INT32)usHeld, (INT32)usSecond );
		fInterfacePanelDirty = DIRTYLEVEL2;
		return;
	}
	BOOLEAN fFilled[ uiSlots ] = { FALSE };
	for ( size_t uiWord = 2; uiWord < words.size(); ++uiWord )
	{
		const INT32 iItem = Number( words, uiWord, 0 );
		OBJECTTYPE object;
		if ( iItem <= 0 || iItem >= MAXITEMS || !CreateItem( (UINT16)iItem, 100, &object ) )
		{
			Log( "SWEEP wear %d: item %d FAULT, it cannot be made", iProfile, iItem );
			continue;
		}
		UINT32 uiSlot = 0;
		while ( uiSlot < uiSlots && ( fFilled[ uiSlot ] || !CanItemFitInPosition( pSoldier, &object, slots[ uiSlot ].bSlot, FALSE ) ) )
			++uiSlot;
		if ( uiSlot == uiSlots )
		{
			Log( "SWEEP wear %d: item %d \"%ls\" FAULT, no slot takes it (class 0x%x)", iProfile, iItem, Item[ iItem ].szItemName, (UINT32)Item[ iItem ].usItemClass );
			continue;
		}
		OBJECTTYPE& worn = pSoldier->inv[ slots[ uiSlot ].bSlot ];
		const INT32 iBefore = worn.exists() ? (INT32)worn.usItem : 0;
		if ( iBefore )
			DeleteObj( &worn );
		worn = object;
		fFilled[ uiSlot ] = TRUE;
		Log( "SWEEP wear %d %ls: item %d \"%ls\" in slot %d (%s), in place of item %d", iProfile, gMercProfiles[ iProfile ].zNickname, iItem,
			Item[ iItem ].szItemName, (INT32)slots[ uiSlot ].bSlot, slots[ uiSlot ].szName, iBefore );
	}
	fInterfacePanelDirty = DIRTYLEVEL2;
}

// worn <profile>: each piece he wears with what the game makes of it, then what all of it does to him: the action
// points taken off at the start of a turn (in hundredths, as CalcActionPoints counts, and in points of the game's own
// scale), the action points he would get now, and his stealth. The weight he carries counts only from his next turn on,
// so two of these lines in the same turn differ by the pieces' own cost alone.
static void Worn( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iProfile = Number( words, 1, -1 );
	SOLDIERTYPE* pSoldier = ValidProfile( iProfile ) ? FindSoldierByProfileID( (ProfileID)iProfile, FALSE ) : NULL;
	if ( !pSoldier )
	{
		Log( "SWEEP worn %d: FAULT, no soldier with that profile", iProfile );
		return;
	}
	static const INT8 slots[] = { HELMETPOS, VESTPOS, LEGPOS, HEAD1POS, HEAD2POS, VESTPOCKPOS, LTHIGHPOCKPOS, RTHIGHPOCKPOS, CPACKPOCKPOS, BPACKPOCKPOS };
	for ( UINT32 uiSlot = 0; uiSlot < sizeof( slots ) / sizeof( slots[ 0 ] ); ++uiSlot )
	{
		OBJECTTYPE& worn = pSoldier->inv[ slots[ uiSlot ] ];
		if ( !worn.exists() )
			continue;
		Log( "SWEEP worn %d slot %d: item %d \"%ls\", condition %d%%, %s; action points shown %d, stealth %d", iProfile, (INT32)slots[ uiSlot ],
			(INT32)worn.usItem, Item[ worn.usItem ].szItemName, (INT32)worn[ 0 ]->data.objectStatus,
			ItemIsDamageable( worn.usItem ) ? "wears" : "does not wear", (INT32)GetAPBonus( &worn ), (INT32)GetStealthBonus( &worn ) );
	}
	const INT16 sGear = GetGearAPBonus( pSoldier );
	Log( "SWEEP worn %d %ls: gear %d in hundredths, %d of %d points; he would get %d action points; stealth %d", iProfile,
		gMercProfiles[ iProfile ].zNickname, (INT32)sGear, (INT32)DynamicAdjustAPConstants( sGear, sGear ), (INT32)APBPConstants[ AP_MAXIMUM ],
		(INT32)pSoldier->CalcActionPoints(), (INT32)GetWornStealth( pSoldier ) );
}

// drawn <profile>: the pictures the game lays over each other for his figure now (Tactical/LogicalBodyTypes, as
// TileEngine/renderworld.cpp asks for them): one line per layer
static void Drawn( const std::vector<std::string>& words, VRSweepLog Log )
{
	using namespace LogicalBodyTypes;
	const INT32 iProfile = Number( words, 1, -1 );
	SOLDIERTYPE* pSoldier = ValidProfile( iProfile ) ? FindSoldierByProfileID( (ProfileID)iProfile, FALSE ) : NULL;
	if ( !pSoldier || !pSoldier->bInSector )
	{
		Log( "SWEEP drawn %d: FAULT, he is not in the loaded sector", iProfile );
		return;
	}
	if ( pSoldier->usAnimState >= NUMANIMATIONSTATES || pSoldier->usAnimSurface >= NUMANIMATIONSURFACETYPES )
	{
		Log( "SWEEP drawn %d: FAULT, no animation surface (state %d, surface %d)", iProfile, (INT32)pSoldier->usAnimState, (INT32)pSoldier->usAnimSurface );
		return;
	}
	BodyType* pBody = BodyTypeDB::Instance().Find( pSoldier );
	const size_t uiLayers = Layers::Instance().GetCount();
	Log( "SWEEP drawn %d %ls: body %d, animation state %d, surface %d \"%s\", facing %d; the option is %s, drawn whole (parachute) %d; %s", iProfile,
		gMercProfiles[ iProfile ].zNickname, (INT32)pSoldier->ubBodyType, (INT32)pSoldier->usAnimState, (INT32)pSoldier->usAnimSurface,
		gAnimSurfaceDatabase[ pSoldier->usAnimSurface ].Filename, (INT32)pSoldier->ubDirection,
		gGameSettings.fOptions[ TOPTION_USE_LOGICAL_BODYTYPES ] ? "on" : "OFF", (INT32)VRDrawnWhole( pSoldier ),
		pBody ? "drawn in layers" : "no layers for him: drawn as that one surface" );
	if ( !pBody )
		return;
	INT32 iDrawn = 0, iMissing = 0;
	for ( size_t uiLayer = 0; uiLayer < uiLayers; ++uiLayer )
	{
		const char* szLayer = Layers::Instance().GetLayerProperties( uiLayer ).identifier;
		const AnimationSurfaceType* pChosen = pBody->VRChosenSurface( uiLayer, pSoldier );
		if ( !pChosen )
		{
			Log( "DRAWN %u %s -", (UINT32)uiLayer, szLayer );
			continue;
		}
		BodyType::LogicalSurfaceType* pSurface = pBody->GetLogicalSurfaceType( uiLayer, pSoldier );
		const BOOLEAN fLoaded = ( pSurface && pSurface->physicalSurfaceType && pSurface->physicalSurfaceType->hVideoObject );
		const Layers::LayerProperties* pProperties = pBody->GetLayerProperties( uiLayer );
		const BOOLEAN fRendered = ( pProperties && pProperties->render );
		if ( !fLoaded )
			++iMissing;
		else if ( fRendered )
			++iDrawn;
		Log( "DRAWN %u %s %s%s%s", (UINT32)uiLayer, szLayer, pChosen->Filename, fLoaded ? "" : " NOT LOADED", fRendered ? "" : " (layer switched off)" );
	}
	Log( "SWEEP drawn %d: %d layers drawn, %d chosen but not loaded, of %u", iProfile, iDrawn, iMissing, (UINT32)uiLayers );
}

// giveitem <profile> <item>: the merc on the team who carries the item hands it to the character, as giving it by
// hand does once he stands next to him: the item leaves his hands and the game looks for a record of the
// character's script that takes it
static OBJECTTYPE gSweepObject;
static void GiveItem( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iProfile = Number( words, 1, -1 );
	const INT32 iItem = Number( words, 2, 0 );
	SOLDIERTYPE* pNPC = ValidProfile( iProfile ) ? FindSoldierByProfileID( (ProfileID)iProfile, FALSE ) : NULL;
	if ( !pNPC )
	{
		Log( "SWEEP giveitem: profile %d is not in the sector", iProfile );
		return;
	}
	for ( SoldierID id = gTacticalStatus.Team[ OUR_TEAM ].bFirstID; id <= gTacticalStatus.Team[ OUR_TEAM ].bLastID; ++id )
	{
		SOLDIERTYPE* pMerc = id;
		if ( !pMerc->bActive || !pMerc->bInSector || pMerc->stats.bLife <= 0 )
			continue;
		for ( UINT32 uiSlot = 0; uiSlot < pMerc->inv.size(); ++uiSlot )
		{
			if ( !pMerc->inv[ uiSlot ].exists() || pMerc->inv[ uiSlot ].usItem != iItem )
				continue;
			gSweepObject = pMerc->inv[ uiSlot ];
			DeleteObj( &pMerc->inv[ uiSlot ] );
			const UINT8 ubQuestBefore = gubQuest[ 0 ];
			const BOOLEAN fStarted = InitiateConversation( pNPC, pMerc, APPROACH_GIVINGITEM, (UINT32)(UINT_PTR)&gSweepObject );
			Log( "SWEEP giveitem: %ls (profile %d) hands item %d from slot %u to %ls (%d): %s; quest 0 %d -> %d (2: done), last record %d",
				gMercProfiles[ pMerc->ubProfile ].zNickname, (INT32)pMerc->ubProfile, iItem, uiSlot, gMercProfiles[ iProfile ].zNickname, iProfile,
				fStarted ? "started" : "refused or put off", (INT32)ubQuestBefore, (INT32)gubQuest[ 0 ], (INT32)gMercProfiles[ iProfile ].ubLastQuoteSaid );
			return;
		}
	}
	Log( "SWEEP giveitem: nobody on the team in the sector carries item %d", iItem );
}

// quest <number>: the state of a quest (0 not started, 1 in progress, 2 done)
static void Quest( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iQuest = Number( words, 1, -1 );
	if ( iQuest < 0 || iQuest >= MAX_QUESTS )
	{
		Log( "SWEEP quest: no such quest" );
		return;
	}
	Log( "SWEEP quest %d: state %d (0 not started, 1 in progress, 2 done)", iQuest, (INT32)gubQuest[ iQuest ] );
}

// exists <file>...: whether the game finds each file through its data layers
static void Exists( const std::vector<std::string>& words, VRSweepLog Log )
{
	for ( size_t i = 1; i < words.size(); ++i )
		Log( "SWEEP exists %s: %s", words[i].c_str(), FileExists( (STR)words[i].c_str() ) ? "found" : "NOT FOUND" );
}

// facefile <file>: whether the face code finds the picture, as .sti or as V:R's .jpc.7z, and under which name
static void FaceFile( const std::vector<std::string>& words, VRSweepLog Log )
{
	for ( size_t i = 1; i < words.size(); ++i )
	{
		CHAR8 szFile[ 512 ];
		strncpy( szFile, words[i].c_str(), sizeof( szFile ) - 8 );
		szFile[ sizeof( szFile ) - 8 ] = 0;
		const BOOLEAN fSti = FileExists( (STR)words[i].c_str() );
		const BOOLEAN fFound = VRFaceFileExists( szFile );
		Log( "SWEEP facefile %s: as named %s; the face code finds %s", words[i].c_str(), fSti ? "found" : "not found",
			fFound ? szFile : "nothing" );
	}
}

// noroom: whether a tile is in a room, asked while no map is loaded (1.13 read the room table's null pointer)
static void NoRoom( VRSweepLog Log )
{
	UINT16 usRoom = 0, usHidden = 0;
	const BOOLEAN fRoom = InARoom( 100, &usRoom );
	const BOOLEAN fHidden = InAHiddenRoom( 100, &usHidden );
	Log( "SWEEP noroom: asked with no map loaded, tile 100: in a room %d (room %d), in a hidden room %d (room %d); no crash",
		(INT32)fRoom, (INT32)usRoom, (INT32)fHidden, (INT32)usHidden );
}

// options: V:R's settings of the completeness check as the game has read them
static void Options( VRSweepLog Log )
{
	Log( "SWEEP options: DISABLE_UNINVOLVED_SECTION_IN_BATTLE_PANEL=%d LIGHT_VEGETATION_STOPS_MISSILES=%d _TANK_CANNON=%d _KNIVES=%d "
		"_FLAMES=%d _HE_AMMO=%d HEAT_INTOLERANT_COLD_DESERT_NIGHTS=%d HEAT_INTOLERANT_COLD_TROPICAL_NIGHTS=%d; I.M.P. cap %d, incremental price %d",
		(INT32)gVRExternalOptions.fDisableUninvolvedSectionInBattlePanel, (INT32)gVRExternalOptions.fLightVegetationStopsMissiles,
		(INT32)gVRExternalOptions.fLightVegetationStopsTankCannon, (INT32)gVRExternalOptions.fLightVegetationStopsKnives,
		(INT32)gVRExternalOptions.fLightVegetationStopsFlames, (INT32)gVRExternalOptions.fLightVegetationStopsHEAmmo,
		(INT32)gVRExternalOptions.fHeatIntolerantColdDesertNights, (INT32)gVRExternalOptions.fHeatIntolerantColdTropicalNights,
		(INT32)gVRGameOptions.ubMaxIMPCharacters, (INT32)gVRGameOptions.fIncrementalIMPPrice );
}

// texts: V:R's own words where they replace 1.13's, as the game gives them in the language it runs in
static void Texts( VRSweepLog Log )
{
	Log( "SWEEP texts: wedding prompt \"%ls\"; map screen mines button \"%ls\"", VRText( VR_TEXT_ASSIST_PROMPT ), VRText( VR_TEXT_MAP_BUTTON_MINES ) );
}

// merc <profile>: the character's entry in M.E.R.C.'s list (MercAvailability.xml) and what the site makes of it:
// unlocked at the start, waiting for him to leave the team (-1), available now, on the team, in the lists of those
// who left; and M.E.R.C.'s bill: mercs of M.E.R.C. hired, the count, the daily charge
static void Merc( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iProfile = Number( words, 1, -1 );
	INT32 iEntry = -1;
	for ( INT32 i = 0; i < NUM_PROFILES && iEntry < 0; ++i )
		if ( (INT32)gConditionsForMercAvailability[ i ].ProfilId == iProfile )
			iEntry = i;
	if ( iEntry < 0 || !ValidProfile( iProfile ) )
	{
		Log( "SWEEP merc %d: no entry in M.E.R.C.'s list", iProfile );
		return;
	}
	BOOLEAN fLeft = FALSE;
	for ( UINT32 i = 0; i < 256; ++i )
		if ( LaptopSaveInfo.ubLeftCharactersList[ i ] == iProfile || LaptopSaveInfo.ubOtherCharactersList[ i ] == iProfile )
			fLeft = TRUE;
	const INT32 iHired = GetNumberOfHiredMercs();
	Log( "SWEEP merc %d %ls: entry %d, unlocked at start %d, money %d day %d, waits for leaving %d, available now %d, on the team %d, "
		"in the lists of those who left %d; M.E.R.C.: any hired %d, count %d, billed %d with daily charge %d",
		iProfile, gMercProfiles[ iProfile ].zNickname, iEntry, (INT32)gConditionsForMercAvailability[ iEntry ].StartMercsAvailable,
		(INT32)(INT16)gConditionsForMercAvailability[ iEntry ].usMoneyPaid, (INT32)(INT16)gConditionsForMercAvailability[ iEntry ].usDay,
		(INT32)VRMercEntryWaitsForLeaving( (UINT32)iEntry ), (INT32)CanMercBeAvailableYet( (ProfileID)iEntry ),
		(INT32)IsMercOnTeam( (ProfileID)iProfile, FALSE, FALSE ), (INT32)fLeft, (INT32)IsAnyMercMercsHired(),
		(INT32)CountNumberOfMercMercsHired(), iHired, giMercTotalContractCharge );
}

// dismiss <profile>: the merc leaves the team as one fired from the map screen does (StrategicRemoveMerc)
static void Dismiss( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iProfile = Number( words, 1, -1 );
	SOLDIERTYPE* pSoldier = ValidProfile( iProfile ) ? FindSoldierByProfileID( (ProfileID)iProfile, TRUE ) : NULL;
	if ( !pSoldier )
	{
		Log( "SWEEP dismiss %d: not on the team", iProfile );
		return;
	}
	pSoldier->ubLeaveHistoryCode = HISTORY_MERC_FIRED;
	const BOOLEAN fDone = StrategicRemoveMerc( pSoldier );
	Log( "SWEEP dismiss %d %ls: %s, team %d", iProfile, gMercProfiles[ iProfile ].zNickname, fDone ? "removed" : "not removed",
		(INT32)NumberOfMercsOnPlayerTeam() );
}

// approach <profile>: the talk values the profile has (MercProfiles.xml's ubApproachVal and ubApproachMod)
static void Approach( const std::vector<std::string>& words, VRSweepLog Log )
{
	const INT32 iProfile = Number( words, 1, -1 );
	if ( !ValidProfile( iProfile ) )
	{
		Log( "SWEEP approach: no such profile" );
		return;
	}
	const MERCPROFILESTRUCT& p = gMercProfiles[ iProfile ];
	Log( "SWEEP approach %d %ls: values %d %d %d %d, mods %d %d %d %d  %d %d %d %d  %d %d %d %d", iProfile, p.zNickname,
		p.ubApproachVal[0], p.ubApproachVal[1], p.ubApproachVal[2], p.ubApproachVal[3],
		p.ubApproachMod[0][0], p.ubApproachMod[0][1], p.ubApproachMod[0][2], p.ubApproachMod[0][3],
		p.ubApproachMod[1][0], p.ubApproachMod[1][1], p.ubApproachMod[1][2], p.ubApproachMod[1][3],
		p.ubApproachMod[2][0], p.ubApproachMod[2][1], p.ubApproachMod[2][2], p.ubApproachMod[2][3] );
}

// faceoff around|into / faceoff report: two civilians walk into each other. "into": the second one stands on the very
// tile the first is going to, the state in which 1.13's TileIsClear called itself for ever (crash report 024 of
// 20 December 2026). "Forced": the two are put there by the test.
static SoldierID gFaceOff[ 2 ] = { NOBODY, NOBODY };
static INT32 gsFaceOffFrom[ 2 ], gsFaceOffTo[ 2 ];

static BOOLEAN FaceOffGround( SOLDIERTYPE* pSoldier, INT32 sGridNo )
{
	// two steps before the first, four behind the second, and a free row on both sides to go round by
	for ( INT32 y = -1; y <= 1; ++y )
	{
		for ( INT32 x = -4; x <= 5; ++x )
		{
			const INT32 sTile = sGridNo + y * WORLD_COLS + x;
			if ( TileIsOutOfBounds( sTile ) || !GridNoOnVisibleWorldTile( sTile ) || WhoIsThere2( sTile, 0 ) != NOBODY || !NewOKDestination( pSoldier, sTile, TRUE, 0 ) )
				return( FALSE );
		}
	}
	return( TRUE );
}

static void FaceOffBlocked( SOLDIERTYPE* pSoldier, INT8 bDirection, INT32 sOther, INT32 sTo )
{
	pSoldier->usUIMovementMode = WALKING;
	pSoldier->pathing.sFinalDestination = sTo;
	pSoldier->flags.fBlockedByAnotherMerc = TRUE;
	pSoldier->bBlockedByAnotherMercDirection = bDirection;
	SetDelayedTileWaiting( pSoldier, sOther, 1 );
	// as the AI leaves one whom it has sent somewhere
	pSoldier->aiData.bAction = AI_ACTION_WALK;
	pSoldier->aiData.usActionData = sTo;
	pSoldier->aiData.bActionInProgress = TRUE;
}

static void FaceOff( const std::vector<std::string>& words, VRSweepLog Log )
{
	if ( words.size() > 1 && words[1] == "report" )
	{
		for ( INT32 i = 0; i < 2; ++i )
		{
			if ( gFaceOff[ i ] == NOBODY )
			{
				Log( "SWEEP faceoff report: FAULT, the two were never set up" );
				return;
			}
			SOLDIERTYPE* pSoldier = gFaceOff[ i ];
			Log( "SWEEP faceoff report: person %d is on tile %d, %d tiles from where he met the other (tile %d), %d from where he was going; waiting %d", i + 1,
				pSoldier->sGridNo, (INT32)PythSpacesAway( pSoldier->sGridNo, gsFaceOffFrom[ i ] ), gsFaceOffFrom[ i ],
				(INT32)PythSpacesAway( pSoldier->sGridNo, gsFaceOffTo[ i ] ), (INT32)pSoldier->flags.fDelayedMovement );
		}
		return;
	}

	if ( words.size() != 2 || ( words[1] != "around" && words[1] != "into" ) )
	{
		Log( "SWEEP faceoff: FAULT, \"around\", \"into\" or \"report\" is missing" );
		return;
	}
	const BOOLEAN fInto = ( words[1] == "into" );

	SOLDIERTYPE* pTwo[ 2 ] = { NULL, NULL };
	INT32 iFound = 0;
	for ( SoldierID id = gTacticalStatus.Team[ CIV_TEAM ].bFirstID; id <= gTacticalStatus.Team[ CIV_TEAM ].bLastID && iFound < 2; ++id )
	{
		SOLDIERTYPE* pSoldier = id;
		if ( pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife >= OKLIFE && pSoldier->aiData.bNeutral && pSoldier->pathing.bLevel == 0 &&
			 pSoldier->ubProfile == NO_PROFILE && !( pSoldier->flags.uiStatusFlags & ( SOLDIER_MULTITILE | SOLDIER_VEHICLE ) ) &&
			 ( IS_MERC_BODY_TYPE( pSoldier ) || IS_CIV_BODY_TYPE( pSoldier ) ) )
			pTwo[ iFound++ ] = pSoldier;
	}
	if ( iFound < 2 )
	{
		Log( "SWEEP faceoff: FAULT, fewer than two civilians to use" );
		return;
	}

	INT32 sGround = NOWHERE;
	INT32 iNearest = 10000;
	for ( INT32 sTile = 0; sTile < WORLD_MAX; ++sTile )
	{
		const INT32 iDistance = PythSpacesAway( sTile, pTwo[ 0 ]->sGridNo );
		if ( iDistance < iNearest && FaceOffGround( pTwo[ 0 ], sTile ) )
		{
			sGround = sTile;
			iNearest = iDistance;
		}
	}
	if ( sGround == NOWHERE )
	{
		Log( "SWEEP faceoff: FAULT, no open ground" );
		return;
	}

	for ( INT32 i = 0; i < 2; ++i )
	{
		pTwo[ i ]->EVENT_StopMerc( pTwo[ i ]->sGridNo, pTwo[ i ]->ubDirection );
		gFaceOff[ i ] = pTwo[ i ]->ubID;
		gsFaceOffFrom[ i ] = sGround + i;
		if ( !TeleportSoldier( pTwo[ i ], sGround + i, TRUE ) || pTwo[ i ]->sGridNo != sGround + i )
		{
			Log( "SWEEP faceoff: FAULT, person %d could not be put on tile %d", i + 1, sGround + i );
			gFaceOff[ 0 ] = NOBODY;
			return;
		}
	}
	// "around": the first is going to a tile beyond the second. "into": to the second one's own tile, as someone on a
	// schedule does, whose goal is an absolute one; without that the game lets him stop where he is.
	gsFaceOffTo[ 0 ] = fInto ? sGround + 1 : sGround + 5;
	gsFaceOffTo[ 1 ] = sGround - 4;

	// the first asks about the tile where the second stands, as HandleNextTileWaiting asks for one who waits
	FaceOffBlocked( pTwo[ 1 ], WEST, sGround, gsFaceOffTo[ 1 ] );
	FaceOffBlocked( pTwo[ 0 ], EAST, sGround + 1, gsFaceOffTo[ 0 ] );
	pTwo[ 0 ]->sAbsoluteFinalDestination = fInto ? gsFaceOffTo[ 0 ] : NOWHERE;
	pTwo[ 1 ]->sAbsoluteFinalDestination = NOWHERE;

	Log( "SWEEP faceoff %s: forced, persons %d and %d on tiles %d and %d; asking", words[1].c_str(), (INT32)pTwo[ 0 ]->ubID.i, (INT32)pTwo[ 1 ]->ubID.i, sGround, sGround + 1 );
	const INT8 bAnswer = TileIsClear( pTwo[ 0 ], EAST, sGround + 1, 0 );
	const INT8 bExpected = fInto ? MOVE_TILE_STATIONARY_BLOCKED : MOVE_TILE_CLEAR;
	Log( "SWEEP faceoff %s: answer %d, expected %d%s", words[1].c_str(), (INT32)bAnswer, (INT32)bExpected, bAnswer == bExpected ? "" : " FAULT" );
}

void VRSweepTest( const char* szLine, VRSweepLog Log )
{
	const std::vector<std::string> words = Words( szLine );
	if ( words.empty() )
		return;
	const std::string& what = words[0];

	if ( what == "music" )
		Music( words, Log );
	else if ( what == "impcode" )
		ImpCode( words, Log );
	else if ( what == "impcap" )
		ImpCap( words, Log );
	else if ( what == "impmake" )
		ImpMake( words, Log );
	else if ( what == "hire" )
		Hire( words, Log );
	else if ( what == "inv" )
		Inventory( words, Log );
	else if ( what == "kit" )
		Kit( words, Log );
	else if ( what == "wear" )
		Wear( words, Log );
	else if ( what == "worn" )
		Worn( words, Log );
	else if ( what == "drawn" )
		Drawn( words, Log );
	else if ( what == "giveitem" )
		GiveItem( words, Log );
	else if ( what == "quest" )
		Quest( words, Log );
	else if ( what == "exists" )
		Exists( words, Log );
	else if ( what == "facefile" )
		FaceFile( words, Log );
	else if ( what == "noroom" )
		NoRoom( Log );
	else if ( what == "options" )
		Options( Log );
	else if ( what == "texts" )
		Texts( Log );
	else if ( what == "merc" )
		Merc( words, Log );
	else if ( what == "dismiss" )
		Dismiss( words, Log );
	else if ( what == "create" )
		Create( words, Log );
	else if ( what == "systems" )
		Systems( Log );
	else if ( what == "approach" )
		Approach( words, Log );
	else if ( what == "tohit" )
		ToHit( words, Log );
	else if ( what == "stock" )
		Stock( words, Log );
	else if ( what == "bobbyray" )
		BobbyRay( words, Log );
	else if ( what == "paint" )
		Paint( words, Log );
	else if ( what == "build" )
		Build( words, Log );
	else if ( what == "misstiles" )
		MissTiles( Log );
	else if ( what == "window" )
		Window( Log );
	else if ( what == "seats" )
		Seats( words, Log );
	else if ( what == "seatboard" )
		SeatBoard( words, Log );
	else if ( what == "seat" )
		Seat( words, Log );
	else if ( what == "faceoff" )
		FaceOff( words, Log );
	else if ( what == "unjam" )
		VRUnjamTest( szLine, Log );
	else
		Log( "  sweep: not understood: %s", szLine );
}
