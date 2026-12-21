#ifndef VR_OLD_SAVE_GENERAL_H
#define VR_OLD_SAVE_GENERAL_H

// Old V:R saves: general information. A template, because GENERAL_SAVE_INFO is local to
// Ja2/SaveLoadGame.cpp; include it only there.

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

	// by profile; 20 squads then
	for ( size_t s = 0; s < VR_OLD_COUNT( n.sDeadMercs ); ++s )
	{
		for ( size_t m = 0; m < VR_OLD_COUNT( n.sDeadMercs[0] ); ++m )
		{
			const INT16 sOld = ( s < VR_OLD_COUNT( old.sDeadMercs ) && m < VR_OLD_COUNT( old.sDeadMercs[0] ) ) ? old.sDeadMercs[ s ][ m ] : -1;
			n.sDeadMercs[ s ][ m ] = ( sOld >= 0 ) ? (INT16)VROldProfileNumber( sOld ) : (INT16)-1;
		}
	}

	// by profile; new ones keep today's data
	for ( size_t i = 0; i < VR_OLD_COUNT( n.HiddenNames ); ++i )
		n.HiddenNames[ i ] = !zHiddenNames[ i ].Hidden;
	for ( UINT32 j = 0; j < 255 && j < VR_OLD_COUNT( old.HiddenNames ); ++j )
	{
		const ProfileID p = VROldProfileNumber( j );
		if ( p < VR_OLD_COUNT( n.HiddenNames ) )
			n.HiddenNames[ p ] = old.HiddenNames[ j ];
	}

	// names a character
	VRCopyOldMEANWHILE_DEFINITION( old.gCurrentMeanwhileDef, n.gCurrentMeanwhileDef );

	// an old save opens on the strategic map
	if ( n.uiCurrentScreen == GAME_SCREEN )
		n.uiCurrentScreen = MAP_SCREEN;

	// no sector is loaded, so no battle
	n.ubEnemyEncounterCode = NO_ENCOUNTER_CODE;
	n.ubExplicitEnemyEncounterCode = NO_ENCOUNTER_CODE;
	n.fBlitBattleSectorLocator = FALSE;

	// aircraft and mobile militia map flags then
	n.usMapDisplayColourMode = 0;

	return( TRUE );
}

#endif
