#include "VRIntel.h"
#include "VRSpecialEnemies.h"
#include "Soldier Profile.h"
#include "Assignments.h"
#include "Town Militia.h"
#include "LuaInitNPCs.h"
#include "Intelmarket.h"
#include "laptop.h"
#include "LaptopSave.h"
#include "Quests.h"
#include "Game Event Hook.h"
#include "Game Clock.h"
#include "random.h"
#include "email.h"
#include "Button System.h"
#include "mousesystem.h"
#include "Overhead.h"
#include "Isometric Utils.h"
#include "Soldier Control.h"
#include "Arms Dealer Init.h"
#include "ShopKeeper Interface.h"
#include "screenids.h"
#include "jascreens.h"
#include "Item Types.h"
#include <sstream>
#include <string>
#include <vector>
#include <utility>

// 1.13's, in Assignments.cpp, Intelmarket.cpp and Quests.cpp
extern int intelarray[ INTEL_MAXINFO ];
extern std::vector<std::pair<INT16, STR16> > gPhotoFactsTakenVector;
extern std::vector<std::pair<INT16, STR16> > gPhotoFactsVerifiedVector;
extern INT32 gubModderLuaData[ MODDER_LUA_DATA_MAX ];

#define VR_PHOTO_FACTS_FIRST	60	// PHOTO_FLAGS_BEGIN and _END in Overhead.lua
#define VR_PHOTO_FACTS_LAST		120

ProfileID VRWantedManForIntel( INT32 iPlace, ProfileID usProfile113 )
{
	if ( iPlace == 0 )
		return( SLAY );

	// the other wanted men of V:R's list, Slay left out, in the list's order
	INT32 iOthers = 0;
	ProfileID usProfile;
	for ( INT32 i = 0; VRBossListEntry( 0, i, &usProfile ); ++i )
	{
		if ( usProfile == SLAY )
			continue;

		if ( ++iOthers == iPlace )
			return( usProfile );
	}

	return( usProfile113 );
}

void VRIntelTestWrite( const char* pLabel, VRIntelLog pLog )
{
	pLog( "INTEL %s: pool %.2f, R.I.S. bookmark %d, Carmen's deal explained %d, bounty quest %d", pLabel, GetIntel(), (INT32)IsBookMarkSet( INTELMARKET_BOOKMARK ),
		(INT32)CheckFact( FACT_CARMEN_EXPLAINED_DEAL, 0 ), (INT32)gubQuest[ QUEST_KILL_TERRORISTS ] );

	for ( INT32 i = VR_PHOTO_FACTS_FIRST; i <= VR_PHOTO_FACTS_LAST; ++i )
	{
		if ( gubModderLuaData[ i ] != 0 )
			pLog( "  photo fact %d: %d", i, gubModderLuaData[ i ] );
	}

	// as the R.I.S. page fills its two lists
	gPhotoFactsTakenVector.clear();
	gPhotoFactsVerifiedVector.clear();
	LuaGetPhotoData( PHOTOFACT_TAKEN );
	LuaGetPhotoData( PHOTOFACT_VERIFIED );
	for ( size_t i = 0; i < gPhotoFactsTakenVector.size(); ++i )
		pLog( "  to upload, fact %d: %ls", (INT32)gPhotoFactsTakenVector[ i ].first, gPhotoFactsTakenVector[ i ].second );
	for ( size_t i = 0; i < gPhotoFactsVerifiedVector.size(); ++i )
		pLog( "  paid for, fact %d: %ls", (INT32)gPhotoFactsVerifiedVector[ i ].first, gPhotoFactsVerifiedVector[ i ].second );

	BuildIntelInfoArray();
	for ( INT32 i = 0; i < INTEL_MAXINFO; ++i )
	{
		if ( intelarray[ i ] > -1 )
		{
			CHAR16 text[ 500 ];
			int iCost = 0;
			GetIntelInfoTextAndPrice( i, text, iCost );
			pLog( "  offer %d (data %d): %d intel, %ls", i, intelarray[ i ], iCost, text );
		}
	}

	for ( INT32 iPlace = 0; iPlace < 6; ++iPlace )
	{
		const ProfileID usProfile = VRWantedManForIntel( iPlace, NO_PROFILE );
		pLog( "  hideout place %d: profile %d \"%ls\" sector %d,%d,%d known %d", iPlace, (INT32)usProfile,
			( usProfile != NO_PROFILE ) ? gMercProfiles[ usProfile ].zNickname : L"(1.13's)",
			( usProfile != NO_PROFILE ) ? (INT32)gMercProfiles[ usProfile ].sSectorX : 0, ( usProfile != NO_PROFILE ) ? (INT32)gMercProfiles[ usProfile ].sSectorY : 0,
			( usProfile != NO_PROFILE ) ? (INT32)gMercProfiles[ usProfile ].bSectorZ : 0, (INT32)CheckFact( FACT_TERRORIST_LOCATION_KNOWN_SLAY + iPlace, 0 ) );
	}
}

void VRIntelTestUpload( INT16 sFact, VRIntelLog pLog )
{
	if ( sFact < VR_PHOTO_FACTS_FIRST || sFact > VR_PHOTO_FACTS_LAST || gubModderLuaData[ sFact ] != PHOTOFACT_TAKEN )
	{
		pLog( "UPLOAD %d: not a taken photo (fact is %d)", (INT32)sFact, ( sFact >= 0 && sFact < MODDER_LUA_DATA_MAX ) ? gubModderLuaData[ sFact ] : -1 );
		return;
	}

	LuaSetPhotoState( sFact, PHOTOFACT_UPLOADED );
	const UINT32 uiDue = GetWorldTotalMin() + ( ( 2 + Random( 3 ) ) * 60 );
	AddStrategicEvent( EVENT_INTEL_PHOTOFACT_VERIFY, uiDue, (UINT32)sFact );
	pLog( "UPLOAD %d: fact now %d, verification due in %d minutes", (INT32)sFact, gubModderLuaData[ sFact ], (INT32)( uiDue - GetWorldTotalMin() ) );
}

void VRIntelTestBuy( INT32 iOffer, VRIntelLog pLog )
{
	BuildIntelInfoArray();
	if ( iOffer == -1 )
	{
		// everything on the list, each bought as a click on it would
		std::vector<INT32> offers;
		for ( INT32 i = 0; i < INTEL_MAXINFO; ++i )
		{
			if ( intelarray[ i ] > -1 )
				offers.push_back( i );
		}
		pLog( "BUYINTEL all: %d offers", (INT32)offers.size() );
		for ( size_t i = 0; i < offers.size(); ++i )
			VRIntelTestBuy( offers[ i ], pLog );
		return;
	}
	if ( iOffer < 0 || iOffer >= INTEL_MAXINFO || intelarray[ iOffer ] < 0 )
	{
		pLog( "BUYINTEL %d: nothing on offer there", iOffer );
		return;
	}

	CHAR16 text[ 500 ];
	int iCost = 0;
	GetIntelInfoTextAndPrice( iOffer, text, iCost );
	if ( GetIntel() < iCost )
	{
		pLog( "BUYINTEL %d: costs %d, the pool has %.2f", iOffer, iCost, GetIntel() );
		return;
	}

	BuyIntelInfo( iOffer );
	AddIntel( (FLOAT)-iCost, TRUE );
	pLog( "BUYINTEL %d: bought for %d: %ls; pool now %.2f", iOffer, iCost, text, GetIntel() );
}

// 1.13's, in email.cpp, laptop.cpp, Intelmarket.cpp and ShopKeeper Interface.cpp
extern INT32 giMessageId;
extern INT32 giPrevMessageId;
extern INT32 gLaptopButton[ 7 ];
extern void EmailRegionButtonCallback( GUI_BUTTON* btn, INT32 reason );
extern INT32 giMessagePage;
extern BOOLEAN fNewMailFlag;
extern void GoToWebPage( INT32 iPageId );
extern INT32 gIntelBuyButton[ 2 ];
extern BOOLEAN gIntelBuyButtonCreated[ 2 ];
extern INT32 gIntelSellButton[ 5 ];
extern BOOLEAN gIntelSellButtonCreated[ 5 ];
extern MOUSE_REGION gIntelmarketbuyLinkRegion[ INTELINFO_MAXNUMBER ];
extern BOOLEAN gIntelmarketbuyLinkRegion_Exists[ INTELINFO_MAXNUMBER ];
extern void BuyLinkRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void SelectLinkRegionCallBack_IM( MOUSE_REGION* pRegion, INT32 iReason );
extern void IntelBuyButtonCallback( GUI_BUTTON* btn, INT32 reason );
extern void IntelSellButtonCallback( GUI_BUTTON* btn, INT32 reason );
extern std::vector<INVENTORY_IN_SLOT> gpTempDealersInventory;
extern INT8 gbSelectedArmsDealerID;
extern UINT32 guiSKI_TransactionButton;
extern UINT32 CalculateTotalArmsDealerCost();
extern void SelectDealersInventoryRegionCallBack( MOUSE_REGION* pRegion, INT32 iReason );
extern void BtnSKI_TransactionButtonCallback( GUI_BUTTON* btn, INT32 reason );

static void PressButton( INT32 iButton, void ( *pCallback )( GUI_BUTTON*, INT32 ) )
{
	pCallback( ButtonList[ iButton ], MSYS_CALLBACK_REASON_LBUTTON_DWN );
	pCallback( ButtonList[ iButton ], MSYS_CALLBACK_REASON_LBUTTON_UP );
}

// A click on a region whose callback only reads the number the region carries.
static void ClickRegionNumber( INT32 iNumber, void ( *pCallback )( MOUSE_REGION*, INT32 ) )
{
	MOUSE_REGION region;
	memset( &region, 0, sizeof( region ) );
	MSYS_SetRegionUserData( &region, 0, iNumber );
	pCallback( &region, MSYS_CALLBACK_REASON_LBUTTON_UP );
}

static void RisEmail( VRIntelLog pLog )
{
	// an email is only drawn, and only then does what it brings, on the e-mail page
	if ( guiCurrentLaptopMode != LAPTOP_MODE_EMAIL )
	{
		pLog( "RIS email: the laptop does not show the e-mail page (page %d)", (INT32)guiCurrentLaptopMode );
		return;
	}

	for ( EmailPtr pEmail = pEmailList; pEmail; pEmail = pEmail->Next )
	{
		// an email from Emails.xml keeps its old number in the third data (AddEmailFromXML), and the game goes by that too
		if ( pEmail->usOffset != INTEL_ENRICO_INTRO && !( pEmail->EmailVersion == TYPE_EMAIL_XML && pEmail->iThirdData == INTEL_ENRICO_INTRO ) )
			continue;

		// the "new mail" box is answered first; then as EmailBtnCallBack does for a click on the line
		fNewMailFlag = FALSE;
		CreateDestroyNewMailButton();
		fDisplayMessageFlag = TRUE;
		giMessagePage = 0;
		giPrevMessageId = giMessageId;
		giMessageId = pEmail->iId;
		pLog( "RIS email: opened \"%ls\"; R.I.S. bookmark before it is shown: %d", pEmail->pSubject ? pEmail->pSubject : L"", (INT32)IsBookMarkSet( INTELMARKET_BOOKMARK ) );
		return;
	}
	pLog( "RIS email: The Agency's email about intelligence is not in the inbox" );
}

static void RisPage( const std::string& which, VRIntelLog pLog )
{
	if ( which == "buy" )
	{
		if ( !IsBookMarkSet( INTELMARKET_BOOKMARK ) )
		{
			pLog( "RIS page: the laptop has no R.I.S. bookmark" );
			return;
		}
		GoToWebPage( INTELMARKET_BOOKMARK );
	}
	else if ( guiCurrentLaptopMode < LAPTOP_MODE_INTELMARKET_BUYINFO || guiCurrentLaptopMode > LAPTOP_MODE_INTELMARKET_ABOUT )
	{
		pLog( "RIS page: the laptop does not show the R.I.S. site (page %d)", (INT32)guiCurrentLaptopMode );
		return;
	}
	else if ( which == "sell" )
		ClickRegionNumber( 1, SelectLinkRegionCallBack_IM );
	else if ( which == "about" )
		ClickRegionNumber( 2, SelectLinkRegionCallBack_IM );
	else
	{
		pLog( "RIS page: not understood: %s", which.c_str() );
		return;
	}
	pLog( "RIS page %s: the laptop goes to page %d", which.c_str(), (INT32)guiCurrentLaptopMode );
}

static void RisPress( const std::string& which, VRIntelLog pLog )
{
	const INT32 iButton = ( which == "previous" ) ? 0 : ( ( which == "next" ) ? 1 : ( ( which == "upload" ) ? 2 : -1 ) );
	if ( iButton < 0 || !gIntelSellButtonCreated[ iButton ] )
	{
		pLog( "RIS press %s: no such button on the screen", which.c_str() );
		return;
	}
	PressButton( gIntelSellButton[ iButton ], IntelSellButtonCallback );
	pLog( "RIS press %s: pressed", which.c_str() );
}

static void RisDealer( INT32 iDealer, VRIntelLog pLog )
{
	for ( UINT32 i = gTacticalStatus.Team[ CIV_TEAM ].bFirstID; i <= gTacticalStatus.Team[ CIV_TEAM ].bLastID; ++i )
	{
		SOLDIERTYPE* pSoldier = MercPtrs[ i ];
		if ( iDealer > 0 && pSoldier && pSoldier->bActive && pSoldier->bInSector && pSoldier->stats.bLife >= OKLIFE && pSoldier->sNonNPCTraderID == iDealer )
		{
			// the trade is with the selected merc, who has to stand near him: the squad's nearest one
			SOLDIERTYPE* pNearest = NULL;
			for ( UINT32 j = gTacticalStatus.Team[ gbPlayerNum ].bFirstID; j <= gTacticalStatus.Team[ gbPlayerNum ].bLastID; ++j )
			{
				SOLDIERTYPE* pMerc = MercPtrs[ j ];
				if ( pMerc && pMerc->bActive && pMerc->bInSector && pMerc->stats.bLife >= OKLIFE &&
					 ( !pNearest || PythSpacesAway( pMerc->sGridNo, pSoldier->sGridNo ) < PythSpacesAway( pNearest->sGridNo, pSoldier->sGridNo ) ) )
					pNearest = pMerc;
			}
			if ( !pNearest )
			{
				pLog( "RIS dealer %d: no merc in the sector", iDealer );
				return;
			}
			SelectSoldier( pNearest->ubID, FALSE, TRUE );
			pLog( "RIS dealer %d: person %d on tile %d opens his shop to profile %d, %d tiles away", iDealer, (INT32)i, (INT32)pSoldier->sGridNo,
				(INT32)pNearest->ubProfile, (INT32)PythSpacesAway( pNearest->sGridNo, pSoldier->sGridNo ) );
			EnterShopKeeperInterfaceScreen_NonNPC( pSoldier->sNonNPCTraderID, pSoldier->ubID );
			return;
		}
	}
	pLog( "RIS dealer %d: nobody in the sector keeps that shop", iDealer );
}

static void RisWares( VRIntelLog pLog )
{
	for ( size_t i = 0; i < gpTempDealersInventory.size(); ++i )
	{
		OBJECTTYPE& object = gpTempDealersInventory[ i ].ItemObject;
		if ( object.exists() )
			pLog( "  ware %d: %d x item %d %ls", (INT32)i, (INT32)object.ubNumberOfObjects, (INT32)object.usItem, Item[ object.usItem ].szLongItemName );
	}
	pLog( "RIS wares: dealer %d has %d lines out; the pool holds %.2f intel", (INT32)gbSelectedArmsDealerID, (INT32)gpTempDealersInventory.size(), GetIntel() );
}

void VRIntelTestScreen( const char* szLine, VRIntelLog pLog )
{
	std::istringstream line( szLine );
	std::string what, which;
	line >> what >> which;
	const INT32 iNumber = which.empty() ? -1 : atoi( which.c_str() );

	const BOOLEAN fLaptopStep = ( what == "mail" || what == "email" || what == "page" || what == "press" || what == "offer" || what == "region" );
	const BOOLEAN fShopStep = ( what == "wares" || what == "take" || what == "pay" );
	const UINT32 uiScreen = fLaptopStep ? LAPTOP_SCREEN : ( fShopStep ? SHOPKEEPER_SCREEN : GAME_SCREEN );
	if ( guiCurrentScreen != uiScreen )
	{
		pLog( "RIS %s: not on the screen this is for", szLine );
		return;
	}

	if ( what == "mail" )
	{
		// the "new mail" box is answered first
		fNewMailFlag = FALSE;
		CreateDestroyNewMailButton();
		PressButton( gLaptopButton[ 0 ], EmailRegionButtonCallback );
		pLog( "RIS mail: pressed; the laptop goes to page %d (e-mail is %d)", (INT32)guiCurrentLaptopMode, (INT32)LAPTOP_MODE_EMAIL );
	}
	else if ( what == "email" )
		RisEmail( pLog );
	else if ( what == "page" )
		RisPage( which, pLog );
	else if ( what == "press" )
		RisPress( which, pLog );
	else if ( what == "offer" )
	{
		if ( iNumber < 0 || iNumber >= INTELINFO_MAXNUMBER || !gIntelmarketbuyLinkRegion_Exists[ iNumber ] )
		{
			pLog( "RIS offer %d: no link there", iNumber );
			return;
		}
		const FLOAT dBefore = GetIntel();
		BuyLinkRegionCallBack( &gIntelmarketbuyLinkRegion[ iNumber ], MSYS_CALLBACK_REASON_LBUTTON_UP );
		pLog( "RIS offer %d: clicked; pool %.2f, then %.2f", iNumber, dBefore, GetIntel() );
	}
	else if ( what == "region" )
	{
		const INT32 iButton = ( which == "detailed" ) ? 1 : 0;
		if ( !gIntelBuyButtonCreated[ iButton ] )
		{
			pLog( "RIS region: no such button on the screen" );
			return;
		}
		const FLOAT dBefore = GetIntel();
		PressButton( gIntelBuyButton[ iButton ], IntelBuyButtonCallback );
		pLog( "RIS region: pressed; pool %.2f, then %.2f; regions bought %08x", dBefore, GetIntel(), (UINT32)LaptopSaveInfo.usMapIntelFlags );
	}
	else if ( what == "restock" )
	{
		DailyUpdateOfArmsDealersInventory();
		pLog( "RIS restock: the shops' daily update has run" );
	}
	else if ( what == "dealer" )
		RisDealer( iNumber, pLog );
	else if ( what == "wares" )
		RisWares( pLog );
	else if ( what == "take" )
	{
		if ( iNumber < 0 || (size_t)iNumber >= gpTempDealersInventory.size() )
		{
			pLog( "RIS take %d: he has no such ware", iNumber );
			return;
		}
		ClickRegionNumber( iNumber, SelectDealersInventoryRegionCallBack );
		pLog( "RIS take %d: the wares picked now cost %d", iNumber, (INT32)CalculateTotalArmsDealerCost() );
	}
	else if ( what == "pay" )
	{
		pLog( "RIS pay: %d to pay, the pool holds %.2f", (INT32)CalculateTotalArmsDealerCost(), GetIntel() );
		BtnSKI_TransactionButtonCallback( ButtonList[ guiSKI_TransactionButton ], MSYS_CALLBACK_REASON_LBUTTON_UP );
	}
	else
		pLog( "RIS: not understood: %s", szLine );
}
