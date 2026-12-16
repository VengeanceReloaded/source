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
#include "Encrypted File.h"
#include "FileMan.h"
#include <string>
#include <vector>
#include <stdlib.h>

BOOLEAN VRMercIsMissing( ProfileID ubProfile )
{
	if ( ubProfile >= NUM_PROFILES )
		return( FALSE );

	// Bubba while he is the invaders' jailer in Tixa: held by the story, not by the daily rolls (VRBubba.h)
	if ( VRBubbaHeldMissing( ubProfile ) )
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
	// as 1.13's death email: only A.I.M. writes
	if ( gMercProfiles[ ubProfile ].Type != PROFILETYPE_AIM )
		return;

	// the email about going missing names a cause and a place (VRCauseAndPlace)
	AddEmailWithSpecialData( iEmail, VR_EMAIL_MERC_MISSING_LENGTH, AIM_SITE, GetWorldTotalMin(), ( iEmail == VR_EMAIL_MERC_MISSING ) ? VRCauseAndPlace( FALSE ) : 0, ubProfile, TYPE_EMAIL_EMAIL_EDT, TYPE_E_NONE );
}

// Old V:R's HandleMIAMercStatus (old source, Tactical/Campaign.cpp).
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

	// the quiet ones live longer, the scouts and rangers find their way back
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

	// Old V:R let a chance made negative by traits eat into the next band of the roll
	// (a stealthy merc with CHANCE_ALIVE_MIA_DIES_PER_DAY 0 made "found" less likely).
	// A chance is not below nothing here.
	if ( sChanceAliveFound < 0 )		sChanceAliveFound = 0;
	if ( sChanceAliveDies < 0 )			sChanceAliveDies = 0;
	if ( sChanceAliveLostForever < 0 )	sChanceAliveLostForever = 0;

	// While mercs cannot die on assignment the chance to die is none. In old V:R the
	// part of the roll kept for dying then fell through to "lost for ever", so with
	// deaths off a missing merc was lost for ever ten times as often as set.
	if ( !gGameExternalOptions.gfMercsDieOnAssignment )
		sChanceAliveDies = 0;

	if ( pProfile->bMercStatus == VR_MERC_IS_MIA_AND_ALIVE )
	{
		if ( sRoll < sChanceAliveFound )
		{
			// found: he comes home and is available again in a day or two
			pProfile->bMercStatus = MERC_RETURNING_HOME;
			pProfile->uiDayBecomesAvailable = 1 + Random( 2 );

			// he was counted with the dead when he went missing
			if ( gStrategicStatus.ubUnhiredMercDeaths > 0 )
				gStrategicStatus.ubUnhiredMercDeaths--;

			SendMissingEmail( VR_EMAIL_MERC_MISSING_FOUND_ALIVE, ubProfile );
		}
		else if ( sRoll < sChanceAliveFound + sChanceAliveDies )
		{
			// dies, and nobody knows it yet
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
			// found dead
			pProfile->bMercStatus = MERC_IS_DEAD;

			SendMissingEmail( VR_EMAIL_MERC_MISSING_FOUND_DEAD, ubProfile );
		}
		else if ( sRoll < sChanceDeadFound + sChanceDeadLostForever )
		{
			pProfile->bMercStatus = VR_MERC_IS_MIA_FOREVER;
		}
	}
}

// Old V:R's HandleUnhiredMercMIA (old source, Tactical/Campaign.cpp).
void VRMissingDailyRoll( ProfileID ubProfile )
{
	if ( !gVRExternalOptions.fMercsGetMIAOnAssignment )
		return;

	MERCPROFILESTRUCT* pProfile = &gMercProfiles[ ubProfile ];

	// 1.13's death roll may have killed him already
	if ( pProfile->bMercStatus != MERC_WORKING_ELSEWHERE )
		return;

	// not a merc the player has never had the chance to hire (1.13's rule for deaths:
	// his very favourite merc is not taken from him before he could hire him)
	if ( !( pProfile->ubMiscFlags3 & PROFILE_MISC_FLAG3_PLAYER_HAD_CHANCE_TO_HIRE ) )
		return;

	// the missing count together with the dead toward the cap of the difficulty, so
	// the whole roster cannot go missing
	if ( gStrategicStatus.ubUnhiredMercDeaths >= zDiffSetting[ gGameOptions.ubDifficultyLevel ].iMaxMercDeaths )
		return;

	// a small chance out of 1000
	INT16 sChance = gVRExternalOptions.usBaseChanceMercGetsMIAOnAssignment - pProfile->bExpLevel;
	INT16 sChanceAlive = gVRExternalOptions.ubChanceMIAIsAlive + pProfile->bExpLevel;

	if ( gGameOptions.fNewTraitSystem )
	{
		// those who work behind the line, and leaders, get lost less often
		sChance -= ProfileHasSkillTrait( ubProfile, TECHNICIAN_NT );
		sChance -= ProfileHasSkillTrait( ubProfile, DOCTOR_NT );
		sChance -= 2 * ProfileHasSkillTrait( ubProfile, SQUADLEADER_NT );

		// those who work away from their squad get lost more often, but live through it more often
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

	// missing; alive for sure while mercs cannot die on assignment
	if ( (INT16)PreRandom( 100 ) < sChanceAlive || !gGameExternalOptions.gfMercsDieOnAssignment )
		pProfile->bMercStatus = VR_MERC_IS_MIA_AND_ALIVE;
	else
		pProfile->bMercStatus = VR_MERC_IS_MIA_AND_DEAD;
	pProfile->uiDayBecomesAvailable = 0;

	gStrategicStatus.ubUnhiredMercDeaths++;

	SendMissingEmail( VR_EMAIL_MERC_MISSING, ubProfile );
}

// --- death and missing emails with a cause and a place --------------------------------------------------------

#define VR_DEATH_CAUSE_FILE		"BINARYDATA\\Email_Death_Cause.edt"
#define VR_MIA_CAUSE_FILE		"BINARYDATA\\Email_MIA_Cause.edt"
#define VR_PLACE_FILE			"BINARYDATA\\Email_Death_MIA_Place.edt"

// The records of an .edt file, from its size; 0 if it is not there.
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

	// a place needs two digits
	return( (INT32)( Random( uiCauses ) + 1 ) * 100 + (INT32)Random( min( uiPlaces, 100 ) ) );
}

void VRCauseAndPlaceLine( struct email* pMail, UINT8 ubLine, CHAR16* pString )
{
	if ( !pMail || !pString || pMail->iFirstData < 100 )
		return;

	// which email, and its line that says what happened: an .edt email's records begin with its subject,
	// an XML email's messages do not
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

	// $PLACE$ wherever it stands; the merc's name is put in by the caller afterwards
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

// ------------------------------------------------------------------------------------------------- the test step

// email.cpp's own, not in its header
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

// The first A.I.M. mercs who are available, in profile order.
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
	// as the daily update marks a merc the player could have hired
	pProfile->ubMiscFlags3 |= PROFILE_MISC_FLAG3_PLAYER_HAD_CHANCE_TO_HIRE;
	WriteMerc( ubProfile, Log );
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
	else if ( what == "elsewhere" && words.size() == 2 )
	{
		// missing elsewhere <count>: the first available A.I.M. mercs go to work elsewhere for five days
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
		// missing die 0|1: 1.13's MERCS_CAN_DIE_ON_ASSIGNMENT for this run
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
		// missing cap <count>: how many are counted as dead or missing so far
		gStrategicStatus.ubUnhiredMercDeaths = (UINT8)atoi( words[1].c_str() );
		Log( "MISSING counted dead or missing: %d", (INT32)gStrategicStatus.ubUnhiredMercDeaths );
	}
	else if ( what == "days" && words.size() == 2 )
	{
		// missing days <n>: the daily update of the mercs, n times; every change of state is written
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
		// every missing-in-action email in the inbox, as the email viewer builds its text
		INT32 iCount = 0;
		for ( EmailPtr pMail = pEmailList; pMail; pMail = pMail->Next )
		{
			// and A.I.M.'s death email, which 1.13 sends from Emails.xml (or Email.edt without it)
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
