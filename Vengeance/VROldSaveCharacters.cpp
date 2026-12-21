// Old V:R saves (VROldSave.h): the merc profiles, the soldiers and the items they carry.
// Layouts: docs/old-saves/layout-1-header-to-soldiers.md, sections 7 and 8.

#include "VROldSave.h"
#include "VRLoadNotes.h"
#include "VROldSaveStructs.h"
#include "VRMapItems.h"
#include "VRProfileLists.h"
#include "VRCivGroups.h"
#include "VRProfiles.h"
#include "Isometric Utils.h"
#include "worlddef.h"
#include "Animation Control.h"
#include "Item Types.h"
#include "Items.h"
#include "Soldier Profile.h"
#include "BufferMan.h"
#include "Overhead.h"
#include "Soldier Create.h"
#include "Keys.h"
#include "Assignments.h"
#include "Animated ProgressBar.h"
#include <cstring>
#include <vector>

// ---------------------------------------------------------------------------------------------
// Items: an OBJECTTYPE as the old game wrote it. Its first five bytes are today's; each stacked
// object's 48 bytes of data have the layout of maps older than 8.0 (ObjectData_PRE_ITS), whose
// conversion 1.13 and V:R already have (VRMapItems.h); a carrying item's pockets (LBENODE) had a
// one-byte soldier number and were 16 bytes.

static_assert( SIZEOF_OBJECTTYPE_POD == 5, "OBJECTTYPE's first bytes changed; old saves' items no longer read" );
static_assert( sizeof( ObjectData_PRE_ITS ) == 48, "an old item's data was 48 bytes" );

struct VROldLBENODE
{
	UINT32	lbeClass;
	UINT16	lbeIndex;
	UINT8	ubID;
	BOOLEAN	ZipperFlag;
	int		uniqueID;
	UINT32	uiNodeChecksum;
};
static_assert( sizeof( VROldLBENODE ) == 16, "old LBENODE" );

extern int gLastLBEUniqueID;

// A bomb's owner is the soldier slot plus 2; 0 and 1 mean the world.
static SoldierID VROldBombOwner( UINT32 uiOld )
{
	if ( uiOld < 2 )
		return( SoldierID( (UINT16)uiOld ) );
	const SoldierID owner = VROldSoldierSlot( uiOld - 2 );
	return( owner == NOBODY ? SoldierID( (UINT16)0 ) : SoldierID( (UINT16)( owner.i + 2 ) ) );
}

BOOLEAN VRLoadOldObject( CHAR8** ppBuffer, OBJECTTYPE* pObj, BOOLEAN fKeep )
{
	pObj->initialize();
	if ( !LoadDataFromBuffer( pObj, *ppBuffer, SIZEOF_OBJECTTYPE_POD, "old OBJECTTYPE" ) )
		return( FALSE );

	int size = 0;
	if ( !LoadDataFromBuffer( &size, *ppBuffer, sizeof( int ), "old OBJECTTYPE size" ) || size < 0 || size >= 512 )
	{
		VRLoadFails( "an item with an impossible stack size" );
		return( FALSE );
	}

	pObj->objectStack.resize( size );
	int x = 0;
	for ( StackedObjects::iterator iter = pObj->objectStack.begin(); iter != pObj->objectStack.end(); ++iter, ++x )
	{
		ObjectData_PRE_ITS old{};
		if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( old ), "old ObjectData" ) )
			return( FALSE );
		VRMapItemBeingRead( pObj->usItem );
		iter->data = old;
		iter->data.ubImprintID = VROldProfileNumber( old.ubImprintID );
		if ( pObj->usItem < MAXITEMS && ( ( Item[ pObj->usItem ].usItemClass & IC_BOMB ) || pObj->usItem == ACTION_ITEM || pObj->usItem == SWITCH ) )
			iter->data.misc.ubBombOwner = VROldBombOwner( old.misc.ubBombOwner );
		if ( pObj->usItem == OWNERSHIP )	// whose things lie here: a character, or a civilian group
		{
			iter->data.owner.ubOwnerProfile = VROldProfileNumber( old.owner.ubOwnerProfile );
			iter->data.owner.ubOwnerCivGroup = VROldCivGroup( old.owner.ubOwnerCivGroup );
		}

		int attachments = 0;
		if ( !LoadDataFromBuffer( &attachments, *ppBuffer, sizeof( int ), "old attachments" ) || attachments < 0 || attachments > 64 )
		{
			VRLoadFails( "an item with an impossible number of attachments" );
			return( FALSE );
		}
		iter->attachments.resize( attachments );
		for ( attachmentList::iterator att = iter->attachments.begin(); att != iter->attachments.end(); ++att )
		{
			if ( !VRLoadOldObject( ppBuffer, &( *att ), fKeep ) )
				return( FALSE );
		}

		if ( pObj->IsActiveLBE( x ) )
		{
			VROldLBENODE oldNode;
			if ( !LoadDataFromBuffer( &oldNode, *ppBuffer, sizeof( oldNode ), "old LBENODE" ) )
				return( FALSE );
			LBENODE discarded;
			if ( fKeep )
				LBEArray.push_back( LBENODE() );
			LBENODE& node = fKeep ? LBEArray.back() : discarded;
			node.lbeClass = oldNode.lbeClass;
			node.lbeIndex = oldNode.lbeIndex;
			node.ubID = VROldSoldierSlot( oldNode.ubID );
			node.ZipperFlag = oldNode.ZipperFlag;
			node.uniqueID = oldNode.uniqueID;
			node.uiNodeChecksum = oldNode.uiNodeChecksum;
			if ( fKeep && node.uniqueID >= gLastLBEUniqueID )
				gLastLBEUniqueID = node.uniqueID + 1;

			int pockets = 0;
			if ( !LoadDataFromBuffer( &pockets, *ppBuffer, sizeof( int ), "old LBENODE size" ) || pockets < 0 || pockets > 64 )
			{
				VRLoadFails( "load-bearing gear with an impossible number of pockets" );
				return( FALSE );
			}
			node.inv.resize( pockets );
			for ( std::vector<OBJECTTYPE>::iterator pocket = node.inv.begin(); pocket != node.inv.end(); ++pocket )
			{
				if ( !VRLoadOldObject( ppBuffer, &( *pocket ), fKeep ) )
					return( FALSE );
			}
		}
	}

	RemoveProhibitedAttachments( NULL, pObj, pObj->usItem );
	return( TRUE );
}

// V:R's two traits moved up by one when 1.13 added a trait before them (NewTraits, Tactical/soldier
// profile type.h). In the old trait system nothing has these numbers.
static UINT8 VROldSkillTrait( UINT8 ubOld )
{
	if ( ubOld == 23 )
		return( DRIVER_NT );
	if ( ubOld == 24 )
		return( PILOT_NT );
	return( ubOld );
}

// ---------------------------------------------------------------------------------------------
// Merc profiles (layout-1, section 7): 255 records then, each the 840 bytes of the profile's
// fixed part, its inventory, its records, its background and its snitch cooldown.

// An entry of a buddy or hated list: 255 was an unused place then, NO_PROFILE is today.
static ProfileID VROldListedProfile( UINT8 ubOld )
{
	return( ubOld == 255 ? NO_PROFILE : VROldProfileNumber( ubOld ) );
}

BOOLEAN VRLoadOldMercProfiles( CHAR8** ppBuffer )
{
	VRNoteOldBlock( "Merc profiles", ppBuffer );

	// characters the old game did not have start as in a new game, whatever was played before
	if ( !LoadMercProfiles() )
	{
		VRLoadFails( "the merc data of today (LoadMercProfiles)" );
		return( FALSE );
	}
	static_assert( sizeof( STRUCT_Records ) == 104, "a profile's records were 104 bytes" );

	for ( UINT32 cnt = 0; cnt < 255; ++cnt )
	{
		VROldMERCPROFILESTRUCT old;
		memset( &old, 0, sizeof( old ) );
		if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( VROldMERCPROFILESTRUCT ), "old MERCPROFILESTRUCT" ) )
			return( FALSE );

		int size = 0;
		if ( !LoadDataFromBuffer( &size, *ppBuffer, sizeof( int ), "old profile inventory size" ) || size < 0 || size > 1000 )
		{
			VRLoadFails( "a profile with an impossible inventory size" );
			return( FALSE );
		}
		std::vector<int> inv( size ), status( size ), number( size );
		for ( int x = 0; x < size; ++x )
		{
			LoadDataFromBuffer( &inv[ x ], *ppBuffer, sizeof( int ), "old profile item" );
			LoadDataFromBuffer( &status[ x ], *ppBuffer, sizeof( int ), "old profile item status" );
			LoadDataFromBuffer( &number[ x ], *ppBuffer, sizeof( int ), "old profile item number" );
		}
		STRUCT_Records records;
		LoadDataFromBuffer( &records, *ppBuffer, sizeof( records ), "old profile records" );
		UINT16 usBackground = 0;
		LoadDataFromBuffer( &usBackground, *ppBuffer, sizeof( usBackground ), "old profile background" );
		UINT8 ubSnitchExposedCooldown = 0;
		LoadDataFromBuffer( &ubSnitchExposedCooldown, *ppBuffer, sizeof( ubSnitchExposedCooldown ), "old profile snitch cooldown" );
		if ( gfBufferLoadFailed )
			return( FALSE );

		// an empty record: today's data stays, as 1.13's loader does it
		if ( old.bLifeMax <= 0 )
			continue;

		// The old record goes to its character's number today. Who the character is (name,
		// face, look, voice, background, pay, buddies) stays today's data; what happened to him
		// comes from the save (VROldSaveStructs.h lists the fields).
		const ProfileID target = VROldProfileNumber( cnt );
		if ( target >= NUM_PROFILES )
			continue;
		MERCPROFILESTRUCT& profile = gMercProfiles[ target ];
		VRCopyOldMERCPROFILESTRUCT( old, profile );

		if ( profile.Type == PROFILETYPE_IMP )
		{
			// An I.M.P. character the player made: who he is stands only in the save. A slot nobody
			// was made in has no name, and stays today's empty one.
			if ( old.zName[ 0 ] )
			{
				VRCopyOldMERCPROFILESTRUCTIdentity( old, profile );
				for ( size_t i = 0; i < VR_OLD_COUNT( old.bSkillTraits ); ++i )
					profile.bSkillTraits[ i ] = VROldSkillTrait( (UINT8)old.bSkillTraits[ i ] );
				for ( size_t i = 0; i < VR_OLD_COUNT( old.bBuddy ); ++i )
				{
					profile.bBuddy[ i ] = VROldListedProfile( old.bBuddy[ i ] );
					profile.bHated[ i ] = VROldListedProfile( old.bHated[ i ] );
				}
				profile.bLearnToLike = VROldListedProfile( old.bLearnToLike );
				profile.bLearnToHate = VROldListedProfile( old.bLearnToHate );
				profile.usBackground = usBackground;
			}
		}

		// Pay rises with experience, and drops to nothing for one who came along for free: the
		// save's, for A.I.M.'s and M.E.R.C.'s mercs and everybody who has joined. The others have
		// not named a price yet and ask today's. (Old Bubba, 101, was not M.E.R.C.'s merc.)
		if ( ( ( profile.Type == PROFILETYPE_AIM || profile.Type == PROFILETYPE_MERC ) && cnt != 101 ) || ( old.ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED ) )
		{
			profile.sSalary = old.sSalary;
			profile.uiWeeklySalary = old.uiWeeklySalary;
			profile.uiBiWeeklySalary = old.uiBiWeeklySalary;
			profile.sMedicalDepositAmount = old.sMedicalDepositAmount;
			profile.bMedicalDeposit = old.bMedicalDeposit;
		}

		// Dick remembers whom he is to marry: one byte then, both his spare bytes today (VRRoles.cpp)
		if ( target == VR_DICK )
		{
			const ProfileID spouse = VROldProfileNumber( (UINT8)old.bNPCData );
			profile.bNPCData = (INT8)(UINT8)( spouse & 0xFF );
			profile.bNPCData2 = (INT8)(UINT8)( spouse >> 8 );
		}

		// what he thinks of the others: by today's number of each
		for ( UINT32 j = 0; j < 255; ++j )
		{
			const ProfileID other = VROldProfileNumber( j );
			if ( other < NUMBER_OF_OPINIONS )
				profile.bMercOpinion[ other ] = old.bMercOpinion[ j ];
		}

		profile.inv = inv;
		profile.bInvStatus = status;
		profile.bInvNumber = number;
		profile.records = records;
		profile.ubSnitchExposedCooldown = ubSnitchExposedCooldown;
		profile.uiProfileChecksum = profile.GetChecksum();
	}

	return( TRUE );
}

// ---------------------------------------------------------------------------------------------
// Soldiers (layout-1, section 8). 254 slots then, each a flag byte and, for a soldier, his fixed
// part (1416 bytes), his inventory, his AI data (624), flags (88), time changes (44), time
// counters (40), the old drug system's data (192), statistics (43), pathing (92), his path and
// his keys.
//
// Only the player's team is kept: an old save opens on the strategic map, and everybody else in
// the sector it was made in is placed again from today's map when the sector is next entered
// (docs/old-saves.md, question 1). The others are read past.

// Ja2/SaveLoadGame.cpp
extern BOOLEAN LoadMercPathToSoldierStructBuffer( CHAR8** ppBuffer, UINT16 ubID );

static_assert( sizeof( STRUCT_Flags ) == 88, "a soldier's flags were 88 bytes" );
static_assert( sizeof( STRUCT_TimeChanges ) == 44, "a soldier's time changes were 44 bytes" );
static_assert( sizeof( STRUCT_TimeCounters ) == 40, "a soldier's time counters were 40 bytes" );
static_assert( sizeof( STRUCT_Pathing ) == 92, "a soldier's pathing was 92 bytes" );
static_assert( sizeof( KEY_ON_RING ) * NUM_KEYS_OLD == 128, "a soldier's keys were 128 bytes" );
#define VR_OLD_SOLDIER_DRUGS		192
#define VR_OLD_SOLDIER_STATISTICS	43
#define VR_OLD_SOLDIER_AIDATA		624

// An old assignment as today's (docs/old-saves.md, "The number maps"): 20 squads then, 40 now.
static INT8 VROldAssignment( INT8 bOld )
{
	if ( bOld < 0 || bOld < 20 )
		return( bOld );
	if ( bOld == 29 )			// training mobile militia: training militia in the same town
		return( TRAIN_TOWN );
	if ( bOld == 48 || bOld == 49 )	// managing a mine or an oil rig: 1.13's facility staff, which VRForemen counts as manager
		return( FACILITY_STAFF );
	if ( bOld < 48 )
		return( (INT8)( bOld + 20 ) );
	return( bOld );
}

// Animation states: 1.13 put new ones before the last two groups of the list.
static_assert( WALKING_WEAPON_RDY == 331 && WALKING_DUAL_RDY == 332 && START_AID_PRN == 336 && LONG_JUMP == 365,
			   "1.13's animation states moved again: see VROldAnimState" );
static UINT16 VROldAnimState( UINT16 usOld )
{
	if ( usOld == NO_PENDING_ANIMATION || usOld < 328 )
		return( usOld );
	if ( usOld < 330 )
		return( usOld + 3 );
	if ( usOld < 360 )
		return( usOld + 6 );
	return( STANDING );
}

// What of a soldier changed its meaning while its place stayed: some of his flags, his counters,
// his animation states, and the new fields for which "nothing" is not 0.
static void VRTranslateOldSoldierState( SOLDIERTYPE& soldier )
{
	// 0x80 was "has spent action points", today it is new trousers
	soldier.usSoldierFlagMask &= ~0x80;
	// only the snitch's two switches mean the same; the rest were notes about the turn being played
	soldier.usSoldierFlagMask2 &= ( SOLDIER_SNITCHING_OFF | SOLDIER_PREVENT_MISBEHAVIOUR_OFF );
	// old V:R's own counters (watching, suspicion, cover, focus) from place 2 on
	for ( INT32 i = SOLDIER_COUNTER_SPOTTER + 1; i < SOLDIER_COUNTER_MAX; ++i )
		soldier.usSkillCounter[ i ] = 0;

	soldier.usAnimState = VROldAnimState( soldier.usAnimState );
	soldier.usOldAniState = VROldAnimState( soldier.usOldAniState );
	soldier.usPendingAnimation = VROldAnimState( soldier.usPendingAnimation );
	soldier.usPendingAnimation2 = VROldAnimState( soldier.usPendingAnimation2 );

	soldier.usDragPersonID = NOBODY;
	soldier.usChatPartnerID = NOBODY;
	soldier.sDragCorpseID = -1;
	soldier.sDragGridNo = NOWHERE;
	soldier.sFocusGridNo = NOWHERE;
}

BOOLEAN VRLoadOldSoldiers( CHAR8** ppBuffer )
{
	VRNoteOldBlock( "Soldiers", ppBuffer );
	for ( UINT16 cnt = 0; cnt < TOTAL_SOLDIERS; ++cnt )
		TacticalRemoveSoldier( cnt );

	static SOLDIERTYPE soldier;		// large; one at a time
	for ( UINT32 cnt = 0; cnt < 254; ++cnt )
	{
		RenderProgressBar( 0, ( cnt * 100 ) / 253 );

		UINT8 ubActive = 0;
		if ( !LoadDataFromBuffer( &ubActive, *ppBuffer, 1, "old soldier active flag" ) )
			return( FALSE );
		if ( !ubActive )
			continue;

		static VROldSOLDIERTYPE old;
		memset( &old, 0, sizeof( old ) );
		if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( VROldSOLDIERTYPE ), "old SOLDIERTYPE" ) )
			return( FALSE );

		const BOOLEAN fKeep = ( old.bTeam == OUR_TEAM && VROldSoldierSlot( cnt ) != NOBODY );

		soldier.initialize();
		if ( fKeep )
		{
			VRCopyOldSOLDIERTYPE( old, soldier );
			soldier.bAssignment = VROldAssignment( old.bAssignment );
			soldier.bOldAssignment = VROldAssignment( old.bOldAssignment );
			soldier.ubCivilianGroup = VROldCivGroup( old.ubCivilianGroup );
			VRTranslateOldSoldierState( soldier );
		}

		// inventory
		int sizeInventory = 0;
		if ( !LoadDataFromBuffer( &sizeInventory, *ppBuffer, sizeof( int ), "old soldier inventory size" ) || sizeInventory < 0 || sizeInventory > 64 )
		{
			VRLoadFails( "a soldier with an impossible inventory size" );
			return( FALSE );
		}
		for ( int x = 0; x < sizeInventory; ++x )
		{
			OBJECTTYPE object;
			if ( !VRLoadOldObject( ppBuffer, &object, fKeep ) )
				return( FALSE );
			int newCount = 0, newCycleCount = 0;
			LoadDataFromBuffer( &newCount, *ppBuffer, sizeof( int ), "old soldier bNewItemCount" );
			LoadDataFromBuffer( &newCycleCount, *ppBuffer, sizeof( int ), "old soldier bNewItemCycleCount" );
			if ( fKeep && (unsigned int)x < soldier.inv.size() )
			{
				soldier.inv[ x ] = object;
				soldier.inv.bNewItemCount[ x ] = newCount;
				soldier.inv.bNewItemCycleCount[ x ] = newCycleCount;
			}
		}

		// AI data
		static VROldSTRUCT_AIData oldAI;
		static_assert( sizeof( VROldSTRUCT_AIData ) == VR_OLD_SOLDIER_AIDATA, "old STRUCT_AIData" );
		if ( !LoadDataFromBuffer( &oldAI, *ppBuffer, VR_OLD_SOLDIER_AIDATA, "old STRUCT_AIData" ) )
			return( FALSE );
		if ( fKeep )
			VRCopyOldSTRUCT_AIData( oldAI, soldier.aiData );

		// flags, time changes, time counters: unchanged
		LoadDataFromBuffer( &soldier.flags, *ppBuffer, sizeof( STRUCT_Flags ), "old STRUCT_Flags" );
		LoadDataFromBuffer( &soldier.timeChanges, *ppBuffer, sizeof( STRUCT_TimeChanges ), "old STRUCT_TimeChanges" );
		LoadDataFromBuffer( &soldier.timeCounters, *ppBuffer, sizeof( STRUCT_TimeCounters ), "old STRUCT_TimeCounters" );

		// the old drug system's data: 1.13 rewrote the drugs in 2015 and drops it too (the reintroduce list)
		UINT8 drugs[ VR_OLD_SOLDIER_DRUGS ];
		LoadDataFromBuffer( drugs, *ppBuffer, sizeof( drugs ), "old drugs" );
		memset( &soldier.newdrugs, 0, sizeof( soldier.newdrugs ) );

		// statistics: the old layout is today's up to its 43 bytes
		UINT8 stats[ VR_OLD_SOLDIER_STATISTICS ];
		LoadDataFromBuffer( stats, *ppBuffer, sizeof( stats ), "old STRUCT_Statistics" );
		static_assert( sizeof( STRUCT_Statistics ) >= VR_OLD_SOLDIER_STATISTICS, "a soldier's statistics" );
		if ( fKeep )
		{
			memcpy( &soldier.stats, stats, sizeof( stats ) );
			for ( size_t i = 0; i < VR_OLD_COUNT( soldier.stats.ubSkillTraits ); ++i )
				soldier.stats.ubSkillTraits[ i ] = VROldSkillTrait( soldier.stats.ubSkillTraits[ i ] );
		}

		LoadDataFromBuffer( &soldier.pathing, *ppBuffer, sizeof( STRUCT_Pathing ), "old STRUCT_Pathing" );
		if ( gfBufferLoadFailed )
			return( FALSE );

		SoldierID ubId = NOBODY;
		if ( fKeep )
		{
			soldier.uiMercChecksum = soldier.GetChecksum();

			SOLDIERCREATE_STRUCT CreateStruct;
			CreateStruct.bTeam = soldier.bTeam;
			CreateStruct.ubProfile = soldier.ubProfile;
			CreateStruct.fUseExistingSoldier = TRUE;
			CreateStruct.pExistingSoldier = &soldier;
			if ( !TacticalCreateSoldier( &CreateStruct, &ubId ) )
			{
				VRLoadFails( "a soldier could not be created (TacticalCreateSoldier)" );
				return( FALSE );
			}
			if ( !LoadMercPathToSoldierStructBuffer( ppBuffer, ubId ) )
				return( FALSE );
		}
		else
		{
			UINT32 uiNodes = 0;
			if ( !LoadDataFromBuffer( &uiNodes, *ppBuffer, sizeof( uiNodes ), "old path nodes" ) || uiNodes > 10000 )
			{
				VRLoadFails( "a soldier with an impossible path" );
				return( FALSE );
			}
			*ppBuffer += 20 * uiNodes;
		}

		// keys: 64 then
		UINT8 ubKeys = 0;
		if ( !LoadDataFromBuffer( &ubKeys, *ppBuffer, 1, "old soldier keys present" ) )
			return( FALSE );
		if ( ubKeys )
		{
			KEY_ON_RING keys[ NUM_KEYS_OLD ];
			if ( !LoadDataFromBuffer( keys, *ppBuffer, sizeof( keys ), "old keys" ) )
				return( FALSE );
			if ( fKeep && ubId != NOBODY && MercPtrs[ ubId ]->pKeyRing )
				memcpy( MercPtrs[ ubId ]->pKeyRing, keys, sizeof( keys ) );
		}
	}

	return( !gfBufferLoadFailed );
}
