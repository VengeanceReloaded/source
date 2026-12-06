#include "VRStartScreen.h"
#include "VRGameOptions.h"
#include "VRText.h"
#include "Button System.h"
#include "Font Control.h"
#include "WordWrap.h"
#include "Render Dirty.h"
#include "Text.h"
#include "MessageBoxScreen.h"
#include "ScreenIds.h"
#include <vfs/Core/vfs.h>
#include <vfs/Tools/vfs_property_container.h>

// from Ja2/GameInitOptionsScreen.cpp
extern BOOLEAN	gfReRenderGIOScreen;
extern void		RenderGIOSmallSelectionFrame( INT16 sX, INT16 sY );
extern BOOLEAN	SpIniExists();
extern BOOLEAN	DoGioMessageBox( UINT8 ubStyle, const STR16 zString, UINT32 uiExitScreen, UINT16 usFlags, MSGBOX_CALLBACK ReturnCallback );
extern BOOLEAN	DisplayMessageToUserAboutIronManMode();
extern void		DisplayMessageToUserAboutGameDifficulty();

// The same file, section and layout numbers the screen uses for its own selectors.
#define VR_SP_INI_FILENAME		"ja2_sp.ini"
#define VR_SP_INI_SECTION		"JA2 Singleplayer Initial Settings"
#define VR_SP_INI_DIE_HARD		"DIE_HARD"
#define VR_SP_INI_MAX_IMP		"MAX_IMP_CHARACTERS"	// the key 1.13 had for it, still in V:R's ja2_sp.ini
#define VR_SP_INI_IMP_PRICE		"DYNAMIC_IMP_PROFILE_COST"	// 0 constant, 1 incremental; named after 1.13's key in Ja2_Options.ini
#define VR_SELECTOR_ROW			58		// COMBO_Y_OFFSET: from one row of selectors to the next

#define VR_SELECTOR_FONT		FONT10ARIAL
#define VR_SELECTOR_COLOR		FONT_MCOLOR_WHITE
#define VR_SELECTOR_TEXT_X		37		// GIO_OFFSET_TO_TEXT + 1
#define VR_SELECTOR_WIDTH		144		// GIO_OFFSET_TO_TOGGLE_BOX - GIO_OFFSET_TO_TEXT
#define VR_SELECTOR_TITLE_Y		( -17 )	// -GIO_GAP_BN_SETTINGS + GIO_TITLE_DISTANCE - 12

static BOOLEAN	gfVRDieHardChoice = FALSE;		// survives a visit to the Features screen
static BOOLEAN	gfVRButtonsCreated = FALSE;
static BOOLEAN	gfVRDieHardConfirmed = FALSE;	// "yes" to the Die Hard question; the screen's own questions follow on its next frame
static INT16	gsVRDieHardX = 0;
static INT16	gsVRDieHardY = 0;
static INT32	giVRDieHardButtonImage[ 2 ];
static INT32	giVRDieHardButton[ 2 ];

static INT32	giVRMaxIMPChoice = 1;			// survives a visit to the Features screen
static INT16	gsVRMaxIMPX = 0;
static INT32	giVRMaxIMPButtonImage[ 2 ];
static INT32	giVRMaxIMPButton[ 2 ];

static BOOLEAN	gfVRIMPPriceChoice = FALSE;		// TRUE: incremental; survives a visit to the Features screen
static INT32	giVRIMPPriceButtonImage[ 2 ];
static INT32	giVRIMPPriceButton[ 2 ];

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

// the highest cap that can be chosen: every I.M.P. slot of the profile data (the saved option is one byte)
static INT32 VRMaxIMPLimit( void )
{
	const INT32 iSlots = VRCountIMPSlots();
	return( ( iSlots < 1 ) ? 1 : ( ( iSlots > 255 ) ? 255 : iSlots ) );
}

// both arrows; a held button keeps counting, as the screen's own selectors do
static void VRMaxIMPArrowCallback( GUI_BUTTON *btn, INT32 reason )
{
	if ( !( btn->uiFlags & BUTTON_ENABLED ) )
		return;

	if ( reason & ( MSYS_CALLBACK_REASON_LBUTTON_DWN | MSYS_CALLBACK_REASON_LBUTTON_REPEAT ) )
	{
		if ( reason & MSYS_CALLBACK_REASON_LBUTTON_DWN )
			btn->uiFlags |= BUTTON_CLICKED_ON;

		const BOOLEAN fUp = ( btn->IDNum == giVRMaxIMPButton[ 1 ] );
		if ( fUp ? ( giVRMaxIMPChoice < VRMaxIMPLimit() ) : ( giVRMaxIMPChoice > 1 ) )
		{
			giVRMaxIMPChoice += fUp ? 1 : -1;
			PlayButtonSound( btn->IDNum, BUTTON_SOUND_CLICKED_ON );
			gfReRenderGIOScreen = TRUE;
		}
		else
		{
			PlayButtonSound( btn->IDNum, BUTTON_SOUND_DISABLED_CLICK );
		}
	}
	else if ( reason & MSYS_CALLBACK_REASON_LBUTTON_UP )
	{
		btn->uiFlags &= ~BUTTON_CLICKED_ON;
	}
}

static void VRIMPPriceArrowCallback( GUI_BUTTON *btn, INT32 reason )
{
	if ( !( btn->uiFlags & BUTTON_ENABLED ) )
		return;

	if ( reason & MSYS_CALLBACK_REASON_LBUTTON_DWN )
	{
		btn->uiFlags |= BUTTON_CLICKED_ON;

		// two values: either arrow switches to the other one
		gfVRIMPPriceChoice = !gfVRIMPPriceChoice;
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
	gfVRDieHardConfirmed = FALSE;

	// without the key: every slot (the choice is held to their number when the screen is entered)
	giVRMaxIMPChoice = (INT32)props.getIntProperty( VR_SP_INI_SECTION, VR_SP_INI_MAX_IMP, 255 );
	if ( giVRMaxIMPChoice < 1 )
		giVRMaxIMPChoice = 1;
	// the screens are initialised before the profile data is read, so the number of I.M.P. slots is not known
	// here: the choice is held to it when the screen is entered

	gfVRIMPPriceChoice = ( props.getIntProperty( VR_SP_INI_SECTION, VR_SP_INI_IMP_PRICE, 0 ) != 0 );

	// a new game starts from a clean set of V:R options until the player confirms the screen
	VRResetGameOptions();
}

void VRStartScreenEnter( INT16 sX, INT16 sY, INT16 sMaxIMPX )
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

	gsVRMaxIMPX = sMaxIMPX;
	if ( giVRMaxIMPChoice > VRMaxIMPLimit() )
		giVRMaxIMPChoice = VRMaxIMPLimit();

	giVRMaxIMPButtonImage[ 0 ] = LoadButtonImage( "INTERFACE\\GIO_SELECTION_ARROWS.STI", -1, 0, -1, 1, -1 );
	giVRMaxIMPButtonImage[ 1 ] = LoadButtonImage( "INTERFACE\\GIO_SELECTION_ARROWS.STI", -1, 2, -1, 3, -1 );

	giVRMaxIMPButton[ 0 ] = QuickCreateButton( giVRMaxIMPButtonImage[ 0 ], sMaxIMPX + 39, sY,
										BUTTON_TOGGLE, MSYS_PRIORITY_HIGHEST - 1,
										BtnGenericMouseMoveButtonCallback, (GUI_CALLBACK)VRMaxIMPArrowCallback );
	giVRMaxIMPButton[ 1 ] = QuickCreateButton( giVRMaxIMPButtonImage[ 1 ], sMaxIMPX + 158, sY,
										BUTTON_TOGGLE, MSYS_PRIORITY_HIGHEST - 1,
										BtnGenericMouseMoveButtonCallback, (GUI_CALLBACK)VRMaxIMPArrowCallback );

	giVRIMPPriceButtonImage[ 0 ] = LoadButtonImage( "INTERFACE\\GIO_SELECTION_ARROWS.STI", -1, 0, -1, 1, -1 );
	giVRIMPPriceButtonImage[ 1 ] = LoadButtonImage( "INTERFACE\\GIO_SELECTION_ARROWS.STI", -1, 2, -1, 3, -1 );

	giVRIMPPriceButton[ 0 ] = QuickCreateButton( giVRIMPPriceButtonImage[ 0 ], sMaxIMPX + 39, sY + VR_SELECTOR_ROW,
										BUTTON_TOGGLE, MSYS_PRIORITY_HIGHEST - 1,
										BtnGenericMouseMoveButtonCallback, (GUI_CALLBACK)VRIMPPriceArrowCallback );
	giVRIMPPriceButton[ 1 ] = QuickCreateButton( giVRIMPPriceButtonImage[ 1 ], sMaxIMPX + 158, sY + VR_SELECTOR_ROW,
										BUTTON_TOGGLE, MSYS_PRIORITY_HIGHEST - 1,
										BtnGenericMouseMoveButtonCallback, (GUI_CALLBACK)VRIMPPriceArrowCallback );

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

	RemoveButton( giVRMaxIMPButton[ 0 ] );
	RemoveButton( giVRMaxIMPButton[ 1 ] );
	UnloadButtonImage( giVRMaxIMPButtonImage[ 0 ] );
	UnloadButtonImage( giVRMaxIMPButtonImage[ 1 ] );

	RemoveButton( giVRIMPPriceButton[ 0 ] );
	RemoveButton( giVRIMPPriceButton[ 1 ] );
	UnloadButtonImage( giVRIMPPriceButtonImage[ 0 ] );
	UnloadButtonImage( giVRIMPPriceButtonImage[ 1 ] );

	gfVRButtonsCreated = FALSE;
}

void VRStartScreenRestoreBackground( void )
{
	if ( gfVRButtonsCreated )
	{
		RestoreExternBackgroundRect( gsVRDieHardX + 56, gsVRDieHardY - 3, 120, 20 );
		RestoreExternBackgroundRect( gsVRMaxIMPX + 56, gsVRDieHardY - 3, 120, 20 );
		RestoreExternBackgroundRect( gsVRMaxIMPX + 56, gsVRDieHardY + VR_SELECTOR_ROW - 3, 120, 20 );
	}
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

	// the cap on I.M.P. characters: the same kind of selector, one column to the right
	CHAR16 zNumber[ 16 ];
	swprintf( zNumber, 16, L"%d", giVRMaxIMPChoice );

	RenderGIOSmallSelectionFrame( gsVRMaxIMPX + 36, gsVRDieHardY - 3 );

	DisplayWrappedString( (UINT16)( gsVRMaxIMPX + VR_SELECTOR_TEXT_X ), (UINT16)( gsVRDieHardY + VR_SELECTOR_TITLE_Y ), VR_SELECTOR_WIDTH, 2,
		VR_SELECTOR_FONT, VR_SELECTOR_COLOR, gzGIOScreenText[ GIO_IMP_NUMBER_TITLE_TEXT ], FONT_MCOLOR_BLACK, FALSE, CENTER_JUSTIFIED );

	DisplayWrappedString( (UINT16)( gsVRMaxIMPX + VR_SELECTOR_TEXT_X ), (UINT16)( gsVRDieHardY + 6 ), VR_SELECTOR_WIDTH, 2,
		VR_SELECTOR_FONT, VR_SELECTOR_COLOR, zNumber, FONT_MCOLOR_BLACK, FALSE, CENTER_JUSTIFIED );

	// the I.M.P. price: one row down
	const INT16 sPriceY = (INT16)( gsVRDieHardY + VR_SELECTOR_ROW );

	RenderGIOSmallSelectionFrame( gsVRMaxIMPX + 36, sPriceY - 3 );

	DisplayWrappedString( (UINT16)( gsVRMaxIMPX + VR_SELECTOR_TEXT_X ), (UINT16)( sPriceY + VR_SELECTOR_TITLE_Y ), VR_SELECTOR_WIDTH, 2,
		VR_SELECTOR_FONT, VR_SELECTOR_COLOR, (STR16)VRText( VR_TEXT_IMP_PRICE_TITLE ), FONT_MCOLOR_BLACK, FALSE, CENTER_JUSTIFIED );

	DisplayWrappedString( (UINT16)( gsVRMaxIMPX + VR_SELECTOR_TEXT_X ), (UINT16)( sPriceY + 6 ), VR_SELECTOR_WIDTH, 2,
		VR_SELECTOR_FONT, VR_SELECTOR_COLOR, (STR16)VRText( gfVRIMPPriceChoice ? VR_TEXT_IMP_PRICE_INCREMENTAL : VR_TEXT_IMP_PRICE_CONSTANT ), FONT_MCOLOR_BLACK, FALSE, CENTER_JUSTIFIED );
}

static void VRDieHardConfirmCallback( UINT8 bExitValue )
{
	if ( bExitValue == MSG_BOX_RETURN_YES )
	{
		// a message box cannot be opened from inside another one's callback
		gfVRDieHardConfirmed = TRUE;
	}
	else
	{
		// "no" switches the mode off, as it does for 1.13's Iron Man
		gfVRDieHardChoice = FALSE;
		gfReRenderGIOScreen = TRUE;
	}
}

BOOLEAN VRStartScreenAsksBeforeStart( void )
{
	if ( !gfVRDieHardChoice )
		return( FALSE );

	DoGioMessageBox( MSG_BOX_BASIC_STYLE, (STR16)VRText( VR_TEXT_DIE_HARD_WARNING ), GAME_INIT_OPTIONS_SCREEN, MSG_BOX_FLAG_YESNO, VRDieHardConfirmCallback );
	return( TRUE );
}

void VRStartScreenHandle( void )
{
	if ( !gfVRDieHardConfirmed )
		return;

	gfVRDieHardConfirmed = FALSE;

	// what the start button does when V:R has nothing to ask
	if ( !DisplayMessageToUserAboutIronManMode() )
		DisplayMessageToUserAboutGameDifficulty();
}

void VRStartScreenApply( void )
{
	VRResetGameOptions();
	gVRGameOptions.fDieHardMode = gfVRDieHardChoice;
	gVRGameOptions.ubMaxIMPCharacters = (UINT8)( ( giVRMaxIMPChoice > VRMaxIMPLimit() ) ? VRMaxIMPLimit() : giVRMaxIMPChoice );
	gVRGameOptions.fIncrementalIMPPrice = gfVRIMPPriceChoice;
}
