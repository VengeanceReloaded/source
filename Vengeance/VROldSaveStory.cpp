// Old V:R saves (VROldSave.h): the numbers of the story, and the laptop's history and finance
// logs. docs/old-saves.md, "The number maps"; VRStoryNumbers.h has today's numbers and what
// each was in the old executable.

#include "VROldSave.h"
#include "VRStoryNumbers.h"
#include "Quests.h"
#include "history.h"
#include "finances.h"
#include "FileMan.h"
#include "BufferMan.h"
#include "email.h"
#include <vector>

// ---------------------------------------------------------------------------------------------
// The maps

// V:R's characters that sat in a slot of the 1.13 cast used 1.13's quests, facts and history
// lines for that slot; today each has a copy of its own (VRRoles.h, docs/cast-triage.md).
struct VROldStoryCopy { UINT16 usOld; UINT16 usNew; };

static const VROldStoryCopy gVROldQuestCopies[] = {
	{ 30, VR_QUEST_ESCORT_CONMAN },
	{ 31, VR_QUEST_RETURN_BUYER_MONEY }, { 32, VR_QUEST_SELL_FAKE_SAMPLE }, { 33, VR_QUEST_CALM_DOWN_GORDON },
	{ 10, VR_QUEST_HANKS_NEIGHBOURS }, { 5, VR_QUEST_RUNAWAY_BOY }, { 20, VR_QUEST_FREE_CHILDREN },
};

static const VROldStoryCopy gVROldFactCopies[] = {
	{ 385, VR_FACT_MENDAX_RECOGNISED }, { 386, VR_FACT_MENDAX_AGREED_TO_HELP },
	{ 273, VR_FACT_HANK_NEIGHBOURS_KILLED }, { 274, VR_FACT_HANK_OUT_OF_BUSINESS }, { 307, VR_FACT_OK_USE_COBRAS_JEEP },
	{ 108, VR_FACT_PACOS_ESCORTED }, { 109, VR_FACT_PACOS_IN_C5 }, { 110, VR_FACT_PACOS_NEAR_MANUEL }, { 111, VR_FACT_PACOS_DEAD },
	{ 340, VR_FACT_PACOS_ALIVE }, { 305, VR_FACT_24_HOURS_SINCE_PACOS_RESCUED }, { 271, VR_FACT_DOC_HEARD_ABOUT_PACOS_RESCUE },
	{ 63, VR_FACT_COCKEYE_HAD_CHANGE_OF_HEART }, { 294, VR_FACT_COCKEYE_ALIVE }, { 272, VR_FACT_DOC_GIVES_DISCOUNT },
	{ 283, VR_FACT_ILYA_AVAILABLE_TO_ARMY },
};

static const VROldStoryCopy gVROldHistoryCopies[] = {
	{ 80, VR_HISTORY_ENRICO }, { 81, VR_HISTORY_TRACONA_ACCESS }, { 82, VR_HISTORY_SCUD_ACCESS },
	{ HISTORY_DEVIN, VR_HISTORY_TNT }, { HISTORY_KEITH, VR_HISTORY_HANK },
	{ HISTORY_KEITH_OUT_OF_BUSINESS, VR_HISTORY_HANK_OUT_OF_BUSINESS }, { HISTORY_WALTER, VR_HISTORY_CALU },
};

template <size_t N>
static UINT16 VRMapStoryNumber( const VROldStoryCopy ( &copies )[ N ], UINT16 usOld )
{
	for ( size_t i = 0; i < N; ++i )
	{
		if ( copies[ i ].usOld == usOld )
			return( copies[ i ].usNew );
	}
	return( usOld );
}

UINT16 VROldQuestNumber( UINT16 usOld )		{ return( VRMapStoryNumber( gVROldQuestCopies, usOld ) ); }
UINT16 VROldFactNumber( UINT16 usOld )		{ return( VRMapStoryNumber( gVROldFactCopies, usOld ) ); }
UINT8 VROldHistoryCode( UINT8 ubOld )		{ return( (UINT8)VRMapStoryNumber( gVROldHistoryCopies, ubOld ) ); }

// The quests and facts as the old save left them, moved to today's numbers; 1.13's own of the
// borrowed numbers start again as in a new game (nobody in an old campaign was 1.13's character).
void VRMoveOldQuestsAndFacts( void )
{
	for ( size_t i = 0; i < sizeof( gVROldQuestCopies ) / sizeof( gVROldQuestCopies[0] ); ++i )
	{
		gubQuest[ gVROldQuestCopies[ i ].usNew ] = gubQuest[ gVROldQuestCopies[ i ].usOld ];
		gubQuest[ gVROldQuestCopies[ i ].usOld ] = QUESTNOTSTARTED;
	}
	for ( size_t i = 0; i < sizeof( gVROldFactCopies ) / sizeof( gVROldFactCopies[0] ); ++i )
	{
		gubFact[ gVROldFactCopies[ i ].usNew ] = gubFact[ gVROldFactCopies[ i ].usOld ];
		gubFact[ gVROldFactCopies[ i ].usOld ] = 0;
	}
}

// ---------------------------------------------------------------------------------------------
// The history and finance logs: files written out of the save (LoadFilesFromSavedGame). Each
// record's second number was one byte, two today; it is a profile number for the codes below,
// and the history codes of V:R's own and borrowed lines moved.

static BOOLEAN VRFinanceCodeNamesProfile( UINT8 ubCode )
{
	switch ( ubCode )
	{
		case HIRED_MERC: case MEDICAL_DEPOSIT: case PURCHASED_INSURANCE: case REDUCED_INSURANCE: case EXTENDED_INSURANCE:
		case CANCELLED_INSURANCE: case INSURANCE_PAYOUT: case EXTENDED_CONTRACT_BY_1_DAY: case EXTENDED_CONTRACT_BY_1_WEEK:
		case EXTENDED_CONTRACT_BY_2_WEEKS: case FULL_MEDICAL_REFUND: case PARTIAL_MEDICAL_REFUND: case NO_MEDICAL_REFUND:
		case TRANSFER_FUNDS_TO_MERC: case TRANSFER_FUNDS_FROM_MERC: case PAYMENT_TO_NPC: case PURCHASED_ITEM_FROM_DEALER:
		case MERC_DEPOSITED_MONEY_TO_PLAYER_ACCOUNT:
			return( TRUE );
	}
	return( FALSE );
}

static BOOLEAN VRHistoryCodeNamesProfile( UINT8 ubCode )
{
	switch ( ubCode )
	{
		case HISTORY_HIRED_MERC_FROM_AIM: case HISTORY_MERC_KILLED: case HISTORY_HIRED_MERC_FROM_MERC: case HISTORY_PURCHASED_INSURANCE:
		case HISTORY_CANCELLED_INSURANCE: case HISTORY_INSURANCE_CLAIM_PAYOUT: case HISTORY_EXTENDED_CONTRACT_1_DAY:
		case HISTORY_EXTENDED_CONTRACT_1_WEEK: case HISTORY_EXTENDED_CONTRACT_2_WEEK: case HISTORY_MERC_FIRED: case HISTORY_MERC_QUIT:
		case HISTORY_MERC_MARRIED_OFF: case HISTORY_MERC_CONTRACT_EXPIRED: case HISTORY_RPC_JOINED_TEAM: case HISTORY_LOST_BOXING:
		case HISTORY_WON_BOXING: case HISTORY_DISQUALIFIED_BOXING: case HISTORY_NPC_KILLED: case HISTORY_MERC_KILLED_CHARACTER:
			return( TRUE );
	}
	return( FALSE );
}

// Rewrites a log file: uiHeader bytes kept, then records of uiOldRecord bytes whose byte 1 (the
// second number) becomes two bytes.
static BOOLEAN VRRewriteOldLog( const char* szFile, UINT32 uiHeader, UINT32 uiOldRecord, BOOLEAN fHistory )
{
	HWFILE hFile = FileOpen( (STR)szFile, FILE_ACCESS_READ | FILE_OPEN_EXISTING, FALSE );
	if ( !hFile )
		return( TRUE );		// no log yet
	const UINT32 uiSize = FileGetSize( hFile );
	std::vector<UINT8> old( uiSize );
	UINT32 uiRead = 0;
	const BOOLEAN fRead = ( uiSize == 0 ) || ( FileRead( hFile, &old[0], uiSize, &uiRead ) && uiRead == uiSize );
	FileClose( hFile );
	if ( !fRead || uiSize < uiHeader || ( uiSize - uiHeader ) % uiOldRecord != 0 )
		return( FALSE );

	std::vector<UINT8> out( old.begin(), old.begin() + uiHeader );
	for ( UINT32 o = uiHeader; o < uiSize; o += uiOldRecord )
	{
		UINT8 ubCode = old[ o ];
		ProfileID usSecond = old[ o + 1 ];
		if ( fHistory )
		{
			if ( VRHistoryCodeNamesProfile( ubCode ) )
				usSecond = VROldProfileNumber( usSecond );
			else if ( ubCode == HISTORY_QUEST_STARTED || ubCode == HISTORY_QUEST_FINISHED )
				usSecond = VROldQuestNumber( usSecond );
			ubCode = VROldHistoryCode( ubCode );
		}
		else
		{
			if ( ubCode == 32 )		// old V:R's "paid a dealer for repairs": 1.13 has no such line, the nearest is a purchase from him
				ubCode = PURCHASED_ITEM_FROM_DEALER;
			if ( VRFinanceCodeNamesProfile( ubCode ) )
				usSecond = VROldProfileNumber( usSecond );
		}
		out.push_back( ubCode );
		out.push_back( (UINT8)( usSecond & 0xFF ) );
		out.push_back( (UINT8)( usSecond >> 8 ) );
		out.insert( out.end(), old.begin() + o + 2, old.begin() + o + uiOldRecord );
	}

	hFile = FileOpen( (STR)szFile, FILE_ACCESS_WRITE | FILE_CREATE_ALWAYS, FALSE );
	if ( !hFile )
		return( FALSE );
	UINT32 uiWritten = 0;
	const BOOLEAN fWritten = out.empty() || ( FileWrite( hFile, &out[0], (UINT32)out.size(), &uiWritten ) && uiWritten == out.size() );
	FileClose( hFile );
	return( fWritten );
}

BOOLEAN VRRewriteOldFinancesAndHistory( void )
{
	// finances: the balance (4 bytes), then code, second number, date, amount, balance
	// history: code, second number, date, x, y, z, colour
	if ( !VRRewriteOldLog( FINANCES_DATA_FILE, 4, 14, FALSE ) || !VRRewriteOldLog( HISTORY_DATA_FILE, 0, 12, TRUE ) )
	{
		gfBufferLoadFailed = TRUE;
		return( FALSE );
	}
	return( TRUE );
}

// ---------------------------------------------------------------------------------------------
// Email (layout-2, section 4). Run at the end of the load, when the emails' kinds (the block
// "New Email Data") are known.

// V:R's own records were 1000 lower in the old executable's Email.edt; the old numbers of the
// cheated buyers' and the conman's emails were also off (VRStoryNumbers.h).
static UINT16 VROldEmailRecord( UINT16 usOld )
{
	if ( usOld == 450 )		return( VR_EMAIL_FARMER_CHEATED );
	if ( usOld == 460 )		return( VR_EMAIL_CIA_CHEATED );
	if ( usOld == 465 )		return( VR_EMAIL_CONMAN_SPOTTED_1 );
	if ( usOld == 470 )		return( VR_EMAIL_CONMAN_SPOTTED_2 );
	if ( usOld == 475 )		return( VR_EMAIL_CONMAN_SPOTTED_3 );
	if ( usOld >= 233 && usOld < 450 )
		return( (UINT16)( usOld + VR_EMAIL_SHIFT ) );
	return( usOld );
}

void VRResolveOldEmails( void )
{
	if ( !pEmailList )
		return;

	for ( EmailPtr pEmail = pEmailList->Next; pEmail; pEmail = pEmail->Next )
	{
		const UINT32 uiKind = ( pEmail->iId >= 0 && pEmail->iId < EMAIL_VAL ) ? gEmailT[ pEmail->iId ].EmailVersion : TYPE_EMAIL_EMAIL_EDT;

		if ( uiKind == TYPE_EMAIL_AIM_AVAILABLE || uiKind == TYPE_EMAIL_MERC_LEVEL_UP )
		{
			// these keep the merc's profile in all three
			pEmail->usOffset = VROldProfileNumber( pEmail->usOffset );
			pEmail->usLength = VROldProfileNumber( pEmail->usLength );
			pEmail->ubSender = VROldProfileNumber( pEmail->ubSender );
			continue;
		}

		pEmail->usOffset = VROldEmailRecord( pEmail->usOffset );

		if ( uiKind == TYPE_EMAIL_EMAIL_EDT_NAME_MERC )
			pEmail->ubSender = VROldProfileNumber( pEmail->ubSender );
		else if ( pEmail->ubSender == 61 )
			pEmail->ubSender = VR_SENDER_WEEKLY_LEAKS;
		else if ( pEmail->ubSender == 62 )
			pEmail->ubSender = VR_SENDER_FARMER_BUYER;
		else if ( pEmail->ubSender == 63 )
			pEmail->ubSender = VR_SENDER_CIA_BUYER;

		// A.I.M.'s and the insurance company's notices about a merc name him in their second number
		if ( ( pEmail->ubSender == AIM_SITE || pEmail->ubSender == INSURANCE_COMPANY ) && pEmail->uiSecondData < 256 )
			pEmail->uiSecondData = VROldProfileNumber( pEmail->uiSecondData );
	}
}
