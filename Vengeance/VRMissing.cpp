#include "VRMissing.h"
#include "VRBubba.h"
#include "VRGameOptions.h"
#include "VRStoryNumbers.h"
#include "VRText.h"
#include "Soldier Profile.h"
#include "Soldier Profile Type.h"
#include "Merc Hiring.h"
#include "Strategic Status.h"
#include "GameSettings.h"
#include "GameInitOptionsScreen.h"
#include "Game Clock.h"
#include "email.h"
#include "random.h"
#include "vsurface.h"
#include "WordWrap.h"
#include "Font Control.h"
#include "Font.h"
#include "Strategic Merc Handler.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "aim.h"
#include "Assignments.h"
#include "Tactical Save.h"
#include "laptop.h"
#include "mousesystem.h"
#include "jascreens.h"
#include "screenids.h"
#include "Encrypted File.h"
#include "FileMan.h"
#include <string>
#include <vector>
#include <stdlib.h>

// personnel.cpp: -1 for one who never left the team
extern INT32 GetTheStateOfDepartedMerc( INT32 iId );
// AimMembers.cpp
extern BOOLEAN LoadMercBioInfo( UINT8 ubIndex, STR16 pInfoString, STR16 pAddInfo );

BOOLEAN VRLostMercOnAim( ProfileID ubProfile )
{
	if ( ubProfile >= NUM_PROFILES || gMercProfiles[ ubProfile ].Type == PROFILETYPE_AIM || gMercProfiles[ ubProfile ].Type == PROFILETYPE_MERC )
		return( FALSE );

	// A.I.M.'s list is kept by profile (XML_AIMAvailability.cpp)
	return( gAimAvailability[ ubProfile ].ProfilId == ubProfile );
}

void VRLostMercLeavesTeam( ProfileID ubProfile )
{
	if ( !VRLostMercOnAim( ubProfile ) )
		return;

	MERCPROFILESTRUCT* pProfile = &gMercProfiles[ ubProfile ];
	if ( pProfile->bMercStatus == MERC_IS_DEAD || pProfile->bMercStatus == MERC_FIRED_AS_A_POW )
		return;

	// 1.13's days of returning home stay; his map placement must not bring him back
	pProfile->Type = PROFILETYPE_AIM;
	pProfile->ubMiscFlags2 |= PROFILE_MISC_FLAG2_LEFT_COUNTRY | PROFILE_MISC_FLAG2_DONT_ADD_TO_SECTOR;
	ChangeNpcToDifferentSector( ubProfile, 0, 0, 0 );
}

// never on the team yet, so never found
static BOOLEAN LostMercNotFound( ProfileID ubProfile )
{
	return( VRLostMercOnAim( ubProfile ) && !IsMercDead( ubProfile ) &&
		!( gMercProfiles[ ubProfile ].ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED ) && GetTheStateOfDepartedMerc( ubProfile ) == -1 );
}

BOOLEAN VRMercIsMissing( ProfileID ubProfile )
{
	if ( ubProfile >= NUM_PROFILES )
		return( FALSE );

	// held by the story, not by the daily rolls (VRBubba.h)
	if ( VRBubbaHeldMissing( ubProfile ) || LostMercNotFound( ubProfile ) )
		return( TRUE );

	INT8 bStatus = gMercProfiles[ ubProfile ].bMercStatus;
	return( bStatus == VR_MERC_IS_MIA_AND_ALIVE || bStatus == VR_MERC_IS_MIA_AND_DEAD || bStatus == VR_MERC_IS_MIA_FOREVER );
}

BOOLEAN VRMercMayTakeNewJob( ProfileID ubProfile )
{
	return( !IsMercDead( ubProfile ) && !VRMercIsMissing( ubProfile ) );
}

static void SendMissingEmail( INT32 iEmail, ProfileID ubProfile )
{
	if ( gMercProfiles[ ubProfile ].Type != PROFILETYPE_AIM )
		return;

	AddEmailWithSpecialData( iEmail, VR_EMAIL_MERC_MISSING_LENGTH, AIM_SITE, GetWorldTotalMin(), ( iEmail == VR_EMAIL_MERC_MISSING ) ? VRCauseAndPlace( FALSE ) : 0, ubProfile, TYPE_EMAIL_EMAIL_EDT, TYPE_E_NONE );
}

// old V:R's HandleMIAMercStatus
void VRMissingDailyStatus( ProfileID ubProfile )
{
	if ( !VRMercIsMissing( ubProfile ) )
		return;

	MERCPROFILESTRUCT* pProfile = &gMercProfiles[ ubProfile ];
	INT16 sRoll = (INT16)PreRandom( 100 );

	INT16 sChanceAliveFound = gVRExternalOptions.ubChanceAliveMIAIsFoundPerDay;
	INT16 sChanceAliveDies = gVRExternalOptions.ubChanceAliveMIADiesPerDay;
	INT16 sChanceAliveLostForever = gVRExternalOptions.ubChanceAliveMIAIsMIAForeverPerDay;
	INT16 sChanceDeadFound = gVRExternalOptions.ubChanceDeadMIAIsFoundPerDay;
	INT16 sChanceDeadLostForever = gVRExternalOptions.ubChanceDeadMIAIsMIAForeverPerDay;

	if ( gGameOptions.fNewTraitSystem )
	{
		sChanceAliveDies -= ProfileHasSkillTrait( ubProfile, STEALTHY_NT );
		sChanceAliveDies -= ProfileHasSkillTrait( ubProfile, COVERT_NT );
		sChanceAliveFound += ProfileHasSkillTrait( ubProfile, SCOUTING_NT );
		sChanceAliveFound += ProfileHasSkillTrait( ubProfile, RANGER_NT );
	}
	else
	{
		sChanceAliveDies -= ProfileHasSkillTrait( ubProfile, STEALTHY_OT );
	}

	switch ( pProfile->bDisability )
	{
		case FORGETFUL:
			sChanceAliveFound -= 1;
			sChanceAliveLostForever += 1;
			break;
		case NERVOUS:
			sChanceAliveDies += 1;
			break;
		case PSYCHO:
			sChanceAliveLostForever += 1;
			break;
	}

	// Unlike old V:R, a negative chance does not eat into the next band of the roll.
	if ( sChanceAliveFound < 0 )		sChanceAliveFound = 0;
	if ( sChanceAliveDies < 0 )			sChanceAliveDies = 0;
	if ( sChanceAliveLostForever < 0 )	sChanceAliveLostForever = 0;

	// With deaths off this band is dropped; in old V:R it fell through to "lost for ever".
	if ( !gGameExternalOptions.gfMercsDieOnAssignment )
		sChanceAliveDies = 0;

	if ( pProfile->bMercStatus == VR_MERC_IS_MIA_AND_ALIVE )
	{
		if ( sRoll < sChanceAliveFound )
		{
			pProfile->bMercStatus = MERC_RETURNING_HOME;
			pProfile->uiDayBecomesAvailable = 1 + Random( 2 );

			// he was counted with the dead when he went missing
			if ( gStrategicStatus.ubUnhiredMercDeaths > 0 )
				gStrategicStatus.ubUnhiredMercDeaths--;

			SendMissingEmail( VR_EMAIL_MERC_MISSING_FOUND_ALIVE, ubProfile );
		}
		else if ( sRoll < sChanceAliveFound + sChanceAliveDies )
		{
			pProfile->bMercStatus = VR_MERC_IS_MIA_AND_DEAD;
		}
		else if ( sRoll < sChanceAliveFound + sChanceAliveDies + sChanceAliveLostForever )
		{
			pProfile->bMercStatus = VR_MERC_IS_MIA_FOREVER;
		}
	}
	else if ( pProfile->bMercStatus == VR_MERC_IS_MIA_AND_DEAD )
	{
		if ( sRoll < sChanceDeadFound )
		{
			pProfile->bMercStatus = MERC_IS_DEAD;

			SendMissingEmail( VR_EMAIL_MERC_MISSING_FOUND_DEAD, ubProfile );
		}
		else if ( sRoll < sChanceDeadFound + sChanceDeadLostForever )
		{
			pProfile->bMercStatus = VR_MERC_IS_MIA_FOREVER;
		}
	}
}

// old V:R's HandleUnhiredMercMIA
void VRMissingDailyRoll( ProfileID ubProfile )
{
	if ( !gVRExternalOptions.fMercsGetMIAOnAssignment )
		return;

	MERCPROFILESTRUCT* pProfile = &gMercProfiles[ ubProfile ];

	// 1.13's death roll may have killed him already
	if ( pProfile->bMercStatus != MERC_WORKING_ELSEWHERE )
		return;

	// 1.13's rule for deaths: not before the player could have hired him
	if ( !( pProfile->ubMiscFlags3 & PROFILE_MISC_FLAG3_PLAYER_HAD_CHANCE_TO_HIRE ) )
		return;

	// the missing count toward the difficulty's cap on deaths
	if ( gStrategicStatus.ubUnhiredMercDeaths >= zDiffSetting[ gGameOptions.ubDifficultyLevel ].iMaxMercDeaths )
		return;

	// out of 1000
	INT16 sChance = gVRExternalOptions.usBaseChanceMercGetsMIAOnAssignment - pProfile->bExpLevel;
	INT16 sChanceAlive = gVRExternalOptions.ubChanceMIAIsAlive + pProfile->bExpLevel;

	if ( gGameOptions.fNewTraitSystem )
	{
		// behind the line, or a leader: lost less often
		sChance -= ProfileHasSkillTrait( ubProfile, TECHNICIAN_NT );
		sChance -= ProfileHasSkillTrait( ubProfile, DOCTOR_NT );
		sChance -= 2 * ProfileHasSkillTrait( ubProfile, SQUADLEADER_NT );

		// away from the squad: lost more often, survives more often
		sChance += ProfileHasSkillTrait( ubProfile, STEALTHY_NT );
		sChanceAlive += ProfileHasSkillTrait( ubProfile, STEALTHY_NT );
		sChance += ProfileHasSkillTrait( ubProfile, SCOUTING_NT );
		sChanceAlive += ProfileHasSkillTrait( ubProfile, SCOUTING_NT );
	}
	else
	{
		sChance += ProfileHasSkillTrait( ubProfile, STEALTHY_OT );
	}

	switch ( pProfile->bDisability )
	{
		case FORGETFUL:
			sChance += 4;
			break;
		case NERVOUS:
			sChance += 2;
			sChanceAlive -= 1;
			break;
		case PSYCHO:
			sChanceAlive -= 1;
			break;
	}

	if ( (INT16)PreRandom( 1000 ) >= sChance )
		return;

	// always alive while mercs cannot die on assignment
	if ( (INT16)PreRandom( 100 ) < sChanceAlive || !gGameExternalOptions.gfMercsDieOnAssignment )
		pProfile->bMercStatus = VR_MERC_IS_MIA_AND_ALIVE;
	else
		pProfile->bMercStatus = VR_MERC_IS_MIA_AND_DEAD;
	pProfile->uiDayBecomesAvailable = 0;

	gStrategicStatus.ubUnhiredMercDeaths++;

	SendMissingEmail( VR_EMAIL_MERC_MISSING, ubProfile );
}


#define VR_DEATH_CAUSE_FILE		"BINARYDATA\\Email_Death_Cause.edt"
#define VR_MIA_CAUSE_FILE		"BINARYDATA\\Email_MIA_Cause.edt"
#define VR_PLACE_FILE			"BINARYDATA\\Email_Death_MIA_Place.edt"

static UINT32 RecordsInFile( const char* szFile )
{
	HWFILE hFile = FileOpen( (STR)szFile, FILE_ACCESS_READ, FALSE );
	if ( !hFile )
		return( 0 );
	const UINT32 uiRecords = FileGetSize( hFile ) / MAIL_STRING_SIZE;
	FileClose( hFile );
	return( uiRecords );
}

INT32 VRCauseAndPlace( BOOLEAN fDeath )
{
	if ( !gVRExternalOptions.fRandomizedDeathAndMIAEmails )
		return( 0 );

	const UINT32 uiCauses = RecordsInFile( fDeath ? VR_DEATH_CAUSE_FILE : VR_MIA_CAUSE_FILE );
	const UINT32 uiPlaces = RecordsInFile( VR_PLACE_FILE );
	if ( uiCauses == 0 || uiPlaces == 0 )
		return( 0 );

	// place takes two digits
	return( (INT32)( Random( uiCauses ) + 1 ) * 100 + (INT32)Random( min( uiPlaces, 100 ) ) );
}

void VRCauseAndPlaceLine( struct email* pMail, UINT8 ubLine, CHAR16* pString )
{
	if ( !pMail || !pString || pMail->iFirstData < 100 )
		return;

	// records of an .edt email begin with its subject, messages of an XML email do not
	const char* szCauses = NULL;
	if ( pMail->EmailVersion == TYPE_EMAIL_EMAIL_EDT && pMail->usOffset == VR_EMAIL_MERC_MISSING && ubLine == 2 )
		szCauses = VR_MIA_CAUSE_FILE;
	else if ( pMail->EmailVersion == TYPE_EMAIL_EMAIL_EDT && pMail->usOffset == MERC_DIED_ON_OTHER_ASSIGNMENT && ubLine == 2 )
		szCauses = VR_DEATH_CAUSE_FILE;
	else if ( pMail->EmailVersion == TYPE_EMAIL_XML && pMail->iThirdData == MERC_DIED_ON_OTHER_ASSIGNMENT && ubLine == 1 )
		szCauses = VR_DEATH_CAUSE_FILE;
	if ( !szCauses )
		return;

	const UINT32 uiCause = (UINT32)( pMail->iFirstData / 100 - 1 );
	const UINT32 uiPlace = (UINT32)( pMail->iFirstData % 100 );
	if ( uiCause >= RecordsInFile( szCauses ) || uiPlace >= RecordsInFile( VR_PLACE_FILE ) )
		return;

	CHAR16 szCause[ MAIL_STRING_SIZE / 2 + 1 ] = { 0 };
	CHAR16 szPlace[ MAIL_STRING_SIZE / 2 + 1 ] = { 0 };
	if ( !LoadEncryptedDataFromFile( (STR)szCauses, szCause, MAIL_STRING_SIZE * uiCause, MAIL_STRING_SIZE ) ||
		 !LoadEncryptedDataFromFile( (STR)VR_PLACE_FILE, szPlace, MAIL_STRING_SIZE * uiPlace, MAIL_STRING_SIZE ) )
		return;

	std::wstring line( szCause );
	const std::wstring token( L"$PLACE$" );
	for ( size_t pos = line.find( token ); pos != std::wstring::npos; pos = line.find( token, pos ) )
	{
		line.replace( pos, token.size(), szPlace );
		pos += wcslen( szPlace );
	}

	wcsncpy( pString, line.c_str(), MAIL_STRING_SIZE / 2 - 1 );
	pString[ MAIL_STRING_SIZE / 2 - 1 ] = 0;
}

BOOLEAN VRMissingIsEmail( UINT16 usMessageId )
{
	return( usMessageId == VR_EMAIL_MERC_MISSING || usMessageId == VR_EMAIL_MERC_MISSING_FOUND_ALIVE || usMessageId == VR_EMAIL_MERC_MISSING_FOUND_DEAD );
}

void VRMissingDrawAimFace( INT32 iX, INT32 iY, INT32 iWidth, INT32 iHeight )
{
	ShadowVideoSurfaceRect( FRAME_BUFFER, iX, iY, iX + iWidth, iY + iHeight );
	DrawTextToScreen( VRText( VR_TEXT_MISSING_IN_ACTION ), (UINT16)( iX + 1 ), (UINT16)( iY + 107 ), (UINT16)iWidth, FONT14ARIAL, 145, FONT_MCOLOR_BLACK, FALSE, CENTER_JUSTIFIED );
}

void VRMissingDrawIndexFace( INT32 iX, INT32 iY, INT32 iWidth, INT32 iHeight, INT32 iTextX, INT32 iTextY, INT32 iTextWidth )
{
	ShadowVideoSurfaceRect( FRAME_BUFFER, iX, iY, iX + iWidth, iY + iHeight );
	DrawTextToScreen( VRText( VR_TEXT_MISSING_IN_ACTION_SHORT ), (UINT16)iTextX, (UINT16)iTextY, (UINT16)iTextWidth, FONT10ARIAL, 145, FONT_MCOLOR_BLACK, FALSE, CENTER_JUSTIFIED );
}

void VRMissingDrawMercFace( INT32 iX, INT32 iY, INT32 iWidth, INT32 iHeight, INT32 iTextOffsetY )
{
	ShadowVideoSurfaceRect( FRAME_BUFFER, iX, iY, iX + iWidth, iY + iHeight );
	DisplayWrappedString( (UINT16)iX, (UINT16)( iY + iTextOffsetY ), (UINT16)iWidth, 2, FONT14ARIAL, 145, (STR16)VRText( VR_TEXT_MISSING_IN_ACTION ), FONT_MCOLOR_BLACK, FALSE, CENTER_JUSTIFIED );
}


// email.cpp
extern BOOLEAN HandleMailSpecialMessages( UINT16 usMessageId, INT32* iResults, EmailPtr pMail );
extern void ClearOutEmailMessageRecordsList( void );
extern RecordPtr pMessageRecordList;

static const char* StatusName( INT8 bStatus )
{
	switch ( bStatus )
	{
		case MERC_OK:					return( "available" );
		case MERC_IS_DEAD:				return( "dead" );
		case MERC_RETURNING_HOME:		return( "returning home" );
		case MERC_WORKING_ELSEWHERE:	return( "working elsewhere" );
		case MERC_FIRED_AS_A_POW:		return( "fired as a prisoner" );
		case VR_MERC_IS_MIA_AND_ALIVE:	return( "missing, alive" );
		case VR_MERC_IS_MIA_AND_DEAD:	return( "missing, dead" );
		case VR_MERC_IS_MIA_FOREVER:	return( "missing for ever" );
	}
	return( bStatus > 0 ? "hired" : "other" );
}

static void WriteMerc( ProfileID ubProfile, VRMissingLog Log )
{
	MERCPROFILESTRUCT* pProfile = &gMercProfiles[ ubProfile ];
	Log( "  MERC %d %ls (%s, level %d): %s (%d), days %u, hireable %d, may take a new job %d, player had the chance to hire %d",
		(INT32)ubProfile, pProfile->zNickname, pProfile->Type == PROFILETYPE_AIM ? "A.I.M." : "M.E.R.C.", (INT32)pProfile->bExpLevel,
		StatusName( pProfile->bMercStatus ), (INT32)pProfile->bMercStatus, pProfile->uiDayBecomesAvailable,
		IsMercHireable( ubProfile ) ? 1 : 0, VRMercMayTakeNewJob( ubProfile ) ? 1 : 0,
		( pProfile->ubMiscFlags3 & PROFILE_MISC_FLAG3_PLAYER_HAD_CHANCE_TO_HIRE ) ? 1 : 0 );
}

static void WriteReport( const char* szLabel, VRMissingLog Log )
{
	Log( "MISSING %s: settings: on %d, chance %u/1000, alive %u%%, a day alive: found %u%%, dies %u%%, lost for ever %u%%; a day dead: found %u%%, lost for ever %u%%; 1.13's MERCS_CAN_DIE_ON_ASSIGNMENT %d",
		szLabel, gVRExternalOptions.fMercsGetMIAOnAssignment ? 1 : 0, gVRExternalOptions.usBaseChanceMercGetsMIAOnAssignment,
		gVRExternalOptions.ubChanceMIAIsAlive, gVRExternalOptions.ubChanceAliveMIAIsFoundPerDay, gVRExternalOptions.ubChanceAliveMIADiesPerDay,
		gVRExternalOptions.ubChanceAliveMIAIsMIAForeverPerDay, gVRExternalOptions.ubChanceDeadMIAIsFoundPerDay,
		gVRExternalOptions.ubChanceDeadMIAIsMIAForeverPerDay, gGameExternalOptions.gfMercsDieOnAssignment ? 1 : 0 );
	Log( "  dead or missing while not hired: %d of at most %d (difficulty %d); day %u",
		(INT32)gStrategicStatus.ubUnhiredMercDeaths, zDiffSetting[ gGameOptions.ubDifficultyLevel ].iMaxMercDeaths,
		(INT32)gGameOptions.ubDifficultyLevel, GetWorldDay() );

	INT32 iAway = 0;
	for ( INT32 i = 0; i < NUM_PROFILES; ++i )
	{
		if ( !IsProfileIdAnAimOrMERCMerc( (ProfileID)i ) )
			continue;
		MERCPROFILESTRUCT* pProfile = &gMercProfiles[ i ];
		if ( pProfile->bMercStatus == MERC_OK && pProfile->uiDayBecomesAvailable == 0 )
			continue;
		WriteMerc( (ProfileID)i, Log );
		++iAway;
	}
	Log( "  %d A.I.M. and M.E.R.C. mercs not available", iAway );
}

static std::vector<ProfileID> AvailableAimMercs( INT32 iCount )
{
	std::vector<ProfileID> list;
	for ( INT32 i = 0; i < NUM_PROFILES && (INT32)list.size() < iCount; ++i )
	{
		if ( gMercProfiles[ i ].Type == PROFILETYPE_AIM && gMercProfiles[ i ].bMercStatus == MERC_OK && gMercProfiles[ i ].uiDayBecomesAvailable == 0 )
			list.push_back( (ProfileID)i );
	}
	return( list );
}

static void SetStatus( ProfileID ubProfile, const std::string& what, VRMissingLog Log )
{
	MERCPROFILESTRUCT* pProfile = &gMercProfiles[ ubProfile ];
	if ( what == "ok" )					{ pProfile->bMercStatus = MERC_OK; pProfile->uiDayBecomesAvailable = 0; }
	else if ( what == "elsewhere" )		{ pProfile->bMercStatus = MERC_WORKING_ELSEWHERE; pProfile->uiDayBecomesAvailable = 5; }
	else if ( what == "alive" )			{ pProfile->bMercStatus = VR_MERC_IS_MIA_AND_ALIVE; pProfile->uiDayBecomesAvailable = 0; }
	else if ( what == "dead" )			{ pProfile->bMercStatus = VR_MERC_IS_MIA_AND_DEAD; pProfile->uiDayBecomesAvailable = 0; }
	else if ( what == "forever" )		{ pProfile->bMercStatus = VR_MERC_IS_MIA_FOREVER; pProfile->uiDayBecomesAvailable = 0; }
	else
	{
		Log( "  missing set: no such state '%s' (ok, elsewhere, alive, dead, forever)", what.c_str() );
		return;
	}
	pProfile->ubMiscFlags3 |= PROFILE_MISC_FLAG3_PLAYER_HAD_CHANCE_TO_HIRE;
	WriteMerc( ubProfile, Log );
}

// as the A.I.M. member page and face index choose
static const char* AimPageShows( ProfileID ubProfile )
{
	SOLDIERTYPE* pSoldier = FindSoldierByProfileID( ubProfile, TRUE );
	if ( IsMercDead( ubProfile ) )
		return( "deceased" );
	if ( VRMercIsMissing( ubProfile ) )
		return( "missing in action" );
	if ( gMercProfiles[ ubProfile ].bMercStatus == MERC_FIRED_AS_A_POW || ( pSoldier && pSoldier->bAssignment == ASSIGNMENT_POW ) )
		return( "prisoner" );
	if ( pSoldier )
		return( "already hired" );
	if ( !IsMercHireable( ubProfile ) )
		return( "away" );
	return( "available" );
}

static void WriteAimMerc( ProfileID ubProfile, VRMissingLog Log )
{
	MERCPROFILESTRUCT* pProfile = &gMercProfiles[ ubProfile ];
	const BOOLEAN fLost = VRLostMercOnAim( ubProfile );
	Log( "  AIM %d %ls: type %d, list slot %d, bio %d, lost merc %d; page: %s, contact %d, fees and kits shown %d; status %s (%d), days %u, recruited %d, departed %d, hireable %d; fees %d %u %u; home %d,%d,%d, left the country %d",
		(INT32)ubProfile, pProfile->zNickname, (INT32)pProfile->Type, (INT32)gAimAvailability[ ubProfile ].ubAimArrayID, (INT32)gAimAvailability[ ubProfile ].AimBio,
		(INT32)fLost, AimPageShows( ubProfile ), ( !IsMercDead( ubProfile ) && !VRMercIsMissing( ubProfile ) && !fLost ) ? 1 : 0, fLost ? 0 : 1,
		StatusName( pProfile->bMercStatus ), (INT32)pProfile->bMercStatus, pProfile->uiDayBecomesAvailable, ( pProfile->ubMiscFlags & PROFILE_MISC_FLAG_RECRUITED ) ? 1 : 0,
		GetTheStateOfDepartedMerc( ubProfile ), IsMercHireable( ubProfile ) ? 1 : 0, (INT32)pProfile->sSalary, pProfile->uiWeeklySalary, pProfile->uiBiWeeklySalary,
		(INT32)pProfile->sSectorX, (INT32)pProfile->sSectorY, (INT32)pProfile->bSectorZ, ( pProfile->ubMiscFlags2 & PROFILE_MISC_FLAG2_LEFT_COUNTRY ) ? 1 : 0 );
}

static void WriteAimList( const char* szLabel, BOOLEAN fLostOnly, VRMissingLog Log )
{
	INT32 iBad = 0, iLost = 0;
	for ( INT32 i = 0; i < MAX_NUMBER_MERCS; ++i )
	{
		const ProfileID ubProfile = AimMercArray[ i ];
		if ( ubProfile >= NUM_PROFILES || gAimAvailability[ ubProfile ].ProfilId != ubProfile )
		{
			Log( "  AIM list entry %d: profile %d has no row of its own", i, (INT32)ubProfile );
			++iBad;
			continue;
		}
		if ( VRLostMercOnAim( ubProfile ) )
			++iLost;
		if ( !fLostOnly || VRLostMercOnAim( ubProfile ) )
			WriteAimMerc( ubProfile, Log );
		if ( fLostOnly && VRLostMercOnAim( ubProfile ) )
		{
			CHAR16 szBio[ 400 ] = { 0 }, szAdd[ 400 ] = { 0 };
			if ( gAimAvailability[ ubProfile ].AimBio != 255 )
				LoadMercBioInfo( gAimAvailability[ ubProfile ].AimBio, szBio, szAdd );
			Log( "    bio: %ls", szBio );
			Log( "    additional: %ls", szAdd );
		}
	}
	Log( "MISSING AIM %s: %d members, %d lost mercs, %d entries without a row; counted dead or missing: %d",
		szLabel, (INT32)MAX_NUMBER_MERCS, iLost, iBad, (INT32)gStrategicStatus.ubUnhiredMercDeaths );
}

// AimSort.cpp: the sorting page's boxes, in the order of its sort modes 0 to 12
extern void SelectPriceBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectExpBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectMarkBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectMechanicalBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectExplosiveBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectMedicalBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectHealthBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectAgilityBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectDexterityBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectStrengthBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectLeadershipBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectWisdomBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectNameBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectAscendBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectDescendBoxRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern UINT8 gubCurrentSortMode;
extern UINT8 gubCurrentListMode;
extern void GoToWebPage( INT32 iPageId );

// missing site open | sort <0-12> up|down | state <label>: A.I.M.'s site itself
static void SiteStep( const std::vector<std::string>& words, VRMissingLog Log )
{
	typedef void ( *BoxCallback )( MOUSE_REGION*, INT32 );
	static const BoxCallback boxes[] = { SelectPriceBoxRegionCallBack, SelectExpBoxRegionCallBack, SelectMarkBoxRegionCallBack,
		SelectMechanicalBoxRegionCallBack, SelectExplosiveBoxRegionCallBack, SelectMedicalBoxRegionCallBack, SelectHealthBoxRegionCallBack,
		SelectAgilityBoxRegionCallBack, SelectDexterityBoxRegionCallBack, SelectStrengthBoxRegionCallBack, SelectLeadershipBoxRegionCallBack,
		SelectWisdomBoxRegionCallBack, SelectNameBoxRegionCallBack };

	const std::string what = words.size() > 1 ? words[1] : "";
	if ( what == "open" )
	{
		if ( guiCurrentScreen != LAPTOP_SCREEN || !IsBookMarkSet( AIM_BOOKMARK ) )
		{
			Log( "MISSING site open: FAULT, laptop open %d, A.I.M. bookmark %d", guiCurrentScreen == LAPTOP_SCREEN ? 1 : 0, (INT32)IsBookMarkSet( AIM_BOOKMARK ) );
			return;
		}
		GoToWebPage( AIM_BOOKMARK );
		Log( "MISSING site open: the laptop goes to page %d", (INT32)guiCurrentLaptopMode );
	}
	else if ( what == "sort" && words.size() == 4 )
	{
		const INT32 iBox = atoi( words[2].c_str() );
		if ( guiCurrentScreen != LAPTOP_SCREEN || guiCurrentLaptopMode != LAPTOP_MODE_AIM_MEMBERS_SORTED_FILES || iBox < 0 || iBox > 12 ||
			( words[3] != "up" && words[3] != "down" ) )
		{
			Log( "MISSING site sort %s %s: FAULT, laptop page %d (the sorting page is %d)", words[2].c_str(), words[3].c_str(),
				(INT32)guiCurrentLaptopMode, (INT32)LAPTOP_MODE_AIM_MEMBERS_SORTED_FILES );
			return;
		}
		MOUSE_REGION region;
		memset( &region, 0, sizeof( region ) );
		boxes[ iBox ]( &region, MSYS_CALLBACK_REASON_LBUTTON_UP );
		( words[3] == "up" ? SelectAscendBoxRegionCallBack : SelectDescendBoxRegionCallBack )( &region, MSYS_CALLBACK_REASON_LBUTTON_UP );
		Log( "MISSING site sort: mode %d, list mode %d", (INT32)gubCurrentSortMode, (INT32)gubCurrentListMode );
	}
	else if ( what == "state" )
	{
		Log( "MISSING site %s: screen %d, laptop page %d, loading %d, members %d, sort mode %d, list mode %d",
			words.size() > 2 ? words[2].c_str() : "", (INT32)guiCurrentScreen, (INT32)guiCurrentLaptopMode, fLoadPendingFlag ? 1 : 0,
			(INT32)MAX_NUMBER_MERCS, (INT32)gubCurrentSortMode, (INT32)gubCurrentListMode );
		std::string line;
		for ( INT32 i = 0; i < MAX_NUMBER_MERCS; ++i )
		{
			char sz[ 64 ];
			const ProfileID ubProfile = AimMercArray[ i ];
			if ( ubProfile < NUM_PROFILES )
				_snprintf( sz, sizeof( sz ), "%d %ls; ", (INT32)ubProfile, gMercProfiles[ ubProfile ].zNickname );
			else
				_snprintf( sz, sizeof( sz ), "%d ?; ", (INT32)ubProfile );
			sz[ sizeof( sz ) - 1 ] = 0;
			line += sz;
			if ( line.size() > 900 )
			{
				Log( "    %s", line.c_str() );
				line.clear();
			}
		}
		if ( !line.empty() )
			Log( "    %s", line.c_str() );
	}
	else
		Log( "  missing site: not understood (open, sort <0-12> up|down, state <label>)" );
}

void VRMissingTest( const char* szLine, VRMissingLog Log )
{
	std::vector<std::string> words;
	{
		std::string word;
		for ( const char* p = szLine; ; ++p )
		{
			if ( *p == '\0' || *p == ' ' || *p == '\t' )
			{
				if ( !word.empty() )
					words.push_back( word );
				word.clear();
				if ( *p == '\0' )
					break;
			}
			else
				word += *p;
		}
	}
	if ( words.empty() )
		return;

	const std::string& what = words[0];
	if ( what == "report" )
	{
		WriteReport( words.size() > 1 ? words[1].c_str() : "", Log );
	}
	else if ( what == "aim" || what == "lost" )
	{
		// missing aim|lost <label>: A.I.M.'s whole list, or only its lost mercs
		WriteAimList( words.size() > 1 ? words[1].c_str() : "", what == "lost", Log );
	}
	else if ( what == "site" )
	{
		SiteStep( words, Log );
	}
	else if ( what == "member" && words.size() == 2 )
	{
		// missing member <profile>: one member of A.I.M.'s list
		const INT32 iProfile = atoi( words[1].c_str() );
		if ( iProfile >= 0 && iProfile < NUM_PROFILES && gAimAvailability[ iProfile ].ProfilId == iProfile )
			WriteAimMerc( (ProfileID)iProfile, Log );
		else
			Log( "  missing member: profile %d is not on A.I.M.'s list", iProfile );
	}
	else if ( what == "elsewhere" && words.size() == 2 )
	{
		// missing elsewhere <count>: available A.I.M. mercs work elsewhere for five days
		std::vector<ProfileID> list = AvailableAimMercs( atoi( words[1].c_str() ) );
		for ( size_t i = 0; i < list.size(); ++i )
			SetStatus( list[ i ], "elsewhere", Log );
		Log( "MISSING %d mercs sent to work elsewhere", (INT32)list.size() );
	}
	else if ( what == "set" && words.size() == 3 )
	{
		INT32 iProfile = atoi( words[1].c_str() );
		if ( iProfile >= 0 && iProfile < NUM_PROFILES )
			SetStatus( (ProfileID)iProfile, words[2], Log );
	}
	else if ( what == "chances" && words.size() == 8 )
	{
		// missing chances <base out of 1000> <alive> <found> <dies> <lost for ever> <dead found> <dead lost for ever>
		gVRExternalOptions.usBaseChanceMercGetsMIAOnAssignment = (UINT16)atoi( words[1].c_str() );
		gVRExternalOptions.ubChanceMIAIsAlive = (UINT8)atoi( words[2].c_str() );
		gVRExternalOptions.ubChanceAliveMIAIsFoundPerDay = (UINT8)atoi( words[3].c_str() );
		gVRExternalOptions.ubChanceAliveMIADiesPerDay = (UINT8)atoi( words[4].c_str() );
		gVRExternalOptions.ubChanceAliveMIAIsMIAForeverPerDay = (UINT8)atoi( words[5].c_str() );
		gVRExternalOptions.ubChanceDeadMIAIsFoundPerDay = (UINT8)atoi( words[6].c_str() );
		gVRExternalOptions.ubChanceDeadMIAIsMIAForeverPerDay = (UINT8)atoi( words[7].c_str() );
		WriteReport( "chances set", Log );
	}
	else if ( what == "die" && words.size() == 2 )
	{
		// missing die 0|1: MERCS_CAN_DIE_ON_ASSIGNMENT
		gGameExternalOptions.gfMercsDieOnAssignment = atoi( words[1].c_str() ) ? TRUE : FALSE;
		Log( "MISSING mercs can die on assignment: %d", gGameExternalOptions.gfMercsDieOnAssignment ? 1 : 0 );
	}
	else if ( what == "on" && words.size() == 2 )
	{
		gVRExternalOptions.fMercsGetMIAOnAssignment = atoi( words[1].c_str() ) ? TRUE : FALSE;
		Log( "MISSING mercs can go missing: %d", gVRExternalOptions.fMercsGetMIAOnAssignment ? 1 : 0 );
	}
	else if ( what == "cap" && words.size() == 2 )
	{
		gStrategicStatus.ubUnhiredMercDeaths = (UINT8)atoi( words[1].c_str() );
		Log( "MISSING counted dead or missing: %d", (INT32)gStrategicStatus.ubUnhiredMercDeaths );
	}
	else if ( what == "days" && words.size() == 2 )
	{
		// missing days <n>: daily update n times
		INT32 iDays = atoi( words[1].c_str() );
		for ( INT32 iDay = 1; iDay <= iDays; ++iDay )
		{
			static INT8 bBefore[ NUM_PROFILES ];
			for ( INT32 i = 0; i < NUM_PROFILES; ++i )
				bBefore[ i ] = gMercProfiles[ i ].bMercStatus;

			MercDailyUpdate();

			for ( INT32 i = 0; i < NUM_PROFILES; ++i )
			{
				if ( IsProfileIdAnAimOrMERCMerc( (ProfileID)i ) && bBefore[ i ] != gMercProfiles[ i ].bMercStatus )
					Log( "  DAY %d: %d %ls: %s -> %s", iDay, i, gMercProfiles[ i ].zNickname, StatusName( bBefore[ i ] ), StatusName( gMercProfiles[ i ].bMercStatus ) );
			}
		}
		Log( "MISSING %d daily updates run; counted dead or missing: %d", iDays, (INT32)gStrategicStatus.ubUnhiredMercDeaths );
	}
	else if ( what == "mail" )
	{
		// missing emails in the inbox, as the viewer builds their text
		INT32 iCount = 0;
		for ( EmailPtr pMail = pEmailList; pMail; pMail = pMail->Next )
		{
			// A.I.M.'s death email, from Emails.xml or Email.edt
			const BOOLEAN fDeathXML = ( pMail->EmailVersion == TYPE_EMAIL_XML && pMail->iThirdData == MERC_DIED_ON_OTHER_ASSIGNMENT );
			const BOOLEAN fDeathEDT = ( pMail->EmailVersion == TYPE_EMAIL_EMAIL_EDT && pMail->usOffset == MERC_DIED_ON_OTHER_ASSIGNMENT );
			if ( !fDeathXML && !fDeathEDT && ( pMail->EmailVersion != TYPE_EMAIL_EMAIL_EDT || !VRMissingIsEmail( pMail->usOffset ) ) )
				continue;

			ClearOutEmailMessageRecordsList();
			INT32 iY = 0;
			HandleMailSpecialMessages( fDeathXML ? (UINT16)pMail->iThirdData : pMail->usOffset, &iY, pMail );
			Log( "  MAIL first data %d (cause and place)", pMail->iFirstData );
			Log( "  MAIL %d about %d %ls, subject \"%ls\"", (INT32)pMail->usOffset, (INT32)pMail->uiSecondData,
				pMail->uiSecondData < NUM_PROFILES ? gMercProfiles[ pMail->uiSecondData ].zNickname : L"?", pMail->pSubject ? pMail->pSubject : L"" );
			INT32 iRecords = 0;
			for ( RecordPtr pRecord = pMessageRecordList; pRecord; pRecord = pRecord->Next )
			{
				Log( "    %ls", pRecord->pRecord );
				++iRecords;
			}
			if ( iRecords == 0 )
				Log( "    (no text built)" );
			ClearOutEmailMessageRecordsList();
			++iCount;
		}
		Log( "MISSING %d missing-in-action emails in the inbox", iCount );
	}
	else
	{
		Log( "  missing: not understood: %s", szLine );
	}
}
