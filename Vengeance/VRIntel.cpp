#include "VRIntel.h"
#include "VRSpecialEnemies.h"
#include "Soldier Profile.h"
#include "Assignments.h"
#include "Town Militia.h"
#include "LuaInitNPCs.h"
#include "Intelmarket.h"
#include "laptop.h"
#include "Quests.h"
#include "Game Event Hook.h"
#include "Game Clock.h"
#include "random.h"
#include <vector>
#include <utility>

// 1.13's, in Assignments.cpp, Intelmarket.cpp and Quests.cpp
#define VR_INTEL_MAXINFO	128	// INTEL_MAXINFO in Assignments.cpp
extern int intelarray[ VR_INTEL_MAXINFO ];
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
	for ( INT32 i = 0; i < VR_INTEL_MAXINFO; ++i )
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
		for ( INT32 i = 0; i < VR_INTEL_MAXINFO; ++i )
		{
			if ( intelarray[ i ] > -1 )
				offers.push_back( i );
		}
		pLog( "BUYINTEL all: %d offers", (INT32)offers.size() );
		for ( size_t i = 0; i < offers.size(); ++i )
			VRIntelTestBuy( offers[ i ], pLog );
		return;
	}
	if ( iOffer < 0 || iOffer >= VR_INTEL_MAXINFO || intelarray[ iOffer ] < 0 )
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
