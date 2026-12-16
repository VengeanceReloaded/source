#include "VRFacts.h"
#include "VRProfiles.h"
#include "VRStoryNumbers.h"
#include "Soldier Profile.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "Quests.h"
#include "Isometric Utils.h"
#include "LOS.h"
#include "opplist.h"

// Tactical/Interface Dialogue.cpp: who is talking to whom
extern SOLDIERTYPE* gpSrcSoldier;
extern SOLDIERTYPE* gpDestSoldier;

#define VR_NEAR_TILES	10
#define VR_IVAN			7	// 1.13's A.I.M. merc Ivan Dolvich; 1.13 has no name for his number
#define VR_IGOR			9	// and his nephew Igor
#define VR_BULL			21	// 1.13's A.I.M. mercs Bull and Buzz, Bubba's friends; 1.13 has no names for their numbers
#define VR_BUZZ			23
#define VR_ANY_BUDDY	(-1)

// The one who started the conversation is this character, or has him within ten
// tiles, on his feet and in sight. In sight: on the talker's list of sighted
// opponents if the two are on different teams, as in the old executable; a clear
// line of sight if they are on the same team, whose members are never on that list.
BOOLEAN VRTalkerIsOrHasNear( ProfileID profile )
{
	if ( !gpSrcSoldier )
		return( FALSE );
	if ( gpSrcSoldier->ubProfile == profile )
		return( TRUE );

	SOLDIERTYPE* pOther = FindSoldierByProfileID( profile, FALSE );
	if ( !pOther || pOther == gpSrcSoldier || pOther->stats.bLife < OKLIFE )
		return( FALSE );
	if ( PythSpacesAway( gpSrcSoldier->sGridNo, pOther->sGridNo ) > VR_NEAR_TILES )
		return( FALSE );

	if ( pOther->bTeam == gpSrcSoldier->bTeam )
		return( SoldierToSoldierLineOfSightTest( gpSrcSoldier, pOther, TRUE ) != 0 );

	return( gpSrcSoldier->aiData.bOppList[ pOther->ubID ] == SEEN_CURRENTLY );
}

// Of the two in the conversation, the player's one is on the other's list of buddies.
static BOOLEAN TalkerIsABuddy( void )
{
	if ( !gpSrcSoldier || !gpDestSoldier || gpSrcSoldier->ubProfile == NO_PROFILE || gpDestSoldier->ubProfile == NO_PROFILE )
		return( FALSE );

	if ( gpSrcSoldier->bTeam == gbPlayerNum )
		return( WhichBuddy( gpDestSoldier->ubProfile, gpSrcSoldier->ubProfile ) != -1 );
	if ( gpDestSoldier->bTeam == gbPlayerNum )
		return( WhichBuddy( gpSrcSoldier->ubProfile, gpDestSoldier->ubProfile ) != -1 );

	return( FALSE );
}

// A merc who is on the character's list of buddies stands within ten tiles of him:
// any of them, or the one at that place of the list.
static BOOLEAN BuddyNear( ProfileID profile, INT8 bPlaceOnList )
{
	SOLDIERTYPE* pCharacter = FindSoldierByProfileID( profile, FALSE );

	if ( !pCharacter )
		return( FALSE );

	for ( UINT32 uiLoop = 0; uiLoop < guiNumMercSlots; ++uiLoop )
	{
		SOLDIERTYPE* pSoldier = MercSlots[ uiLoop ];

		if ( !pSoldier || pSoldier->bTeam != gbPlayerNum || pSoldier->stats.bLife < OKLIFE || pSoldier->ubProfile == NO_PROFILE )
			continue;

		INT8 bPlace = WhichBuddy( profile, pSoldier->ubProfile );
		if ( bPlace == -1 || ( bPlaceOnList != VR_ANY_BUDDY && bPlace != bPlaceOnList ) )
			continue;

		if ( PythSpacesAway( pCharacter->sGridNo, pSoldier->sGridNo ) <= VR_NEAR_TILES )
			return( TRUE );
	}

	return( FALSE );
}

void VRFactsUpdateComputedFact( UINT16 usFact, ProfileID ubProfileID )
{
	switch ( usFact )
	{
		case VR_FACT_IVAN_SPEAKING_OR_NEARBY:
			gubFact[ usFact ] = VRTalkerIsOrHasNear( VR_IVAN );
			break;

		case VR_FACT_IGGY_SPEAKING_OR_NEARBY:
			gubFact[ usFact ] = VRTalkerIsOrHasNear( VR_IGGY );
			break;

		case VR_FACT_IGOR_OR_ILYA_SPEAKING_OR_NEARBY:
			gubFact[ usFact ] = ( VRTalkerIsOrHasNear( VR_IGOR ) || VRTalkerIsOrHasNear( VR_ILYA ) );
			break;

		case VR_FACT_A_DOLVICH_SPEAKING_OR_NEARBY:
			gubFact[ usFact ] = ( VRTalkerIsOrHasNear( VR_IVAN ) || VRTalkerIsOrHasNear( VR_IGOR ) || VRTalkerIsOrHasNear( VR_ILYA ) );
			break;

		case VR_FACT_BULL_SPEAKING_OR_NEARBY:
			gubFact[ usFact ] = VRTalkerIsOrHasNear( VR_BULL );
			break;

		case VR_FACT_BULL_OR_BUZZ_SPEAKING_OR_NEARBY:
			gubFact[ usFact ] = ( VRTalkerIsOrHasNear( VR_BULL ) || VRTalkerIsOrHasNear( VR_BUZZ ) );
			break;

		case VR_FACT_BUDDY_SPEAKING:
			gubFact[ usFact ] = TalkerIsABuddy();
			break;

		case VR_FACT_BUDDY_SPEAKING_OR_NEARBY:
			gubFact[ usFact ] = ( TalkerIsABuddy() && BuddyNear( ubProfileID, VR_ANY_BUDDY ) );
			break;

		case VR_FACT_FIRST_BUDDY_SPEAKING_OR_NEARBY:
			gubFact[ usFact ] = ( TalkerIsABuddy() && BuddyNear( ubProfileID, 0 ) );
			break;

		case VR_FACT_SECOND_BUDDY_SPEAKING_OR_NEARBY:
			gubFact[ usFact ] = ( TalkerIsABuddy() && BuddyNear( ubProfileID, 1 ) );
			break;

		case VR_FACT_GORDON_DEAD:
			gubFact[ usFact ] = ( gMercProfiles[ VR_GORDON ].bMercStatus == MERC_IS_DEAD );
			break;
	}
}
