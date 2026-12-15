#include "VRConvoys.h"
#include "GameSettings.h"
#include "INIReader.h"
#include "Campaign Types.h"
#include "strategic.h"
#include "strategicmap.h"
#include "Strategic Movement.h"
#include "Strategic AI.h"
#include "Campaign.h"

#include <ctype.h>
#include <stdlib.h>

// 1.13's own, in Strategic/Strategic AI.cpp, not in a header: the group's men go to the reinforcement pool, its
// vehicles back to the deployment's stock, and the group is removed
void TransferGroupToPool( GROUP **pGroup );

#define VR_CONVOY_MAX_BASES		4
#define VR_CONVOY_NO_SECTOR		255

static UINT8 gubVRConvoyBases[ VR_CONVOY_MAX_BASES ];
static UINT8 gubVRConvoyBaseCount = 0;

// "N3" -> the sector's number, or VR_CONVOY_NO_SECTOR
static UINT8 VRParseSector( const char*& p )
{
	while ( *p == ' ' || *p == '\t' || *p == ',' || *p == ';' )
		++p;
	const char cRow = (char)toupper( (unsigned char)*p );
	if ( cRow < 'A' || cRow > 'P' )
		return( VR_CONVOY_NO_SECTOR );
	++p;
	if ( !isdigit( (unsigned char)*p ) )
		return( VR_CONVOY_NO_SECTOR );
	INT32 iColumn = 0;
	while ( isdigit( (unsigned char)*p ) )
	{
		iColumn = iColumn * 10 + ( *p - '0' );
		++p;
	}
	if ( iColumn < 1 || iColumn > 16 )
		return( VR_CONVOY_NO_SECTOR );
	return( (UINT8)SECTOR( iColumn, cRow - 'A' + 1 ) );
}

void VRLoadConvoyBases( void )
{
	CIniReader iniReader( "Ja2_Options.ini" );
	char szBases[ 128 ];
	// V:R's value as the default: Burton Airport, then the strategic AI's headquarters in Burton (Andrzej, 15 December
	// 2026: "From P3"; his "N3, then N16." of the day before could not work, see VRConvoys.h)
	iniReader.ReadString( "Strategic Gameplay Settings", "STRATEGIC_TRANSPORT_GROUPS_BASES", "N3,P3", szBases, sizeof( szBases ) );

	gubVRConvoyBaseCount = 0;
	const char* p = szBases;
	while ( *p && gubVRConvoyBaseCount < VR_CONVOY_MAX_BASES )
	{
		const UINT8 ubSector = VRParseSector( p );
		if ( ubSector == VR_CONVOY_NO_SECTOR )
			break;
		gubVRConvoyBases[ gubVRConvoyBaseCount++ ] = ubSector;
	}
}

UINT8 VRConvoyBaseCount( void )
{
	return( gubVRConvoyBaseCount );
}

UINT8 VRConvoyBase( UINT8 ubIndex )
{
	return( ubIndex < gubVRConvoyBaseCount ? gubVRConvoyBases[ ubIndex ] : VR_CONVOY_NO_SECTOR );
}

static BOOLEAN VREnemyHolds( UINT8 ubSector )
{
	return( StrategicMap[ CALCULATE_STRATEGIC_INDEX( SECTORX( ubSector ), SECTORY( ubSector ) ) ].fEnemyControlled );
}

static UINT8 VRHeadquarters( void )
{
	return( (UINT8)SECTOR( gModSettings.ubSAISpawnSectorX, gModSettings.ubSAISpawnSectorY ) );
}

static BOOLEAN VRIsConvoyBase( UINT8 ubSector )
{
	if ( gubVRConvoyBaseCount == 0 )
		return( ubSector == VRHeadquarters() );
	for ( UINT8 i = 0; i < gubVRConvoyBaseCount; ++i )
	{
		if ( gubVRConvoyBases[ i ] == ubSector )
			return( TRUE );
	}
	return( FALSE );
}

UINT8 VRConvoyDepartureSector( void )
{
	if ( gubVRConvoyBaseCount == 0 )
		return( VREnemyHolds( VRHeadquarters() ) ? VRHeadquarters() : VR_CONVOY_NO_SECTOR );

	for ( UINT8 i = 0; i < gubVRConvoyBaseCount; ++i )
	{
		if ( VREnemyHolds( gubVRConvoyBases[ i ] ) )
			return( gubVRConvoyBases[ i ] );
	}
	return( VR_CONVOY_NO_SECTOR );
}

UINT8 VRConvoyHomeSector( GROUP* pGroup )
{
	// the base it left from, while the enemy holds it
	if ( pGroup && VRIsConvoyBase( pGroup->ubCreatedSectorID ) && VREnemyHolds( pGroup->ubCreatedSectorID ) )
		return( pGroup->ubCreatedSectorID );

	// else the first base the enemy still holds, else the strategic AI's headquarters
	const UINT8 ubBase = VRConvoyDepartureSector();
	return( ubBase != VR_CONVOY_NO_SECTOR ? ubBase : VRHeadquarters() );
}

BOOLEAN VRConvoyOutbound( GROUP* pGroup )
{
	return( ( pGroup->uiFlags & GROUPFLAG_TRANSPORT_ENROUTE ) ? TRUE : FALSE );
}

static UINT8 gubVRConvoyTestLootProgress = 255;

UINT8 VRConvoyLootProgress( void )
{
	return( gubVRConvoyTestLootProgress <= 100 ? gubVRConvoyTestLootProgress : CurrentPlayerProgressPercentage() );
}

void VRConvoySetTestLootProgress( UINT8 ubProgress )
{
	gubVRConvoyTestLootProgress = ubProgress;
}

BOOLEAN VRConvoyKeepsToRoute( GROUP* pGroup )
{
	return( ( pGroup && pGroup->usGroupTeam == ENEMY_TEAM && pGroup->pEnemyGroup && pGroup->pEnemyGroup->ubIntention == TRANSPORT ) ? TRUE : FALSE );
}

BOOLEAN VRConvoyHomeLost( GROUP** ppGroup )
{
	GROUP* pGroup = *ppGroup;
	const UINT8 ubHere = (UINT8)SECTOR( pGroup->ubSectorX, pGroup->ubSectorY );
	if ( VREnemyHolds( ubHere ) )
		return( FALSE );

	// the home was lost while the convoy was on its way back: on to the next home, if the enemy holds one
	const UINT8 ubHome = VRConvoyHomeSector( pGroup );
	if ( ubHome != ubHere && VREnemyHolds( ubHome ) )
	{
		pGroup->ubSectorIDOfLastReassignment = ubHere;
		MoveSAIGroupToSector( ppGroup, ubHome, EVASIVE, TRANSPORT );
		return( TRUE );
	}

	// nowhere left to go: the convoy is broken up, and the enemy is paid nothing
	TransferGroupToPool( ppGroup );
	return( TRUE );
}

void VRConvoyEnds( GROUP** ppGroup )
{
	TransferGroupToPool( ppGroup );
}
