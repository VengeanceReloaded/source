#include "VRStartScreen.h"
#include "VRGameOptions.h"
#include "VRText.h"
#include "Button System.h"
#include "Font Control.h"
#include "WordWrap.h"
#include "Render Dirty.h"
#include "Text.h"
#include <vfs/Core/vfs.h>
#include <vfs/Tools/vfs_property_container.h>

// from Ja2/GameInitOptionsScreen.cpp
extern BOOLEAN	gfReRenderGIOScreen;
extern void		RenderGIOSmallSelectionFrame( INT16 sX, INT16 sY );
extern BOOLEAN	SpIniExists();

// The same file, section and layout numbers the screen uses for its own selectors.
#define VR_SP_INI_FILENAME		"ja2_sp.ini"
#define VR_SP_INI_SECTION		"JA2 Singleplayer Initial Settings"
#define VR_SP_INI_DIE_HARD		"DIE_HARD"

#define VR_SELECTOR_FONT		FONT10ARIAL
#define VR_SELECTOR_COLOR		FONT_MCOLOR_WHITE
#define VR_SELECTOR_TEXT_X		37		// GIO_OFFSET_TO_TEXT + 1
#define VR_SELECTOR_WIDTH		144		// GIO_OFFSET_TO_TOGGLE_BOX - GIO_OFFSET_TO_TEXT
#define VR_SELECTOR_TITLE_Y		( -17 )	// -GIO_GAP_BN_SETTINGS + GIO_TITLE_DISTANCE - 12

static BOOLEAN	gfVRDieHardChoice = FALSE;		// survives a visit to the Features screen
static BOOLEAN	gfVRButtonsCreated = FALSE;
static INT16	gsVRDieHardX = 0;
static INT16	gsVRDieHardY = 0;
static INT32	giVRDieHardButtonImage[ 2 ];
static INT32	giVRDieHardButton[ 2 ];

static void VRDieHardArrowCallback( GUI_BUTTON *btn, INT32 reason )
{
	if ( !( btn->uiFlags & BUTTON_ENABLED ) )
		return;

	if ( reason & MSYS_CALLBACK_REASON_LBUTTON_DWN )
	{
		btn->uiFlags |= BUTTON_CLICKED_ON;

		// two values: either arrow switches to the other one
		gfVRDieHardChoice = !gfVRDieHardChoice;
		PlayButtonSound( btn->IDNum, BUTTON_SOUND_CLICKED_ON );
		gfReRenderGIOScreen = TRUE;
	}
	else if ( reason & MSYS_CALLBACK_REASON_LBUTTON_UP )
	{
		btn->uiFlags &= ~BUTTON_CLICKED_ON;
	}
}

void VRStartScreenInit( void )
{
	vfs::PropertyContainer props;
	if ( SpIniExists() )
		props.initFromIniFile( VR_SP_INI_FILENAME );

	gfVRDieHardChoice = ( props.getIntProperty( VR_SP_INI_SECTION, VR_SP_INI_DIE_HARD, 0 ) != 0 );

	// a new game starts from a clean set of V:R options until the player confirms the screen
	VRResetGameOptions();
}

void VRStartScreenEnter( INT16 sX, INT16 sY )
{
	if ( gfVRButtonsCreated )
		return;

	gsVRDieHardX = sX;
	gsVRDieHardY = sY;

	giVRDieHardButtonImage[ 0 ] = LoadButtonImage( "INTERFACE\\GIO_SELECTION_ARROWS.STI", -1, 0, -1, 1, -1 );
	giVRDieHardButtonImage[ 1 ] = LoadButtonImage( "INTERFACE\\GIO_SELECTION_ARROWS.STI", -1, 2, -1, 3, -1 );

	giVRDieHardButton[ 0 ] = QuickCreateButton( giVRDieHardButtonImage[ 0 ], sX + 39, sY,
										BUTTON_TOGGLE, MSYS_PRIORITY_HIGHEST - 1,
										BtnGenericMouseMoveButtonCallback, (GUI_CALLBACK)VRDieHardArrowCallback );
	giVRDieHardButton[ 1 ] = QuickCreateButton( giVRDieHardButtonImage[ 1 ], sX + 158, sY,
										BUTTON_TOGGLE, MSYS_PRIORITY_HIGHEST - 1,
										BtnGenericMouseMoveButtonCallback, (GUI_CALLBACK)VRDieHardArrowCallback );

	gfVRButtonsCreated = TRUE;
}

void VRStartScreenExit( void )
{
	if ( !gfVRButtonsCreated )
		return;

	RemoveButton( giVRDieHardButton[ 0 ] );
	RemoveButton( giVRDieHardButton[ 1 ] );
	UnloadButtonImage( giVRDieHardButtonImage[ 0 ] );
	UnloadButtonImage( giVRDieHardButtonImage[ 1 ] );

	gfVRButtonsCreated = FALSE;
}

void VRStartScreenRestoreBackground( void )
{
	if ( gfVRButtonsCreated )
		RestoreExternBackgroundRect( gsVRDieHardX + 56, gsVRDieHardY - 3, 120, 20 );
}

void VRStartScreenRender( void )
{
	if ( !gfVRButtonsCreated )
		return;

	RenderGIOSmallSelectionFrame( gsVRDieHardX + 36, gsVRDieHardY - 3 );

	DisplayWrappedString( (UINT16)( gsVRDieHardX + VR_SELECTOR_TEXT_X ), (UINT16)( gsVRDieHardY + VR_SELECTOR_TITLE_Y ), VR_SELECTOR_WIDTH, 2,
		VR_SELECTOR_FONT, VR_SELECTOR_COLOR, (STR16)VRText( VR_TEXT_DIE_HARD_TITLE ), FONT_MCOLOR_BLACK, FALSE, CENTER_JUSTIFIED );

	DisplayWrappedString( (UINT16)( gsVRDieHardX + VR_SELECTOR_TEXT_X ), (UINT16)( gsVRDieHardY + 6 ), VR_SELECTOR_WIDTH, 2,
		VR_SELECTOR_FONT, VR_SELECTOR_COLOR, gzGIOScreenText[ gfVRDieHardChoice ? GIO_DROPALL_ON_TEXT : GIO_DROPALL_OFF_TEXT ], FONT_MCOLOR_BLACK, FALSE, CENTER_JUSTIFIED );
}

void VRStartScreenApply( void )
{
	VRResetGameOptions();
	gVRGameOptions.fDieHardMode = gfVRDieHardChoice;
}
