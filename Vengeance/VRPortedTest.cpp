#include "VRPortedTest.h"
#include "VRKeepsOn.h"
#include "VRItems.h"
#include "Weapons.h"
#include "FileMan.h"
#include "VRStartCamo.h"
#include "VRSandbags.h"
#include "VRMissing.h"
#include "email.h"
#include "Game Clock.h"
#include "VRInterface.h"
#include "Font Control.h"
#include "Text.h"
#include "Interface Items.h"
#include "Soldier Profile.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "Item Types.h"
#include "Items.h"
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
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

// itemdesc <width> <lines> [gun|other]: every item whose description needs more lines than that in the description font
// at that width (the 30 longest named), as the game's own wrapping counts them
static void ItemDesc( const std::vector<std::string>& words, VRPortedLog Log )
{
	const int iWidth = Number( words, 1, 210 );
	const int iLines = Number( words, 2, 5 );
	const std::string kind = words.size() > 3 ? words[3] : "";

	struct Long { UINT16 usItem; UINT16 usLines; };
	std::vector<Long> longs;
	INT32 iChecked = 0;
	for ( UINT32 uiItem = 1; uiItem < MAXITEMS; ++uiItem )
	{
		if ( Item[ uiItem ].usItemClass == 0 )
			continue;
		const BOOLEAN fGun = ( Item[ uiItem ].usItemClass & IC_GUN ) ? TRUE : FALSE;
		if ( ( kind == "gun" && !fGun ) || ( kind == "other" && fGun ) )
			continue;

		CHAR16 szName[ SIZE_ITEM_NAME ] = { 0 };
		CHAR16 szDesc[ SIZE_ITEM_INFO ] = { 0 };
		if ( !LoadItemInfo( (UINT16)uiItem, szName, szDesc ) || szDesc[0] == 0 )
			continue;
		++iChecked;
		const UINT16 usLines = VRWrappedLineCount( (UINT16)iWidth, ITEMDESC_FONT, szDesc );
		if ( usLines > iLines )
			longs.push_back( { (UINT16)uiItem, usLines } );
	}
	std::sort( longs.begin(), longs.end(), []( const Long& a, const Long& b ) { return a.usLines > b.usLines; } );
	Log( "PORTED itemdesc width %d, %d lines, %s: %d descriptions checked, %d longer", iWidth, iLines, kind.empty() ? "all" : kind.c_str(), iChecked, (int)longs.size() );
	for ( size_t i = 0; i < longs.size() && i < 30; ++i )
		Log( "  %d %ls: %d lines", (int)longs[ i ].usItem, Item[ longs[ i ].usItem ].szItemName, (int)longs[ i ].usLines );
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
	else if ( words[0] == "itemdesc" )
		ItemDesc( words, Log );
	else if ( words[0] == "deathmail" )	// deathmail <profile>: A.I.M.'s email about his death on another job, sent as HandleUnhiredMercDeaths sends it
	{
		const int iProfile = Number( words, 1, -1 );
		const INT32 iCauseAndPlace = VRCauseAndPlace( TRUE );
		if ( iProfile >= 0 && iProfile < NUM_PROFILES )
			AddEmailWithSpecialData( MERC_DIED_ON_OTHER_ASSIGNMENT, MERC_DIED_ON_OTHER_ASSIGNMENT_LENGTH, AIM_SITE, GetWorldTotalMin(), iCauseAndPlace, iProfile, TYPE_EMAIL_EMAIL_EDT, TYPE_E_NONE, XML_AIM_NOTICE_OF_DEATH );
		Log( "PORTED deathmail %d: cause and place %d", iProfile, iCauseAndPlace );
	}
	else if ( words[0] == "startcamo" )	// startcamo <profile>: the profile's starting paint, and the soldier's paint now
	{
		const int iProfile = Number( words, 1, -1 );
		char szRow[ 64 ];
		VRStartCamoDescribe( (UINT32)iProfile, szRow, sizeof( szRow ) );
		SOLDIERTYPE* pSoldier = ( iProfile >= 0 && iProfile < NUM_PROFILES ) ? FindSoldierByProfileID( (ProfileID)iProfile, FALSE ) : NULL;
		if ( pSoldier )
			Log( "PORTED startcamo %d: tags %s; soldier jungle %d urban %d desert %d snow %d, worn %d %d %d %d", iProfile, szRow, pSoldier->bCamo, pSoldier->urbanCamo,
				 pSoldier->desertCamo, pSoldier->snowCamo, pSoldier->wornCamo, pSoldier->wornUrbanCamo, pSoldier->wornDesertCamo, pSoldier->wornSnowCamo );
		else
			Log( "PORTED startcamo %d: tags %s; no soldier", iProfile, szRow );
	}
	else if ( words[0] == "lastshot" )	// lastshot <item>: the gun's last-round files (VRItems.h) and whether each is there
	{
		const int iItem = Number( words, 1, 0 );
		if ( iItem <= 0 || iItem >= MAXITEMS )
			Log( "PORTED lastshot: no such item" );
		else
		{
			CHAR8 szShot[ 300 ], szSilenced[ 300 ];
			VRLastShotSoundFile( Weapon[ iItem ].sSound, szShot, sizeof( szShot ) );
			VRLastShotSoundFile( Weapon[ iItem ].silencedSound, szSilenced, sizeof( szSilenced ) );
			Log( "PORTED lastshot %d %ls: \"%s\" %s; silenced \"%s\" %s", iItem, Item[ iItem ].szItemName,
				 szShot, ( szShot[0] && FileExists( szShot ) ) ? "there" : "not there", szSilenced, ( szSilenced[0] && FileExists( szSilenced ) ) ? "there" : "not there" );
		}
	}
	else if ( words[0] == "fortsounds" )	// the sound table's numbers of V:R's four fortification sounds (-1: not in the table)
		Log( "PORTED fortsounds: build %d remove %d fill %d empty %d", VRFortificationSoundNumber( VR_WORK_BUILD, FALSE ),
			 VRFortificationSoundNumber( VR_WORK_REMOVE, FALSE ), VRFortificationSoundNumber( VR_WORK_FILL, FALSE ), VRFortificationSoundNumber( VR_WORK_NONE, TRUE ) );
	else
		Log( "PORTED: unknown word %s", words[0].c_str() );
}
