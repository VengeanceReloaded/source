#include "VREnemyHeli.h"
#include "GameSettings.h"
#include "INIReader.h"
#include "Campaign Types.h"
#include "Player Command.h"

#define VR_HELIS_AT_FIRST_BASE		2		// 1.13's ENEMYHELI_MAX
#define VR_HELIS_AT_SECOND_BASE		1

static INT32 giVRSecondBase = VR_NO_HELI_BASE;
static INT32 giVRSecondBaseTile = -1;

void VRLoadEnemyHeliBase( void )
{
	CIniReader iniReader( "Mod_Settings.ini" );
	const INT32 iX = iniReader.ReadInteger( "Enemy Heli", "ENEMYHELI_SECOND_BASE_X", 16, 0, 16 );
	const INT32 iY = iniReader.ReadInteger( "Enemy Heli", "ENEMYHELI_SECOND_BASE_Y", 14, 1, 16 );
	giVRSecondBaseTile = iniReader.ReadInteger( "Enemy Heli", "ENEMYHELI_SECOND_BASE_PARKPOSITION", 11277, -1, 2147483647 );
	giVRSecondBase = iX ? (INT32)SECTOR( iX, iY ) : VR_NO_HELI_BASE;
}

static INT32 FirstBase( void )
{
	return( (INT32)SECTOR( gModSettings.usEnemyHeliBaseSectorX, gModSettings.usEnemyHeliBaseSectorY ) );
}

BOOLEAN VREnemyHeliIsSecondBase( INT32 iSector )
{
	return( giVRSecondBase != VR_NO_HELI_BASE && iSector == giVRSecondBase && iSector != FirstBase() );
}

BOOLEAN VREnemyHeliIsBase( INT32 iSector )
{
	return( iSector == FirstBase() || VREnemyHeliIsSecondBase( iSector ) );
}

INT32 VREnemyHeliBase( void )
{
	const INT32 iFirst = FirstBase();
	if ( IsSectorEnemyControlled( SECTORX( iFirst ), SECTORY( iFirst ), 0 ) )
		return( iFirst );
	if ( VREnemyHeliIsSecondBase( giVRSecondBase ) && IsSectorEnemyControlled( SECTORX( giVRSecondBase ), SECTORY( giVRSecondBase ), 0 ) )
		return( giVRSecondBase );
	return( VR_NO_HELI_BASE );
}

INT32 VREnemyHeliMax( INT32 iSector )
{
	if ( iSector == FirstBase() )
		return( VR_HELIS_AT_FIRST_BASE );
	return( VREnemyHeliIsSecondBase( iSector ) ? VR_HELIS_AT_SECOND_BASE : 0 );
}

INT32 VREnemyHeliParkTile( INT32 iSector, INT32 iHeli, INT32 iHome )
{
	if ( iHome != iSector )
		return( -1 );
	if ( iSector == FirstBase() )
		return( ( iHeli >= 0 && iHeli < VR_HELIS_AT_FIRST_BASE ) ? gModSettings.sEnemyHeliBaseParkGridno[ iHeli ] : -1 );
	return( VREnemyHeliIsSecondBase( iSector ) ? giVRSecondBaseTile : -1 );
}

BOOLEAN VREnemyFuelArrives( void )
{
	if ( IsSectorEnemyControlled( gModSettings.usASDSupplyArrivalSectorX, gModSettings.usASDSupplyArrivalSectorY, 0 ) )
		return( TRUE );
	return( VREnemyHeliIsSecondBase( VREnemyHeliBase() ) );
}
