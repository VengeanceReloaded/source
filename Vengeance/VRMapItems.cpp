#include "VRMapItems.h"
#include "Item Types.h"
#include <string.h>

// the twelve bytes that mean different things for different items
#define ITEM_DATA_UNION_SIZE	12

static_assert( offsetof( ObjectData, bTrap ) == ITEM_DATA_UNION_SIZE && offsetof( ObjectData_PRE_ITS, bTrap ) == ITEM_DATA_UNION_SIZE,
			   "an item's data no longer begins with twelve bytes of its own kind: see VRMapItems.h" );

// the item whose data is read next; used once
static UINT16	gusItemBeingRead = 0;
static BOOLEAN	gfItemKnown = FALSE;

void VRMapItemBeingRead( UINT16 usItem )
{
	gusItemBeingRead = usItem;
	gfItemKnown = TRUE;
}

void VRMapItemDataFromOldLayout( ObjectData* pData, const ObjectData_PRE_ITS* pOld )
{
	// an item's attachments are read after its own data and name themselves: the note is good for one reading
	const BOOLEAN fKnown = gfItemKnown;
	gfItemKnown = FALSE;

	if ( !fKnown || !pData || !pOld || gusItemBeingRead >= MAXITEMS )
		return;

	if ( Item[ gusItemBeingRead ].usItemClass & ( IC_GUN | IC_LAUNCHER | IC_MONEY | IC_LBEGEAR ) )
		memcpy( pData, pOld, ITEM_DATA_UNION_SIZE );
}
