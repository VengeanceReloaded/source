// Old V:R saves (VROldSave.h): the numbers of the story, and the laptop's history and finance
// logs. docs/old-saves.md, "The number maps"; VRStoryNumbers.h has today's numbers and what
// each was in the old executable.

#include "VROldSave.h"
#include "VRLoadNotes.h"
#include "VRStoryNumbers.h"
#include "Quests.h"
#include "history.h"
#include "finances.h"
#include "FileMan.h"
#include "BufferMan.h"
#include "email.h"
#include "NPC.h"
#include "opplist.h"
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

// NPC actions of 1.13's that V:R's characters borrowed and have copies of today. V:R's own
// actions (800 to 816) kept their numbers.
static const VROldStoryCopy gVROldActionCopies[] = {
	{ 269, VR_NPC_ACTION_HISTORY_TNT }, { 234, VR_NPC_ACTION_START_TIMER_ON_HANK_GOING_OUT_OF_BUSINESS },
	{ 235, VR_NPC_ACTION_HANK_GOING_BACK_IN_BUSINESS }, { 276, VR_NPC_ACTION_HISTORY_HANK_OUT_OF_BUSINESS },
	{ 278, VR_NPC_ACTION_HISTORY_HANK }, { 226, VR_NPC_ACTION_TRIGGER_MARRY_DICK_PROMPT },
	{ 227, VR_NPC_ACTION_HAVE_MARRIED_NPC_LEAVE_TEAM }, { 136, VR_NPC_ACTION_ADD_PACOS_TO_WORLD },
	{ 140, VR_NPC_ACTION_MANUEL_DIES }, { 257, VR_NPC_ACTION_24_HOURS_SINCE_PACOS_RESCUED },
	{ 195, VR_NPC_ACTION_CALU_GIVEN_MONEY_INITIALLY }, { 196, VR_NPC_ACTION_CALU_GIVEN_MONEY },
	{ 288, VR_NPC_ACTION_HISTORY_CALU },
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

UINT16 VROldNPCAction( UINT16 usOld )		{ return( VRMapStoryNumber( gVROldActionCopies, usOld ) ); }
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
		VRLoadFails( "the finance or history log could not be written again" );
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
	for ( EmailPtr pEmail = pEmailList; pEmail; pEmail = pEmail->Next )
	{
		const UINT32 uiKind = pEmail->EmailVersion;

		if ( pEmail->iCurrentIMPPosition >= 0 )		// whose I.M.P. results it brings
			pEmail->iCurrentIMPPosition = VROldProfileNumber( pEmail->iCurrentIMPPosition );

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

// ---------------------------------------------------------------------------------------------
// The characters' script records (layout-2, section 12, and layout-3, section 13). The old
// save holds the old executable's records, with its numbers of profiles, facts, quests, items
// and actions. Today's scripts are the converted ones, so each character's script is loaded
// under his number today and only the marks of what he has already said are carried over, by
// record number.

extern NPCQuoteInfo* gpNPCQuoteInfoArray[ NUM_PROFILES ];		// TacticalAI/NPC.cpp
extern NPCQuoteInfo* gpBackupNPCQuoteInfoArray[ NUM_PROFILES ];
#define VR_OLD_CIVQUOTE_SECTORS	20
extern NPCQuoteInfo* gpCivQuoteInfoArray[ VR_OLD_CIVQUOTE_SECTORS ];
extern NPCQuoteInfo* LoadQuoteFile( ProfileID ubNPC );
extern NPCQuoteInfo* LoadCivQuoteFile( UINT8 ubIndex );

static_assert( sizeof( NPCQuoteInfo ) == 40, "a script record was 40 bytes" );

// Where an old script record of a character is in his script today, -1 when it has no place there.
// All but five characters kept every record's number (the data session's comparison of the 139 old
// scripts with today's, 21 December 2026). uiOldProfile is his old number; VR_NOT_A_CHARACTER for
// the townspeople's scripts.
#define VR_NOT_A_CHARACTER	0xFFFF

static INT32 VROldScriptRecord( UINT32 uiOldProfile, UINT32 uiRecord )
{
	switch ( uiOldProfile )
	{
		case 101:	// Bubba, Iggy and Morris have new scripts: nothing in them has been said
		case 140:
		case 141:
			return( -1 );

		case 202:	// Dwight: rearranged with the Conman affair; his old record 20 was empty
			switch ( uiRecord )
			{
				case 0:		return( 17 );
				case 17:	return( 0 );
				case 14:	return( 16 );
				case 15:	return( 14 );
				case 16:	return( 15 );
				case 20:	return( -1 );
			}
			break;

		case 97:	// Skyrider: 14 is a new line today; his old 19 was garbage
			if ( uiRecord == 14 )
				return( 19 );
			if ( uiRecord == 19 )
				return( -1 );
			break;
	}
	return( (INT32)uiRecord );
}

static void VRCopySaidMarks( NPCQuoteInfo* pNew, const NPCQuoteInfo* pOld, UINT32 uiOldProfile )
{
	if ( !pNew )
		return;
	for ( UINT32 i = 0; i < NUM_NPC_QUOTE_RECORDS; ++i )
	{
		const INT32 iNew = VROldScriptRecord( uiOldProfile, i );
		if ( iNew >= 0 && ( pOld[ i ].fFlags & QUOTE_FLAG_SAID ) )
			pNew[ iNew ].fFlags |= QUOTE_FLAG_SAID;
	}
}

BOOLEAN VRLoadOldNPCInfo( CHAR8** ppBuffer )
{
	VRNoteOldBlock( "NPC records", ppBuffer );
	static NPCQuoteInfo old[ NUM_NPC_QUOTE_RECORDS ];

	for ( UINT32 p = 0; p < NUM_PROFILES; ++p )
	{
		if ( gpNPCQuoteInfoArray[ p ] )
		{
			MemFree( gpNPCQuoteInfoArray[ p ] );
			gpNPCQuoteInfoArray[ p ] = NULL;
		}
	}

	for ( UINT32 cnt = 0; cnt < 255; ++cnt )
	{
		UINT8 ubLoadQuote = 0;
		if ( !LoadDataFromBuffer( &ubLoadQuote, *ppBuffer, sizeof( ubLoadQuote ), "old NPC quote flag" ) )
			return( FALSE );
		if ( !ubLoadQuote )
			continue;
		if ( !LoadDataFromBuffer( old, *ppBuffer, sizeof( old ), "old NPC quotes" ) )
			return( FALSE );

		const ProfileID target = VROldProfileNumber( cnt );
		if ( target >= NUM_PROFILES || gpNPCQuoteInfoArray[ target ] )
			continue;
		gpNPCQuoteInfoArray[ target ] = LoadQuoteFile( target );
		VRCopySaidMarks( gpNPCQuoteInfoArray[ target ], old, cnt );
	}

	for ( UINT32 cnt = 0; cnt < VR_OLD_CIVQUOTE_SECTORS; ++cnt )
	{
		UINT8 ubLoadQuote = 0;
		if ( !LoadDataFromBuffer( &ubLoadQuote, *ppBuffer, sizeof( ubLoadQuote ), "old civ quote flag" ) )
			return( FALSE );
		if ( gpCivQuoteInfoArray[ cnt ] )
		{
			MemFree( gpCivQuoteInfoArray[ cnt ] );
			gpCivQuoteInfoArray[ cnt ] = NULL;
		}
		if ( !ubLoadQuote )
			continue;
		if ( !LoadDataFromBuffer( old, *ppBuffer, sizeof( old ), "old civ quotes" ) )
			return( FALSE );
		gpCivQuoteInfoArray[ cnt ] = LoadCivQuoteFile( (UINT8)cnt );
		VRCopySaidMarks( gpCivQuoteInfoArray[ cnt ], old, VR_NOT_A_CHARACTER );
	}

	return( !gfBufferLoadFailed );
}

// The backups of the scripts of characters who joined the team: read past; 1.13 makes a new
// backup from today's script the next time it needs one (EnsureQuoteFileLoaded).
BOOLEAN VRLoadOldBackedUpNPCInfo( CHAR8** ppBuffer )
{
	VRNoteOldBlock( "NPC backups", ppBuffer );
	static NPCQuoteInfo old[ NUM_NPC_QUOTE_RECORDS ];
	for ( UINT32 p = 0; p < NUM_PROFILES; ++p )
	{
		if ( gpBackupNPCQuoteInfoArray[ p ] )
		{
			MemFree( gpBackupNPCQuoteInfoArray[ p ] );
			gpBackupNPCQuoteInfoArray[ p ] = NULL;
		}
	}
	for ( UINT32 cnt = 0; cnt < 255; ++cnt )
	{
		UINT8 ubLoadQuote = 0;
		if ( !LoadDataFromBuffer( &ubLoadQuote, *ppBuffer, sizeof( ubLoadQuote ), "old NPC backup flag" ) )
			return( FALSE );
		if ( ubLoadQuote && !LoadDataFromBuffer( old, *ppBuffer, sizeof( old ), "old NPC backup" ) )
			return( FALSE );
	}
	return( TRUE );
}

// ---------------------------------------------------------------------------------------------
// Who saw whom (layout-2, section 10): sized by the old 254 soldier slots. Started empty, as in
// a sector nobody has looked at yet; it is worked out again when a sector is loaded.

#define VR_OLD_OPPLIST_BYTES	201952

BOOLEAN VRLoadOldOppList( CHAR8** ppBuffer )
{
	VRNoteOldBlock( "Sight lists", ppBuffer );
	InitOpponentKnowledgeSystem();
	if ( ( *ppBuffer - gpLoadBufferStart ) + VR_OLD_OPPLIST_BYTES > giLoadBufferSize )
	{
		VRLoadFails( "the sight lists are cut short" );
		return( FALSE );
	}
	*ppBuffer += VR_OLD_OPPLIST_BYTES;
	return( TRUE );
}

// ---------------------------------------------------------------------------------------------
// The file of the script records' changing parts (layout-2, section 14): 50 records of 12 bytes
// per character, the character's place in the file being his profile number less FIRST_RPC;
// 255 characters then, NUM_PROFILES today. Written again in full: today's script of each
// character with the "said" marks of his old records.

#define VR_NPC_TEMP_QUOTE_FILE	"Temp\\NpcQuote.tmp"

struct VRTempNPCQuote { UINT16 usFlags; INT16 sRequiredItem; INT32 sRequiredGridNo; INT32 usGoToGridNo; };
static_assert( sizeof( VRTempNPCQuote ) == 12, "a record of the NPC quote file" );

BOOLEAN VRRebuildOldNpcTempQuoteFile( void )
{
	std::vector<UINT8> old;
	HWFILE hFile = FileOpen( VR_NPC_TEMP_QUOTE_FILE, FILE_ACCESS_READ | FILE_OPEN_EXISTING, FALSE );
	if ( hFile )
	{
		const UINT32 uiSize = FileGetSize( hFile );
		old.resize( uiSize );
		UINT32 uiRead = 0;
		if ( uiSize && ( !FileRead( hFile, &old[0], uiSize, &uiRead ) || uiRead != uiSize ) )
			old.clear();
		FileClose( hFile );
	}
	const UINT32 uiChunk = sizeof( VRTempNPCQuote ) * NUM_NPC_QUOTE_RECORDS;
	const UINT32 uiOldChunks = (UINT32)old.size() / uiChunk;

	// which old character each of today's numbers was
	std::vector<INT32> oldOf( NUM_PROFILES + FIRST_RPC, -1 );
	for ( UINT32 q = 0; q < 255; ++q )
	{
		const ProfileID p = VROldProfileNumber( q );
		if ( p < oldOf.size() && oldOf[ p ] < 0 )
			oldOf[ p ] = (INT32)q;
	}

	hFile = FileOpen( VR_NPC_TEMP_QUOTE_FILE, FILE_ACCESS_WRITE | FILE_CREATE_ALWAYS, FALSE );
	if ( !hFile )
		return( FALSE );

	BOOLEAN fOK = TRUE;
	for ( UINT32 c = 0; c < NUM_PROFILES && fOK; ++c )
	{
		VRTempNPCQuote records[ NUM_NPC_QUOTE_RECORDS ];
		memset( records, 0, sizeof( records ) );

		const UINT32 p = c + FIRST_RPC;
		if ( p < NUM_PROFILES )
		{
			NPCQuoteInfo* pScript = gpNPCQuoteInfoArray[ p ];
			NPCQuoteInfo* pLoaded = NULL;
			if ( !pScript )
				pScript = pLoaded = LoadQuoteFile( (ProfileID)p );
			if ( pScript )
			{
				const INT32 q = oldOf[ p ];
				const UINT32 uiOldChunk = ( q >= FIRST_RPC ) ? (UINT32)( q - FIRST_RPC ) : uiOldChunks;
				for ( UINT32 r = 0; r < NUM_NPC_QUOTE_RECORDS; ++r )
				{
					records[ r ].usFlags = pScript[ r ].fFlags;
					records[ r ].sRequiredItem = pScript[ r ].sRequiredItem;
					records[ r ].sRequiredGridNo = pScript[ r ].sRequiredGridNo;
					records[ r ].usGoToGridNo = pScript[ r ].usGoToGridNo;
				}
				if ( uiOldChunk < uiOldChunks )
				{
					const VRTempNPCQuote* pOld = (const VRTempNPCQuote*)&old[ uiOldChunk * uiChunk ];
					for ( UINT32 r = 0; r < NUM_NPC_QUOTE_RECORDS; ++r )
					{
						const INT32 iNew = VROldScriptRecord( (UINT32)q, r );
						if ( iNew >= 0 && ( pOld[ r ].usFlags & QUOTE_FLAG_SAID ) )
							records[ iNew ].usFlags |= QUOTE_FLAG_SAID;
					}
				}
			}
			if ( pLoaded )
				MemFree( pLoaded );
		}

		UINT32 uiWritten = 0;
		fOK = FileWrite( hFile, records, sizeof( records ), &uiWritten ) && uiWritten == sizeof( records );
	}
	FileClose( hFile );

	if ( !fOK )
		VRLoadFails( "the file of the script records could not be written" );
	return( fOK );
}
