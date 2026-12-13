#include "VRPortedTest.h"
#include "VRKeepsOn.h"
#include "Soldier Profile.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "Item Types.h"
#include "Items.h"
#include <string>
#include <vector>
#include <sstream>
#include <stdlib.h>
#include <string.h>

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

// keepson <profile> [<slot> <replacement item>]: the table's row, and whether the soldier with that profile in
// the sector refuses to have the item in the slot taken off (replacement 0) or swapped
static void KeepsOn( const std::vector<std::string>& words, VRPortedLog Log )
{
	const int iProfile = Number( words, 1, -1 );
	if ( iProfile < 0 || iProfile >= NUM_PROFILES )
	{
		Log( "PORTED keepson: no such profile" );
		return;
	}

	char szRow[ 256 ];
	VRKeepsOnDescribe( (UINT32)iProfile, szRow, sizeof( szRow ) );
	Log( "PORTED keepson %d: %s", iProfile, szRow );

	if ( words.size() < 4 )
		return;

	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)iProfile, FALSE );

	// keepson <profile> put <slot> <item>: for the test, the item is created in the slot
	if ( words[2] == "put" )
	{
		const int iPutSlot = Number( words, 3, -1 );
		const int iItem = Number( words, 4 );
		if ( pSoldier && iPutSlot >= 0 && iPutSlot < NUM_INV_SLOTS && iItem > 0 && iItem < MAXITEMS )
		{
			CreateItem( (UINT16)iItem, 100, &pSoldier->inv[ iPutSlot ] );
			Log( "PORTED keepson %d: put %d into slot %d", iProfile, iItem, iPutSlot );
		}
		else
			Log( "PORTED keepson %d: cannot put", iProfile );
		return;
	}
	const int iSlot = Number( words, 2 );
	const int iReplace = Number( words, 3 );
	if ( !pSoldier || iSlot < 0 || iSlot >= NUM_INV_SLOTS )
	{
		Log( "PORTED keepson %d slot %d: no soldier or no such slot", iProfile, iSlot );
		return;
	}

	Log( "PORTED keepson %d slot %d holds %d, replaced by %d: refuses=%d", iProfile, iSlot, (int)pSoldier->inv[ iSlot ].usItem, iReplace,
		 (int)VRKeepsOnRefuses( pSoldier, (UINT32)iSlot, (UINT16)iReplace ) );
}

// profilestats <profile>: the eleven stats with their change on the team and subpoints, and the salary
static void ProfileStats( const std::vector<std::string>& words, VRPortedLog Log )
{
	const int iProfile = Number( words, 1, -1 );
	if ( iProfile < 0 || iProfile >= NUM_PROFILES )
	{
		Log( "PORTED profilestats: no such profile" );
		return;
	}
	const MERCPROFILESTRUCT& p = gMercProfiles[ iProfile ];
	Log( "PORTED profilestats %d %ls: life %d/%d/%d agi %d/%d/%d dex %d/%d/%d str %d/%d/%d wis %d/%d/%d lvl %d/%d/%d", iProfile, p.zNickname,
		 p.bLife, p.bLifeDelta, p.sLifeGain, p.bAgility, p.bAgilityDelta, p.sAgilityGain, p.bDexterity, p.bDexterityDelta, p.sDexterityGain,
		 p.bStrength, p.bStrengthDelta, p.sStrengthGain, p.bWisdom, p.bWisdomDelta, p.sWisdomGain, p.bExpLevel, p.bExpLevelDelta, p.sExpLevelGain );
	Log( "PORTED profilestats %d: ldr %d/%d/%d mrk %d/%d/%d mech %d/%d/%d med %d/%d/%d expl %d/%d/%d; salary %d weekly %d biweekly %d", iProfile,
		 p.bLeadership, p.bLeadershipDelta, p.sLeadershipGain, p.bMarksmanship, p.bMarksmanshipDelta, p.sMarksmanshipGain,
		 p.bMechanical, p.bMechanicDelta, p.sMechanicGain, p.bMedical, p.bMedicalDelta, p.sMedicalGain, p.bExplosive, p.bExplosivesDelta, p.sExplosivesGain,
		 (int)p.sSalary, (int)p.uiWeeklySalary, (int)p.uiBiWeeklySalary );
}

// grow <profile> <points> <subpoints> [<salary>]: for a test, as if the merc had gained that many points of every
// stat on the team, with subpoints towards the next, and earned that salary; the soldier gets the stats too
static void Grow( const std::vector<std::string>& words, VRPortedLog Log )
{
	const int iProfile = Number( words, 1, -1 );
	const int iPoints = Number( words, 2 );
	const int iSub = Number( words, 3 );
	if ( iProfile < 0 || iProfile >= NUM_PROFILES )
	{
		Log( "PORTED grow: no such profile" );
		return;
	}
	MERCPROFILESTRUCT& p = gMercProfiles[ iProfile ];
#define VR_GROW( stat, delta, gain )	p.stat = (INT8)( p.stat + iPoints ); p.delta = (INT8)( p.delta + iPoints ); p.gain = (INT16)iSub;
	VR_GROW( bLife, bLifeDelta, sLifeGain ) VR_GROW( bAgility, bAgilityDelta, sAgilityGain ) VR_GROW( bDexterity, bDexterityDelta, sDexterityGain )
	VR_GROW( bStrength, bStrengthDelta, sStrengthGain ) VR_GROW( bWisdom, bWisdomDelta, sWisdomGain ) VR_GROW( bExpLevel, bExpLevelDelta, sExpLevelGain )
	VR_GROW( bLeadership, bLeadershipDelta, sLeadershipGain ) VR_GROW( bMarksmanship, bMarksmanshipDelta, sMarksmanshipGain )
	VR_GROW( bMechanical, bMechanicDelta, sMechanicGain ) VR_GROW( bMedical, bMedicalDelta, sMedicalGain ) VR_GROW( bExplosive, bExplosivesDelta, sExplosivesGain )
#undef VR_GROW
	if ( words.size() > 4 )
		p.sSalary = (INT16)Number( words, 4 );

	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)iProfile, FALSE );
	if ( pSoldier )
	{
		pSoldier->stats.bLifeMax = p.bLife; pSoldier->stats.bAgility = p.bAgility; pSoldier->stats.bDexterity = p.bDexterity;
		pSoldier->stats.bStrength = p.bStrength; pSoldier->stats.bWisdom = p.bWisdom; pSoldier->stats.bExpLevel = p.bExpLevel;
		pSoldier->stats.bLeadership = p.bLeadership; pSoldier->stats.bMarksmanship = p.bMarksmanship; pSoldier->stats.bMechanical = p.bMechanical;
		pSoldier->stats.bMedical = p.bMedical; pSoldier->stats.bExplosive = p.bExplosive;
	}
	Log( "PORTED grow %d: %d points and %d subpoints on every stat", iProfile, iPoints, iSub );
}

// soldierstats <profile>: the soldier's own stats
static void SoldierStats( const std::vector<std::string>& words, VRPortedLog Log )
{
	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( (ProfileID)Number( words, 1, -1 ), FALSE );
	if ( !pSoldier )
	{
		Log( "PORTED soldierstats: no such soldier" );
		return;
	}
	Log( "PORTED soldierstats %d: agi %d dex %d str %d wis %d lvl %d ldr %d mrk %d mech %d med %d expl %d", (int)pSoldier->ubProfile,
		 pSoldier->stats.bAgility, pSoldier->stats.bDexterity, pSoldier->stats.bStrength, pSoldier->stats.bWisdom, pSoldier->stats.bExpLevel,
		 pSoldier->stats.bLeadership, pSoldier->stats.bMarksmanship, pSoldier->stats.bMechanical, pSoldier->stats.bMedical, pSoldier->stats.bExplosive );
}

void VRPortedTest( const char* szLine, VRPortedLog Log )
{
	const std::vector<std::string> words = Words( szLine );
	if ( words.empty() )
	{
		Log( "PORTED: nothing to do" );
		return;
	}

	if ( words[0] == "keepson" )
		KeepsOn( words, Log );
	else if ( words[0] == "profilestats" )
		ProfileStats( words, Log );
	else if ( words[0] == "grow" )
		Grow( words, Log );
	else if ( words[0] == "soldierstats" )
		SoldierStats( words, Log );
	else
		Log( "PORTED: unknown word %s", words[0].c_str() );
}
