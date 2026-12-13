#include "VRInterface.h"
#include "Font Control.h"

UINT8 VRPreBattleColour( UINT8 ubUsual )
{
	if ( ubUsual == FONT_BEIGE || ubUsual == FONT_YELLOW )
		return( FONT_WHITE );
	return( ubUsual );
}

UINT8 VRPreBattleCountColour( void )
{
	return( FONT_RED );
}
