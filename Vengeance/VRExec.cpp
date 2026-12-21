#include "VRExec.h"
#include "VRProfiles.h"
#include "VRStoryNumbers.h"
#include "Soldier Profile.h"
#include "Soldier Control.h"
#include "Quests.h"
#include "Drugs And Alcohol.h"
#include "random.h"
#include "Interface.h"
#include "Item Types.h"
#include "Items.h"
#include "Faces.h"
#include "Player Command.h"
#include <algorithm>
#include <vector>

// as for Larry
#define EXEC_FALLS_OFF_WAGON	LARRY_FALLS_OFF_WAGON
#define EXEC_AS_FAR_GONE_AS_IT_GETS	24

BOOLEAN VRIsRelapser( ProfileID profile )
{
	return( profile == VR_EXEC || profile == VR_EXEC_DRUNK );
}

ProfileID VRMercSwapPartner( ProfileID profile )
{
	if ( profile == VR_EXEC )
		return( VR_EXEC_DRUNK );
	if ( profile == VR_EXEC_DRUNK )
		return( VR_EXEC );

	return( NO_PROFILE );
}

ProfileID VRActiveHalf( ProfileID profile )
{
	if ( profile == VR_EXEC && CheckFact( VR_FACT_EXEC_CHANGED, 0 ) )
		return( VR_EXEC_DRUNK );
	if ( profile == VR_EXEC_DRUNK && !CheckFact( VR_FACT_EXEC_CHANGED, 0 ) )
		return( VR_EXEC );

	return( profile );
}

void VRProfileSwapped( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->ubProfile == VR_EXEC_DRUNK )
		SetFactTrue( VR_FACT_EXEC_CHANGED );
	else if ( pSoldier->ubProfile == VR_EXEC )
		SetFactFalse( VR_FACT_EXEC_CHANGED );
}

// Kept in the sober profile, whichever he has now.
static void ExecTookMore( UINT16 usUpTo )
{
	INT8& bFarGone = gMercProfiles[ VR_EXEC ].bNPCData;

	bFarGone += (INT8)Random( usUpTo );
	bFarGone = __min( bFarGone, EXEC_AS_FAR_GONE_AS_IT_GETS );
	bFarGone = __max( bFarGone, EXEC_FALLS_OFF_WAGON );
}

static void ExecFallsOffTheWagon( SOLDIERTYPE* pSoldier )
{
	SwapToProfile( pSoldier, VR_EXEC_DRUNK );
	gMercProfiles[ VR_EXEC ].bNPCData = EXEC_FALLS_OFF_WAGON;
}

// An item or a kind of drug his background lists; if it names nothing, anything will do.
static BOOLEAN IsHisDrug( SOLDIERTYPE* pSoldier, UINT16 usItem )
{
	const std::vector<INT16>& items = pSoldier->GetBackgroundValueVector( BackgroundVectorTypes::BG_DRUGUSE_ITEMS );
	const std::vector<INT16>& kinds = pSoldier->GetBackgroundValueVector( BackgroundVectorTypes::BG_DRUGUSE_TYPES );

	if ( items.empty() && kinds.empty() )
		return( TRUE );
	if ( std::find( items.begin(), items.end(), (INT16)usItem ) != items.end() )
		return( TRUE );

	return( std::find( kinds.begin(), kinds.end(), (INT16)Item[ usItem ].drugtype ) != kinds.end() );
}

void VRRelapserTookDrugs( SOLDIERTYPE* pSoldier, UINT16 usItem )
{
	if ( !VRIsRelapser( pSoldier->ubProfile ) || !IsHisDrug( pSoldier, usItem ) )
		return;

	if ( pSoldier->ubProfile == VR_EXEC )
		ExecFallsOffTheWagon( pSoldier );
	else if ( pSoldier->ubProfile == VR_EXEC_DRUNK )
		ExecTookMore( 5 );
}

void VRRelapserHourly( SOLDIERTYPE* pSoldier, BOOLEAN fTookDrugs, UINT16 usTemptation )
{
	if ( !VRIsRelapser( pSoldier->ubProfile ) )
		return;

	if ( fTookDrugs )
	{
		if ( pSoldier->ubProfile == VR_EXEC )
			ExecFallsOffTheWagon( pSoldier );
		else
			ExecTookMore( usTemptation );
	}
	else if ( pSoldier->ubProfile == VR_EXEC_DRUNK )
	{
		// nothing to be had this hour: a little closer to sober
		gMercProfiles[ VR_EXEC ].bNPCData -= (INT8)Random( 2 );
		if ( gMercProfiles[ VR_EXEC ].bNPCData <= 0 )
			SwapToProfile( pSoldier, VR_EXEC );
	}
}

void VRExecLeavesTeam( SOLDIERTYPE* pSoldier )
{
	if ( pSoldier->ubProfile == VR_EXEC_DRUNK )
		SwapToProfile( pSoldier, VR_EXEC );
}

// --- the swap of his two profiles ---

// Copy of 1.13's SwapToProfile, except: each profile keeps its base stats and takes the growth of all
// eleven, the salary goes along, and the soldier's stats are the profile's (1.13 adds the delta twice).
SOLDIERTYPE* VRSwapToProfile( SOLDIERTYPE * pSoldier, ProfileID ubDestProfile )
{
	MERCPROFILESTRUCT* pNewProfile;
	ProfileID ubSrcProfile = pSoldier->ubProfile;

	pNewProfile = &gMercProfiles[ ubDestProfile ];
	pNewProfile->ubMiscFlags2 = gMercProfiles[ ubSrcProfile ].ubMiscFlags2;
	pNewProfile->ubMiscFlags = gMercProfiles[ ubSrcProfile ].ubMiscFlags;
	pNewProfile->sSectorX = gMercProfiles[ ubSrcProfile ].sSectorX;
	pNewProfile->sSectorY = gMercProfiles[ ubSrcProfile ].sSectorY;
	pNewProfile->uiDayBecomesAvailable = gMercProfiles[ ubSrcProfile ].uiDayBecomesAvailable;
	pNewProfile->records.usKillsElites = gMercProfiles[ ubSrcProfile ].records.usKillsElites;
	pNewProfile->records.usKillsRegulars = gMercProfiles[ ubSrcProfile ].records.usKillsRegulars;
	pNewProfile->records.usKillsAdmins = gMercProfiles[ ubSrcProfile ].records.usKillsAdmins;
	pNewProfile->records.usKillsCreatures = gMercProfiles[ ubSrcProfile ].records.usKillsCreatures;
	pNewProfile->records.usKillsZombies = gMercProfiles[ ubSrcProfile ].records.usKillsZombies;
	pNewProfile->records.usKillsTanks = gMercProfiles[ ubSrcProfile ].records.usKillsTanks;
	pNewProfile->records.usKillsOthers = gMercProfiles[ ubSrcProfile ].records.usKillsOthers;
	pNewProfile->records.usAssistsMercs = gMercProfiles[ ubSrcProfile ].records.usAssistsMercs;
	pNewProfile->records.usAssistsMilitia = gMercProfiles[ ubSrcProfile ].records.usAssistsMilitia;
	pNewProfile->records.usAssistsOthers = gMercProfiles[ ubSrcProfile ].records.usAssistsOthers;
	pNewProfile->records.usShotsFired = gMercProfiles[ ubSrcProfile ].records.usShotsFired;
	pNewProfile->records.usMissilesLaunched = gMercProfiles[ ubSrcProfile ].records.usMissilesLaunched;
	pNewProfile->records.usGrenadesThrown = gMercProfiles[ ubSrcProfile ].records.usGrenadesThrown;
	pNewProfile->records.usKnivesThrown = gMercProfiles[ ubSrcProfile ].records.usKnivesThrown;
	pNewProfile->records.usBladeAttacks = gMercProfiles[ ubSrcProfile ].records.usBladeAttacks;
	pNewProfile->records.usHtHAttacks = gMercProfiles[ ubSrcProfile ].records.usHtHAttacks;
	pNewProfile->records.usShotsHit = gMercProfiles[ ubSrcProfile ].records.usShotsHit;
	pNewProfile->records.usBattlesTactical = gMercProfiles[ ubSrcProfile ].records.usBattlesTactical;
	pNewProfile->records.usBattlesAutoresolve = gMercProfiles[ ubSrcProfile ].records.usBattlesAutoresolve;
	pNewProfile->records.usBattlesRetreated = gMercProfiles[ ubSrcProfile ].records.usBattlesRetreated;
	pNewProfile->records.usAmbushesExperienced = gMercProfiles[ ubSrcProfile ].records.usAmbushesExperienced;
	pNewProfile->records.usLargestBattleFought = gMercProfiles[ ubSrcProfile ].records.usLargestBattleFought;
	pNewProfile->records.usTimesWoundedShot = gMercProfiles[ ubSrcProfile ].records.usTimesWoundedShot;
	pNewProfile->records.usTimesWoundedStabbed = gMercProfiles[ ubSrcProfile ].records.usTimesWoundedStabbed;
	pNewProfile->records.usTimesWoundedPunched = gMercProfiles[ ubSrcProfile ].records.usTimesWoundedPunched;
	pNewProfile->records.usTimesWoundedBlasted = gMercProfiles[ ubSrcProfile ].records.usTimesWoundedBlasted;
	pNewProfile->records.usTimesStatDamaged = gMercProfiles[ ubSrcProfile ].records.usTimesStatDamaged;
	pNewProfile->records.usFacilityAccidents = gMercProfiles[ ubSrcProfile ].records.usFacilityAccidents;
	pNewProfile->records.usLocksPicked = gMercProfiles[ ubSrcProfile ].records.usLocksPicked;
	pNewProfile->records.usLocksBreached = gMercProfiles[ ubSrcProfile ].records.usLocksBreached;
	pNewProfile->records.usTrapsRemoved = gMercProfiles[ ubSrcProfile ].records.usTrapsRemoved;
	pNewProfile->records.usExpDetonated = gMercProfiles[ ubSrcProfile ].records.usExpDetonated;
	pNewProfile->records.usItemsRepaired = gMercProfiles[ ubSrcProfile ].records.usItemsRepaired;
	pNewProfile->records.usItemsCombined = gMercProfiles[ ubSrcProfile ].records.usItemsCombined;
	pNewProfile->records.usItemsStolen = gMercProfiles[ ubSrcProfile ].records.usItemsStolen;
	pNewProfile->records.usMercsBandaged = gMercProfiles[ ubSrcProfile ].records.usMercsBandaged;
	pNewProfile->records.usSurgeriesMade = gMercProfiles[ ubSrcProfile ].records.usSurgeriesMade;
	pNewProfile->records.usNPCsDiscovered = gMercProfiles[ ubSrcProfile ].records.usNPCsDiscovered;
	pNewProfile->records.usSectorsDiscovered = gMercProfiles[ ubSrcProfile ].records.usSectorsDiscovered;
	pNewProfile->records.usMilitiaTrained = gMercProfiles[ ubSrcProfile ].records.usMilitiaTrained;
	pNewProfile->records.ubQuestsHandled = gMercProfiles[ ubSrcProfile ].records.ubQuestsHandled;
	pNewProfile->records.usInterrogations = gMercProfiles[ubSrcProfile].records.usInterrogations;
	pNewProfile->records.usDamageTaken = gMercProfiles[ubSrcProfile].records.usDamageTaken;
	pNewProfile->records.usDamageDealt = gMercProfiles[ubSrcProfile].records.usDamageDealt;
	pNewProfile->records.usTimesInfected = gMercProfiles[ubSrcProfile].records.usTimesInfected;
	pNewProfile->records.usPointsHealed = gMercProfiles[ubSrcProfile].records.usPointsHealed;

	pNewProfile->usTotalDaysServed = gMercProfiles[ ubSrcProfile ].usTotalDaysServed;
	pNewProfile->bResigned = gMercProfiles[ ubSrcProfile ].bResigned;
	pNewProfile->bActive = gMercProfiles[ ubSrcProfile ].bActive;
	pNewProfile->fUseProfileInsertionInfo = gMercProfiles[ ubSrcProfile ].fUseProfileInsertionInfo;
	pNewProfile->sGridNo = gMercProfiles[ ubSrcProfile ].sGridNo;
	pNewProfile->ubQuoteActionID = gMercProfiles[ ubSrcProfile ].ubQuoteActionID;
	pNewProfile->ubLastQuoteSaid = gMercProfiles[ ubSrcProfile ].ubLastQuoteSaid;
	pNewProfile->ubStrategicInsertionCode = gMercProfiles[ ubSrcProfile ].ubStrategicInsertionCode;
	pNewProfile->bMercStatus = gMercProfiles[ ubSrcProfile ].bMercStatus;
	pNewProfile->bSectorZ = gMercProfiles[ ubSrcProfile ].bSectorZ;
	pNewProfile->usStrategicInsertionData = gMercProfiles[ ubSrcProfile ].usStrategicInsertionData;
	pNewProfile->sTrueSalary = gMercProfiles[ ubSrcProfile ].sTrueSalary;

	// V:R's: the salary goes with him
	pNewProfile->sSalary = gMercProfiles[ ubSrcProfile ].sSalary;
	pNewProfile->uiWeeklySalary = gMercProfiles[ ubSrcProfile ].uiWeeklySalary;
	pNewProfile->uiBiWeeklySalary = gMercProfiles[ ubSrcProfile ].uiBiWeeklySalary;

	// permanent, must not carry over
	BOOLEAN goodguy = ( (gMercProfiles[ubDestProfile].ubMiscFlags3) & PROFILE_MISC_FLAG3_GOODGUY ) ? TRUE : FALSE;

	pNewProfile->ubMiscFlags3 = gMercProfiles[ ubSrcProfile ].ubMiscFlags3;

	pNewProfile->ubMiscFlags3 &= ~PROFILE_MISC_FLAG3_GOODGUY;
	if ( goodguy )
		pNewProfile->ubMiscFlags3 |= PROFILE_MISC_FLAG3_GOODGUY;

	pNewProfile->ubDaysOfMoraleHangover = gMercProfiles[ ubSrcProfile ].ubDaysOfMoraleHangover;
	pNewProfile->ubNumTimesDrugUseInLifetime = gMercProfiles[ ubSrcProfile ].ubNumTimesDrugUseInLifetime;
	pNewProfile->uiPrecedentQuoteSaid = gMercProfiles[ ubSrcProfile ].uiPrecedentQuoteSaid;
	pNewProfile->sPreCombatGridNo = gMercProfiles[ ubSrcProfile ].sPreCombatGridNo;
	pNewProfile->ubSnitchExposedCooldown = gMercProfiles[ubSrcProfile].ubSnitchExposedCooldown;

	// V:R's: each profile keeps its base and takes the other's growth (delta and subpoints). A profile's stat is
	// the current value, its delta the change on the team. 1.13 copies six attributes and no skills.
	{
		MERCPROFILESTRUCT& dest = *pNewProfile;
		const MERCPROFILESTRUCT& from = gMercProfiles[ ubSrcProfile ];
#define VR_TAKE_GROWTH( stat, delta, gain, lowest )	\
		dest.stat = (INT8)min( 100, max( lowest, dest.stat - dest.delta + from.delta ) );	\
		dest.delta = from.delta;	\
		dest.gain = from.gain;
		VR_TAKE_GROWTH( bLife, bLifeDelta, sLifeGain, 1 )
		VR_TAKE_GROWTH( bAgility, bAgilityDelta, sAgilityGain, 1 )
		VR_TAKE_GROWTH( bDexterity, bDexterityDelta, sDexterityGain, 1 )
		VR_TAKE_GROWTH( bStrength, bStrengthDelta, sStrengthGain, 1 )
		VR_TAKE_GROWTH( bWisdom, bWisdomDelta, sWisdomGain, 1 )
		VR_TAKE_GROWTH( bExpLevel, bExpLevelDelta, sExpLevelGain, 1 )
		VR_TAKE_GROWTH( bLeadership, bLeadershipDelta, sLeadershipGain, 0 )
		VR_TAKE_GROWTH( bMarksmanship, bMarksmanshipDelta, sMarksmanshipGain, 0 )
		VR_TAKE_GROWTH( bMechanical, bMechanicDelta, sMechanicGain, 0 )
		VR_TAKE_GROWTH( bMedical, bMedicalDelta, sMedicalGain, 0 )
		VR_TAKE_GROWTH( bExplosive, bExplosivesDelta, sExplosivesGain, 0 )
#undef VR_TAKE_GROWTH
	}


	pNewProfile->bInvStatus = gMercProfiles[ ubSrcProfile ].bInvStatus;
	pNewProfile->bInvNumber = gMercProfiles[ ubSrcProfile ].bInvNumber;
	pNewProfile->inv = gMercProfiles[ ubSrcProfile ].inv;
	memcpy( pNewProfile->bMercTownReputation , gMercProfiles[ ubSrcProfile ].bMercTownReputation , sizeof( UINT8 ) * 20 );

	DeleteSoldierFace( pSoldier );

	pSoldier->ubProfile = ubDestProfile;

	pSoldier->iFaceIndex = InitSoldierFace( pSoldier );

	ReplaceSoldierProfileInPlayerGroup( pSoldier->ubGroupID, ubSrcProfile, ubDestProfile );

	pSoldier->stats.bStrength =			pNewProfile->bStrength;
	pSoldier->stats.bDexterity =		pNewProfile->bDexterity;
	pSoldier->stats.bAgility =			pNewProfile->bAgility;
	pSoldier->stats.bWisdom =			pNewProfile->bWisdom;
	pSoldier->stats.bExpLevel =			pNewProfile->bExpLevel;
	pSoldier->stats.bLeadership =		pNewProfile->bLeadership;

	pSoldier->stats.bMarksmanship =		pNewProfile->bMarksmanship;
	pSoldier->stats.bMechanical =		pNewProfile->bMechanical;
	pSoldier->stats.bMedical =			pNewProfile->bMedical;
	pSoldier->stats.bExplosive =		pNewProfile->bExplosive;
	
	VRProfileSwapped( pSoldier );

	// The hire status lives on the new profile. Clear the old one, or a dismissal or death, written only to the
	// current profile, leaves it "on assignment" forever.
	gMercProfiles[ ubSrcProfile ].bMercStatus			= MERC_OK;
	gMercProfiles[ ubSrcProfile ].uiDayBecomesAvailable	= 0;

	DirtyMercPanelInterface( pSoldier, DIRTYLEVEL2 );

	return( pSoldier );
}
