#include "VRUnjam.h"
#include "VRText.h"
#include "Soldier Control.h"
#include "Soldier Profile.h"
#include "Overhead.h"
#include "Items.h"
#include "Item Types.h"
#include "Weapons.h"
#include "Points.h"
#include "SkillCheck.h"
#include "Campaign.h"
#include "Sound Control.h"
#include "Interface.h"
#include "Interface Items.h"
#include "popup_class.h"
#include "GameSettings.h"
#include "Random.h"
#include <string>
#include <vector>
#include <stdlib.h>
#include <stdio.h>

// the item description box's merc and item (Tactical/Interface Items.cpp)
extern SOLDIERTYPE* gpItemDescSoldier;
extern OBJECTTYPE* gpItemDescObject;

// old V:R's GetUnjamAP (Tactical/Points.cpp of its source)
INT16 VRUnjamAP( SOLDIERTYPE* pSoldier, OBJECTTYPE* pObj )
{
	if ( !pSoldier || !pObj )
		return( 0 );

	const UINT16 usClass = Item[ pObj->usItem ].ubClassIndex;
	INT16 sManualAP = Weapon[ usClass ].APsToReloadManually;

	if ( !sManualAP )
		return( (INT16)APBPConstants[ AP_UNJAM ] );

	// modify by ini values
	if ( Item[ pObj->usItem ].usItemClass == IC_GUN )
		sManualAP = (INT16)( sManualAP * gItemSettings.fAPtoReloadManuallyModifierGun[ Weapon[ pObj->usItem ].ubWeaponType ] );
	else if ( Item[ pObj->usItem ].usItemClass == IC_LAUNCHER )
		sManualAP = (INT16)( sManualAP * gItemSettings.fAPtoReloadManuallyModifierLauncher );

	if ( gGameOptions.fNewTraitSystem )
	{
		const UINT8 ubType = Weapon[ usClass ].ubWeaponType;

		// the Sniper trait makes chambering a round faster, the Ranger trait pumping a shotgun
		if ( ( ubType == GUN_SN_RIFLE || ubType == GUN_RIFLE ) && HAS_SKILL_TRAIT( pSoldier, SNIPER_NT ) )
			sManualAP = (INT16)( ( sManualAP * ( 100 - gSkillTraitValues.ubSNChamberRoundAPsReduction * NUM_SKILL_TRAITS( pSoldier, SNIPER_NT ) ) ) / 100 );
		else if ( ubType == GUN_SHOTGUN && HAS_SKILL_TRAIT( pSoldier, RANGER_NT ) )
			sManualAP = (INT16)( ( sManualAP * ( 100 - gSkillTraitValues.ubRAPumpShotgunsAPsReduction * NUM_SKILL_TRAITS( pSoldier, RANGER_NT ) ) ) / 100 );
	}

	return( sManualAP );
}

// the gun the key acts on: the one in the main hand, or its underbarrel gun in that fire mode
static OBJECTTYPE* KeyGun( SOLDIERTYPE* pSoldier )
{
	if ( !pSoldier || !pSoldier->inv[ HANDPOS ].exists() )
		return( NULL );

	OBJECTTYPE* pObj = pSoldier->GetUsedWeapon( &pSoldier->inv[ HANDPOS ] );
	if ( !pObj || !pObj->exists() || Item[ pObj->usItem ].usItemClass != IC_GUN || EXPLOSIVE_GUN( pObj->usItem ) )
		return( NULL );

	return( pObj );
}

static BOOLEAN IsJammed( OBJECTTYPE* pObj )
{
	return( pObj && Item[ pObj->usItem ].usItemClass == IC_GUN && !EXPLOSIVE_GUN( pObj->usItem ) && (*pObj)[0]->data.gun.bGunAmmoStatus < 0 );
}

// one round goes out unfired: from the external feed if the settings use one, else from the magazine
static void LoseRound( SOLDIERTYPE* pSoldier, OBJECTTYPE* pObj )
{
	if ( (*pObj)[0]->data.gun.ubGunShotsLeft == 0 )
		return;

	if ( gGameExternalOptions.ubExternalFeeding > 0 && DeductBulletViaExternalFeeding( pSoldier, pObj ) )
		return;

	if ( (*pObj)[0]->data.gun.ubGunShotsLeft != 0 )
		(*pObj)[0]->data.gun.ubGunShotsLeft--;
}

// the gun's lock-and-load sound, or its manual reload sound when it is chambered by hand
static void ActionSound( SOLDIERTYPE* pSoldier, OBJECTTYPE* pObj )
{
	const UINT16 usClass = Item[ pObj->usItem ].ubClassIndex;
	const UINT32 uiSound = Weapon[ usClass ].APsToReloadManually ? Weapon[ usClass ].ManualReloadSound : Weapon[ usClass ].sLocknLoadSound;

	PlayJA2Sample( uiSound, RATE_11025, SoundVolume( HIGHVOLUME, pSoldier->sGridNo ), 1, SoundDir( pSoldier->sGridNo ) );
}

// The last try's outcome, for the test: -1 none (no points), 0 failed, 1 cleared; the roll's result.
static INT32 giLastOutcome = -1;
static INT32 giLastSkillResult = 0;
static INT32 giLastChanceMod = 0;

// A try at clearing a jam, old V:R's code for the key and the menu. TRUE if the merc had the points.
static BOOLEAN TryUnjam( SOLDIERTYPE* pSoldier, OBJECTTYPE* pObj, BOOLEAN fDisplayMessage )
{
	giLastOutcome = -1;

	const INT16 sAP = VRUnjamAP( pSoldier, pObj );
	if ( !EnoughPoints( pSoldier, sAP, APBPConstants[ BP_UNJAM ], fDisplayMessage ) )
		return( FALSE );

	DeductPoints( pSoldier, sAP, APBPConstants[ BP_UNJAM ] );

	INT8 bChanceMod;
	if ( Weapon[ pObj->usItem ].EasyUnjam )
		bChanceMod = 100;
	else
		bChanceMod = (INT8)( GetReliability( pObj ) * 4 );

	const INT32 iResult = SkillCheck( pSoldier, UNJAM_GUN_CHECK, bChanceMod );
	giLastSkillResult = iResult;
	giLastChanceMod = bChanceMod;

	if ( iResult > 0 )
	{
		// cleared
		(*pObj)[0]->data.gun.bGunAmmoStatus *= -1;
		LoseRound( pSoldier, pObj );

		// MECHANICAL/DEXTERITY GAIN: unjammed a gun (no experience from an easily unjammable one)
		if ( bChanceMod < 100 )
		{
			StatChange( pSoldier, MECHANAMT, 5, FALSE );
			StatChange( pSoldier, DEXTAMT, 5, FALSE );
		}

		if ( Random( 2 ) )
			pSoldier->DoMercBattleSound( BATTLE_SOUND_HUMM );
		else
			pSoldier->DoMercBattleSound( BATTLE_SOUND_COOL1 );

		giLastOutcome = 1;
	}
	else
	{
		// possibly damage the gun
		if ( (*pObj)[0]->data.objectStatus > 0 &&
			(INT32)Random( 100 ) > (*pObj)[0]->data.objectStatus + GetReliability( pObj ) * 4 )
		{
			(*pObj)[0]->data.objectStatus--;
			pSoldier->DoMercBattleSound( BATTLE_SOUND_CURSE1 );
		}

		giLastOutcome = 0;
	}

	ActionSound( pSoldier, pObj );
	DirtyMercPanelInterface( pSoldier, DIRTYLEVEL2 );
	return( TRUE );
}

void VRUnjamKey( SOLDIERTYPE* pSoldier )
{
	OBJECTTYPE* pObj = KeyGun( pSoldier );
	if ( !pObj )
		return;

	const INT16 sAP = VRUnjamAP( pSoldier, pObj );
	const UINT16 usClass = Item[ pObj->usItem ].ubClassIndex;

	if ( IsJammed( pObj ) )
	{
		TryUnjam( pSoldier, pObj, TRUE );
	}
	else if ( Weapon[ usClass ].APsToReloadManually &&
		(*pObj)[0]->data.gun.ubGunShotsLeft &&
		!( (*pObj)[0]->data.gun.ubGunState & GS_CARTRIDGE_IN_CHAMBER ) )
	{
		// a gun chambered by hand: chamber a round
		if ( EnoughPoints( pSoldier, sAP, 0, TRUE ) )
		{
			DeductPoints( pSoldier, sAP, 0 );

			(*pObj)[0]->data.gun.ubGunState |= GS_CARTRIDGE_IN_CHAMBER;
			(*pObj)[0]->data.gun.ubGunState &= ~GS_WEAPON_BEING_RELOADED;

			PlayJA2Sample( Weapon[ usClass ].ManualReloadSound, RATE_11025, SoundVolume( HIGHVOLUME, pSoldier->sGridNo ), 1, SoundDir( pSoldier->sGridNo ) );
		}
	}
	else
	{
		// work the action: a round goes out unfired
		if ( EnoughPoints( pSoldier, sAP, APBPConstants[ BP_UNJAM ], TRUE ) )
		{
			DeductPoints( pSoldier, sAP, APBPConstants[ BP_UNJAM ] );
			LoseRound( pSoldier, pObj );
			ActionSound( pSoldier, pObj );
		}
	}

	DirtyMercPanelInterface( pSoldier, DIRTYLEVEL2 );
}

// the menu's entry: its text, whether the merc has the points, and what choosing it does
static void MenuText( SOLDIERTYPE* pSoldier, OBJECTTYPE* pObj, CHAR16* szText, size_t uiLength )
{
	const INT16 sAP = VRUnjamAP( pSoldier, pObj );

	if ( sAP > 0 && ( gTacticalStatus.uiFlags & INCOMBAT ) && ( gTacticalStatus.uiFlags & TURNBASED ) )
		swprintf( szText, uiLength, VRText( VR_TEXT_UNJAM_AP ), sAP );
	else
		swprintf( szText, uiLength, L"%s", VRText( VR_TEXT_UNJAM ) );
}

static bool MenuAvailable( OBJECTTYPE* pObj )
{
	if ( !pObj || !gpItemDescSoldier )
		return( false );

	return( EnoughPoints( gpItemDescSoldier, VRUnjamAP( gpItemDescSoldier, pObj ), APBPConstants[ BP_UNJAM ], FALSE ) != FALSE );
}

static BOOLEAN MenuUnjam( SOLDIERTYPE* pSoldier, OBJECTTYPE* pObj )
{
	if ( !pSoldier || !IsJammed( pObj ) )
		return( FALSE );

	return( TryUnjam( pSoldier, pObj, FALSE ) );
}

static void MenuChosen( void )
{
	if ( gItemDescTransformPopup != NULL && gfItemDescTransformPopupInitialized == TRUE )
		gItemDescTransformPopup->hide();

	MenuUnjam( gpItemDescSoldier, gpItemDescObject );

	if ( InItemDescriptionBox() )
		RenderItemDescriptionBox();
}

void VRUnjamAddMenuOption( POPUP* pPopup, BOOLEAN& fFound )
{
	if ( !pPopup || !gpItemDescObject || !IsJammed( gpItemDescObject ) )
		return;

	CHAR16 szText[ 128 ];
	MenuText( gpItemDescSoldier, gpItemDescObject, szText, sizeof( szText ) / sizeof( szText[0] ) );

	POPUP_OPTION* pOption = new POPUP_OPTION( std::wstring( szText ), new popupCallbackFunction<void, void>( &MenuChosen ) );
	pOption->setAvail( new popupCallbackFunction<bool, OBJECTTYPE*>( &MenuAvailable, gpItemDescObject ) );
	pPopup->addOption( *pOption );
	fFound = TRUE;
}

//**********************************************************************************************
// The test step "unjam" (VRTest.h)
//**********************************************************************************************

static std::vector<std::string> Words( const char* szLine )
{
	std::vector<std::string> words;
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
	return( words );
}

static SOLDIERTYPE* Merc( const std::vector<std::string>& words, size_t i )
{
	if ( words.size() <= i )
		return( NULL );
	const int iProfile = atoi( words[ i ].c_str() );
	if ( iProfile < 0 || iProfile >= NUM_PROFILES )
		return( NULL );
	return( FindSoldierByProfileID( (ProfileID)iProfile, FALSE ) );
}

static void State( SOLDIERTYPE* pSoldier, const char* szLabel, VRUnjamLog Log )
{
	OBJECTTYPE* pObj = KeyGun( pSoldier );
	if ( !pObj )
	{
		Log( "UNJAM state %s: %d holds no gun the key acts on (main hand item %d)", szLabel, (INT32)pSoldier->ubProfile, (INT32)pSoldier->inv[ HANDPOS ].usItem );
		return;
	}

	const UINT16 usClass = Item[ pObj->usItem ].ubClassIndex;
	Log( "UNJAM state %s: merc %d gun %d jammed %d ammostatus %d shots %d chambered %d condition %d reliability %d easyunjam %d manualAP %d unjamAP %d BP %d | AP %d breath %d mech %d dex %d | combat %d turnbased %d",
		szLabel, (INT32)pSoldier->ubProfile, (INT32)pObj->usItem, (INT32)IsJammed( pObj ),
		(INT32)(*pObj)[0]->data.gun.bGunAmmoStatus, (INT32)(*pObj)[0]->data.gun.ubGunShotsLeft,
		(INT32)( ( (*pObj)[0]->data.gun.ubGunState & GS_CARTRIDGE_IN_CHAMBER ) != 0 ),
		(INT32)(*pObj)[0]->data.objectStatus, (INT32)GetReliability( pObj ), (INT32)Weapon[ pObj->usItem ].EasyUnjam,
		(INT32)Weapon[ usClass ].APsToReloadManually, (INT32)VRUnjamAP( pSoldier, pObj ), (INT32)APBPConstants[ BP_UNJAM ],
		(INT32)pSoldier->bActionPoints, (INT32)pSoldier->bBreath, (INT32)pSoldier->stats.bMechanical, (INT32)pSoldier->stats.bDexterity,
		(INT32)( ( gTacticalStatus.uiFlags & INCOMBAT ) != 0 ), (INT32)( ( gTacticalStatus.uiFlags & TURNBASED ) != 0 ) );
}

void VRUnjamTest( const char* szLine, VRUnjamLog Log )
{
	// "sweep unjam ..." hands on its whole line
	std::vector<std::string> words = Words( szLine );
	if ( !words.empty() && words[0] == "unjam" )
		words.erase( words.begin() );
	const std::string what = words.empty() ? "" : words[0];
	SOLDIERTYPE* pSoldier = Merc( words, 1 );

	if ( !pSoldier )
	{
		Log( "UNJAM FAULT: \"%s\": no such merc in the sector", szLine );
		return;
	}

	if ( what == "load" )
	{
		// the gun in his main hand gets a full magazine of its default ammo and a round in the chamber
		OBJECTTYPE* pObj = KeyGun( pSoldier );
		if ( !pObj )
		{
			Log( "UNJAM FAULT load: no gun in hand" );
			return;
		}
		const UINT16 usMagazine = DefaultMagazine( pObj->usItem );
		(*pObj)[0]->data.gun.usGunAmmoItem = usMagazine;
		if ( usMagazine )
			(*pObj)[0]->data.gun.ubGunAmmoType = Magazine[ Item[ usMagazine ].ubClassIndex ].ubAmmoType;
		(*pObj)[0]->data.gun.ubGunShotsLeft = (UINT16)GetMagSize( pObj );
		(*pObj)[0]->data.gun.ubGunState |= GS_CARTRIDGE_IN_CHAMBER;
		if ( (*pObj)[0]->data.gun.bGunAmmoStatus <= 0 )
			(*pObj)[0]->data.gun.bGunAmmoStatus = 100;
		DirtyMercPanelInterface( pSoldier, DIRTYLEVEL2 );
		State( pSoldier, "loaded", Log );
	}
	else if ( what == "jam" )
	{
		// the gun in his main hand jams, as a jam when firing does (the ammo status negated)
		OBJECTTYPE* pObj = KeyGun( pSoldier );
		if ( !pObj )
		{
			Log( "UNJAM FAULT jam: no gun in hand" );
			return;
		}
		if ( (*pObj)[0]->data.gun.bGunAmmoStatus > 0 )
			(*pObj)[0]->data.gun.bGunAmmoStatus *= -1;
		if ( words.size() >= 3 )
			(*pObj)[0]->data.objectStatus = (INT16)atoi( words[2].c_str() );
		DirtyMercPanelInterface( pSoldier, DIRTYLEVEL2 );
		State( pSoldier, "jammed", Log );
	}
	else if ( what == "unchamber" )
	{
		// the round in the chamber is gone, as after a shot of a gun chambered by hand
		OBJECTTYPE* pObj = KeyGun( pSoldier );
		if ( !pObj )
		{
			Log( "UNJAM FAULT unchamber: no gun in hand" );
			return;
		}
		(*pObj)[0]->data.gun.ubGunState &= ~GS_CARTRIDGE_IN_CHAMBER;
		State( pSoldier, "unchambered", Log );
	}
	else if ( what == "select" )
	{
		// he becomes the selected merc, so that the u key acts on him
		SelectSoldier( pSoldier->ubID, FALSE, TRUE );
		Log( "UNJAM select: selected %d (merc %d)", (INT32)gusSelectedSoldier, (INT32)pSoldier->ubProfile );
	}
	else if ( what == "state" )
	{
		State( pSoldier, words.size() >= 3 ? words[2].c_str() : "-", Log );
	}
	else if ( what == "try" )
	{
		// what the u key does, up to <times> times while the gun stays jammed
		const INT32 iTimes = words.size() >= 3 ? __max( 1, atoi( words[2].c_str() ) ) : 1;
		for ( INT32 i = 1; i <= iTimes; ++i )
		{
			if ( !IsJammed( KeyGun( pSoldier ) ) )
			{
				// the key would work the action instead; not done here
				Log( "UNJAM try %d: the gun is not jammed, no try", i );
				break;
			}
			giLastOutcome = -1;
			VRUnjamKey( pSoldier );
			Log( "UNJAM try %d: outcome %s (skill check %d, chance mod %d)", i,
				giLastOutcome == 1 ? "CLEARED" : ( giLastOutcome == 0 ? "failed" : "no points" ), giLastSkillResult, giLastChanceMod );
			State( pSoldier, "after-try", Log );
			if ( !IsJammed( KeyGun( pSoldier ) ) || giLastOutcome == -1 )
				break;
		}
	}
	else if ( what == "menu" )
	{
		// the item description box's menu entry for the gun in his main hand: its text and whether it is
		// available; with "choose", what choosing it does
		OBJECTTYPE* pObj = &pSoldier->inv[ HANDPOS ];
		if ( !pObj->exists() || !IsJammed( pObj ) )
		{
			Log( "UNJAM menu: no entry (the gun in his main hand is not jammed, item %d)", (INT32)pObj->usItem );
			return;
		}
		SOLDIERTYPE* pOldSoldier = gpItemDescSoldier;
		gpItemDescSoldier = pSoldier;
		CHAR16 szText[ 128 ];
		MenuText( pSoldier, pObj, szText, sizeof( szText ) / sizeof( szText[0] ) );
		char szNarrow[ 128 ];
		sprintf( szNarrow, "%S", szText );
		Log( "UNJAM menu: entry \"%s\" available %d", szNarrow, (INT32)MenuAvailable( pObj ) );
		if ( words.size() >= 3 && words[2] == "choose" )
		{
			const BOOLEAN fTried = MenuUnjam( pSoldier, pObj );
			Log( "UNJAM menu choose: tried %d outcome %s (skill check %d, chance mod %d)", (INT32)fTried,
				giLastOutcome == 1 ? "CLEARED" : ( giLastOutcome == 0 ? "failed" : "no points" ), giLastSkillResult, giLastChanceMod );
			State( pSoldier, "after-menu", Log );
		}
		gpItemDescSoldier = pOldSoldier;
	}
	else
	{
		Log( "UNJAM FAULT: unknown \"%s\"", szLine );
	}
}
