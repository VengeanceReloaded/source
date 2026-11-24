#include "VRProfileOpinions.h"
#include "soldier profile type.h"
#include "BufferMan.h"
#include <string.h>

static BOOLEAN RowHoldsSomething( const MERCPROFILESTRUCT* pProfile, UINT32 uiOther )
{
	if ( pProfile->sDynamicOpinionLongTerm[uiOther] != 0 )
		return( TRUE );

	for ( UINT32 i = 0; i < OPINION_FLAGMASKS_NUMBER; ++i )
	{
		if ( pProfile->usDynamicOpinionFlagmask[uiOther][i] != 0 )
			return( TRUE );
	}

	return( FALSE );
}

BOOLEAN VRSaveProfileOpinions( HWFILE hFile, const MERCPROFILESTRUCT* pProfile )
{
	UINT32 uiNumBytesWritten = 0;
	UINT16 usRows = 0;

	for ( UINT32 uiOther = 0; uiOther < NUM_PROFILES; ++uiOther )
	{
		if ( RowHoldsSomething( pProfile, uiOther ) )
			++usRows;
	}

	if ( !FileWrite( hFile, &usRows, sizeof(usRows), &uiNumBytesWritten ) )
		return( FALSE );

	for ( UINT32 uiOther = 0; uiOther < NUM_PROFILES; ++uiOther )
	{
		if ( !RowHoldsSomething( pProfile, uiOther ) )
			continue;

		ProfileID usOther = (ProfileID)uiOther;

		if ( !FileWrite( hFile, &usOther, sizeof(usOther), &uiNumBytesWritten ) )
			return( FALSE );
		if ( !FileWrite( hFile, (PTR)pProfile->usDynamicOpinionFlagmask[uiOther], sizeof(pProfile->usDynamicOpinionFlagmask[uiOther]), &uiNumBytesWritten ) )
			return( FALSE );
		if ( !FileWrite( hFile, (PTR)&pProfile->sDynamicOpinionLongTerm[uiOther], sizeof(INT8), &uiNumBytesWritten ) )
			return( FALSE );
	}

	return( TRUE );
}

static void ClearOpinions( MERCPROFILESTRUCT* pProfile )
{
	memset( pProfile->usDynamicOpinionFlagmask, 0, sizeof(pProfile->usDynamicOpinionFlagmask) );
	memset( pProfile->sDynamicOpinionLongTerm, 0, sizeof(pProfile->sDynamicOpinionLongTerm) );
}

BOOLEAN VRLoadProfileOpinions( HWFILE hFile, MERCPROFILESTRUCT* pProfile )
{
	UINT32 uiNumBytesRead = 0;
	UINT16 usRows = 0;

	ClearOpinions( pProfile );

	if ( !FileRead( hFile, &usRows, sizeof(usRows), &uiNumBytesRead ) )
		return( FALSE );

	for ( UINT16 usRow = 0; usRow < usRows; ++usRow )
	{
		ProfileID	usOther = 0;
		UINT32		uiMasks[OPINION_FLAGMASKS_NUMBER];
		INT8		bLongTerm = 0;

		if ( !FileRead( hFile, &usOther, sizeof(usOther), &uiNumBytesRead ) )
			return( FALSE );
		if ( !FileRead( hFile, uiMasks, sizeof(uiMasks), &uiNumBytesRead ) )
			return( FALSE );
		if ( !FileRead( hFile, &bLongTerm, sizeof(bLongTerm), &uiNumBytesRead ) )
			return( FALSE );

		if ( usOther >= NUM_PROFILES )
			return( FALSE );

		memcpy( pProfile->usDynamicOpinionFlagmask[usOther], uiMasks, sizeof(uiMasks) );
		pProfile->sDynamicOpinionLongTerm[usOther] = bLongTerm;
	}

	return( TRUE );
}

BOOLEAN VRLoadProfileOpinions( CHAR8** ppBuffer, MERCPROFILESTRUCT* pProfile )
{
	UINT16 usRows = 0;

	ClearOpinions( pProfile );

	if ( !LoadDataFromBuffer( &usRows, *ppBuffer, sizeof(usRows), "V:R profile opinions: number of rows" ) )
		return( FALSE );

	for ( UINT16 usRow = 0; usRow < usRows; ++usRow )
	{
		ProfileID	usOther = 0;
		UINT32		uiMasks[OPINION_FLAGMASKS_NUMBER];
		INT8		bLongTerm = 0;

		if ( !LoadDataFromBuffer( &usOther, *ppBuffer, sizeof(usOther), "V:R profile opinions: other profile" ) )
			return( FALSE );
		if ( !LoadDataFromBuffer( uiMasks, *ppBuffer, sizeof(uiMasks), "V:R profile opinions: flag masks" ) )
			return( FALSE );
		if ( !LoadDataFromBuffer( &bLongTerm, *ppBuffer, sizeof(bLongTerm), "V:R profile opinions: long-term opinion" ) )
			return( FALSE );

		if ( usOther >= NUM_PROFILES )
			return( FALSE );

		memcpy( pProfile->usDynamicOpinionFlagmask[usOther], uiMasks, sizeof(uiMasks) );
		pProfile->sDynamicOpinionLongTerm[usOther] = bLongTerm;
	}

	return( TRUE );
}
