#include "VRCivVoices.h"
#include "VRCivGroups.h"
#include "VRForemen.h"
#include "Civ Quotes.h"
#include "strategicmap.h"
#include "Soldier Control.h"
#include "Animation Data.h"
#include "Overhead.h"
#include "FileMan.h"
#include "random.h"
#include "GameSettings.h"
#include <stdio.h>
#include <string.h>

// ---------------------------------------------------------------------------------------
// Battle sounds

// V:R's sets, by the number in the file names
enum
{
	SOUNDSET_CIA_OPERATIVES_A	= 101,
	SOUNDSET_COCKEYE_THUGS		= 102,
	SOUNDSET_HICKS_MEN			= 103,
	SOUNDSET_HICKS_WOMEN		= 104,
	SOUNDSET_KINGPIN			= 105,
	SOUNDSET_MILITIA_MEN		= 106,
	SOUNDSET_MILITIA_WOMEN		= 107,
	SOUNDSET_TRACONA_OPERATIVES	= 108,
	SOUNDSET_TRACONIAN_ARMY		= 109,
	SOUNDSET_WARDEN_MEN			= 110,
	SOUNDSET_WARDEN_WOMEN		= 111,
	SOUNDSET_CIA_OPERATIVES_B	= 112,

	SOUNDSET_NONE				= -1,	// V:R has no recording: 1.13's set stays
};

enum VoiceSex { VOICE_NONE, VOICE_MAN, VOICE_WOMAN };

// Whose voice a body has. The women are the bodies 1.13 gives its women's sets to.
// Children, animals, machines and vehicles have none of V:R's.
static VoiceSex VoiceOf( UINT8 ubBodyType )
{
	switch ( ubBodyType )
	{
		case REGMALE:
		case BIGMALE:
		case STOCKYMALE:
		case FATCIV:
		case MANCIV:
		case CRIPPLECIV:
			return( VOICE_MAN );

		case REGFEMALE:
		case MINICIV:
		case DRESSCIV:
			return( VOICE_WOMAN );
	}
	return( VOICE_NONE );
}

void VRChooseBattleSoundSet( SOLDIERTYPE* pSoldier )
{
	// a character with a profile has his own voice
	if ( pSoldier->ubProfile != NO_PROFILE )
		return;

	const VoiceSex sex = VoiceOf( pSoldier->ubBodyType );
	if ( sex == VOICE_NONE )
		return;

	INT32 iMen = SOUNDSET_NONE;
	INT32 iWomen = SOUNDSET_NONE;

	if ( pSoldier->bTeam == MILITIA_TEAM )
	{
		iMen = SOUNDSET_MILITIA_MEN;
		iWomen = SOUNDSET_MILITIA_WOMEN;
	}
	else
	{
		switch ( pSoldier->ubCivilianGroup )
		{
			case VR_CIA_OPERATIVES_GROUP:
				iMen = Random( 2 ) ? SOUNDSET_CIA_OPERATIVES_B : SOUNDSET_CIA_OPERATIVES_A;
				break;
			case VR_COCKEYE_THUGS_GROUP:
				iMen = SOUNDSET_COCKEYE_THUGS;
				break;
			case HICKS_CIV_GROUP:
				iMen = SOUNDSET_HICKS_MEN;
				iWomen = SOUNDSET_HICKS_WOMEN;
				break;
			case KINGPIN_CIV_GROUP:
			case VR_KINGPIN_FORT_GROUP:
				iMen = SOUNDSET_KINGPIN;
				break;
			case VR_TRACONA_OPERATIVES_GROUP:
				iMen = SOUNDSET_TRACONA_OPERATIVES;
				break;
			case VR_TRACONIAN_ARMY_GROUP:
				iMen = SOUNDSET_TRACONIAN_ARMY;
				break;
			case WARDEN_CIV_GROUP:
				iMen = SOUNDSET_WARDEN_MEN;
				iWomen = SOUNDSET_WARDEN_WOMEN;
				break;
		}

		// A group with men's recordings only: its women borrow those of the prison's
		// women guards (Andrzej, 5 Dec 2026). The old executable gave them the men's.
		if ( iMen != SOUNDSET_NONE && iWomen == SOUNDSET_NONE )
			iWomen = SOUNDSET_WARDEN_WOMEN;
	}

	const INT32 iSet = ( sex == VOICE_WOMAN ) ? iWomen : iMen;
	if ( iSet != SOUNDSET_NONE )
		pSoldier->ubBattleSoundID = (UINT8)iSet;
}

// ---------------------------------------------------------------------------------------
// Voice taunts

// Where a woman of a group with men's voices only takes her voice from: the prison's
// women guards (Andrzej, 5 Dec 2026). The old executable gave her a man's voice.
#define WOMEN_OF_MEN_ONLY_GROUPS	"Warden\\Female"

// The folder of a civilian group under Voice, and whether it is split into Male and
// Female below that. NULL for a group without a folder of its own.
static const CHAR8* GroupVoiceFolder( UINT8 ubCivilianGroup, BOOLEAN* pfBySex )
{
	*pfBySex = FALSE;

	switch ( ubCivilianGroup )
	{
		case WARDEN_CIV_GROUP:
			*pfBySex = TRUE;
			return( "Warden" );
		case KINGPIN_CIV_GROUP:
		case VR_KINGPIN_FORT_GROUP:			return( "Kingpin" );
		case HICKS_CIV_GROUP:				return( "Hale and Burton" );
		case VR_TRACONIAN_ARMY_GROUP:		return( "Traconian Army" );
		case VR_CIA_OPERATIVES_GROUP:		return( "CIA Operatives" );
		case VR_TRACONA_OPERATIVES_GROUP:	return( "Tracona Operatives" );
		case VR_COCKEYE_THUGS_GROUP:		return( "Cockeye Thugs" );
		case VR_CIA_STANLEY_GROUP:			return( "CIA Stanley" );
		case VR_TRACONA_DRAGON_GROUP:		return( "TracOps Dragon" );
	}
	return( NULL );
}

BOOLEAN VRVoiceTauntFolder( SOLDIERTYPE* pCiv, CHAR8* szFolder )
{
	CHAR8 szChosen[ 160 ];
	CHAR8 szFirstVoice[ 200 ];

	const BOOLEAN fWoman = ( pCiv->ubBodyType == REGFEMALE );
	const CHAR8* szSex = fWoman ? "Female" : "Male";

	if ( pCiv->bTeam == ENEMY_TEAM )
	{
		const CHAR8* szRank = "";
		switch ( pCiv->ubSoldierClass )
		{
			case SOLDIER_CLASS_ELITE:			szRank = "Elite\\";		break;
			case SOLDIER_CLASS_ARMY:			szRank = "Regular\\";	break;
			case SOLDIER_CLASS_ADMINISTRATOR:	szRank = "Admin\\";		break;
		}
		sprintf( szChosen, "Voice\\Army\\%s\\%s", szSex, szRank );
	}
	else if ( pCiv->bTeam == MILITIA_TEAM )
	{
		const CHAR8* szRank = "";
		switch ( pCiv->ubSoldierClass )
		{
			case SOLDIER_CLASS_ELITE_MILITIA:	szRank = "Elite\\";		break;
			case SOLDIER_CLASS_REG_MILITIA:		szRank = "Regular\\";	break;
			case SOLDIER_CLASS_GREEN_MILITIA:	szRank = "Green\\";		break;
		}
		sprintf( szChosen, "Voice\\Militia\\%s\\%s", szSex, szRank );
	}
	else if ( pCiv->bTeam == CIV_TEAM )
	{
		BOOLEAN fBySex = FALSE;
		const CHAR8* szGroup = GroupVoiceFolder( pCiv->ubCivilianGroup, &fBySex );

		if ( szGroup == NULL )
			sprintf( szChosen, "Voice\\Civilian\\%s\\", szSex );
		else if ( fBySex )
			sprintf( szChosen, "Voice\\%s\\%s\\", szGroup, szSex );
		else if ( fWoman )
			sprintf( szChosen, "Voice\\%s\\", WOMEN_OF_MEN_ONLY_GROUPS );	// the group has men's voices only
		else
			sprintf( szChosen, "Voice\\%s\\", szGroup );
	}
	else
	{
		return( FALSE );
	}

	// A voice is a numbered folder with at least the "alert" shout in it, which is how
	// 1.13 counts them. No first voice, no recordings.
	sprintf( szFirstVoice, "%s01\\alert.ogg", szChosen );
	if ( !FileExists( szFirstVoice ) )
		return( FALSE );

	strcpy( szFolder, szChosen );
	return( TRUE );
}

static CHAR8 gszLastHeardTaunt[ 260 ] = "";
static INT32 giHeardTaunts = 0;

BOOLEAN VRHeardVoiceTaunt( const CHAR8* szName )
{
	const size_t len = strlen( szName );

	// 1.13's layout anywhere in the name, as 1.13 asks; V:R's at its start:
	// Voice\<folder>\...\<number>\<shout>.ogg
	const BOOLEAN fTaunt = ( strstr( szName, "VoiceTaunts\\" ) != NULL ) ||
		( _strnicmp( szName, "Voice\\", 6 ) == 0 && len > 4 && _stricmp( szName + len - 4, ".ogg" ) == 0 );

	if ( fTaunt )
	{
		strncpy( gszLastHeardTaunt, szName, sizeof( gszLastHeardTaunt ) - 1 );
		gszLastHeardTaunt[ sizeof( gszLastHeardTaunt ) - 1 ] = '\0';
		++giHeardTaunts;
	}
	return( fTaunt );
}

const CHAR8* VRLastHeardVoiceTaunt( INT32* piCount )
{
	*piCount = giHeardTaunts;
	return( gszLastHeardTaunt );
}

// The groups whose members shout while still friendly: the old executable's list.
static BOOLEAN ShoutsWhileFriendly( UINT8 ubCivilianGroup )
{
	switch ( ubCivilianGroup )
	{
		case KINGPIN_CIV_GROUP:
		case VR_KINGPIN_FORT_GROUP:
		case HICKS_CIV_GROUP:
		case WARDEN_CIV_GROUP:
		case VR_TRACONIAN_ARMY_GROUP:
		case VR_CIA_OPERATIVES_GROUP:
		case VR_CIA_STANLEY_GROUP:
		case VR_TRACONA_OPERATIVES_GROUP:
		case VR_TRACONA_DRAGON_GROUP:
		case VR_COCKEYE_THUGS_GROUP:
			return( TRUE );
	}
	return( FALSE );
}

BOOLEAN VRFriendlyMemberTaunts( SOLDIERTYPE* pCiv, INT32 iTauntType, SOLDIERTYPE* pTarget )
{
	// as in 1.13, civilians shout only where taunts are spoken
	if ( !gTauntsSettings.fTauntVoice )
		return( FALSE );
	// a hostile member: 1.13's rule lets him shout already
	if ( pCiv->bTeam != CIV_TEAM || !pCiv->aiData.bNeutral || !ShoutsWhileFriendly( pCiv->ubCivilianGroup ) )
		return( FALSE );

	if ( pTarget != NULL )
	{
		// never at the player's mercs or militia, nor at a bystander: only at his own enemies
		if ( pTarget->bTeam == OUR_TEAM || pTarget->bTeam == MILITIA_TEAM || pTarget->bSide == gbPlayerNum )
			return( FALSE );
		if ( pTarget->bTeam == CIV_TEAM && pTarget->aiData.bNeutral )
			return( FALSE );
		return( TRUE );
	}

	// Nobody aimed at: only what happens to himself. A shout of alarm, a charge or a
	// retreat without a target would be about the player's mercs as often as not.
	switch ( iTauntType )
	{
		case TAUNT_GOT_HIT:
		case TAUNT_GOT_HIT_BLOODLOSS:
		case TAUNT_GOT_HIT_FALLROOF:
		case TAUNT_GOT_HIT_GAS:
		case TAUNT_GOT_HIT_EXPLOSION:
		case TAUNT_GOT_HIT_STRUCTURE_EXPLOSION:
		case TAUNT_GOT_BLINDED:
		case TAUNT_GOT_DEAFENED:
		case TAUNT_RELOAD:
		case TAUNT_OUT_OF_AMMO:
			return( TRUE );
	}
	return( FALSE );
}

// ---------------------------------------------------------------------------------------
// Civilian quotes

#define QUOTE_FILE_WARDEN_FRIENDLY	88
#define QUOTE_FILE_WARDEN_ENEMIES	89
#define QUOTE_FILE_RIG_WORKERS_NOT_FOR_PLAYER	86
#define QUOTE_FILE_RIG_WORKERS_FOR_PLAYER		87

BOOLEAN VRCivQuoteFile( SOLDIERTYPE* pCiv, UINT16* pusQuoteFile )
{
	// the guards of the prison
	if ( pCiv->ubCivilianGroup == WARDEN_CIV_GROUP )
	{
		*pusQuoteFile = pCiv->aiData.bNeutral ? QUOTE_FILE_WARDEN_FRIENDLY : QUOTE_FILE_WARDEN_ENEMIES;
		return( TRUE );
	}

	return( FALSE );
}

UINT16 VRMinersQuoteFile( UINT16 usQuoteFile )
{
	if ( !VRSectorHasOilRig( (UINT8)SECTOR( gWorldSectorX, gWorldSectorY ) ) )
		return( usQuoteFile );

	if ( usQuoteFile == CIV_QUOTE_MINERS_FOR_PLAYER )
		return( QUOTE_FILE_RIG_WORKERS_FOR_PLAYER );
	if ( usQuoteFile == CIV_QUOTE_MINERS_NOT_FOR_PLAYER )
		return( QUOTE_FILE_RIG_WORKERS_NOT_FOR_PLAYER );

	return( usQuoteFile );
}
