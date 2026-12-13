#include "VRInventory.h"
#include "Item Types.h"
#include "Items.h"
#include "GameSettings.h"

BOOLEAN VRKitsOffered( void )
{
	return( TRUE );
}

BOOLEAN VRDefaultAttachmentsUnderOldSystem( void )
{
	return( TRUE );
}

BOOLEAN VRKitItemTaken( UINT16 usItem )
{
	if ( UsingNewInventorySystem() )
		return( TRUE );

	return( !( Item[ usItem ].usItemClass & IC_LBEGEAR ) );
}
