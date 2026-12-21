#ifndef VR_OLD_SAVE_GENERAL_H
#define VR_OLD_SAVE_GENERAL_H

// Old V:R saves (VROldSave.h): the block of general information (layout-2, section 18). Its
// structure, GENERAL_SAVE_INFO, is local to Ja2/SaveLoadGame.cpp, so this reader is a template
// made there. Only for Ja2/SaveLoadGame.cpp.

#include "VROldSave.h"
#include "VROldSaveStructs.h"
#include "Interface.h"
#include "BufferMan.h"
#include "screenids.h"
#include "PreBattle Interface.h"

template <class T>
BOOLEAN VRReadOldGeneralInfo( CHAR8** ppBuffer, T& n )
{
	VRNoteOldBlock( "General information", ppBuffer );
	static VROldGENERAL_SAVE_INFO old;
	if ( !LoadDataFromBuffer( &old, *ppBuffer, sizeof( old ), "old GENERAL_SAVE_INFO" ) )
		return( FALSE );

	VRCopyOldGENERAL_SAVE_INFO( old, n );

	n.GameOptions = old.GameOptions;
	VRTakeOldGameOptions( &n.GameOptions );

	for ( size_t i = 0; i < VR_OLD_COUNT( n.ubBoxerID ) && i < VR_OLD_COUNT( old.ubBoxerID ); ++i )
		n.ubBoxerID[ i ] = VROldSoldierSlot( old.ubBoxerID[ i ] );

	// the dead of each squad, by profile: 20 squads then
	for ( size_t s = 0; s < VR_OLD_COUNT( n.sDeadMercs ); ++s )
	{
		for ( size_t m = 0; m < VR_OLD_COUNT( n.sDeadMercs[0] ); ++m )
		{
			const INT16 sOld = ( s < VR_OLD_COUNT( old.sDeadMercs ) && m < VR_OLD_COUNT( old.sDeadMercs[0] ) ) ? old.sDeadMercs[ s ][ m ] : -1;
			n.sDeadMercs[ s ][ m ] = ( sOld >= 0 ) ? (INT16)VROldProfileNumber( sOld ) : (INT16)-1;
		}
	}

	// which names are shown, by profile: today's data for every profile, the save's for the old ones
	for ( size_t i = 0; i < VR_OLD_COUNT( n.HiddenNames ); ++i )
		n.HiddenNames[ i ] = !zHiddenNames[ i ].Hidden;
	for ( UINT32 j = 0; j < 255 && j < VR_OLD_COUNT( old.HiddenNames ); ++j )
	{
		const ProfileID p = VROldProfileNumber( j );
		if ( p < VR_OLD_COUNT( n.HiddenNames ) )
			n.HiddenNames[ p ] = old.HiddenNames[ j ];
	}

	// the meanwhile scene in progress names a character
	VRCopyOldMEANWHILE_DEFINITION( old.gCurrentMeanwhileDef, n.gCurrentMeanwhileDef );

	// an old save opens on the strategic map, whatever screen it was saved in (VRBeginOldSaveLoad)
	if ( n.uiCurrentScreen == GAME_SCREEN )
		n.uiCurrentScreen = MAP_SCREEN;

	// no battle is under way on a map that is not loaded, and none is marked on the strategic map
	n.ubEnemyEncounterCode = NO_ENCOUNTER_CODE;
	n.ubExplicitEnemyEncounterCode = NO_ENCOUNTER_CODE;
	n.fBlitBattleSectorLocator = FALSE;

	// the old layout's map flags of aircraft and mobile militia were where today's colour mode is
	n.usMapDisplayColourMode = 0;

	return( TRUE );
}

#endif
