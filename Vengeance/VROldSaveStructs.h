#ifndef VR_OLD_SAVE_STRUCTS_H
#define VR_OLD_SAVE_STRUCTS_H

// WRITTEN BY tools/oldsave_structs.py; do not change by hand, change the program and run it again.
//
// Structures of old V:R's saves (the 2014 build), copied from its source with the old values of the
// constants that size their arrays, and for each a copy into today's structure, field by field by name.
// Soldier and profile numbers are copied as they are; VROldSave.cpp translates them afterwards.
// Only for VROldSave*.cpp.

#include "types.h"
#include "Soldier Control.h"
#include "Overhead.h"
#include "soldier profile type.h"
#include "Campaign Types.h"
#include "Strategic Movement.h"
#include "Meanwhile.h"
#include "Vehicles.h"
#include <cstddef>
#include <cstring>
#include <type_traits>

// VROldSave.cpp: an old soldier slot (one byte, 254 slots) as today's, and an old profile number as today's.
SoldierID VROldSoldierSlot( UINT32 uiOldSlot );
ProfileID VROldProfileNumber( UINT32 uiOldProfile );

#define VR_OLD_COUNT( a ) ( sizeof( a ) / sizeof( ( a )[0] ) )
#define VR_OLD_MIN( a, b ) ( ( a ) < ( b ) ? ( a ) : ( b ) )

// SOLDIERTYPE as old V:R wrote it (source\Tactical\Soldier Control.h), 1416 bytes
#pragma pack( push, 4 )
struct VROldSOLDIERTYPE
{
	UINT8 ubID;
	UINT8 bReserved1;
	CHAR16 name[10];
	UINT8 ubBodyType;
	INT16 bActionPoints;
	INT16 bInitialActionPoints;
	INT8 bOldLife;
	INT8 bVisible;
	INT8 bActive;
	INT8 bTeam;
	void* pTempObject;
	void* pKeyRing;
	UINT8 bInSector;
	INT8 bFlashPortraitFrame;
	INT16 sFractLife;
	INT8 bBleeding;
	INT8 bBreath;
	INT8 bBreathMax;
	INT8 bStealthMode;
	INT16 sBreathRed;
	UINT8 ubWaitActionToDo;
	INT8 ubInsertionDirection;
	INT8 bGunType;
	UINT8 ubOppNum;
	INT8 bLastRenderVisibleValue;
	UINT8 ubAttackingHand;
	INT16 sWeightCarriedAtTurnStart;
	INT32 iHealableInjury;
	BOOLEAN fDoingSurgery;
	signed long lUnregainableBreath;
	UINT8 ubCriticalStatDamage[10];
	UINT8 ubGroupID;
	UINT8 ubMovementNoiseHeard;
	FLOAT dXPos;
	FLOAT dYPos;
	INT16 sOldXPos;
	INT16 sOldYPos;
	INT32 sInitialGridNo;
	INT32 sGridNo;
	UINT8 ubDirection;
	INT16 sHeightAdjustment;
	INT16 sDesiredHeight;
	INT32 sTempNewGridNo;
	INT16 sRoomNo;
	INT8 bOverTerrainType;
	INT8 bOldOverTerrainType;
	INT8 bCollapsed;
	INT8 bBreathCollapsed;
	UINT8 ubDesiredHeight;
	UINT16 usPendingAnimation;
	UINT8 ubPendingStanceChange;
	UINT16 usAnimState;
	UINT32 uiAIDelay;
	INT16 sReloadDelay;
	UINT8 ubAttackerID;
	UINT8 ubPreviousAttackerID;
	INT32 sInsertionGridNo;
	AnimationSurfaceCacheType AnimCache;
	UINT8 bSide;
	UINT8 bViewRange;
	INT8 bNewOppCnt;
	INT8 bService;
	UINT16 usAniCode;
	UINT16 usAniFrame;
	INT16 sAniDelay;
	UINT8 ubDelayedMovementCauseMerc;
	INT32 sDelayedMovementCauseGridNo;
	INT32 sReservedMovementGridNo;
	INT32 sTargetGridNo;
	INT8 bTargetLevel;
	INT8 bTargetCubeLevel;
	INT32 sLastTarget;
	FLOAT dPrevMuzzleOffsetX[2];
	FLOAT dPrevMuzzleOffsetY[2];
	FLOAT dPrevCounterForceX[2];
	FLOAT dPrevCounterForceY[2];
	FLOAT dInitialMuzzleOffsetX;
	FLOAT dInitialMuzzleOffsetY;
	INT8 bTilesMoved;
	FLOAT dNextBleed;
	UINT8 ubTilesMovedPerRTBreathUpdate;
	UINT16 usLastMovementAnimPerRTBreathUpdate;
	INT16 sLocatorFrame;
	INT32 iFaceIndex;
	UINT16 usFrontArcFullTileList[3];
	INT32 usFrontArcFullTileGridNos[3];
	PaletteRepID HeadPal;
	PaletteRepID PantsPal;
	PaletteRepID VestPal;
	PaletteRepID SkinPal;
	PaletteRepID MiscPal;
	void* p8BPPPalette;
	void* p16BPPPalette;
	void* pShades[48];
	void* pGlowShades[20];
	void* pCurrentShade;
	UINT8 ubFadeLevel;
	UINT8 ubServiceCount;
	UINT8 ubServicePartner;
	void* pThrowParams;
	INT8 bReverse;
	void* pLevelNode;
	void* pExternShadowLevelNode;
	void* pRoofUILevelNode;
	void* pBackGround;
	void* pZBackground;
	UINT16 usUnblitX;
	UINT16 usUnblitY;
	UINT16 usUnblitWidth;
	UINT16 usUnblitHeight;
	UINT8 ubStrategicInsertionCode;
	INT32 usStrategicInsertionData;
	INT32 iLight;
	INT32 iMuzFlash;
	INT8 bMuzFlashCount;
	INT16 sX;
	INT16 sY;
	UINT16 usOldAniState;
	INT16 sOldAniCode;
	INT8 bBulletsLeft;
	UINT8 ubSuppressionPoints;
	UINT32 uiTimeOfLastRandomAction;
	INT16 usLastRandomAnim;
	UINT16 usAnimSurface;
	UINT16 sZLevel;
	INT32 sWalkToAttackGridNo;
	INT16 sWalkToAttackWalkToCost;
	INT16 sLocatorOffX;
	INT16 sLocatorOffY;
	void* pForcedShade;
	INT8 bDisplayDamageCount;
	INT16 sDamage;
	INT16 sDamageX;
	INT16 sDamageY;
	INT8 bDamageDir;
	INT8 bDoBurst;
	INT16 usUIMovementMode;
	INT8 bUIInterfaceLevel;
	UINT8 ubProfile;
	UINT8 ubQuoteRecord;
	UINT8 ubQuoteActionID;
	UINT8 ubBattleSoundID;
	UINT8 ubClosePanelFrame;
	UINT8 ubDeadPanelFrame;
	INT8 bOpenPanelFrame;
	INT16 sPanelFaceX;
	INT16 sPanelFaceY;
	INT8 bNumHitsThisTurn;
	UINT16 usQuoteSaidFlags;
	INT8 bLastSkillCheck;
	INT8 ubSkillCheckAttempts;
	INT8 bVocalVolume;
	INT8 bStartFallDir;
	UINT8 ubPendingDirection;
	UINT32 uiAnimSubFlags;
	UINT8 bAimShotLocation;
	UINT8 ubHitLocation;
	void* pEffectShades[2];
	UINT8 ubPlannedUIAPCost;
	INT16 sPlannedTargetX;
	INT16 sPlannedTargetY;
	INT32 sSpreadLocations[6];
	INT32 sStartGridNo;
	INT32 sEndGridNo;
	INT32 sForcastGridno;
	INT16 sZLevelOverride;
	INT8 bMovedPriorToInterrupt;
	INT32 iEndofContractTime;
	INT32 iStartContractTime;
	INT32 iTotalContractLength;
	INT32 iNextActionSpecialData;
	UINT8 ubWhatKindOfMercAmI;
	INT8 bAssignment;
	INT8 bOldAssignment;
	INT8 bTrainStat;
	INT16 sSectorX;
	INT16 sSectorY;
	INT8 bSectorZ;
	INT32 iVehicleId;
	PathStPtr pMercPath;
	UINT16 usMedicalDeposit;
	UINT16 usLifeInsurance;
	UINT32 uiStartMovementTime;
	UINT32 uiOptimumMovementTime;
	UINT32 usLastUpdateTime;
	UINT32 uiSoldierUpdateNumber;
	BYTE ubSoldierUpdateType;
	INT32 sScheduledStop;
	INT32 iStartOfInsuranceContract;
	UINT32 uiLastAssignmentChangeMin;
	INT32 iTotalLengthOfInsuranceContract;
	UINT8 ubSoldierClass;
	UINT8 ubAPsLostToSuppression;
	UINT8 ubSuppressorID;
	UINT8 ubDesiredSquadAssignment;
	UINT8 ubNumTraversalsAllowedToMerge;
	UINT16 usPendingAnimation2;
	UINT8 ubCivilianGroup;
	UINT32 uiUniqueSoldierIdValue;
	INT8 bEndDoorOpenCode;
	UINT8 ubScheduleID;
	INT32 sEndDoorOpenCodeData;
	INT8 bBlockedByAnotherMercDirection;
	UINT16 usAttackingWeapon;
	INT8 bWeaponMode;
	UINT8 ubTargetID;
	INT8 bAIScheduleProgress;
	INT32 sOffWorldGridNo;
	void* pAniTile;
	INT8 bCamo;
	INT32 sAbsoluteFinalDestination;
	UINT8 ubHiResDirection;
	UINT8 ubHiResDesiredDirection;
	UINT8 ubLastFootPrintSound;
	INT8 bVehicleID;
	INT8 bMovementDirection;
	INT32 sOldGridNo;
	UINT16 usDontUpdateNewGridNoOnMoveAnimChange;
	INT16 sBoundingBoxWidth;
	INT16 sBoundingBoxHeight;
	INT16 sBoundingBoxOffsetX;
	INT16 sBoundingBoxOffsetY;
	UINT32 uiTimeSameBattleSndDone;
	INT8 bOldBattleSnd;
	INT32 iBurstSoundID;
	INT8 bSlotItemTakenFrom;
	UINT8 ubAutoBandagingMedic;
	UINT8 ubRobotRemoteHolderID;
	UINT32 uiTimeOfLastContractUpdate;
	INT8 bTypeOfLastContract;
	INT8 bTurnsCollapsed;
	INT8 bSleepDrugCounter;
	UINT8 ubMilitiaKills;
	INT8 bBlindedCounter;
	UINT8 ubHoursOnAssignment;
	UINT8 ubMercJustFired;
	UINT8 ubTurnsUntilCanSayHeardNoise;
	UINT16 usQuoteSaidExtFlags;
	INT32 sContPathLocation;
	INT8 bGoodContPath;
	UINT8 ubPendingActionInterrupted;
	INT8 bNoiseLevel;
	INT8 bRegenerationCounter;
	INT8 bRegenBoostersUsedToday;
	INT8 bNumPelletsHitBy;
	INT32 sSkillCheckGridNo;
	UINT8 ubLastEnemyCycledID;
	UINT8 ubPrevSectorID;
	UINT8 ubNumTilesMovesSinceLastForget;
	INT8 bTurningIncrement;
	UINT32 uiBattleSoundID;
	UINT16 usValueGoneUp;
	UINT8 ubNumLocateCycles;
	UINT8 ubDelayedMovementFlags;
	UINT8 ubCTGTTargetID;
	UINT32 uiMercChecksum;
	INT8 bCurrentCivQuote;
	INT8 bCurrentCivQuoteDelta;
	UINT8 ubMiscSoldierFlags;
	UINT8 ubReasonCantFinishMove;
	INT32 sLocationOfFadeStart;
	UINT8 bUseExitGridForReentryDirection;
	UINT32 uiTimeSinceLastSpoke;
	UINT8 ubContractRenewalQuoteCode;
	INT32 sPreTraversalGridNo;
	UINT32 uiXRayActivatedTime;
	INT8 bTurningFromUI;
	INT8 bPendingActionData5;
	INT8 bDelayedStrategicMoraleMod;
	UINT8 ubDoorOpeningNoise;
	void* pGroup;
	UINT8 ubLeaveHistoryCode;
	INT8 bOverrideMoveSpeed;
	UINT32 uiTimeSoldierWillArrive;
	INT8 bVehicleUnderRepairID;
	INT32 iTimeCanSignElsewhere;
	INT8 bHospitalPriceModifier;
	UINT32 uiStartTimeOfInsuranceContract;
	INT8 bCorpseQuoteTolerance;
	INT8 bDeafenedCounter;
	INT32 iPositionSndID;
	INT32 iTuringSoundID;
	UINT8 ubLastDamageReason;
	INT32 sLastTwoLocations[2];
	INT32 uiTimeSinceLastBleedGrunt;
	UINT8 ubNextToPreviousAttackerID;
	UINT8 bDoAutofire;
	INT8 numFlanks;
	INT32 lastFlankSpot;
	INT8 sniper;
	INT16 origDir;
	INT8 wornCamo;
	INT8 urbanCamo;
	INT8 wornUrbanCamo;
	INT8 desertCamo;
	INT8 wornDesertCamo;
	INT8 snowCamo;
	INT8 wornSnowCamo;
	INT16 sFacilityTypeOperated;
	INT8 bScopeMode;
	INT8 bPoisonBleeding;
	INT8 bPoisonLife;
	INT8 bPoisonSum;
	INT16 bPoisonResistance;
	INT16 bPoisonAbsorption;
	INT16 bExtraStrength;
	INT16 bExtraDexterity;
	INT16 bExtraAgility;
	INT16 bExtraWisdom;
	INT8 bExtraExpLevel;
	UINT32 usSoldierFlagMask;
	INT32 bFoodLevel;
	INT32 bDrinkLevel;
	UINT8 usStarveDamageHealth;
	UINT8 usStarveDamageStrength;
	INT16 bOverTurnAPS;
	INT32 sMTActionGridNo;
	UINT8 usMultiTurnAction;
	INT16 bAIIndex;
	UINT16 usSoldierProfile;
	UINT8 usItemMoveSectorID;
	UINT8 usAISkillUse;
	UINT16 usSkillCounter[20];
	UINT32 usSkillCooldown[20];
	UINT8 ubFiller[20];
	UINT32 usSoldierFlagMask2;
};
#pragma pack( pop )
static_assert( sizeof( VROldSOLDIERTYPE ) == 1416, "old SOLDIERTYPE: size measured in the old saves" );
static_assert( offsetof( VROldSOLDIERTYPE, ubOppNum ) == 53, "old SOLDIERTYPE: offset measured in the old saves" );
static_assert( offsetof( VROldSOLDIERTYPE, ubAttackerID ) == 138, "old SOLDIERTYPE: offset measured in the old saves" );
static_assert( offsetof( VROldSOLDIERTYPE, ubProfile ) == 813, "old SOLDIERTYPE: offset measured in the old saves" );
static_assert( offsetof( VROldSOLDIERTYPE, bAssignment ) == 917, "old SOLDIERTYPE: offset measured in the old saves" );
static_assert( offsetof( VROldSOLDIERTYPE, sSectorX ) == 920, "old SOLDIERTYPE: offset measured in the old saves" );
static_assert( offsetof( VROldSOLDIERTYPE, ubFiller ) == 1392, "old SOLDIERTYPE: offset measured in the old saves" );
static_assert( offsetof( VROldSOLDIERTYPE, usSoldierFlagMask2 ) == 1412, "old SOLDIERTYPE: offset measured in the old saves" );

// Copies the 286 fields old and new SOLDIERTYPE share. Not copied: pointers, fillers, and
//   translated: soldier slots and profile numbers (ubID, ubOppNum, ubAttackerID, ubPreviousAttackerID, ubServicePartner, ubProfile, ubSuppressorID, ubTargetID, ubAutoBandagingMedic, ubRobotRemoteHolderID, ubLastEnemyCycledID, ubCTGTTargetID, bOverrideMoveSpeed, ubNextToPreviousAttackerID)
//   one byte then, two now, copied as they are (none may hold a soldier slot or profile): none
//   dropped (only the old structure has them): bPoisonBleeding, bPoisonLife, bPoisonSum, bPoisonResistance, bPoisonAbsorption
//   left alone (not plain values): AnimCache (AnimationSurfaceCacheType)
//   kept from today's data (who the character is, or copied by hand): none
//   only today's structure has: sWalkToAttackMovementMode, sWalkToAttackEndDirection, bAimMeleeLocation, ubMilitiaAssists, sNonNPCTraderID, usDragPersonID, sDragCorpseID, usChatPartnerID, sDiseasePoints, sDiseaseFlag, ubHoursRemainingOnMiniEvent, usGLDelayMode, usBarrelMode, usBarrelCounter, sFocusGridNo, usIndividualMilitiaID, usDisabilityFlagMask, sDragGridNo
inline void VRCopyOldSOLDIERTYPE( const VROldSOLDIERTYPE& o, SOLDIERTYPE& n )
{
	n.ubID = VROldSoldierSlot( o.ubID );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.name ), VR_OLD_COUNT( o.name ) ); ++i ) n.name[i] = static_cast<std::remove_reference<decltype( n.name[0] )>::type>( o.name[i] );
	n.ubBodyType = static_cast<decltype( n.ubBodyType )>( o.ubBodyType );
	n.bActionPoints = static_cast<decltype( n.bActionPoints )>( o.bActionPoints );
	n.bInitialActionPoints = static_cast<decltype( n.bInitialActionPoints )>( o.bInitialActionPoints );
	n.bOldLife = static_cast<decltype( n.bOldLife )>( o.bOldLife );
	n.bVisible = static_cast<decltype( n.bVisible )>( o.bVisible );
	n.bActive = static_cast<decltype( n.bActive )>( o.bActive );
	n.bTeam = static_cast<decltype( n.bTeam )>( o.bTeam );
	n.bInSector = static_cast<decltype( n.bInSector )>( o.bInSector );
	n.bFlashPortraitFrame = static_cast<decltype( n.bFlashPortraitFrame )>( o.bFlashPortraitFrame );
	n.sFractLife = static_cast<decltype( n.sFractLife )>( o.sFractLife );
	n.bBleeding = static_cast<decltype( n.bBleeding )>( o.bBleeding );
	n.bBreath = static_cast<decltype( n.bBreath )>( o.bBreath );
	n.bBreathMax = static_cast<decltype( n.bBreathMax )>( o.bBreathMax );
	n.bStealthMode = static_cast<decltype( n.bStealthMode )>( o.bStealthMode );
	n.sBreathRed = static_cast<decltype( n.sBreathRed )>( o.sBreathRed );
	n.ubWaitActionToDo = static_cast<decltype( n.ubWaitActionToDo )>( o.ubWaitActionToDo );
	n.ubInsertionDirection = static_cast<decltype( n.ubInsertionDirection )>( o.ubInsertionDirection );
	n.bGunType = static_cast<decltype( n.bGunType )>( o.bGunType );
	n.ubOppNum = VROldSoldierSlot( o.ubOppNum );
	n.bLastRenderVisibleValue = static_cast<decltype( n.bLastRenderVisibleValue )>( o.bLastRenderVisibleValue );
	n.ubAttackingHand = static_cast<decltype( n.ubAttackingHand )>( o.ubAttackingHand );
	n.sWeightCarriedAtTurnStart = static_cast<decltype( n.sWeightCarriedAtTurnStart )>( o.sWeightCarriedAtTurnStart );
	n.iHealableInjury = static_cast<decltype( n.iHealableInjury )>( o.iHealableInjury );
	n.fDoingSurgery = static_cast<decltype( n.fDoingSurgery )>( o.fDoingSurgery );
	n.lUnregainableBreath = static_cast<decltype( n.lUnregainableBreath )>( o.lUnregainableBreath );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.ubCriticalStatDamage ), VR_OLD_COUNT( o.ubCriticalStatDamage ) ); ++i ) n.ubCriticalStatDamage[i] = static_cast<std::remove_reference<decltype( n.ubCriticalStatDamage[0] )>::type>( o.ubCriticalStatDamage[i] );
	n.ubGroupID = static_cast<decltype( n.ubGroupID )>( o.ubGroupID );
	n.ubMovementNoiseHeard = static_cast<decltype( n.ubMovementNoiseHeard )>( o.ubMovementNoiseHeard );
	n.dXPos = static_cast<decltype( n.dXPos )>( o.dXPos );
	n.dYPos = static_cast<decltype( n.dYPos )>( o.dYPos );
	n.sOldXPos = static_cast<decltype( n.sOldXPos )>( o.sOldXPos );
	n.sOldYPos = static_cast<decltype( n.sOldYPos )>( o.sOldYPos );
	n.sInitialGridNo = static_cast<decltype( n.sInitialGridNo )>( o.sInitialGridNo );
	n.sGridNo = static_cast<decltype( n.sGridNo )>( o.sGridNo );
	n.ubDirection = static_cast<decltype( n.ubDirection )>( o.ubDirection );
	n.sHeightAdjustment = static_cast<decltype( n.sHeightAdjustment )>( o.sHeightAdjustment );
	n.sDesiredHeight = static_cast<decltype( n.sDesiredHeight )>( o.sDesiredHeight );
	n.sTempNewGridNo = static_cast<decltype( n.sTempNewGridNo )>( o.sTempNewGridNo );
	n.sRoomNo = static_cast<decltype( n.sRoomNo )>( o.sRoomNo );
	n.bOverTerrainType = static_cast<decltype( n.bOverTerrainType )>( o.bOverTerrainType );
	n.bOldOverTerrainType = static_cast<decltype( n.bOldOverTerrainType )>( o.bOldOverTerrainType );
	n.bCollapsed = static_cast<decltype( n.bCollapsed )>( o.bCollapsed );
	n.bBreathCollapsed = static_cast<decltype( n.bBreathCollapsed )>( o.bBreathCollapsed );
	n.ubDesiredHeight = static_cast<decltype( n.ubDesiredHeight )>( o.ubDesiredHeight );
	n.usPendingAnimation = static_cast<decltype( n.usPendingAnimation )>( o.usPendingAnimation );
	n.ubPendingStanceChange = static_cast<decltype( n.ubPendingStanceChange )>( o.ubPendingStanceChange );
	n.usAnimState = static_cast<decltype( n.usAnimState )>( o.usAnimState );
	n.uiAIDelay = static_cast<decltype( n.uiAIDelay )>( o.uiAIDelay );
	n.sReloadDelay = static_cast<decltype( n.sReloadDelay )>( o.sReloadDelay );
	n.ubAttackerID = VROldSoldierSlot( o.ubAttackerID );
	n.ubPreviousAttackerID = VROldSoldierSlot( o.ubPreviousAttackerID );
	n.sInsertionGridNo = static_cast<decltype( n.sInsertionGridNo )>( o.sInsertionGridNo );
	n.bSide = static_cast<decltype( n.bSide )>( o.bSide );
	n.bViewRange = static_cast<decltype( n.bViewRange )>( o.bViewRange );
	n.bNewOppCnt = static_cast<decltype( n.bNewOppCnt )>( o.bNewOppCnt );
	n.bService = static_cast<decltype( n.bService )>( o.bService );
	n.usAniCode = static_cast<decltype( n.usAniCode )>( o.usAniCode );
	n.usAniFrame = static_cast<decltype( n.usAniFrame )>( o.usAniFrame );
	n.sAniDelay = static_cast<decltype( n.sAniDelay )>( o.sAniDelay );
	n.ubDelayedMovementCauseMerc = static_cast<decltype( n.ubDelayedMovementCauseMerc )>( o.ubDelayedMovementCauseMerc );
	n.sDelayedMovementCauseGridNo = static_cast<decltype( n.sDelayedMovementCauseGridNo )>( o.sDelayedMovementCauseGridNo );
	n.sReservedMovementGridNo = static_cast<decltype( n.sReservedMovementGridNo )>( o.sReservedMovementGridNo );
	n.sTargetGridNo = static_cast<decltype( n.sTargetGridNo )>( o.sTargetGridNo );
	n.bTargetLevel = static_cast<decltype( n.bTargetLevel )>( o.bTargetLevel );
	n.bTargetCubeLevel = static_cast<decltype( n.bTargetCubeLevel )>( o.bTargetCubeLevel );
	n.sLastTarget = static_cast<decltype( n.sLastTarget )>( o.sLastTarget );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.dPrevMuzzleOffsetX ), VR_OLD_COUNT( o.dPrevMuzzleOffsetX ) ); ++i ) n.dPrevMuzzleOffsetX[i] = static_cast<std::remove_reference<decltype( n.dPrevMuzzleOffsetX[0] )>::type>( o.dPrevMuzzleOffsetX[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.dPrevMuzzleOffsetY ), VR_OLD_COUNT( o.dPrevMuzzleOffsetY ) ); ++i ) n.dPrevMuzzleOffsetY[i] = static_cast<std::remove_reference<decltype( n.dPrevMuzzleOffsetY[0] )>::type>( o.dPrevMuzzleOffsetY[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.dPrevCounterForceX ), VR_OLD_COUNT( o.dPrevCounterForceX ) ); ++i ) n.dPrevCounterForceX[i] = static_cast<std::remove_reference<decltype( n.dPrevCounterForceX[0] )>::type>( o.dPrevCounterForceX[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.dPrevCounterForceY ), VR_OLD_COUNT( o.dPrevCounterForceY ) ); ++i ) n.dPrevCounterForceY[i] = static_cast<std::remove_reference<decltype( n.dPrevCounterForceY[0] )>::type>( o.dPrevCounterForceY[i] );
	n.dInitialMuzzleOffsetX = static_cast<decltype( n.dInitialMuzzleOffsetX )>( o.dInitialMuzzleOffsetX );
	n.dInitialMuzzleOffsetY = static_cast<decltype( n.dInitialMuzzleOffsetY )>( o.dInitialMuzzleOffsetY );
	n.bTilesMoved = static_cast<decltype( n.bTilesMoved )>( o.bTilesMoved );
	n.dNextBleed = static_cast<decltype( n.dNextBleed )>( o.dNextBleed );
	n.ubTilesMovedPerRTBreathUpdate = static_cast<decltype( n.ubTilesMovedPerRTBreathUpdate )>( o.ubTilesMovedPerRTBreathUpdate );
	n.usLastMovementAnimPerRTBreathUpdate = static_cast<decltype( n.usLastMovementAnimPerRTBreathUpdate )>( o.usLastMovementAnimPerRTBreathUpdate );
	n.sLocatorFrame = static_cast<decltype( n.sLocatorFrame )>( o.sLocatorFrame );
	n.iFaceIndex = static_cast<decltype( n.iFaceIndex )>( o.iFaceIndex );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.usFrontArcFullTileList ), VR_OLD_COUNT( o.usFrontArcFullTileList ) ); ++i ) n.usFrontArcFullTileList[i] = static_cast<std::remove_reference<decltype( n.usFrontArcFullTileList[0] )>::type>( o.usFrontArcFullTileList[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.usFrontArcFullTileGridNos ), VR_OLD_COUNT( o.usFrontArcFullTileGridNos ) ); ++i ) n.usFrontArcFullTileGridNos[i] = static_cast<std::remove_reference<decltype( n.usFrontArcFullTileGridNos[0] )>::type>( o.usFrontArcFullTileGridNos[i] );
	static_assert( sizeof( n.HeadPal ) == sizeof( o.HeadPal ), "HeadPal changed size" ); memcpy( &n.HeadPal, &o.HeadPal, sizeof( n.HeadPal ) );
	static_assert( sizeof( n.PantsPal ) == sizeof( o.PantsPal ), "PantsPal changed size" ); memcpy( &n.PantsPal, &o.PantsPal, sizeof( n.PantsPal ) );
	static_assert( sizeof( n.VestPal ) == sizeof( o.VestPal ), "VestPal changed size" ); memcpy( &n.VestPal, &o.VestPal, sizeof( n.VestPal ) );
	static_assert( sizeof( n.SkinPal ) == sizeof( o.SkinPal ), "SkinPal changed size" ); memcpy( &n.SkinPal, &o.SkinPal, sizeof( n.SkinPal ) );
	static_assert( sizeof( n.MiscPal ) == sizeof( o.MiscPal ), "MiscPal changed size" ); memcpy( &n.MiscPal, &o.MiscPal, sizeof( n.MiscPal ) );
	n.ubFadeLevel = static_cast<decltype( n.ubFadeLevel )>( o.ubFadeLevel );
	n.ubServiceCount = static_cast<decltype( n.ubServiceCount )>( o.ubServiceCount );
	n.ubServicePartner = VROldSoldierSlot( o.ubServicePartner );
	n.bReverse = static_cast<decltype( n.bReverse )>( o.bReverse );
	n.usUnblitX = static_cast<decltype( n.usUnblitX )>( o.usUnblitX );
	n.usUnblitY = static_cast<decltype( n.usUnblitY )>( o.usUnblitY );
	n.usUnblitWidth = static_cast<decltype( n.usUnblitWidth )>( o.usUnblitWidth );
	n.usUnblitHeight = static_cast<decltype( n.usUnblitHeight )>( o.usUnblitHeight );
	n.ubStrategicInsertionCode = static_cast<decltype( n.ubStrategicInsertionCode )>( o.ubStrategicInsertionCode );
	n.usStrategicInsertionData = static_cast<decltype( n.usStrategicInsertionData )>( o.usStrategicInsertionData );
	n.iLight = static_cast<decltype( n.iLight )>( o.iLight );
	n.iMuzFlash = static_cast<decltype( n.iMuzFlash )>( o.iMuzFlash );
	n.bMuzFlashCount = static_cast<decltype( n.bMuzFlashCount )>( o.bMuzFlashCount );
	n.sX = static_cast<decltype( n.sX )>( o.sX );
	n.sY = static_cast<decltype( n.sY )>( o.sY );
	n.usOldAniState = static_cast<decltype( n.usOldAniState )>( o.usOldAniState );
	n.sOldAniCode = static_cast<decltype( n.sOldAniCode )>( o.sOldAniCode );
	n.bBulletsLeft = static_cast<decltype( n.bBulletsLeft )>( o.bBulletsLeft );
	n.ubSuppressionPoints = static_cast<decltype( n.ubSuppressionPoints )>( o.ubSuppressionPoints );
	n.uiTimeOfLastRandomAction = static_cast<decltype( n.uiTimeOfLastRandomAction )>( o.uiTimeOfLastRandomAction );
	n.usLastRandomAnim = static_cast<decltype( n.usLastRandomAnim )>( o.usLastRandomAnim );
	n.usAnimSurface = static_cast<decltype( n.usAnimSurface )>( o.usAnimSurface );
	n.sZLevel = static_cast<decltype( n.sZLevel )>( o.sZLevel );
	n.sWalkToAttackGridNo = static_cast<decltype( n.sWalkToAttackGridNo )>( o.sWalkToAttackGridNo );
	n.sWalkToAttackWalkToCost = static_cast<decltype( n.sWalkToAttackWalkToCost )>( o.sWalkToAttackWalkToCost );
	n.sLocatorOffX = static_cast<decltype( n.sLocatorOffX )>( o.sLocatorOffX );
	n.sLocatorOffY = static_cast<decltype( n.sLocatorOffY )>( o.sLocatorOffY );
	n.bDisplayDamageCount = static_cast<decltype( n.bDisplayDamageCount )>( o.bDisplayDamageCount );
	n.sDamage = static_cast<decltype( n.sDamage )>( o.sDamage );
	n.sDamageX = static_cast<decltype( n.sDamageX )>( o.sDamageX );
	n.sDamageY = static_cast<decltype( n.sDamageY )>( o.sDamageY );
	n.bDamageDir = static_cast<decltype( n.bDamageDir )>( o.bDamageDir );
	n.bDoBurst = static_cast<decltype( n.bDoBurst )>( o.bDoBurst );
	n.usUIMovementMode = static_cast<decltype( n.usUIMovementMode )>( o.usUIMovementMode );
	n.bUIInterfaceLevel = static_cast<decltype( n.bUIInterfaceLevel )>( o.bUIInterfaceLevel );
	n.ubProfile = VROldProfileNumber( o.ubProfile );
	n.ubQuoteRecord = static_cast<decltype( n.ubQuoteRecord )>( o.ubQuoteRecord );
	n.ubQuoteActionID = static_cast<decltype( n.ubQuoteActionID )>( o.ubQuoteActionID );
	n.ubBattleSoundID = static_cast<decltype( n.ubBattleSoundID )>( o.ubBattleSoundID );
	n.ubClosePanelFrame = static_cast<decltype( n.ubClosePanelFrame )>( o.ubClosePanelFrame );
	n.ubDeadPanelFrame = static_cast<decltype( n.ubDeadPanelFrame )>( o.ubDeadPanelFrame );
	n.bOpenPanelFrame = static_cast<decltype( n.bOpenPanelFrame )>( o.bOpenPanelFrame );
	n.sPanelFaceX = static_cast<decltype( n.sPanelFaceX )>( o.sPanelFaceX );
	n.sPanelFaceY = static_cast<decltype( n.sPanelFaceY )>( o.sPanelFaceY );
	n.bNumHitsThisTurn = static_cast<decltype( n.bNumHitsThisTurn )>( o.bNumHitsThisTurn );
	n.usQuoteSaidFlags = static_cast<decltype( n.usQuoteSaidFlags )>( o.usQuoteSaidFlags );
	n.bLastSkillCheck = static_cast<decltype( n.bLastSkillCheck )>( o.bLastSkillCheck );
	n.ubSkillCheckAttempts = static_cast<decltype( n.ubSkillCheckAttempts )>( o.ubSkillCheckAttempts );
	n.bVocalVolume = static_cast<decltype( n.bVocalVolume )>( o.bVocalVolume );
	n.bStartFallDir = static_cast<decltype( n.bStartFallDir )>( o.bStartFallDir );
	n.ubPendingDirection = static_cast<decltype( n.ubPendingDirection )>( o.ubPendingDirection );
	n.uiAnimSubFlags = static_cast<decltype( n.uiAnimSubFlags )>( o.uiAnimSubFlags );
	n.bAimShotLocation = static_cast<decltype( n.bAimShotLocation )>( o.bAimShotLocation );
	n.ubHitLocation = static_cast<decltype( n.ubHitLocation )>( o.ubHitLocation );
	n.ubPlannedUIAPCost = static_cast<decltype( n.ubPlannedUIAPCost )>( o.ubPlannedUIAPCost );
	n.sPlannedTargetX = static_cast<decltype( n.sPlannedTargetX )>( o.sPlannedTargetX );
	n.sPlannedTargetY = static_cast<decltype( n.sPlannedTargetY )>( o.sPlannedTargetY );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.sSpreadLocations ), VR_OLD_COUNT( o.sSpreadLocations ) ); ++i ) n.sSpreadLocations[i] = static_cast<std::remove_reference<decltype( n.sSpreadLocations[0] )>::type>( o.sSpreadLocations[i] );
	n.sStartGridNo = static_cast<decltype( n.sStartGridNo )>( o.sStartGridNo );
	n.sEndGridNo = static_cast<decltype( n.sEndGridNo )>( o.sEndGridNo );
	n.sForcastGridno = static_cast<decltype( n.sForcastGridno )>( o.sForcastGridno );
	n.sZLevelOverride = static_cast<decltype( n.sZLevelOverride )>( o.sZLevelOverride );
	n.bMovedPriorToInterrupt = static_cast<decltype( n.bMovedPriorToInterrupt )>( o.bMovedPriorToInterrupt );
	n.iEndofContractTime = static_cast<decltype( n.iEndofContractTime )>( o.iEndofContractTime );
	n.iStartContractTime = static_cast<decltype( n.iStartContractTime )>( o.iStartContractTime );
	n.iTotalContractLength = static_cast<decltype( n.iTotalContractLength )>( o.iTotalContractLength );
	n.iNextActionSpecialData = static_cast<decltype( n.iNextActionSpecialData )>( o.iNextActionSpecialData );
	n.ubWhatKindOfMercAmI = static_cast<decltype( n.ubWhatKindOfMercAmI )>( o.ubWhatKindOfMercAmI );
	n.bAssignment = static_cast<decltype( n.bAssignment )>( o.bAssignment );
	n.bOldAssignment = static_cast<decltype( n.bOldAssignment )>( o.bOldAssignment );
	n.bTrainStat = static_cast<decltype( n.bTrainStat )>( o.bTrainStat );
	n.sSectorX = static_cast<decltype( n.sSectorX )>( o.sSectorX );
	n.sSectorY = static_cast<decltype( n.sSectorY )>( o.sSectorY );
	n.bSectorZ = static_cast<decltype( n.bSectorZ )>( o.bSectorZ );
	n.iVehicleId = static_cast<decltype( n.iVehicleId )>( o.iVehicleId );
	n.usMedicalDeposit = static_cast<decltype( n.usMedicalDeposit )>( o.usMedicalDeposit );
	n.usLifeInsurance = static_cast<decltype( n.usLifeInsurance )>( o.usLifeInsurance );
	n.uiStartMovementTime = static_cast<decltype( n.uiStartMovementTime )>( o.uiStartMovementTime );
	n.uiOptimumMovementTime = static_cast<decltype( n.uiOptimumMovementTime )>( o.uiOptimumMovementTime );
	n.usLastUpdateTime = static_cast<decltype( n.usLastUpdateTime )>( o.usLastUpdateTime );
	n.uiSoldierUpdateNumber = static_cast<decltype( n.uiSoldierUpdateNumber )>( o.uiSoldierUpdateNumber );
	n.ubSoldierUpdateType = static_cast<decltype( n.ubSoldierUpdateType )>( o.ubSoldierUpdateType );
	n.sScheduledStop = static_cast<decltype( n.sScheduledStop )>( o.sScheduledStop );
	n.iStartOfInsuranceContract = static_cast<decltype( n.iStartOfInsuranceContract )>( o.iStartOfInsuranceContract );
	n.uiLastAssignmentChangeMin = static_cast<decltype( n.uiLastAssignmentChangeMin )>( o.uiLastAssignmentChangeMin );
	n.iTotalLengthOfInsuranceContract = static_cast<decltype( n.iTotalLengthOfInsuranceContract )>( o.iTotalLengthOfInsuranceContract );
	n.ubSoldierClass = static_cast<decltype( n.ubSoldierClass )>( o.ubSoldierClass );
	n.ubAPsLostToSuppression = static_cast<decltype( n.ubAPsLostToSuppression )>( o.ubAPsLostToSuppression );
	n.ubSuppressorID = VROldSoldierSlot( o.ubSuppressorID );
	n.ubDesiredSquadAssignment = static_cast<decltype( n.ubDesiredSquadAssignment )>( o.ubDesiredSquadAssignment );
	n.ubNumTraversalsAllowedToMerge = static_cast<decltype( n.ubNumTraversalsAllowedToMerge )>( o.ubNumTraversalsAllowedToMerge );
	n.usPendingAnimation2 = static_cast<decltype( n.usPendingAnimation2 )>( o.usPendingAnimation2 );
	n.ubCivilianGroup = static_cast<decltype( n.ubCivilianGroup )>( o.ubCivilianGroup );
	n.uiUniqueSoldierIdValue = static_cast<decltype( n.uiUniqueSoldierIdValue )>( o.uiUniqueSoldierIdValue );
	n.bEndDoorOpenCode = static_cast<decltype( n.bEndDoorOpenCode )>( o.bEndDoorOpenCode );
	n.ubScheduleID = static_cast<decltype( n.ubScheduleID )>( o.ubScheduleID );
	n.sEndDoorOpenCodeData = static_cast<decltype( n.sEndDoorOpenCodeData )>( o.sEndDoorOpenCodeData );
	n.bBlockedByAnotherMercDirection = static_cast<decltype( n.bBlockedByAnotherMercDirection )>( o.bBlockedByAnotherMercDirection );
	n.usAttackingWeapon = static_cast<decltype( n.usAttackingWeapon )>( o.usAttackingWeapon );
	n.bWeaponMode = static_cast<decltype( n.bWeaponMode )>( o.bWeaponMode );
	n.ubTargetID = VROldSoldierSlot( o.ubTargetID );
	n.bAIScheduleProgress = static_cast<decltype( n.bAIScheduleProgress )>( o.bAIScheduleProgress );
	n.sOffWorldGridNo = static_cast<decltype( n.sOffWorldGridNo )>( o.sOffWorldGridNo );
	n.bCamo = static_cast<decltype( n.bCamo )>( o.bCamo );
	n.sAbsoluteFinalDestination = static_cast<decltype( n.sAbsoluteFinalDestination )>( o.sAbsoluteFinalDestination );
	n.ubHiResDirection = static_cast<decltype( n.ubHiResDirection )>( o.ubHiResDirection );
	n.ubHiResDesiredDirection = static_cast<decltype( n.ubHiResDesiredDirection )>( o.ubHiResDesiredDirection );
	n.ubLastFootPrintSound = static_cast<decltype( n.ubLastFootPrintSound )>( o.ubLastFootPrintSound );
	n.bVehicleID = static_cast<decltype( n.bVehicleID )>( o.bVehicleID );
	n.bMovementDirection = static_cast<decltype( n.bMovementDirection )>( o.bMovementDirection );
	n.sOldGridNo = static_cast<decltype( n.sOldGridNo )>( o.sOldGridNo );
	n.usDontUpdateNewGridNoOnMoveAnimChange = static_cast<decltype( n.usDontUpdateNewGridNoOnMoveAnimChange )>( o.usDontUpdateNewGridNoOnMoveAnimChange );
	n.sBoundingBoxWidth = static_cast<decltype( n.sBoundingBoxWidth )>( o.sBoundingBoxWidth );
	n.sBoundingBoxHeight = static_cast<decltype( n.sBoundingBoxHeight )>( o.sBoundingBoxHeight );
	n.sBoundingBoxOffsetX = static_cast<decltype( n.sBoundingBoxOffsetX )>( o.sBoundingBoxOffsetX );
	n.sBoundingBoxOffsetY = static_cast<decltype( n.sBoundingBoxOffsetY )>( o.sBoundingBoxOffsetY );
	n.uiTimeSameBattleSndDone = static_cast<decltype( n.uiTimeSameBattleSndDone )>( o.uiTimeSameBattleSndDone );
	n.bOldBattleSnd = static_cast<decltype( n.bOldBattleSnd )>( o.bOldBattleSnd );
	n.iBurstSoundID = static_cast<decltype( n.iBurstSoundID )>( o.iBurstSoundID );
	n.bSlotItemTakenFrom = static_cast<decltype( n.bSlotItemTakenFrom )>( o.bSlotItemTakenFrom );
	n.ubAutoBandagingMedic = VROldSoldierSlot( o.ubAutoBandagingMedic );
	n.ubRobotRemoteHolderID = VROldSoldierSlot( o.ubRobotRemoteHolderID );
	n.uiTimeOfLastContractUpdate = static_cast<decltype( n.uiTimeOfLastContractUpdate )>( o.uiTimeOfLastContractUpdate );
	n.bTypeOfLastContract = static_cast<decltype( n.bTypeOfLastContract )>( o.bTypeOfLastContract );
	n.bTurnsCollapsed = static_cast<decltype( n.bTurnsCollapsed )>( o.bTurnsCollapsed );
	n.bSleepDrugCounter = static_cast<decltype( n.bSleepDrugCounter )>( o.bSleepDrugCounter );
	n.ubMilitiaKills = static_cast<decltype( n.ubMilitiaKills )>( o.ubMilitiaKills );
	n.bBlindedCounter = static_cast<decltype( n.bBlindedCounter )>( o.bBlindedCounter );
	n.ubHoursOnAssignment = static_cast<decltype( n.ubHoursOnAssignment )>( o.ubHoursOnAssignment );
	n.ubMercJustFired = static_cast<decltype( n.ubMercJustFired )>( o.ubMercJustFired );
	n.ubTurnsUntilCanSayHeardNoise = static_cast<decltype( n.ubTurnsUntilCanSayHeardNoise )>( o.ubTurnsUntilCanSayHeardNoise );
	n.usQuoteSaidExtFlags = static_cast<decltype( n.usQuoteSaidExtFlags )>( o.usQuoteSaidExtFlags );
	n.sContPathLocation = static_cast<decltype( n.sContPathLocation )>( o.sContPathLocation );
	n.bGoodContPath = static_cast<decltype( n.bGoodContPath )>( o.bGoodContPath );
	n.ubPendingActionInterrupted = static_cast<decltype( n.ubPendingActionInterrupted )>( o.ubPendingActionInterrupted );
	n.bNoiseLevel = static_cast<decltype( n.bNoiseLevel )>( o.bNoiseLevel );
	n.bRegenerationCounter = static_cast<decltype( n.bRegenerationCounter )>( o.bRegenerationCounter );
	n.bRegenBoostersUsedToday = static_cast<decltype( n.bRegenBoostersUsedToday )>( o.bRegenBoostersUsedToday );
	n.bNumPelletsHitBy = static_cast<decltype( n.bNumPelletsHitBy )>( o.bNumPelletsHitBy );
	n.sSkillCheckGridNo = static_cast<decltype( n.sSkillCheckGridNo )>( o.sSkillCheckGridNo );
	n.ubLastEnemyCycledID = VROldSoldierSlot( o.ubLastEnemyCycledID );
	n.ubPrevSectorID = static_cast<decltype( n.ubPrevSectorID )>( o.ubPrevSectorID );
	n.ubNumTilesMovesSinceLastForget = static_cast<decltype( n.ubNumTilesMovesSinceLastForget )>( o.ubNumTilesMovesSinceLastForget );
	n.bTurningIncrement = static_cast<decltype( n.bTurningIncrement )>( o.bTurningIncrement );
	n.uiBattleSoundID = static_cast<decltype( n.uiBattleSoundID )>( o.uiBattleSoundID );
	n.usValueGoneUp = static_cast<decltype( n.usValueGoneUp )>( o.usValueGoneUp );
	n.ubNumLocateCycles = static_cast<decltype( n.ubNumLocateCycles )>( o.ubNumLocateCycles );
	n.ubDelayedMovementFlags = static_cast<decltype( n.ubDelayedMovementFlags )>( o.ubDelayedMovementFlags );
	n.ubCTGTTargetID = VROldSoldierSlot( o.ubCTGTTargetID );
	n.uiMercChecksum = static_cast<decltype( n.uiMercChecksum )>( o.uiMercChecksum );
	n.bCurrentCivQuote = static_cast<decltype( n.bCurrentCivQuote )>( o.bCurrentCivQuote );
	n.bCurrentCivQuoteDelta = static_cast<decltype( n.bCurrentCivQuoteDelta )>( o.bCurrentCivQuoteDelta );
	n.ubMiscSoldierFlags = static_cast<decltype( n.ubMiscSoldierFlags )>( o.ubMiscSoldierFlags );
	n.ubReasonCantFinishMove = static_cast<decltype( n.ubReasonCantFinishMove )>( o.ubReasonCantFinishMove );
	n.sLocationOfFadeStart = static_cast<decltype( n.sLocationOfFadeStart )>( o.sLocationOfFadeStart );
	n.bUseExitGridForReentryDirection = static_cast<decltype( n.bUseExitGridForReentryDirection )>( o.bUseExitGridForReentryDirection );
	n.uiTimeSinceLastSpoke = static_cast<decltype( n.uiTimeSinceLastSpoke )>( o.uiTimeSinceLastSpoke );
	n.ubContractRenewalQuoteCode = static_cast<decltype( n.ubContractRenewalQuoteCode )>( o.ubContractRenewalQuoteCode );
	n.sPreTraversalGridNo = static_cast<decltype( n.sPreTraversalGridNo )>( o.sPreTraversalGridNo );
	n.uiXRayActivatedTime = static_cast<decltype( n.uiXRayActivatedTime )>( o.uiXRayActivatedTime );
	n.bTurningFromUI = static_cast<decltype( n.bTurningFromUI )>( o.bTurningFromUI );
	n.bPendingActionData5 = static_cast<decltype( n.bPendingActionData5 )>( o.bPendingActionData5 );
	n.bDelayedStrategicMoraleMod = static_cast<decltype( n.bDelayedStrategicMoraleMod )>( o.bDelayedStrategicMoraleMod );
	n.ubDoorOpeningNoise = static_cast<decltype( n.ubDoorOpeningNoise )>( o.ubDoorOpeningNoise );
	n.ubLeaveHistoryCode = static_cast<decltype( n.ubLeaveHistoryCode )>( o.ubLeaveHistoryCode );
	n.bOverrideMoveSpeed = VROldSoldierSlot( o.bOverrideMoveSpeed );
	n.uiTimeSoldierWillArrive = static_cast<decltype( n.uiTimeSoldierWillArrive )>( o.uiTimeSoldierWillArrive );
	n.bVehicleUnderRepairID = static_cast<decltype( n.bVehicleUnderRepairID )>( o.bVehicleUnderRepairID );
	n.iTimeCanSignElsewhere = static_cast<decltype( n.iTimeCanSignElsewhere )>( o.iTimeCanSignElsewhere );
	n.bHospitalPriceModifier = static_cast<decltype( n.bHospitalPriceModifier )>( o.bHospitalPriceModifier );
	n.uiStartTimeOfInsuranceContract = static_cast<decltype( n.uiStartTimeOfInsuranceContract )>( o.uiStartTimeOfInsuranceContract );
	n.bCorpseQuoteTolerance = static_cast<decltype( n.bCorpseQuoteTolerance )>( o.bCorpseQuoteTolerance );
	n.bDeafenedCounter = static_cast<decltype( n.bDeafenedCounter )>( o.bDeafenedCounter );
	n.iPositionSndID = static_cast<decltype( n.iPositionSndID )>( o.iPositionSndID );
	n.iTuringSoundID = static_cast<decltype( n.iTuringSoundID )>( o.iTuringSoundID );
	n.ubLastDamageReason = static_cast<decltype( n.ubLastDamageReason )>( o.ubLastDamageReason );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.sLastTwoLocations ), VR_OLD_COUNT( o.sLastTwoLocations ) ); ++i ) n.sLastTwoLocations[i] = static_cast<std::remove_reference<decltype( n.sLastTwoLocations[0] )>::type>( o.sLastTwoLocations[i] );
	n.uiTimeSinceLastBleedGrunt = static_cast<decltype( n.uiTimeSinceLastBleedGrunt )>( o.uiTimeSinceLastBleedGrunt );
	n.ubNextToPreviousAttackerID = VROldSoldierSlot( o.ubNextToPreviousAttackerID );
	n.bDoAutofire = static_cast<decltype( n.bDoAutofire )>( o.bDoAutofire );
	n.numFlanks = static_cast<decltype( n.numFlanks )>( o.numFlanks );
	n.lastFlankSpot = static_cast<decltype( n.lastFlankSpot )>( o.lastFlankSpot );
	n.sniper = static_cast<decltype( n.sniper )>( o.sniper );
	n.origDir = static_cast<decltype( n.origDir )>( o.origDir );
	n.wornCamo = static_cast<decltype( n.wornCamo )>( o.wornCamo );
	n.urbanCamo = static_cast<decltype( n.urbanCamo )>( o.urbanCamo );
	n.wornUrbanCamo = static_cast<decltype( n.wornUrbanCamo )>( o.wornUrbanCamo );
	n.desertCamo = static_cast<decltype( n.desertCamo )>( o.desertCamo );
	n.wornDesertCamo = static_cast<decltype( n.wornDesertCamo )>( o.wornDesertCamo );
	n.snowCamo = static_cast<decltype( n.snowCamo )>( o.snowCamo );
	n.wornSnowCamo = static_cast<decltype( n.wornSnowCamo )>( o.wornSnowCamo );
	n.sFacilityTypeOperated = static_cast<decltype( n.sFacilityTypeOperated )>( o.sFacilityTypeOperated );
	n.bScopeMode = static_cast<decltype( n.bScopeMode )>( o.bScopeMode );
	n.bExtraStrength = static_cast<decltype( n.bExtraStrength )>( o.bExtraStrength );
	n.bExtraDexterity = static_cast<decltype( n.bExtraDexterity )>( o.bExtraDexterity );
	n.bExtraAgility = static_cast<decltype( n.bExtraAgility )>( o.bExtraAgility );
	n.bExtraWisdom = static_cast<decltype( n.bExtraWisdom )>( o.bExtraWisdom );
	n.bExtraExpLevel = static_cast<decltype( n.bExtraExpLevel )>( o.bExtraExpLevel );
	n.usSoldierFlagMask = static_cast<decltype( n.usSoldierFlagMask )>( o.usSoldierFlagMask );
	n.bFoodLevel = static_cast<decltype( n.bFoodLevel )>( o.bFoodLevel );
	n.bDrinkLevel = static_cast<decltype( n.bDrinkLevel )>( o.bDrinkLevel );
	n.usStarveDamageHealth = static_cast<decltype( n.usStarveDamageHealth )>( o.usStarveDamageHealth );
	n.usStarveDamageStrength = static_cast<decltype( n.usStarveDamageStrength )>( o.usStarveDamageStrength );
	n.bOverTurnAPS = static_cast<decltype( n.bOverTurnAPS )>( o.bOverTurnAPS );
	n.sMTActionGridNo = static_cast<decltype( n.sMTActionGridNo )>( o.sMTActionGridNo );
	n.usMultiTurnAction = static_cast<decltype( n.usMultiTurnAction )>( o.usMultiTurnAction );
	n.bAIIndex = static_cast<decltype( n.bAIIndex )>( o.bAIIndex );
	n.usSoldierProfile = static_cast<decltype( n.usSoldierProfile )>( o.usSoldierProfile );
	n.usItemMoveSectorID = static_cast<decltype( n.usItemMoveSectorID )>( o.usItemMoveSectorID );
	n.usAISkillUse = static_cast<decltype( n.usAISkillUse )>( o.usAISkillUse );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.usSkillCounter ), VR_OLD_COUNT( o.usSkillCounter ) ); ++i ) n.usSkillCounter[i] = static_cast<std::remove_reference<decltype( n.usSkillCounter[0] )>::type>( o.usSkillCounter[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.usSkillCooldown ), VR_OLD_COUNT( o.usSkillCooldown ) ); ++i ) n.usSkillCooldown[i] = static_cast<std::remove_reference<decltype( n.usSkillCooldown[0] )>::type>( o.usSkillCooldown[i] );
	n.usSoldierFlagMask2 = static_cast<decltype( n.usSoldierFlagMask2 )>( o.usSoldierFlagMask2 );
}

// TacticalTeamType as old V:R wrote it (source\Tactical\Overhead.h), 16 bytes
#pragma pack( push, 4 )
struct VROldTacticalTeamType
{
	UINT8 bFirstID;
	UINT8 bLastID;
	COLORVAL RadarColor;
	INT8 bSide;
	INT8 bMenInSector;
	UINT8 ubLastMercToRadio;
	INT8 bTeamActive;
	INT8 bAwareOfOpposition;
	INT8 bHuman;
};
#pragma pack( pop )
static_assert( sizeof( VROldTacticalTeamType ) == 16, "old TacticalTeamType: size measured in the old saves" );
static_assert( offsetof( VROldTacticalTeamType, RadarColor ) == 4, "old TacticalTeamType: offset measured in the old saves" );

// TacticalStatusType as old V:R wrote it (source\Tactical\Overhead.h), 664 bytes
#pragma pack( push, 4 )
struct VROldTacticalStatusType
{
	UINT32 uiFlags;
	VROldTacticalTeamType Team[11];
	UINT8 ubCurrentTeam;
	INT32 sSlideTarget;
	INT16 sSlideReason;
	UINT32 uiTimeSinceMercAIStart;
	INT8 fPanicFlags;
	INT32 sPanicTriggerGridNoUnused;
	INT16 sHandGrid;
	UINT8 ubSpottersCalledForBy;
	UINT8 ubTheChosenOne;
	UINT32 uiTimeOfLastInput;
	UINT32 uiTimeSinceDemoOn;
	UINT32 uiCountdownToRestart;
	BOOLEAN fGoingToEnterDemo;
	BOOLEAN fNOTDOLASTDEMO;
	BOOLEAN fMultiplayer;
	BOOLEAN fCivGroupHostile[255];
	UINT8 ubLastBattleSectorX;
	UINT8 ubLastBattleSectorY;
	BOOLEAN fLastBattleWon;
	INT8 bOriginalSizeOfEnemyForce;
	INT8 bPanicTriggerIsAlarmUnused;
	BOOLEAN fVirginSector;
	BOOLEAN fEnemyInSector;
	BOOLEAN fInterruptOccurred;
	INT8 bRealtimeSpeed;
	UINT8 ubEnemyIntention;
	UINT8 ubEnemyIntendedRetreatDirection;
	UINT8 ubEnemySightingOnTheirTurnEnemyID;
	UINT8 ubEnemySightingOnTheirTurnPlayerID;
	BOOLEAN fEnemySightingOnTheirTurn;
	BOOLEAN fAutoBandageMode;
	UINT8 ubAttackBusyCount;
	INT8 bNumEnemiesFoughtInBattleUnused;
	UINT8 ubEngagedInConvFromActionMercID;
	UINT16 usTactialTurnLimitCounter;
	BOOLEAN fInTopMessage;
	UINT8 ubTopMessageType;
	CHAR16 zTopMessageString[20];
	UINT16 usTactialTurnLimitMax;
	UINT32 uiTactialTurnLimitClock;
	BOOLEAN fTactialTurnLimitStartedBeep;
	INT8 bBoxingState;
	INT8 bConsNumTurnsNotSeen;
	UINT8 ubArmyGuysKilled;
	INT32 sPanicTriggerGridNo[3];
	INT8 bPanicTriggerIsAlarm[3];
	UINT8 ubPanicTolerance[3];
	BOOLEAN fAtLeastOneGuyOnMultiSelect;
	BOOLEAN fSaidCreatureFlavourQuote;
	BOOLEAN fHaveSeenCreature;
	BOOLEAN fKilledEnemyOnAttack;
	UINT8 ubEnemyKilledOnAttack;
	INT8 bEnemyKilledOnAttackLevel;
	UINT16 ubEnemyKilledOnAttackLocation;
	BOOLEAN fItemsSeenOnAttack;
	BOOLEAN ubItemsSeenOnAttackSoldier;
	BOOLEAN fBeenInCombatOnce;
	BOOLEAN fSaidCreatureSmellQuote;
	UINT32 usItemsSeenOnAttackGridNo;
	BOOLEAN fLockItemLocators;
	UINT8 ubLastQuoteSaid;
	UINT8 ubLastQuoteProfileNUm;
	BOOLEAN fCantGetThrough;
	INT32 sCantGetThroughGridNo;
	INT32 sCantGetThroughSoldierGridNo;
	UINT8 ubCantGetThroughID;
	BOOLEAN fDidGameJustStart;
	BOOLEAN fStatChangeCheatOn;
	UINT8 ubLastRequesterTargetID;
	BOOLEAN fGoodToAllowCrows;
	UINT8 ubNumCrowsPossible;
	UINT32 uiTimeCounterForGiveItemSrc;
	BOOLEAN fUnLockUIAfterHiddenInterrupt;
	INT8 bNumFoughtInBattle[11];
	UINT32 uiDecayBloodLastUpdate;
	UINT32 uiTimeSinceLastInTactical;
	BOOLEAN fHasAGameBeenStarted;
	INT8 bConsNumTurnsWeHaventSeenButEnemyDoes;
	BOOLEAN fSomeoneHit;
	UINT8 ubPaddingSmall;
	UINT32 uiTimeSinceLastOpplistDecay;
	INT8 bMercArrivingQuoteBeingUsed;
	UINT8 ubEnemyKilledOnAttackKiller;
	BOOLEAN fCountingDownForGuideDescription;
	INT8 bGuideDescriptionCountDown;
	UINT8 ubGuideDescriptionToUse;
	INT8 bGuideDescriptionSectorX;
	INT8 bGuideDescriptionSectorY;
	INT8 fEnemyFlags;
	BOOLEAN fAutoBandagePending;
	BOOLEAN fHasEnteredCombatModeSinceEntering;
	BOOLEAN fDontAddNewCrows;
	UINT8 ubMorePadding;
	UINT16 sCreatureTenseQuoteDelay;
	UINT32 uiCreatureTenseQuoteLastUpdate;
	UINT8 ubLastRequesterSurgeryTargetID;
	UINT8 ubInterruptPending;
	BOOLEAN ubDisablePlayerInterrupts;
};
#pragma pack( pop )
static_assert( sizeof( VROldTacticalStatusType ) == 664, "old TacticalStatusType: size measured in the old saves" );
static_assert( offsetof( VROldTacticalStatusType, fCivGroupHostile ) == 223, "old TacticalStatusType: offset measured in the old saves" );
static_assert( offsetof( VROldTacticalStatusType, ubEnemySightingOnTheirTurnEnemyID ) == 489, "old TacticalStatusType: offset measured in the old saves" );
static_assert( offsetof( VROldTacticalStatusType, ubLastQuoteProfileNUm ) == 590, "old TacticalStatusType: offset measured in the old saves" );
static_assert( offsetof( VROldTacticalStatusType, bNumFoughtInBattle ) == 613, "old TacticalStatusType: offset measured in the old saves" );
static_assert( offsetof( VROldTacticalStatusType, ubLastRequesterSurgeryTargetID ) == 660, "old TacticalStatusType: offset measured in the old saves" );

// Copies the 86 fields old and new TacticalStatusType share. Not copied: pointers, fillers, and
//   translated: soldier slots and profile numbers (ubSpottersCalledForBy, ubTheChosenOne, ubEnemySightingOnTheirTurnEnemyID, ubEnemySightingOnTheirTurnPlayerID, ubEngagedInConvFromActionMercID, ubEnemyKilledOnAttack, ubLastQuoteProfileNUm, ubCantGetThroughID, ubLastRequesterTargetID, ubEnemyKilledOnAttackKiller, ubLastRequesterSurgeryTargetID)
//   one byte then, two now, copied as they are (none may hold a soldier slot or profile): none
//   dropped (only the old structure has them): sSlideReason
//   left alone (not plain values): Team (TacticalTeamType)
//   kept from today's data (who the character is, or copied by hand): none
//   only today's structure has: sSlideReason_UNUSED
inline void VRCopyOldTacticalStatusType( const VROldTacticalStatusType& o, TacticalStatusType& n )
{
	n.uiFlags = static_cast<decltype( n.uiFlags )>( o.uiFlags );
	n.ubCurrentTeam = static_cast<decltype( n.ubCurrentTeam )>( o.ubCurrentTeam );
	n.sSlideTarget = static_cast<decltype( n.sSlideTarget )>( o.sSlideTarget );
	n.uiTimeSinceMercAIStart = static_cast<decltype( n.uiTimeSinceMercAIStart )>( o.uiTimeSinceMercAIStart );
	n.fPanicFlags = static_cast<decltype( n.fPanicFlags )>( o.fPanicFlags );
	n.sPanicTriggerGridNoUnused = static_cast<decltype( n.sPanicTriggerGridNoUnused )>( o.sPanicTriggerGridNoUnused );
	n.sHandGrid = static_cast<decltype( n.sHandGrid )>( o.sHandGrid );
	n.ubSpottersCalledForBy = VROldSoldierSlot( o.ubSpottersCalledForBy );
	n.ubTheChosenOne = VROldSoldierSlot( o.ubTheChosenOne );
	n.uiTimeOfLastInput = static_cast<decltype( n.uiTimeOfLastInput )>( o.uiTimeOfLastInput );
	n.uiTimeSinceDemoOn = static_cast<decltype( n.uiTimeSinceDemoOn )>( o.uiTimeSinceDemoOn );
	n.uiCountdownToRestart = static_cast<decltype( n.uiCountdownToRestart )>( o.uiCountdownToRestart );
	n.fGoingToEnterDemo = static_cast<decltype( n.fGoingToEnterDemo )>( o.fGoingToEnterDemo );
	n.fNOTDOLASTDEMO = static_cast<decltype( n.fNOTDOLASTDEMO )>( o.fNOTDOLASTDEMO );
	n.fMultiplayer = static_cast<decltype( n.fMultiplayer )>( o.fMultiplayer );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.fCivGroupHostile ), VR_OLD_COUNT( o.fCivGroupHostile ) ); ++i ) n.fCivGroupHostile[i] = static_cast<std::remove_reference<decltype( n.fCivGroupHostile[0] )>::type>( o.fCivGroupHostile[i] );
	n.ubLastBattleSectorX = static_cast<decltype( n.ubLastBattleSectorX )>( o.ubLastBattleSectorX );
	n.ubLastBattleSectorY = static_cast<decltype( n.ubLastBattleSectorY )>( o.ubLastBattleSectorY );
	n.fLastBattleWon = static_cast<decltype( n.fLastBattleWon )>( o.fLastBattleWon );
	n.bOriginalSizeOfEnemyForce = static_cast<decltype( n.bOriginalSizeOfEnemyForce )>( o.bOriginalSizeOfEnemyForce );
	n.bPanicTriggerIsAlarmUnused = static_cast<decltype( n.bPanicTriggerIsAlarmUnused )>( o.bPanicTriggerIsAlarmUnused );
	n.fVirginSector = static_cast<decltype( n.fVirginSector )>( o.fVirginSector );
	n.fEnemyInSector = static_cast<decltype( n.fEnemyInSector )>( o.fEnemyInSector );
	n.fInterruptOccurred = static_cast<decltype( n.fInterruptOccurred )>( o.fInterruptOccurred );
	n.bRealtimeSpeed = static_cast<decltype( n.bRealtimeSpeed )>( o.bRealtimeSpeed );
	n.ubEnemyIntention = static_cast<decltype( n.ubEnemyIntention )>( o.ubEnemyIntention );
	n.ubEnemyIntendedRetreatDirection = static_cast<decltype( n.ubEnemyIntendedRetreatDirection )>( o.ubEnemyIntendedRetreatDirection );
	n.ubEnemySightingOnTheirTurnEnemyID = VROldSoldierSlot( o.ubEnemySightingOnTheirTurnEnemyID );
	n.ubEnemySightingOnTheirTurnPlayerID = VROldSoldierSlot( o.ubEnemySightingOnTheirTurnPlayerID );
	n.fEnemySightingOnTheirTurn = static_cast<decltype( n.fEnemySightingOnTheirTurn )>( o.fEnemySightingOnTheirTurn );
	n.fAutoBandageMode = static_cast<decltype( n.fAutoBandageMode )>( o.fAutoBandageMode );
	n.ubAttackBusyCount = static_cast<decltype( n.ubAttackBusyCount )>( o.ubAttackBusyCount );
	n.bNumEnemiesFoughtInBattleUnused = static_cast<decltype( n.bNumEnemiesFoughtInBattleUnused )>( o.bNumEnemiesFoughtInBattleUnused );
	n.ubEngagedInConvFromActionMercID = static_cast<decltype( n.ubEngagedInConvFromActionMercID )>( (UINT16)VROldSoldierSlot( o.ubEngagedInConvFromActionMercID ) );
	n.usTactialTurnLimitCounter = static_cast<decltype( n.usTactialTurnLimitCounter )>( o.usTactialTurnLimitCounter );
	n.fInTopMessage = static_cast<decltype( n.fInTopMessage )>( o.fInTopMessage );
	n.ubTopMessageType = static_cast<decltype( n.ubTopMessageType )>( o.ubTopMessageType );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.zTopMessageString ), VR_OLD_COUNT( o.zTopMessageString ) ); ++i ) n.zTopMessageString[i] = static_cast<std::remove_reference<decltype( n.zTopMessageString[0] )>::type>( o.zTopMessageString[i] );
	n.usTactialTurnLimitMax = static_cast<decltype( n.usTactialTurnLimitMax )>( o.usTactialTurnLimitMax );
	n.uiTactialTurnLimitClock = static_cast<decltype( n.uiTactialTurnLimitClock )>( o.uiTactialTurnLimitClock );
	n.fTactialTurnLimitStartedBeep = static_cast<decltype( n.fTactialTurnLimitStartedBeep )>( o.fTactialTurnLimitStartedBeep );
	n.bBoxingState = static_cast<decltype( n.bBoxingState )>( o.bBoxingState );
	n.bConsNumTurnsNotSeen = static_cast<decltype( n.bConsNumTurnsNotSeen )>( o.bConsNumTurnsNotSeen );
	n.ubArmyGuysKilled = static_cast<decltype( n.ubArmyGuysKilled )>( o.ubArmyGuysKilled );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.sPanicTriggerGridNo ), VR_OLD_COUNT( o.sPanicTriggerGridNo ) ); ++i ) n.sPanicTriggerGridNo[i] = static_cast<std::remove_reference<decltype( n.sPanicTriggerGridNo[0] )>::type>( o.sPanicTriggerGridNo[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.bPanicTriggerIsAlarm ), VR_OLD_COUNT( o.bPanicTriggerIsAlarm ) ); ++i ) n.bPanicTriggerIsAlarm[i] = static_cast<std::remove_reference<decltype( n.bPanicTriggerIsAlarm[0] )>::type>( o.bPanicTriggerIsAlarm[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.ubPanicTolerance ), VR_OLD_COUNT( o.ubPanicTolerance ) ); ++i ) n.ubPanicTolerance[i] = static_cast<std::remove_reference<decltype( n.ubPanicTolerance[0] )>::type>( o.ubPanicTolerance[i] );
	n.fAtLeastOneGuyOnMultiSelect = static_cast<decltype( n.fAtLeastOneGuyOnMultiSelect )>( o.fAtLeastOneGuyOnMultiSelect );
	n.fSaidCreatureFlavourQuote = static_cast<decltype( n.fSaidCreatureFlavourQuote )>( o.fSaidCreatureFlavourQuote );
	n.fHaveSeenCreature = static_cast<decltype( n.fHaveSeenCreature )>( o.fHaveSeenCreature );
	n.fKilledEnemyOnAttack = static_cast<decltype( n.fKilledEnemyOnAttack )>( o.fKilledEnemyOnAttack );
	n.ubEnemyKilledOnAttack = static_cast<decltype( n.ubEnemyKilledOnAttack )>( (UINT16)VROldSoldierSlot( o.ubEnemyKilledOnAttack ) );
	n.bEnemyKilledOnAttackLevel = static_cast<decltype( n.bEnemyKilledOnAttackLevel )>( o.bEnemyKilledOnAttackLevel );
	n.ubEnemyKilledOnAttackLocation = static_cast<decltype( n.ubEnemyKilledOnAttackLocation )>( o.ubEnemyKilledOnAttackLocation );
	n.fItemsSeenOnAttack = static_cast<decltype( n.fItemsSeenOnAttack )>( o.fItemsSeenOnAttack );
	n.ubItemsSeenOnAttackSoldier = static_cast<decltype( n.ubItemsSeenOnAttackSoldier )>( o.ubItemsSeenOnAttackSoldier );
	n.fBeenInCombatOnce = static_cast<decltype( n.fBeenInCombatOnce )>( o.fBeenInCombatOnce );
	n.fSaidCreatureSmellQuote = static_cast<decltype( n.fSaidCreatureSmellQuote )>( o.fSaidCreatureSmellQuote );
	n.usItemsSeenOnAttackGridNo = static_cast<decltype( n.usItemsSeenOnAttackGridNo )>( o.usItemsSeenOnAttackGridNo );
	n.fLockItemLocators = static_cast<decltype( n.fLockItemLocators )>( o.fLockItemLocators );
	n.ubLastQuoteSaid = static_cast<decltype( n.ubLastQuoteSaid )>( o.ubLastQuoteSaid );
	n.ubLastQuoteProfileNUm = VROldProfileNumber( o.ubLastQuoteProfileNUm );
	n.fCantGetThrough = static_cast<decltype( n.fCantGetThrough )>( o.fCantGetThrough );
	n.sCantGetThroughGridNo = static_cast<decltype( n.sCantGetThroughGridNo )>( o.sCantGetThroughGridNo );
	n.sCantGetThroughSoldierGridNo = static_cast<decltype( n.sCantGetThroughSoldierGridNo )>( o.sCantGetThroughSoldierGridNo );
	n.ubCantGetThroughID = VROldSoldierSlot( o.ubCantGetThroughID );
	n.fDidGameJustStart = static_cast<decltype( n.fDidGameJustStart )>( o.fDidGameJustStart );
	n.fStatChangeCheatOn = static_cast<decltype( n.fStatChangeCheatOn )>( o.fStatChangeCheatOn );
	n.ubLastRequesterTargetID = VROldProfileNumber( o.ubLastRequesterTargetID );
	n.fGoodToAllowCrows = static_cast<decltype( n.fGoodToAllowCrows )>( o.fGoodToAllowCrows );
	n.ubNumCrowsPossible = static_cast<decltype( n.ubNumCrowsPossible )>( o.ubNumCrowsPossible );
	n.uiTimeCounterForGiveItemSrc = static_cast<decltype( n.uiTimeCounterForGiveItemSrc )>( o.uiTimeCounterForGiveItemSrc );
	n.fUnLockUIAfterHiddenInterrupt = static_cast<decltype( n.fUnLockUIAfterHiddenInterrupt )>( o.fUnLockUIAfterHiddenInterrupt );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.bNumFoughtInBattle ), VR_OLD_COUNT( o.bNumFoughtInBattle ) ); ++i ) n.bNumFoughtInBattle[i] = static_cast<std::remove_reference<decltype( n.bNumFoughtInBattle[0] )>::type>( o.bNumFoughtInBattle[i] );
	n.uiDecayBloodLastUpdate = static_cast<decltype( n.uiDecayBloodLastUpdate )>( o.uiDecayBloodLastUpdate );
	n.uiTimeSinceLastInTactical = static_cast<decltype( n.uiTimeSinceLastInTactical )>( o.uiTimeSinceLastInTactical );
	n.fHasAGameBeenStarted = static_cast<decltype( n.fHasAGameBeenStarted )>( o.fHasAGameBeenStarted );
	n.bConsNumTurnsWeHaventSeenButEnemyDoes = static_cast<decltype( n.bConsNumTurnsWeHaventSeenButEnemyDoes )>( o.bConsNumTurnsWeHaventSeenButEnemyDoes );
	n.fSomeoneHit = static_cast<decltype( n.fSomeoneHit )>( o.fSomeoneHit );
	n.uiTimeSinceLastOpplistDecay = static_cast<decltype( n.uiTimeSinceLastOpplistDecay )>( o.uiTimeSinceLastOpplistDecay );
	n.bMercArrivingQuoteBeingUsed = static_cast<decltype( n.bMercArrivingQuoteBeingUsed )>( o.bMercArrivingQuoteBeingUsed );
	n.ubEnemyKilledOnAttackKiller = static_cast<decltype( n.ubEnemyKilledOnAttackKiller )>( (UINT16)VROldSoldierSlot( o.ubEnemyKilledOnAttackKiller ) );
	n.fCountingDownForGuideDescription = static_cast<decltype( n.fCountingDownForGuideDescription )>( o.fCountingDownForGuideDescription );
	n.bGuideDescriptionCountDown = static_cast<decltype( n.bGuideDescriptionCountDown )>( o.bGuideDescriptionCountDown );
	n.ubGuideDescriptionToUse = static_cast<decltype( n.ubGuideDescriptionToUse )>( o.ubGuideDescriptionToUse );
	n.bGuideDescriptionSectorX = static_cast<decltype( n.bGuideDescriptionSectorX )>( o.bGuideDescriptionSectorX );
	n.bGuideDescriptionSectorY = static_cast<decltype( n.bGuideDescriptionSectorY )>( o.bGuideDescriptionSectorY );
	n.fEnemyFlags = static_cast<decltype( n.fEnemyFlags )>( o.fEnemyFlags );
	n.fAutoBandagePending = static_cast<decltype( n.fAutoBandagePending )>( o.fAutoBandagePending );
	n.fHasEnteredCombatModeSinceEntering = static_cast<decltype( n.fHasEnteredCombatModeSinceEntering )>( o.fHasEnteredCombatModeSinceEntering );
	n.fDontAddNewCrows = static_cast<decltype( n.fDontAddNewCrows )>( o.fDontAddNewCrows );
	n.ubMorePadding = static_cast<decltype( n.ubMorePadding )>( o.ubMorePadding );
	n.sCreatureTenseQuoteDelay = static_cast<decltype( n.sCreatureTenseQuoteDelay )>( o.sCreatureTenseQuoteDelay );
	n.uiCreatureTenseQuoteLastUpdate = static_cast<decltype( n.uiCreatureTenseQuoteLastUpdate )>( o.uiCreatureTenseQuoteLastUpdate );
	n.ubLastRequesterSurgeryTargetID = VROldSoldierSlot( o.ubLastRequesterSurgeryTargetID );
	n.ubInterruptPending = static_cast<decltype( n.ubInterruptPending )>( o.ubInterruptPending );
	n.ubDisablePlayerInterrupts = static_cast<decltype( n.ubDisablePlayerInterrupts )>( o.ubDisablePlayerInterrupts );
}

// STRUCT_AIData as old V:R wrote it (source\Tactical\Soldier Control.h), 624 bytes
#pragma pack( push, 4 )
struct VROldSTRUCT_AIData
{
	INT8 bOppList[246];
	INT8 bLastAction;
	INT8 bAction;
	INT32 usActionData;
	INT8 bNextAction;
	INT32 usNextActionData;
	INT8 bActionInProgress;
	INT8 bAlertStatus;
	INT8 bOppCnt;
	INT8 bNeutral;
	INT8 bNewSituation;
	INT8 bNextTargetLevel;
	INT8 bOrders;
	INT8 bAttitude;
	INT8 bUnderFire;
	INT8 bShock;
	INT8 bUnderEscort;
	INT8 bBypassToGreen;
	UINT8 ubLastMercToRadio;
	INT8 bDominantDir;
	INT8 bPatrolCnt;
	INT8 bNextPatrolPnt;
	INT32 sPatrolGrid[10];
	INT32 sNoiseGridno;
	UINT8 ubNoiseVolume;
	INT8 bLastAttackHit;
	UINT8 ubXRayedBy;
	FLOAT dHeightAdjustment;
	INT8 bMorale;
	INT8 bTeamMoraleMod;
	INT8 bTacticalMoraleMod;
	INT8 bStrategicMoraleMod;
	INT8 bAIMorale;
	UINT8 ubPendingAction;
	UINT8 ubPendingActionAnimCount;
	UINT32 uiPendingActionData1;
	INT32 sPendingActionData2;
	INT8 bPendingActionData3;
	INT8 ubDoorHandleCode;
	UINT32 uiPendingActionData4;
	INT8 bInterruptDuelPts;
	INT8 bPassedLastInterrupt;
	INT16 bIntStartAPs;
	INT8 bMoved;
	INT8 bHunting;
	UINT8 ubLastCall;
	UINT8 ubCaller;
	INT32 sCallerGridNo;
	UINT8 bCallPriority;
	INT8 bCallActedUpon;
	INT8 bFrenzied;
	INT8 bNormalSmell;
	INT8 bMonsterSmell;
	INT8 bMobility;
	INT8 bRTPCombat;
	INT8 fAIFlags;
	INT16 bAimTime;
	INT8 bShownAimTime;
	UINT8 ubInterruptCounter[246];
};
#pragma pack( pop )
static_assert( sizeof( VROldSTRUCT_AIData ) == 624, "old STRUCT_AIData: size measured in the old saves" );
static_assert( offsetof( VROldSTRUCT_AIData, ubLastMercToRadio ) == 272, "old STRUCT_AIData: offset measured in the old saves" );
static_assert( offsetof( VROldSTRUCT_AIData, ubXRayedBy ) == 322, "old STRUCT_AIData: offset measured in the old saves" );
static_assert( offsetof( VROldSTRUCT_AIData, ubCaller ) == 359, "old STRUCT_AIData: offset measured in the old saves" );
static_assert( offsetof( VROldSTRUCT_AIData, ubInterruptCounter ) == 375, "old STRUCT_AIData: offset measured in the old saves" );

// Copies the 54 fields old and new STRUCT_AIData share. Not copied: pointers, fillers, and
//   translated: soldier slots and profile numbers (ubLastMercToRadio, ubXRayedBy, ubCaller)
//   one byte then, two now, copied as they are (none may hold a soldier slot or profile): none
//   dropped (only the old structure has them): none
//   left alone (not plain values): none
//   kept from today's data (who the character is, or copied by hand): bOppList, ubInterruptCounter
//   only today's structure has: none
inline void VRCopyOldSTRUCT_AIData( const VROldSTRUCT_AIData& o, STRUCT_AIData& n )
{
	n.bLastAction = static_cast<decltype( n.bLastAction )>( o.bLastAction );
	n.bAction = static_cast<decltype( n.bAction )>( o.bAction );
	n.usActionData = static_cast<decltype( n.usActionData )>( o.usActionData );
	n.bNextAction = static_cast<decltype( n.bNextAction )>( o.bNextAction );
	n.usNextActionData = static_cast<decltype( n.usNextActionData )>( o.usNextActionData );
	n.bActionInProgress = static_cast<decltype( n.bActionInProgress )>( o.bActionInProgress );
	n.bAlertStatus = static_cast<decltype( n.bAlertStatus )>( o.bAlertStatus );
	n.bOppCnt = static_cast<decltype( n.bOppCnt )>( o.bOppCnt );
	n.bNeutral = static_cast<decltype( n.bNeutral )>( o.bNeutral );
	n.bNewSituation = static_cast<decltype( n.bNewSituation )>( o.bNewSituation );
	n.bNextTargetLevel = static_cast<decltype( n.bNextTargetLevel )>( o.bNextTargetLevel );
	n.bOrders = static_cast<decltype( n.bOrders )>( o.bOrders );
	n.bAttitude = static_cast<decltype( n.bAttitude )>( o.bAttitude );
	n.bUnderFire = static_cast<decltype( n.bUnderFire )>( o.bUnderFire );
	n.bShock = static_cast<decltype( n.bShock )>( o.bShock );
	n.bUnderEscort = static_cast<decltype( n.bUnderEscort )>( o.bUnderEscort );
	n.bBypassToGreen = static_cast<decltype( n.bBypassToGreen )>( o.bBypassToGreen );
	n.ubLastMercToRadio = static_cast<decltype( n.ubLastMercToRadio )>( (UINT16)VROldSoldierSlot( o.ubLastMercToRadio ) );
	n.bDominantDir = static_cast<decltype( n.bDominantDir )>( o.bDominantDir );
	n.bPatrolCnt = static_cast<decltype( n.bPatrolCnt )>( o.bPatrolCnt );
	n.bNextPatrolPnt = static_cast<decltype( n.bNextPatrolPnt )>( o.bNextPatrolPnt );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.sPatrolGrid ), VR_OLD_COUNT( o.sPatrolGrid ) ); ++i ) n.sPatrolGrid[i] = static_cast<std::remove_reference<decltype( n.sPatrolGrid[0] )>::type>( o.sPatrolGrid[i] );
	n.sNoiseGridno = static_cast<decltype( n.sNoiseGridno )>( o.sNoiseGridno );
	n.ubNoiseVolume = static_cast<decltype( n.ubNoiseVolume )>( o.ubNoiseVolume );
	n.bLastAttackHit = static_cast<decltype( n.bLastAttackHit )>( o.bLastAttackHit );
	n.ubXRayedBy = static_cast<decltype( n.ubXRayedBy )>( (UINT16)VROldSoldierSlot( o.ubXRayedBy ) );
	n.dHeightAdjustment = static_cast<decltype( n.dHeightAdjustment )>( o.dHeightAdjustment );
	n.bMorale = static_cast<decltype( n.bMorale )>( o.bMorale );
	n.bTeamMoraleMod = static_cast<decltype( n.bTeamMoraleMod )>( o.bTeamMoraleMod );
	n.bTacticalMoraleMod = static_cast<decltype( n.bTacticalMoraleMod )>( o.bTacticalMoraleMod );
	n.bStrategicMoraleMod = static_cast<decltype( n.bStrategicMoraleMod )>( o.bStrategicMoraleMod );
	n.bAIMorale = static_cast<decltype( n.bAIMorale )>( o.bAIMorale );
	n.ubPendingAction = static_cast<decltype( n.ubPendingAction )>( o.ubPendingAction );
	n.ubPendingActionAnimCount = static_cast<decltype( n.ubPendingActionAnimCount )>( o.ubPendingActionAnimCount );
	n.uiPendingActionData1 = static_cast<decltype( n.uiPendingActionData1 )>( o.uiPendingActionData1 );
	n.sPendingActionData2 = static_cast<decltype( n.sPendingActionData2 )>( o.sPendingActionData2 );
	n.bPendingActionData3 = static_cast<decltype( n.bPendingActionData3 )>( o.bPendingActionData3 );
	n.ubDoorHandleCode = static_cast<decltype( n.ubDoorHandleCode )>( o.ubDoorHandleCode );
	n.uiPendingActionData4 = static_cast<decltype( n.uiPendingActionData4 )>( o.uiPendingActionData4 );
	n.bInterruptDuelPts = static_cast<decltype( n.bInterruptDuelPts )>( o.bInterruptDuelPts );
	n.bPassedLastInterrupt = static_cast<decltype( n.bPassedLastInterrupt )>( o.bPassedLastInterrupt );
	n.bIntStartAPs = static_cast<decltype( n.bIntStartAPs )>( o.bIntStartAPs );
	n.bMoved = static_cast<decltype( n.bMoved )>( o.bMoved );
	n.bHunting = static_cast<decltype( n.bHunting )>( o.bHunting );
	n.ubLastCall = static_cast<decltype( n.ubLastCall )>( o.ubLastCall );
	n.ubCaller = static_cast<decltype( n.ubCaller )>( (UINT16)VROldSoldierSlot( o.ubCaller ) );
	n.sCallerGridNo = static_cast<decltype( n.sCallerGridNo )>( o.sCallerGridNo );
	n.bCallPriority = static_cast<decltype( n.bCallPriority )>( o.bCallPriority );
	n.bCallActedUpon = static_cast<decltype( n.bCallActedUpon )>( o.bCallActedUpon );
	n.bFrenzied = static_cast<decltype( n.bFrenzied )>( o.bFrenzied );
	n.bNormalSmell = static_cast<decltype( n.bNormalSmell )>( o.bNormalSmell );
	n.bMonsterSmell = static_cast<decltype( n.bMonsterSmell )>( o.bMonsterSmell );
	n.bMobility = static_cast<decltype( n.bMobility )>( o.bMobility );
	n.bRTPCombat = static_cast<decltype( n.bRTPCombat )>( o.bRTPCombat );
	n.fAIFlags = static_cast<decltype( n.fAIFlags )>( o.fAIFlags );
	n.bAimTime = static_cast<decltype( n.bAimTime )>( o.bAimTime );
	n.bShownAimTime = static_cast<decltype( n.bShownAimTime )>( o.bShownAimTime );
}

// SECTORINFO as old V:R wrote it (source\Strategic\Campaign Types.h), 116 bytes
#pragma pack( push, 4 )
struct VROldSECTORINFO
{
	UINT32 uiFlags;
	UINT8 ubInvestigativeState;
	UINT8 ubGarrisonID;
	INT8 ubPendingReinforcements;
	BOOLEAN fMilitiaTrainingPaid;
	UINT8 ubMilitiaTrainingPercentDone;
	UINT8 ubMilitiaTrainingHundredths;
	BOOLEAN fPlayer[4];
	UINT8 ubNumTroops;
	UINT8 ubNumElites;
	UINT8 ubNumAdmins;
	UINT8 ubNumCreatures;
	UINT8 ubTroopsInBattle;
	UINT8 ubElitesInBattle;
	UINT8 ubAdminsInBattle;
	UINT8 ubCreaturesInBattle;
	INT8 bLastKnownEnemies;
	UINT32 ubDayOfLastCreatureAttack;
	UINT32 uiFacilitiesFlags;
	UINT8 ubTraversability[5];
	INT8 bNameId;
	INT8 bUSUSED;
	INT8 bBloodCats;
	INT8 bBloodCatPlacements;
	INT8 UNUSEDbSAMCondition;
	UINT8 ubTravelRating;
	UINT8 ubNumberOfCivsAtLevel[3];
	UINT8 ubMobileMilitiaTrainingPercentDone;
	UINT8 ubMobileMilitiaTrainingHundredths;
	BOOLEAN fMobileMilitiaTrainingPaid;
	UINT32 uiTimeCurrentSectorWasLastLoaded;
	UINT8 ubUNUSEDNumberOfEnemiesThoughtToBeHere;
	UINT32 uiTimeLastPlayerLiberated;
	BOOLEAN fSurfaceWasEverPlayerControlled;
	UINT8 ubDetectionLevel;
	UINT8 bFiller2;
	UINT8 bFiller3;
	UINT32 uiNumberOfWorldItemsInTempFileThatCanBeSeenByPlayer;
	UINT8 uiNumberOfPrisonersOfWar[4];
	UINT8 uiInterrogationHundredsLeft;
	UINT32 uiTimeAIArtillerywasOrdered;
	INT8 bPadding[29];
};
#pragma pack( pop )
static_assert( sizeof( VROldSECTORINFO ) == 116, "old SECTORINFO: size measured in the old saves" );
static_assert( offsetof( VROldSECTORINFO, bLastKnownEnemies ) == 22, "old SECTORINFO: offset measured in the old saves" );
static_assert( offsetof( VROldSECTORINFO, ubNumberOfCivsAtLevel ) == 43, "old SECTORINFO: offset measured in the old saves" );
static_assert( offsetof( VROldSECTORINFO, uiTimeCurrentSectorWasLastLoaded ) == 52, "old SECTORINFO: offset measured in the old saves" );

// Copies the 34 fields old and new SECTORINFO share. Not copied: pointers, fillers, and
//   translated: soldier slots and profile numbers (none)
//   one byte then, two now, copied as they are (none may hold a soldier slot or profile): ubNumTroops, ubNumElites, ubNumAdmins, ubNumCreatures, ubTroopsInBattle, ubElitesInBattle, ubAdminsInBattle, ubCreaturesInBattle, bBloodCats, bBloodCatPlacements, ubNumberOfCivsAtLevel
//   dropped (only the old structure has them): bLastKnownEnemies, ubMobileMilitiaTrainingPercentDone, ubMobileMilitiaTrainingHundredths, fMobileMilitiaTrainingPaid
//   left alone (not plain values): uiInterrogationHundredsLeft (dimensions differ)
//   kept from today's data (who the character is, or copied by hand): none
//   only today's structure has: usFiller3, usFiller1, fFiller2, usSectorInfoFlag, ubNumTanks, ubTanksInBattle, usNumCorpses, fDiseasePoints, usInfectionFlag, dFortification_MaxPossible, dFortification_UnappliedProgress, ubNumJeeps, ubJeepsInBattle, usWorkers, ubWorkerTrainingHundredths, usWeather, dBurial_UnappliedProgress, ubNumAdmins_Turncoat, ubNumTroops_Turncoat, ubNumElites_Turncoat, usExplorationProgress, ubNumRobots, ubRobotsInBattle
inline void VRCopyOldSECTORINFO( const VROldSECTORINFO& o, SECTORINFO& n )
{
	n.uiFlags = static_cast<decltype( n.uiFlags )>( o.uiFlags );
	n.ubInvestigativeState = static_cast<decltype( n.ubInvestigativeState )>( o.ubInvestigativeState );
	n.ubGarrisonID = static_cast<decltype( n.ubGarrisonID )>( o.ubGarrisonID );
	n.ubPendingReinforcements = static_cast<decltype( n.ubPendingReinforcements )>( o.ubPendingReinforcements );
	n.fMilitiaTrainingPaid = static_cast<decltype( n.fMilitiaTrainingPaid )>( o.fMilitiaTrainingPaid );
	n.ubMilitiaTrainingPercentDone = static_cast<decltype( n.ubMilitiaTrainingPercentDone )>( o.ubMilitiaTrainingPercentDone );
	n.ubMilitiaTrainingHundredths = static_cast<decltype( n.ubMilitiaTrainingHundredths )>( o.ubMilitiaTrainingHundredths );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.fPlayer ), VR_OLD_COUNT( o.fPlayer ) ); ++i ) n.fPlayer[i] = static_cast<std::remove_reference<decltype( n.fPlayer[0] )>::type>( o.fPlayer[i] );
	n.ubNumTroops = static_cast<decltype( n.ubNumTroops )>( o.ubNumTroops );
	n.ubNumElites = static_cast<decltype( n.ubNumElites )>( o.ubNumElites );
	n.ubNumAdmins = static_cast<decltype( n.ubNumAdmins )>( o.ubNumAdmins );
	n.ubNumCreatures = static_cast<decltype( n.ubNumCreatures )>( o.ubNumCreatures );
	n.ubTroopsInBattle = static_cast<decltype( n.ubTroopsInBattle )>( o.ubTroopsInBattle );
	n.ubElitesInBattle = static_cast<decltype( n.ubElitesInBattle )>( o.ubElitesInBattle );
	n.ubAdminsInBattle = static_cast<decltype( n.ubAdminsInBattle )>( o.ubAdminsInBattle );
	n.ubCreaturesInBattle = static_cast<decltype( n.ubCreaturesInBattle )>( o.ubCreaturesInBattle );
	n.ubDayOfLastCreatureAttack = static_cast<decltype( n.ubDayOfLastCreatureAttack )>( o.ubDayOfLastCreatureAttack );
	n.uiFacilitiesFlags = static_cast<decltype( n.uiFacilitiesFlags )>( o.uiFacilitiesFlags );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.ubTraversability ), VR_OLD_COUNT( o.ubTraversability ) ); ++i ) n.ubTraversability[i] = static_cast<std::remove_reference<decltype( n.ubTraversability[0] )>::type>( o.ubTraversability[i] );
	n.bNameId = static_cast<decltype( n.bNameId )>( o.bNameId );
	n.bUSUSED = static_cast<decltype( n.bUSUSED )>( o.bUSUSED );
	n.bBloodCats = static_cast<decltype( n.bBloodCats )>( o.bBloodCats );
	n.bBloodCatPlacements = static_cast<decltype( n.bBloodCatPlacements )>( o.bBloodCatPlacements );
	n.UNUSEDbSAMCondition = static_cast<decltype( n.UNUSEDbSAMCondition )>( o.UNUSEDbSAMCondition );
	n.ubTravelRating = static_cast<decltype( n.ubTravelRating )>( o.ubTravelRating );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.ubNumberOfCivsAtLevel ), VR_OLD_COUNT( o.ubNumberOfCivsAtLevel ) ); ++i ) n.ubNumberOfCivsAtLevel[i] = static_cast<std::remove_reference<decltype( n.ubNumberOfCivsAtLevel[0] )>::type>( o.ubNumberOfCivsAtLevel[i] );
	n.uiTimeCurrentSectorWasLastLoaded = static_cast<decltype( n.uiTimeCurrentSectorWasLastLoaded )>( o.uiTimeCurrentSectorWasLastLoaded );
	n.ubUNUSEDNumberOfEnemiesThoughtToBeHere = static_cast<decltype( n.ubUNUSEDNumberOfEnemiesThoughtToBeHere )>( o.ubUNUSEDNumberOfEnemiesThoughtToBeHere );
	n.uiTimeLastPlayerLiberated = static_cast<decltype( n.uiTimeLastPlayerLiberated )>( o.uiTimeLastPlayerLiberated );
	n.fSurfaceWasEverPlayerControlled = static_cast<decltype( n.fSurfaceWasEverPlayerControlled )>( o.fSurfaceWasEverPlayerControlled );
	n.ubDetectionLevel = static_cast<decltype( n.ubDetectionLevel )>( o.ubDetectionLevel );
	n.uiNumberOfWorldItemsInTempFileThatCanBeSeenByPlayer = static_cast<decltype( n.uiNumberOfWorldItemsInTempFileThatCanBeSeenByPlayer )>( o.uiNumberOfWorldItemsInTempFileThatCanBeSeenByPlayer );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.uiNumberOfPrisonersOfWar ), VR_OLD_COUNT( o.uiNumberOfPrisonersOfWar ) ); ++i ) n.uiNumberOfPrisonersOfWar[i] = static_cast<std::remove_reference<decltype( n.uiNumberOfPrisonersOfWar[0] )>::type>( o.uiNumberOfPrisonersOfWar[i] );
	n.uiTimeAIArtillerywasOrdered = static_cast<decltype( n.uiTimeAIArtillerywasOrdered )>( o.uiTimeAIArtillerywasOrdered );
}

// UNDERGROUND_SECTORINFO as old V:R wrote it (source\Strategic\Campaign Types.h), 72 bytes
#pragma pack( push, 4 )
struct VROldUNDERGROUND_SECTORINFO
{
	UINT32 uiFlags;
	UINT8 ubSectorX;
	UINT8 ubSectorY;
	UINT8 ubSectorZ;
	UINT8 ubNumElites;
	UINT8 ubNumTroops;
	UINT8 ubNumAdmins;
	UINT8 ubNumCreatures;
	UINT8 fVisited;
	INT8 ubTravelRating;
	UINT32 uiTimeCurrentSectorWasLastLoaded;
	void* next;
	UINT8 ubNumBloodcats;
	UINT8 ubCreatureHabitat;
	UINT8 ubElitesInBattle;
	UINT8 ubTroopsInBattle;
	UINT8 ubAdminsInBattle;
	UINT8 ubCreaturesInBattle;
	UINT8 ubMusicMode;
	UINT8 ubUnsed;
	UINT32 uiNumberOfWorldItemsInTempFileThatCanBeSeenByPlayer;
	UINT8 uiNumberOfPrisonersOfWar[4];
	INT8 bPadding[32];
};
#pragma pack( pop )
static_assert( sizeof( VROldUNDERGROUND_SECTORINFO ) == 72, "old UNDERGROUND_SECTORINFO: size measured in the old saves" );
static_assert( offsetof( VROldUNDERGROUND_SECTORINFO, ubNumElites ) == 7, "old UNDERGROUND_SECTORINFO: offset measured in the old saves" );
static_assert( offsetof( VROldUNDERGROUND_SECTORINFO, uiTimeCurrentSectorWasLastLoaded ) == 16, "old UNDERGROUND_SECTORINFO: offset measured in the old saves" );
static_assert( offsetof( VROldUNDERGROUND_SECTORINFO, ubNumBloodcats ) == 24, "old UNDERGROUND_SECTORINFO: offset measured in the old saves" );

// Copies the 21 fields old and new UNDERGROUND_SECTORINFO share. Not copied: pointers, fillers, and
//   translated: soldier slots and profile numbers (none)
//   one byte then, two now, copied as they are (none may hold a soldier slot or profile): ubNumElites, ubNumTroops, ubNumAdmins, ubNumCreatures, ubNumBloodcats, ubElitesInBattle, ubTroopsInBattle, ubAdminsInBattle, ubCreaturesInBattle, uiNumberOfPrisonersOfWar
//   dropped (only the old structure has them): none
//   left alone (not plain values): none
//   kept from today's data (who the character is, or copied by hand): none
//   only today's structure has: ubNumTanks, ubTanksInBattle, dFortification_MaxPossible, dFortification_UnappliedProgress, ubNumJeeps, ubJeepsInBattle, usExplorationProgress, ubNumRobots, ubRobotsInBattle
inline void VRCopyOldUNDERGROUND_SECTORINFO( const VROldUNDERGROUND_SECTORINFO& o, UNDERGROUND_SECTORINFO& n )
{
	n.uiFlags = static_cast<decltype( n.uiFlags )>( o.uiFlags );
	n.ubSectorX = static_cast<decltype( n.ubSectorX )>( o.ubSectorX );
	n.ubSectorY = static_cast<decltype( n.ubSectorY )>( o.ubSectorY );
	n.ubSectorZ = static_cast<decltype( n.ubSectorZ )>( o.ubSectorZ );
	n.ubNumElites = static_cast<decltype( n.ubNumElites )>( o.ubNumElites );
	n.ubNumTroops = static_cast<decltype( n.ubNumTroops )>( o.ubNumTroops );
	n.ubNumAdmins = static_cast<decltype( n.ubNumAdmins )>( o.ubNumAdmins );
	n.ubNumCreatures = static_cast<decltype( n.ubNumCreatures )>( o.ubNumCreatures );
	n.fVisited = static_cast<decltype( n.fVisited )>( o.fVisited );
	n.ubTravelRating = static_cast<decltype( n.ubTravelRating )>( o.ubTravelRating );
	n.uiTimeCurrentSectorWasLastLoaded = static_cast<decltype( n.uiTimeCurrentSectorWasLastLoaded )>( o.uiTimeCurrentSectorWasLastLoaded );
	n.ubNumBloodcats = static_cast<decltype( n.ubNumBloodcats )>( o.ubNumBloodcats );
	n.ubCreatureHabitat = static_cast<decltype( n.ubCreatureHabitat )>( o.ubCreatureHabitat );
	n.ubElitesInBattle = static_cast<decltype( n.ubElitesInBattle )>( o.ubElitesInBattle );
	n.ubTroopsInBattle = static_cast<decltype( n.ubTroopsInBattle )>( o.ubTroopsInBattle );
	n.ubAdminsInBattle = static_cast<decltype( n.ubAdminsInBattle )>( o.ubAdminsInBattle );
	n.ubCreaturesInBattle = static_cast<decltype( n.ubCreaturesInBattle )>( o.ubCreaturesInBattle );
	n.ubMusicMode = static_cast<decltype( n.ubMusicMode )>( o.ubMusicMode );
	n.ubUnsed = static_cast<decltype( n.ubUnsed )>( o.ubUnsed );
	n.uiNumberOfWorldItemsInTempFileThatCanBeSeenByPlayer = static_cast<decltype( n.uiNumberOfWorldItemsInTempFileThatCanBeSeenByPlayer )>( o.uiNumberOfWorldItemsInTempFileThatCanBeSeenByPlayer );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.uiNumberOfPrisonersOfWar ), VR_OLD_COUNT( o.uiNumberOfPrisonersOfWar ) ); ++i ) n.uiNumberOfPrisonersOfWar[i] = static_cast<std::remove_reference<decltype( n.uiNumberOfPrisonersOfWar[0] )>::type>( o.uiNumberOfPrisonersOfWar[i] );
}

// ENEMYGROUP as old V:R wrote it (source\Strategic\Strategic Movement.h), 29 bytes
#pragma pack( push, 4 )
struct VROldENEMYGROUP
{
	UINT8 ubNumTroops;
	UINT8 ubNumElites;
	UINT8 ubNumAdmins;
	UINT8 ubLeaderProfileID;
	UINT8 ubPendingReinforcements;
	UINT8 ubAdminsInBattle;
	UINT8 ubIntention;
	UINT8 ubTroopsInBattle;
	UINT8 ubElitesInBattle;
	UINT8 numTanks;
	INT8 bPadding[19];
};
#pragma pack( pop )
static_assert( sizeof( VROldENEMYGROUP ) == 29, "old ENEMYGROUP: size measured in the old saves" );
static_assert( offsetof( VROldENEMYGROUP, ubLeaderProfileID ) == 3, "old ENEMYGROUP: offset measured in the old saves" );

// Copies the 9 fields old and new ENEMYGROUP share. Not copied: pointers, fillers, and
//   translated: soldier slots and profile numbers (none)
//   one byte then, two now, copied as they are (none may hold a soldier slot or profile): ubNumTroops, ubNumElites, ubNumAdmins, ubPendingReinforcements, ubAdminsInBattle, ubTroopsInBattle, ubElitesInBattle
//   dropped (only the old structure has them): numTanks
//   left alone (not plain values): none
//   kept from today's data (who the character is, or copied by hand): none
//   only today's structure has: ubNumTanks, ubTanksInBattle, ubNumJeeps, ubJeepsInBattle, ubNumAdmins_Turncoat, ubNumTroops_Turncoat, ubNumElites_Turncoat, ubNumRobots, ubRobotsInBattle
inline void VRCopyOldENEMYGROUP( const VROldENEMYGROUP& o, ENEMYGROUP& n )
{
	n.ubNumTroops = static_cast<decltype( n.ubNumTroops )>( o.ubNumTroops );
	n.ubNumElites = static_cast<decltype( n.ubNumElites )>( o.ubNumElites );
	n.ubNumAdmins = static_cast<decltype( n.ubNumAdmins )>( o.ubNumAdmins );
	n.ubLeaderProfileID = static_cast<decltype( n.ubLeaderProfileID )>( o.ubLeaderProfileID );
	n.ubPendingReinforcements = static_cast<decltype( n.ubPendingReinforcements )>( o.ubPendingReinforcements );
	n.ubAdminsInBattle = static_cast<decltype( n.ubAdminsInBattle )>( o.ubAdminsInBattle );
	n.ubIntention = static_cast<decltype( n.ubIntention )>( o.ubIntention );
	n.ubTroopsInBattle = static_cast<decltype( n.ubTroopsInBattle )>( o.ubTroopsInBattle );
	n.ubElitesInBattle = static_cast<decltype( n.ubElitesInBattle )>( o.ubElitesInBattle );
}

// GROUP as old V:R wrote it (source\Strategic\Strategic Movement.h), 84 bytes
#pragma pack( push, 4 )
struct VROldGROUP
{
	BOOLEAN fDebugGroup;
	BOOLEAN fPlayer;
	BOOLEAN fVehicle;
	BOOLEAN fPersistant;
	UINT8 ubGroupID;
	UINT8 ubGroupSize;
	UINT8 ubSectorX;
	UINT8 ubSectorY;
	UINT8 ubSectorZ;
	UINT8 ubNextX;
	UINT8 ubNextY;
	UINT8 ubPrevX;
	UINT8 ubPrevY;
	UINT8 ubOriginalSector;
	BOOLEAN fBetweenSectors;
	UINT8 ubMoveType;
	UINT8 ubNextWaypointID;
	UINT8 ubFatigueLevel;
	UINT8 ubRestAtFatigueLevel;
	UINT8 ubRestToFatigueLevel;
	UINT32 uiArrivalTime;
	UINT32 uiTraverseTime;
	BOOLEAN fRestAtNight;
	BOOLEAN fWaypointsCancelled;
	void* pWaypoints;
	UINT8 ubTransportationMask;
	UINT32 uiFlags;
	UINT8 ubCreatedSectorID;
	UINT8 ubSectorIDOfLastReassignment;
	INT8 bPadding[29];
	union
	{
		void* pPlayerList;
		void* pEnemyGroup;
	} vrUnion0;
	void* next;
};
#pragma pack( pop )
static_assert( sizeof( VROldGROUP ) == 84, "old GROUP: size measured in the old saves" );
static_assert( offsetof( VROldGROUP, ubGroupID ) == 4, "old GROUP: offset measured in the old saves" );
static_assert( offsetof( VROldGROUP, ubGroupSize ) == 5, "old GROUP: offset measured in the old saves" );

// Copies the 27 fields old and new GROUP share. Not copied: pointers, fillers, and
//   translated: soldier slots and profile numbers (none)
//   one byte then, two now, copied as they are (none may hold a soldier slot or profile): ubGroupSize
//   dropped (only the old structure has them): fPlayer
//   left alone (not plain values): vrUnion0 (an unnamed union: pPlayerList, pEnemyGroup)
//   kept from today's data (who the character is, or copied by hand): none
//   only today's structure has: usGroupTeam
inline void VRCopyOldGROUP( const VROldGROUP& o, GROUP& n )
{
	n.fDebugGroup = static_cast<decltype( n.fDebugGroup )>( o.fDebugGroup );
	n.fVehicle = static_cast<decltype( n.fVehicle )>( o.fVehicle );
	n.fPersistant = static_cast<decltype( n.fPersistant )>( o.fPersistant );
	n.ubGroupID = static_cast<decltype( n.ubGroupID )>( o.ubGroupID );
	n.ubGroupSize = static_cast<decltype( n.ubGroupSize )>( o.ubGroupSize );
	n.ubSectorX = static_cast<decltype( n.ubSectorX )>( o.ubSectorX );
	n.ubSectorY = static_cast<decltype( n.ubSectorY )>( o.ubSectorY );
	n.ubSectorZ = static_cast<decltype( n.ubSectorZ )>( o.ubSectorZ );
	n.ubNextX = static_cast<decltype( n.ubNextX )>( o.ubNextX );
	n.ubNextY = static_cast<decltype( n.ubNextY )>( o.ubNextY );
	n.ubPrevX = static_cast<decltype( n.ubPrevX )>( o.ubPrevX );
	n.ubPrevY = static_cast<decltype( n.ubPrevY )>( o.ubPrevY );
	n.ubOriginalSector = static_cast<decltype( n.ubOriginalSector )>( o.ubOriginalSector );
	n.fBetweenSectors = static_cast<decltype( n.fBetweenSectors )>( o.fBetweenSectors );
	n.ubMoveType = static_cast<decltype( n.ubMoveType )>( o.ubMoveType );
	n.ubNextWaypointID = static_cast<decltype( n.ubNextWaypointID )>( o.ubNextWaypointID );
	n.ubFatigueLevel = static_cast<decltype( n.ubFatigueLevel )>( o.ubFatigueLevel );
	n.ubRestAtFatigueLevel = static_cast<decltype( n.ubRestAtFatigueLevel )>( o.ubRestAtFatigueLevel );
	n.ubRestToFatigueLevel = static_cast<decltype( n.ubRestToFatigueLevel )>( o.ubRestToFatigueLevel );
	n.uiArrivalTime = static_cast<decltype( n.uiArrivalTime )>( o.uiArrivalTime );
	n.uiTraverseTime = static_cast<decltype( n.uiTraverseTime )>( o.uiTraverseTime );
	n.fRestAtNight = static_cast<decltype( n.fRestAtNight )>( o.fRestAtNight );
	n.fWaypointsCancelled = static_cast<decltype( n.fWaypointsCancelled )>( o.fWaypointsCancelled );
	n.ubTransportationMask = static_cast<decltype( n.ubTransportationMask )>( o.ubTransportationMask );
	n.uiFlags = static_cast<decltype( n.uiFlags )>( o.uiFlags );
	n.ubCreatedSectorID = static_cast<decltype( n.ubCreatedSectorID )>( o.ubCreatedSectorID );
	n.ubSectorIDOfLastReassignment = static_cast<decltype( n.ubSectorIDOfLastReassignment )>( o.ubSectorIDOfLastReassignment );
}

// MEANWHILE_DEFINITION as old V:R wrote it (source\Strategic\Meanwhile.h), 8 bytes
#pragma pack( push, 4 )
struct VROldMEANWHILE_DEFINITION
{
	INT16 sSectorX;
	INT16 sSectorY;
	UINT16 usTriggerEvent;
	UINT8 ubMeanwhileID;
	UINT8 ubNPCNumber;
};
#pragma pack( pop )
static_assert( sizeof( VROldMEANWHILE_DEFINITION ) == 8, "old MEANWHILE_DEFINITION: size measured in the old saves" );

// Copies the 4 fields old and new MEANWHILE_DEFINITION share. Not copied: pointers, fillers, and
//   translated: soldier slots and profile numbers (ubNPCNumber)
//   one byte then, two now, copied as they are (none may hold a soldier slot or profile): none
//   dropped (only the old structure has them): none
//   left alone (not plain values): none
//   kept from today's data (who the character is, or copied by hand): none
//   only today's structure has: none
inline void VRCopyOldMEANWHILE_DEFINITION( const VROldMEANWHILE_DEFINITION& o, MEANWHILE_DEFINITION& n )
{
	n.sSectorX = static_cast<decltype( n.sSectorX )>( o.sSectorX );
	n.sSectorY = static_cast<decltype( n.sSectorY )>( o.sSectorY );
	n.usTriggerEvent = static_cast<decltype( n.usTriggerEvent )>( o.usTriggerEvent );
	n.ubMeanwhileID = static_cast<decltype( n.ubMeanwhileID )>( o.ubMeanwhileID );
	n.ubNPCNumber = VROldProfileNumber( o.ubNPCNumber );
}

// GENERAL_SAVE_INFO as old V:R wrote it (source\SaveLoadGame.cpp), 2252 bytes
#pragma pack( push, 4 )
struct VROldGENERAL_SAVE_INFO
{
	UINT32 uiCurrentScreen;
	UINT32 uiCurrentUniqueSoldierId;
	UINT8 ubMusicMode;
	BOOLEAN fHavePurchasedItemsFromTony;
	UINT16 usSelectedSoldier;
	INT16 sRenderCenterX;
	INT16 sRenderCenterY;
	BOOLEAN fAtLeastOneMercWasHired;
	BOOLEAN fShowItemsFlag;
	BOOLEAN fShowTownFlag;
	BOOLEAN fShowTeamFlag;
	BOOLEAN fShowMineFlag;
	BOOLEAN fShowAircraftFlag;
	BOOLEAN fShowMobileRestrictionsFlag;
	BOOLEAN fHelicopterAvailable;
	INT32 iHelicopterVehicleId;
	INT32 iTotalHeliDistanceSinceRefuel;
	INT32 iTotalAccumulatedCostByPlayer;
	BOOLEAN fSkyRiderAvailable;
	BOOLEAN UNUSEDfSkyriderMonologue;
	INT16 UNUSED[2][2];
	BOOLEAN fHelicopterIsAirBorne;
	BOOLEAN fHeliReturnStraightToBase;
	BOOLEAN fHoveringHelicopter;
	UINT32 uiStartHoverTime;
	UINT32 uiHelicopterSkyriderTalkState;
	BOOLEAN fShowEstoniRefuelHighLight;
	BOOLEAN fShowOtherSAMHighLight;
	BOOLEAN fShowDrassenSAMHighLight;
	UINT32 uiEnvWeather;
	UINT8 ubDefaultButton;
	BOOLEAN fSkyriderEmptyHelpGiven;
	BOOLEAN fEnterMapDueToContract;
	UINT8 ubHelicopterHitsTaken;
	UINT8 ubQuitType;
	BOOLEAN fSkyriderSaidCongratsOnTakingSAM;
	INT16 sContractRehireSoldierID;
	GAME_OPTIONS GameOptions;
	UINT32 uiSeedNumber;
	UINT32 uiBaseJA2Clock;
	INT16 sCurInterfacePanel;
	UINT8 ubSMCurrentMercID;
	BOOLEAN fFirstTimeInMapScreen;
	BOOLEAN fDisableDueToBattleRoster;
	BOOLEAN fDisableMapInterfaceDueToBattle;
	INT32 sBoxerGridNo[3];
	UINT8 ubBoxerID[3];
	BOOLEAN fBoxerFought[3];
	BOOLEAN fHelicopterDestroyed;
	BOOLEAN fShowMapScreenHelpText;
	INT32 iSortStateForMapScreenList;
	BOOLEAN fFoundTixa;
	UINT32 uiTimeOfLastSkyriderMonologue;
	BOOLEAN fShowCambriaHospitalHighLight;
	BOOLEAN fSkyRiderSetUp;
	BOOLEAN fRefuelingSiteAvailable[2];
	VROldMEANWHILE_DEFINITION gCurrentMeanwhileDef;
	BOOLEAN ubPlayerProgressSkyriderLastCommentedOn;
	BOOLEAN gfMeanwhileTryingToStart;
	BOOLEAN gfInMeanwhile;
	INT16 sDeadMercs[20][10];
	INT8 gbPublicNoiseLevel[11];
	UINT8 gubScreenCount;
	UINT16 usOldMeanWhileFlags;
	INT32 iPortraitNumber;
	INT16 sWorldSectorLocationOfFirstBattle;
	BOOLEAN fUnReadMailFlag;
	BOOLEAN fNewMailFlag;
	BOOLEAN fOldUnReadFlag;
	BOOLEAN fOldNewMailFlag;
	BOOLEAN fShowMilitia;
	BOOLEAN fNewFilesInFileViewer;
	BOOLEAN fLastBoxingMatchWonByPlayer;
	UINT32 uiUNUSED;
	BOOLEAN fSamSiteFound[50];
	UINT8 ubNumTerrorists;
	UINT8 ubCambriaMedicalObjects;
	BOOLEAN fDisableTacticalPanelButtons;
	INT16 sSelMapX;
	INT16 sSelMapY;
	INT32 iCurrentMapSectorZ;
	UINT16 usHasPlayerSeenHelpScreenInCurrentScreen;
	BOOLEAN fHideHelpInAllScreens;
	UINT8 ubBoxingMatchesWon;
	UINT8 ubBoxersRests;
	BOOLEAN fBoxersResting;
	UINT8 ubDesertTemperature;
	UINT8 ubGlobalTemperature;
	INT16 sMercArriveSectorX;
	INT16 sMercArriveSectorY;
	BOOLEAN fCreatureMeanwhileScenePlayed;
	UINT8 ubPlayerNum;
	BOOLEAN fPersistantPBI;
	UINT8 ubEnemyEncounterCode;
	BOOLEAN ubExplicitEnemyEncounterCode;
	BOOLEAN fBlitBattleSectorLocator;
	UINT8 ubPBSectorX;
	UINT8 ubPBSectorY;
	UINT8 ubPBSectorZ;
	BOOLEAN fCantRetreatInPBI;
	BOOLEAN fExplosionQueueActive;
	UINT8 ubUnused[1];
	UINT32 uiMeanWhileFlags;
	INT8 bSelectedInfoChar;
	INT8 bHospitalPriceModifier;
	INT8 bUnused2[2];
	INT32 iHospitalTempBalance;
	INT32 iHospitalRefund;
	INT8 fPlayerTeamSawJoey;
	INT8 fMikeShouldSayHi;
	INT32 iTotalOwedForFacilityOperationsToday;
	INT16 sSkyriderCostModifier;
	BOOLEAN fOutstandingFacilityDebt;
	UINT32 uiTotalUpkeepForMilitia;
	UINT32 sMercArrivalGridNo;
	UINT8 ubManualRestrictMilitia[256];
	BOOLEAN HiddenNames[500];
	UINT8 ubHelicopterHoursToRepair;
	UINT8 ubHelicopterBasicRepairsSoFar;
	UINT8 ubHelicopterSeriousRepairsSoFar;
	UINT8 ubHelicopterHoverTime;
	UINT8 ubHelicopterTimeToFullRefuel;
	INT32 iTotalEarnedForFacilityOperationsToday;
	UINT8 ubFiller[266];
};
#pragma pack( pop )
static_assert( sizeof( VROldGENERAL_SAVE_INFO ) == 2252, "old GENERAL_SAVE_INFO: size measured in the old saves" );
static_assert( offsetof( VROldGENERAL_SAVE_INFO, ubSMCurrentMercID ) == 602, "old GENERAL_SAVE_INFO: offset measured in the old saves" );

// Copies the 112 fields old and new GENERAL_SAVE_INFO share. Not copied: pointers, fillers, and
//   translated: soldier slots and profile numbers (usSelectedSoldier, sContractRehireSoldierID, ubSMCurrentMercID)
//   one byte then, two now, copied as they are (none may hold a soldier slot or profile): bSelectedInfoChar
//   dropped (only the old structure has them): fShowAircraftFlag, fShowMobileRestrictionsFlag, ubManualRestrictMilitia
//   left alone (not plain values): GameOptions (GAME_OPTIONS), ubBoxerID (an array of SoldierID: translate by hand)
//   kept from today's data (who the character is, or copied by hand): gCurrentMeanwhileDef, sDeadMercs, HiddenNames
//   only today's structure has: usMapDisplayColourMode
template <class T>
inline void VRCopyOldGENERAL_SAVE_INFO( const VROldGENERAL_SAVE_INFO& o, T& n )
{
	n.uiCurrentScreen = static_cast<decltype( n.uiCurrentScreen )>( o.uiCurrentScreen );
	n.uiCurrentUniqueSoldierId = static_cast<decltype( n.uiCurrentUniqueSoldierId )>( o.uiCurrentUniqueSoldierId );
	n.ubMusicMode = static_cast<decltype( n.ubMusicMode )>( o.ubMusicMode );
	n.fHavePurchasedItemsFromTony = static_cast<decltype( n.fHavePurchasedItemsFromTony )>( o.fHavePurchasedItemsFromTony );
	n.usSelectedSoldier = static_cast<decltype( n.usSelectedSoldier )>( (UINT16)VROldSoldierSlot( o.usSelectedSoldier ) );
	n.sRenderCenterX = static_cast<decltype( n.sRenderCenterX )>( o.sRenderCenterX );
	n.sRenderCenterY = static_cast<decltype( n.sRenderCenterY )>( o.sRenderCenterY );
	n.fAtLeastOneMercWasHired = static_cast<decltype( n.fAtLeastOneMercWasHired )>( o.fAtLeastOneMercWasHired );
	n.fShowItemsFlag = static_cast<decltype( n.fShowItemsFlag )>( o.fShowItemsFlag );
	n.fShowTownFlag = static_cast<decltype( n.fShowTownFlag )>( o.fShowTownFlag );
	n.fShowTeamFlag = static_cast<decltype( n.fShowTeamFlag )>( o.fShowTeamFlag );
	n.fShowMineFlag = static_cast<decltype( n.fShowMineFlag )>( o.fShowMineFlag );
	n.fHelicopterAvailable = static_cast<decltype( n.fHelicopterAvailable )>( o.fHelicopterAvailable );
	n.iHelicopterVehicleId = static_cast<decltype( n.iHelicopterVehicleId )>( o.iHelicopterVehicleId );
	n.iTotalHeliDistanceSinceRefuel = static_cast<decltype( n.iTotalHeliDistanceSinceRefuel )>( o.iTotalHeliDistanceSinceRefuel );
	n.iTotalAccumulatedCostByPlayer = static_cast<decltype( n.iTotalAccumulatedCostByPlayer )>( o.iTotalAccumulatedCostByPlayer );
	n.fSkyRiderAvailable = static_cast<decltype( n.fSkyRiderAvailable )>( o.fSkyRiderAvailable );
	n.UNUSEDfSkyriderMonologue = static_cast<decltype( n.UNUSEDfSkyriderMonologue )>( o.UNUSEDfSkyriderMonologue );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.UNUSED ), VR_OLD_COUNT( o.UNUSED ) ); ++i ) for ( size_t j = 0; j < VR_OLD_MIN( VR_OLD_COUNT( n.UNUSED[0] ), VR_OLD_COUNT( o.UNUSED[0] ) ); ++j ) n.UNUSED[i][j] = static_cast<std::remove_reference<decltype( n.UNUSED[0][0] )>::type>( o.UNUSED[i][j] );
	n.fHelicopterIsAirBorne = static_cast<decltype( n.fHelicopterIsAirBorne )>( o.fHelicopterIsAirBorne );
	n.fHeliReturnStraightToBase = static_cast<decltype( n.fHeliReturnStraightToBase )>( o.fHeliReturnStraightToBase );
	n.fHoveringHelicopter = static_cast<decltype( n.fHoveringHelicopter )>( o.fHoveringHelicopter );
	n.uiStartHoverTime = static_cast<decltype( n.uiStartHoverTime )>( o.uiStartHoverTime );
	n.uiHelicopterSkyriderTalkState = static_cast<decltype( n.uiHelicopterSkyriderTalkState )>( o.uiHelicopterSkyriderTalkState );
	n.fShowEstoniRefuelHighLight = static_cast<decltype( n.fShowEstoniRefuelHighLight )>( o.fShowEstoniRefuelHighLight );
	n.fShowOtherSAMHighLight = static_cast<decltype( n.fShowOtherSAMHighLight )>( o.fShowOtherSAMHighLight );
	n.fShowDrassenSAMHighLight = static_cast<decltype( n.fShowDrassenSAMHighLight )>( o.fShowDrassenSAMHighLight );
	n.uiEnvWeather = static_cast<decltype( n.uiEnvWeather )>( o.uiEnvWeather );
	n.ubDefaultButton = static_cast<decltype( n.ubDefaultButton )>( o.ubDefaultButton );
	n.fSkyriderEmptyHelpGiven = static_cast<decltype( n.fSkyriderEmptyHelpGiven )>( o.fSkyriderEmptyHelpGiven );
	n.fEnterMapDueToContract = static_cast<decltype( n.fEnterMapDueToContract )>( o.fEnterMapDueToContract );
	n.ubHelicopterHitsTaken = static_cast<decltype( n.ubHelicopterHitsTaken )>( o.ubHelicopterHitsTaken );
	n.ubQuitType = static_cast<decltype( n.ubQuitType )>( o.ubQuitType );
	n.fSkyriderSaidCongratsOnTakingSAM = static_cast<decltype( n.fSkyriderSaidCongratsOnTakingSAM )>( o.fSkyriderSaidCongratsOnTakingSAM );
	n.sContractRehireSoldierID = static_cast<decltype( n.sContractRehireSoldierID )>( (UINT16)VROldSoldierSlot( o.sContractRehireSoldierID ) );
	n.uiSeedNumber = static_cast<decltype( n.uiSeedNumber )>( o.uiSeedNumber );
	n.uiBaseJA2Clock = static_cast<decltype( n.uiBaseJA2Clock )>( o.uiBaseJA2Clock );
	n.sCurInterfacePanel = static_cast<decltype( n.sCurInterfacePanel )>( o.sCurInterfacePanel );
	n.ubSMCurrentMercID = VROldSoldierSlot( o.ubSMCurrentMercID );
	n.fFirstTimeInMapScreen = static_cast<decltype( n.fFirstTimeInMapScreen )>( o.fFirstTimeInMapScreen );
	n.fDisableDueToBattleRoster = static_cast<decltype( n.fDisableDueToBattleRoster )>( o.fDisableDueToBattleRoster );
	n.fDisableMapInterfaceDueToBattle = static_cast<decltype( n.fDisableMapInterfaceDueToBattle )>( o.fDisableMapInterfaceDueToBattle );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.sBoxerGridNo ), VR_OLD_COUNT( o.sBoxerGridNo ) ); ++i ) n.sBoxerGridNo[i] = static_cast<std::remove_reference<decltype( n.sBoxerGridNo[0] )>::type>( o.sBoxerGridNo[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.fBoxerFought ), VR_OLD_COUNT( o.fBoxerFought ) ); ++i ) n.fBoxerFought[i] = static_cast<std::remove_reference<decltype( n.fBoxerFought[0] )>::type>( o.fBoxerFought[i] );
	n.fHelicopterDestroyed = static_cast<decltype( n.fHelicopterDestroyed )>( o.fHelicopterDestroyed );
	n.fShowMapScreenHelpText = static_cast<decltype( n.fShowMapScreenHelpText )>( o.fShowMapScreenHelpText );
	n.iSortStateForMapScreenList = static_cast<decltype( n.iSortStateForMapScreenList )>( o.iSortStateForMapScreenList );
	n.fFoundTixa = static_cast<decltype( n.fFoundTixa )>( o.fFoundTixa );
	n.uiTimeOfLastSkyriderMonologue = static_cast<decltype( n.uiTimeOfLastSkyriderMonologue )>( o.uiTimeOfLastSkyriderMonologue );
	n.fShowCambriaHospitalHighLight = static_cast<decltype( n.fShowCambriaHospitalHighLight )>( o.fShowCambriaHospitalHighLight );
	n.fSkyRiderSetUp = static_cast<decltype( n.fSkyRiderSetUp )>( o.fSkyRiderSetUp );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.fRefuelingSiteAvailable ), VR_OLD_COUNT( o.fRefuelingSiteAvailable ) ); ++i ) n.fRefuelingSiteAvailable[i] = static_cast<std::remove_reference<decltype( n.fRefuelingSiteAvailable[0] )>::type>( o.fRefuelingSiteAvailable[i] );
	n.ubPlayerProgressSkyriderLastCommentedOn = static_cast<decltype( n.ubPlayerProgressSkyriderLastCommentedOn )>( o.ubPlayerProgressSkyriderLastCommentedOn );
	n.gfMeanwhileTryingToStart = static_cast<decltype( n.gfMeanwhileTryingToStart )>( o.gfMeanwhileTryingToStart );
	n.gfInMeanwhile = static_cast<decltype( n.gfInMeanwhile )>( o.gfInMeanwhile );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.gbPublicNoiseLevel ), VR_OLD_COUNT( o.gbPublicNoiseLevel ) ); ++i ) n.gbPublicNoiseLevel[i] = static_cast<std::remove_reference<decltype( n.gbPublicNoiseLevel[0] )>::type>( o.gbPublicNoiseLevel[i] );
	n.gubScreenCount = static_cast<decltype( n.gubScreenCount )>( o.gubScreenCount );
	n.usOldMeanWhileFlags = static_cast<decltype( n.usOldMeanWhileFlags )>( o.usOldMeanWhileFlags );
	n.iPortraitNumber = static_cast<decltype( n.iPortraitNumber )>( o.iPortraitNumber );
	n.sWorldSectorLocationOfFirstBattle = static_cast<decltype( n.sWorldSectorLocationOfFirstBattle )>( o.sWorldSectorLocationOfFirstBattle );
	n.fUnReadMailFlag = static_cast<decltype( n.fUnReadMailFlag )>( o.fUnReadMailFlag );
	n.fNewMailFlag = static_cast<decltype( n.fNewMailFlag )>( o.fNewMailFlag );
	n.fOldUnReadFlag = static_cast<decltype( n.fOldUnReadFlag )>( o.fOldUnReadFlag );
	n.fOldNewMailFlag = static_cast<decltype( n.fOldNewMailFlag )>( o.fOldNewMailFlag );
	n.fShowMilitia = static_cast<decltype( n.fShowMilitia )>( o.fShowMilitia );
	n.fNewFilesInFileViewer = static_cast<decltype( n.fNewFilesInFileViewer )>( o.fNewFilesInFileViewer );
	n.fLastBoxingMatchWonByPlayer = static_cast<decltype( n.fLastBoxingMatchWonByPlayer )>( o.fLastBoxingMatchWonByPlayer );
	n.uiUNUSED = static_cast<decltype( n.uiUNUSED )>( o.uiUNUSED );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.fSamSiteFound ), VR_OLD_COUNT( o.fSamSiteFound ) ); ++i ) n.fSamSiteFound[i] = static_cast<std::remove_reference<decltype( n.fSamSiteFound[0] )>::type>( o.fSamSiteFound[i] );
	n.ubNumTerrorists = static_cast<decltype( n.ubNumTerrorists )>( o.ubNumTerrorists );
	n.ubCambriaMedicalObjects = static_cast<decltype( n.ubCambriaMedicalObjects )>( o.ubCambriaMedicalObjects );
	n.fDisableTacticalPanelButtons = static_cast<decltype( n.fDisableTacticalPanelButtons )>( o.fDisableTacticalPanelButtons );
	n.sSelMapX = static_cast<decltype( n.sSelMapX )>( o.sSelMapX );
	n.sSelMapY = static_cast<decltype( n.sSelMapY )>( o.sSelMapY );
	n.iCurrentMapSectorZ = static_cast<decltype( n.iCurrentMapSectorZ )>( o.iCurrentMapSectorZ );
	n.usHasPlayerSeenHelpScreenInCurrentScreen = static_cast<decltype( n.usHasPlayerSeenHelpScreenInCurrentScreen )>( o.usHasPlayerSeenHelpScreenInCurrentScreen );
	n.fHideHelpInAllScreens = static_cast<decltype( n.fHideHelpInAllScreens )>( o.fHideHelpInAllScreens );
	n.ubBoxingMatchesWon = static_cast<decltype( n.ubBoxingMatchesWon )>( o.ubBoxingMatchesWon );
	n.ubBoxersRests = static_cast<decltype( n.ubBoxersRests )>( o.ubBoxersRests );
	n.fBoxersResting = static_cast<decltype( n.fBoxersResting )>( o.fBoxersResting );
	n.ubDesertTemperature = static_cast<decltype( n.ubDesertTemperature )>( o.ubDesertTemperature );
	n.ubGlobalTemperature = static_cast<decltype( n.ubGlobalTemperature )>( o.ubGlobalTemperature );
	n.sMercArriveSectorX = static_cast<decltype( n.sMercArriveSectorX )>( o.sMercArriveSectorX );
	n.sMercArriveSectorY = static_cast<decltype( n.sMercArriveSectorY )>( o.sMercArriveSectorY );
	n.fCreatureMeanwhileScenePlayed = static_cast<decltype( n.fCreatureMeanwhileScenePlayed )>( o.fCreatureMeanwhileScenePlayed );
	n.ubPlayerNum = static_cast<decltype( n.ubPlayerNum )>( o.ubPlayerNum );
	n.fPersistantPBI = static_cast<decltype( n.fPersistantPBI )>( o.fPersistantPBI );
	n.ubEnemyEncounterCode = static_cast<decltype( n.ubEnemyEncounterCode )>( o.ubEnemyEncounterCode );
	n.ubExplicitEnemyEncounterCode = static_cast<decltype( n.ubExplicitEnemyEncounterCode )>( o.ubExplicitEnemyEncounterCode );
	n.fBlitBattleSectorLocator = static_cast<decltype( n.fBlitBattleSectorLocator )>( o.fBlitBattleSectorLocator );
	n.ubPBSectorX = static_cast<decltype( n.ubPBSectorX )>( o.ubPBSectorX );
	n.ubPBSectorY = static_cast<decltype( n.ubPBSectorY )>( o.ubPBSectorY );
	n.ubPBSectorZ = static_cast<decltype( n.ubPBSectorZ )>( o.ubPBSectorZ );
	n.fCantRetreatInPBI = static_cast<decltype( n.fCantRetreatInPBI )>( o.fCantRetreatInPBI );
	n.fExplosionQueueActive = static_cast<decltype( n.fExplosionQueueActive )>( o.fExplosionQueueActive );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.ubUnused ), VR_OLD_COUNT( o.ubUnused ) ); ++i ) n.ubUnused[i] = static_cast<std::remove_reference<decltype( n.ubUnused[0] )>::type>( o.ubUnused[i] );
	n.uiMeanWhileFlags = static_cast<decltype( n.uiMeanWhileFlags )>( o.uiMeanWhileFlags );
	n.bSelectedInfoChar = static_cast<decltype( n.bSelectedInfoChar )>( o.bSelectedInfoChar );
	n.bHospitalPriceModifier = static_cast<decltype( n.bHospitalPriceModifier )>( o.bHospitalPriceModifier );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.bUnused2 ), VR_OLD_COUNT( o.bUnused2 ) ); ++i ) n.bUnused2[i] = static_cast<std::remove_reference<decltype( n.bUnused2[0] )>::type>( o.bUnused2[i] );
	n.iHospitalTempBalance = static_cast<decltype( n.iHospitalTempBalance )>( o.iHospitalTempBalance );
	n.iHospitalRefund = static_cast<decltype( n.iHospitalRefund )>( o.iHospitalRefund );
	n.fPlayerTeamSawJoey = static_cast<decltype( n.fPlayerTeamSawJoey )>( o.fPlayerTeamSawJoey );
	n.fMikeShouldSayHi = static_cast<decltype( n.fMikeShouldSayHi )>( o.fMikeShouldSayHi );
	n.iTotalOwedForFacilityOperationsToday = static_cast<decltype( n.iTotalOwedForFacilityOperationsToday )>( o.iTotalOwedForFacilityOperationsToday );
	n.sSkyriderCostModifier = static_cast<decltype( n.sSkyriderCostModifier )>( o.sSkyriderCostModifier );
	n.fOutstandingFacilityDebt = static_cast<decltype( n.fOutstandingFacilityDebt )>( o.fOutstandingFacilityDebt );
	n.uiTotalUpkeepForMilitia = static_cast<decltype( n.uiTotalUpkeepForMilitia )>( o.uiTotalUpkeepForMilitia );
	n.sMercArrivalGridNo = static_cast<decltype( n.sMercArrivalGridNo )>( o.sMercArrivalGridNo );
	n.ubHelicopterHoursToRepair = static_cast<decltype( n.ubHelicopterHoursToRepair )>( o.ubHelicopterHoursToRepair );
	n.ubHelicopterBasicRepairsSoFar = static_cast<decltype( n.ubHelicopterBasicRepairsSoFar )>( o.ubHelicopterBasicRepairsSoFar );
	n.ubHelicopterSeriousRepairsSoFar = static_cast<decltype( n.ubHelicopterSeriousRepairsSoFar )>( o.ubHelicopterSeriousRepairsSoFar );
	n.ubHelicopterHoverTime = static_cast<decltype( n.ubHelicopterHoverTime )>( o.ubHelicopterHoverTime );
	n.ubHelicopterTimeToFullRefuel = static_cast<decltype( n.ubHelicopterTimeToFullRefuel )>( o.ubHelicopterTimeToFullRefuel );
	n.iTotalEarnedForFacilityOperationsToday = static_cast<decltype( n.iTotalEarnedForFacilityOperationsToday )>( o.iTotalEarnedForFacilityOperationsToday );
}

// VEHICLETYPE as old V:R wrote it (source\Tactical\Vehicles.h), 132 bytes
#pragma pack( push, 4 )
struct VROldVEHICLETYPE
{
	PathStPtr pMercPath;
	UINT8 ubMovementGroup;
	UINT8 ubVehicleType;
	INT16 sSectorX;
	INT16 sSectorY;
	INT16 sSectorZ;
	BOOLEAN fBetweenSectors;
	INT32 sGridNo;
	void* pPassengers[10];
	UINT8 ubDriver;
	INT16 sInternalHitLocations[6];
	INT16 sArmourType;
	INT16 sExternalArmorLocationsStatus[6];
	INT16 sCriticalHits[7];
	INT32 iOnSound;
	INT32 iOffSound;
	INT32 iMoveSound;
	INT32 iOutOfSound;
	BOOLEAN fFunctional;
	BOOLEAN fDestroyed;
	INT32 iMovementSoundID;
	UINT8 ubProfileID;
	BOOLEAN fValid;
};
#pragma pack( pop )
static_assert( sizeof( VROldVEHICLETYPE ) == 132, "old VEHICLETYPE: size measured in the old saves" );
static_assert( offsetof( VROldVEHICLETYPE, ubVehicleType ) == 5, "old VEHICLETYPE: offset measured in the old saves" );
static_assert( offsetof( VROldVEHICLETYPE, sSectorX ) == 6, "old VEHICLETYPE: offset measured in the old saves" );
static_assert( offsetof( VROldVEHICLETYPE, ubDriver ) == 60, "old VEHICLETYPE: offset measured in the old saves" );
static_assert( offsetof( VROldVEHICLETYPE, ubProfileID ) == 128, "old VEHICLETYPE: offset measured in the old saves" );

// Copies the 18 fields old and new VEHICLETYPE share. Not copied: pointers, fillers, and
//   translated: soldier slots and profile numbers (ubDriver)
//   one byte then, two now, copied as they are (none may hold a soldier slot or profile): none
//   dropped (only the old structure has them): none
//   left alone (not plain values): none
//   kept from today's data (who the character is, or copied by hand): ubVehicleType, ubProfileID
//   only today's structure has: none
inline void VRCopyOldVEHICLETYPE( const VROldVEHICLETYPE& o, VEHICLETYPE& n )
{
	n.ubMovementGroup = static_cast<decltype( n.ubMovementGroup )>( o.ubMovementGroup );
	n.sSectorX = static_cast<decltype( n.sSectorX )>( o.sSectorX );
	n.sSectorY = static_cast<decltype( n.sSectorY )>( o.sSectorY );
	n.sSectorZ = static_cast<decltype( n.sSectorZ )>( o.sSectorZ );
	n.fBetweenSectors = static_cast<decltype( n.fBetweenSectors )>( o.fBetweenSectors );
	n.sGridNo = static_cast<decltype( n.sGridNo )>( o.sGridNo );
	n.ubDriver = VROldSoldierSlot( o.ubDriver );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.sInternalHitLocations ), VR_OLD_COUNT( o.sInternalHitLocations ) ); ++i ) n.sInternalHitLocations[i] = static_cast<std::remove_reference<decltype( n.sInternalHitLocations[0] )>::type>( o.sInternalHitLocations[i] );
	n.sArmourType = static_cast<decltype( n.sArmourType )>( o.sArmourType );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.sExternalArmorLocationsStatus ), VR_OLD_COUNT( o.sExternalArmorLocationsStatus ) ); ++i ) n.sExternalArmorLocationsStatus[i] = static_cast<std::remove_reference<decltype( n.sExternalArmorLocationsStatus[0] )>::type>( o.sExternalArmorLocationsStatus[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.sCriticalHits ), VR_OLD_COUNT( o.sCriticalHits ) ); ++i ) n.sCriticalHits[i] = static_cast<std::remove_reference<decltype( n.sCriticalHits[0] )>::type>( o.sCriticalHits[i] );
	n.iOnSound = static_cast<decltype( n.iOnSound )>( o.iOnSound );
	n.iOffSound = static_cast<decltype( n.iOffSound )>( o.iOffSound );
	n.iMoveSound = static_cast<decltype( n.iMoveSound )>( o.iMoveSound );
	n.iOutOfSound = static_cast<decltype( n.iOutOfSound )>( o.iOutOfSound );
	n.fFunctional = static_cast<decltype( n.fFunctional )>( o.fFunctional );
	n.fDestroyed = static_cast<decltype( n.fDestroyed )>( o.fDestroyed );
	n.iMovementSoundID = static_cast<decltype( n.iMovementSoundID )>( o.iMovementSoundID );
	n.fValid = static_cast<decltype( n.fValid )>( o.fValid );
}

// MERCPROFILESTRUCT as old V:R wrote it (source\Tactical\soldier profile type.h), 840 bytes
#pragma pack( push, 4 )
struct VROldMERCPROFILESTRUCT
{
	CHAR16 zName[30];
	CHAR16 zNickname[10];
	UINT32 uiAttnSound;
	UINT32 uiCurseSound;
	UINT32 uiDieSound;
	UINT32 uiGoodSound;
	UINT32 uiGruntSound;
	UINT32 uiGrunt2Sound;
	UINT32 uiOkSound;
	UINT8 ubFaceIndex;
	PaletteRepID PANTS;
	PaletteRepID VEST;
	PaletteRepID SKIN;
	PaletteRepID HAIR;
	INT8 bSex;
	INT8 bArmourAttractiveness;
	UINT8 ubMiscFlags2;
	INT8 bEvolution;
	UINT8 ubMiscFlags;
	UINT8 bSexist;
	UINT8 bLearnToHate;
	INT8 bStealRate;
	INT8 bVocalVolume;
	UINT8 ubQuoteRecord;
	INT8 bDeathRate;
	INT8 bScientific;
	INT16 sExpLevelGain;
	INT16 sLifeGain;
	INT16 sAgilityGain;
	INT16 sDexterityGain;
	INT16 sWisdomGain;
	INT16 sMarksmanshipGain;
	INT16 sMedicalGain;
	INT16 sMechanicGain;
	INT16 sExplosivesGain;
	UINT8 ubBodyType;
	INT8 bMedical;
	UINT16 usEyesX;
	UINT16 usEyesY;
	UINT16 usMouthX;
	UINT16 usMouthY;
	UINT32 uiEyeDelay;
	UINT32 uiMouthDelay;
	UINT32 uiBlinkFrequency;
	UINT32 uiExpressionFrequency;
	UINT16 sSectorX;
	UINT16 sSectorY;
	UINT32 uiDayBecomesAvailable;
	INT8 bStrength;
	INT8 bLifeMax;
	INT8 bExpLevelDelta;
	INT8 bLifeDelta;
	INT8 bAgilityDelta;
	INT8 bDexterityDelta;
	INT8 bWisdomDelta;
	INT8 bMarksmanshipDelta;
	INT8 bMedicalDelta;
	INT8 bMechanicDelta;
	INT8 bExplosivesDelta;
	INT8 bStrengthDelta;
	INT8 bLeadershipDelta;
	UINT16 usTotalDaysServed;
	INT16 sLeadershipGain;
	INT16 sStrengthGain;
	UINT32 uiBodyTypeSubFlags;
	INT16 sSalary;
	INT8 bLife;
	INT8 bDexterity;
	INT8 bDisability;
	INT8 bSkillTraits[30];
	INT8 bReputationTolerance;
	INT8 bExplosive;
	INT8 bLeadership;
	UINT8 bBuddy[5];
	UINT8 bHated[5];
	INT8 bExpLevel;
	INT8 bMarksmanship;
	UINT8 bMinService;
	INT8 bWisdom;
	UINT8 bResigned;
	UINT8 bActive;
	UINT16 usApproachFactor[4];
	INT8 bMainGunAttractiveness;
	INT8 bAgility;
	BOOLEAN fUseProfileInsertionInfo;
	INT16 _old_sGridNo;
	UINT8 ubQuoteActionID;
	INT8 bMechanical;
	UINT8 ubInvUndroppable;
	UINT16 usRoomRangeStart[2];
	INT8 bMercTownReputation[20];
	UINT16 usStatChangeChances[12];
	UINT16 usStatChangeSuccesses[12];
	UINT8 ubStrategicInsertionCode;
	UINT16 usRoomRangeEnd[2];
	UINT8 ubLastQuoteSaid;
	INT8 bRace;
	INT8 bNationality;
	INT8 bAppearance;
	INT8 bAppearanceCareLevel;
	INT8 bRefinement;
	INT8 bRefinementCareLevel;
	INT8 bHatedNationality;
	INT8 bHatedNationalityCareLevel;
	INT8 bRacist;
	UINT32 uiWeeklySalary;
	UINT32 uiBiWeeklySalary;
	INT8 bMedicalDeposit;
	INT8 bAttitude;
	INT8 bCharacterTrait;
	INT8 bBaseMorale;
	UINT16 sMedicalDepositAmount;
	UINT8 bLearnToLike;
	UINT8 ubApproachVal[4];
	UINT8 ubApproachMod[3][4];
	INT8 bTown;
	INT8 bTownAttachment;
	UINT16 usOptionalGearCost;
	INT8 bMercOpinion[255];
	INT8 bApproached;
	INT8 bMercStatus;
	INT8 bHatedTime[5];
	INT8 bLearnToLikeTime;
	INT8 bLearnToHateTime;
	INT8 bHatedCount[5];
	INT8 bLearnToLikeCount;
	INT8 bLearnToHateCount;
	UINT8 ubLastDateSpokenTo;
	UINT8 bLastQuoteSaidWasSpecial;
	INT8 bSectorZ;
	UINT16 usStrategicInsertionData;
	INT8 bFriendlyOrDirectDefaultResponseUsedRecently;
	INT8 bRecruitDefaultResponseUsedRecently;
	INT8 bThreatenDefaultResponseUsedRecently;
	INT8 bNPCData;
	INT32 iBalance;
	INT16 sTrueSalary;
	UINT8 ubCivilianGroup;
	UINT8 ubNeedForSleep;
	UINT32 uiMoney;
	INT8 bNPCData2;
	UINT8 ubMiscFlags3;
	UINT8 ubDaysOfMoraleHangover;
	UINT8 ubNumTimesDrugUseInLifetime;
	UINT32 uiPrecedentQuoteSaid;
	UINT32 uiProfileChecksum;
	INT16 _old_sPreCombatGridNo;
	UINT8 ubTimeTillNextHatedComplaint;
	UINT8 ubSuspiciousDeath;
	INT32 iMercMercContractLength;
	UINT32 uiTotalCostToDate;
	INT32 sGridNo;
	INT32 sPreCombatGridNo;
};
#pragma pack( pop )
static_assert( sizeof( VROldMERCPROFILESTRUCT ) == 840, "old MERCPROFILESTRUCT: size measured in the old saves" );
static_assert( offsetof( VROldMERCPROFILESTRUCT, ubFaceIndex ) == 108, "old MERCPROFILESTRUCT: offset measured in the old saves" );
static_assert( offsetof( VROldMERCPROFILESTRUCT, bEvolution ) == 232, "old MERCPROFILESTRUCT: offset measured in the old saves" );
static_assert( offsetof( VROldMERCPROFILESTRUCT, bLearnToHate ) == 235, "old MERCPROFILESTRUCT: offset measured in the old saves" );
static_assert( offsetof( VROldMERCPROFILESTRUCT, bBuddy ) == 358, "old MERCPROFILESTRUCT: offset measured in the old saves" );
static_assert( offsetof( VROldMERCPROFILESTRUCT, bHated ) == 363, "old MERCPROFILESTRUCT: offset measured in the old saves" );
static_assert( offsetof( VROldMERCPROFILESTRUCT, bLearnToLike ) == 494, "old MERCPROFILESTRUCT: offset measured in the old saves" );
static_assert( offsetof( VROldMERCPROFILESTRUCT, bMercOpinion ) == 516, "old MERCPROFILESTRUCT: offset measured in the old saves" );
static_assert( offsetof( VROldMERCPROFILESTRUCT, usStrategicInsertionData ) == 790, "old MERCPROFILESTRUCT: offset measured in the old saves" );
static_assert( offsetof( VROldMERCPROFILESTRUCT, uiProfileChecksum ) == 816, "old MERCPROFILESTRUCT: offset measured in the old saves" );

// Copies the 91 fields old and new MERCPROFILESTRUCT share. Not copied: pointers, fillers, and
//   translated: soldier slots and profile numbers (none)
//   one byte then, two now, copied as they are (none may hold a soldier slot or profile): none
//   dropped (only the old structure has them): bEvolution
//   left alone (not plain values): none
//   kept from today's data (who the character is, or copied by hand): zName, zNickname, uiAttnSound, uiCurseSound, uiDieSound, uiGoodSound, uiGruntSound, uiGrunt2Sound, uiOkSound, ubFaceIndex, PANTS, VEST, SKIN, HAIR, bSex, bArmourAttractiveness, bSexist, bLearnToHate, bVocalVolume, bDeathRate, bScientific, ubBodyType, usEyesX, usEyesY, usMouthX, usMouthY, uiEyeDelay, uiMouthDelay, uiBlinkFrequency, uiExpressionFrequency, uiBodyTypeSubFlags, sSalary, bDisability, bSkillTraits, bReputationTolerance, bBuddy, bHated, usApproachFactor, bMainGunAttractiveness, bRace, bNationality, bAppearance, bAppearanceCareLevel, bRefinement, bRefinementCareLevel, bHatedNationality, bHatedNationalityCareLevel, bRacist, uiWeeklySalary, uiBiWeeklySalary, bMedicalDeposit, bAttitude, bCharacterTrait, sMedicalDepositAmount, bLearnToLike, ubApproachVal, ubApproachMod, usOptionalGearCost, bMercOpinion, ubCivilianGroup, ubNeedForSleep
//   only today's structure has: fRegresses
inline void VRCopyOldMERCPROFILESTRUCT( const VROldMERCPROFILESTRUCT& o, MERCPROFILESTRUCT& n )
{
	n.ubMiscFlags2 = static_cast<decltype( n.ubMiscFlags2 )>( o.ubMiscFlags2 );
	n.ubMiscFlags = static_cast<decltype( n.ubMiscFlags )>( o.ubMiscFlags );
	n.bStealRate = static_cast<decltype( n.bStealRate )>( o.bStealRate );
	n.ubQuoteRecord = static_cast<decltype( n.ubQuoteRecord )>( o.ubQuoteRecord );
	n.sExpLevelGain = static_cast<decltype( n.sExpLevelGain )>( o.sExpLevelGain );
	n.sLifeGain = static_cast<decltype( n.sLifeGain )>( o.sLifeGain );
	n.sAgilityGain = static_cast<decltype( n.sAgilityGain )>( o.sAgilityGain );
	n.sDexterityGain = static_cast<decltype( n.sDexterityGain )>( o.sDexterityGain );
	n.sWisdomGain = static_cast<decltype( n.sWisdomGain )>( o.sWisdomGain );
	n.sMarksmanshipGain = static_cast<decltype( n.sMarksmanshipGain )>( o.sMarksmanshipGain );
	n.sMedicalGain = static_cast<decltype( n.sMedicalGain )>( o.sMedicalGain );
	n.sMechanicGain = static_cast<decltype( n.sMechanicGain )>( o.sMechanicGain );
	n.sExplosivesGain = static_cast<decltype( n.sExplosivesGain )>( o.sExplosivesGain );
	n.bMedical = static_cast<decltype( n.bMedical )>( o.bMedical );
	n.sSectorX = static_cast<decltype( n.sSectorX )>( o.sSectorX );
	n.sSectorY = static_cast<decltype( n.sSectorY )>( o.sSectorY );
	n.uiDayBecomesAvailable = static_cast<decltype( n.uiDayBecomesAvailable )>( o.uiDayBecomesAvailable );
	n.bStrength = static_cast<decltype( n.bStrength )>( o.bStrength );
	n.bLifeMax = static_cast<decltype( n.bLifeMax )>( o.bLifeMax );
	n.bExpLevelDelta = static_cast<decltype( n.bExpLevelDelta )>( o.bExpLevelDelta );
	n.bLifeDelta = static_cast<decltype( n.bLifeDelta )>( o.bLifeDelta );
	n.bAgilityDelta = static_cast<decltype( n.bAgilityDelta )>( o.bAgilityDelta );
	n.bDexterityDelta = static_cast<decltype( n.bDexterityDelta )>( o.bDexterityDelta );
	n.bWisdomDelta = static_cast<decltype( n.bWisdomDelta )>( o.bWisdomDelta );
	n.bMarksmanshipDelta = static_cast<decltype( n.bMarksmanshipDelta )>( o.bMarksmanshipDelta );
	n.bMedicalDelta = static_cast<decltype( n.bMedicalDelta )>( o.bMedicalDelta );
	n.bMechanicDelta = static_cast<decltype( n.bMechanicDelta )>( o.bMechanicDelta );
	n.bExplosivesDelta = static_cast<decltype( n.bExplosivesDelta )>( o.bExplosivesDelta );
	n.bStrengthDelta = static_cast<decltype( n.bStrengthDelta )>( o.bStrengthDelta );
	n.bLeadershipDelta = static_cast<decltype( n.bLeadershipDelta )>( o.bLeadershipDelta );
	n.usTotalDaysServed = static_cast<decltype( n.usTotalDaysServed )>( o.usTotalDaysServed );
	n.sLeadershipGain = static_cast<decltype( n.sLeadershipGain )>( o.sLeadershipGain );
	n.sStrengthGain = static_cast<decltype( n.sStrengthGain )>( o.sStrengthGain );
	n.bLife = static_cast<decltype( n.bLife )>( o.bLife );
	n.bDexterity = static_cast<decltype( n.bDexterity )>( o.bDexterity );
	n.bExplosive = static_cast<decltype( n.bExplosive )>( o.bExplosive );
	n.bLeadership = static_cast<decltype( n.bLeadership )>( o.bLeadership );
	n.bExpLevel = static_cast<decltype( n.bExpLevel )>( o.bExpLevel );
	n.bMarksmanship = static_cast<decltype( n.bMarksmanship )>( o.bMarksmanship );
	n.bMinService = static_cast<decltype( n.bMinService )>( o.bMinService );
	n.bWisdom = static_cast<decltype( n.bWisdom )>( o.bWisdom );
	n.bResigned = static_cast<decltype( n.bResigned )>( o.bResigned );
	n.bActive = static_cast<decltype( n.bActive )>( o.bActive );
	n.bAgility = static_cast<decltype( n.bAgility )>( o.bAgility );
	n.fUseProfileInsertionInfo = static_cast<decltype( n.fUseProfileInsertionInfo )>( o.fUseProfileInsertionInfo );
	n._old_sGridNo = static_cast<decltype( n._old_sGridNo )>( o._old_sGridNo );
	n.ubQuoteActionID = static_cast<decltype( n.ubQuoteActionID )>( o.ubQuoteActionID );
	n.bMechanical = static_cast<decltype( n.bMechanical )>( o.bMechanical );
	n.ubInvUndroppable = static_cast<decltype( n.ubInvUndroppable )>( o.ubInvUndroppable );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.usRoomRangeStart ), VR_OLD_COUNT( o.usRoomRangeStart ) ); ++i ) n.usRoomRangeStart[i] = static_cast<std::remove_reference<decltype( n.usRoomRangeStart[0] )>::type>( o.usRoomRangeStart[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.bMercTownReputation ), VR_OLD_COUNT( o.bMercTownReputation ) ); ++i ) n.bMercTownReputation[i] = static_cast<std::remove_reference<decltype( n.bMercTownReputation[0] )>::type>( o.bMercTownReputation[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.usStatChangeChances ), VR_OLD_COUNT( o.usStatChangeChances ) ); ++i ) n.usStatChangeChances[i] = static_cast<std::remove_reference<decltype( n.usStatChangeChances[0] )>::type>( o.usStatChangeChances[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.usStatChangeSuccesses ), VR_OLD_COUNT( o.usStatChangeSuccesses ) ); ++i ) n.usStatChangeSuccesses[i] = static_cast<std::remove_reference<decltype( n.usStatChangeSuccesses[0] )>::type>( o.usStatChangeSuccesses[i] );
	n.ubStrategicInsertionCode = static_cast<decltype( n.ubStrategicInsertionCode )>( o.ubStrategicInsertionCode );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.usRoomRangeEnd ), VR_OLD_COUNT( o.usRoomRangeEnd ) ); ++i ) n.usRoomRangeEnd[i] = static_cast<std::remove_reference<decltype( n.usRoomRangeEnd[0] )>::type>( o.usRoomRangeEnd[i] );
	n.ubLastQuoteSaid = static_cast<decltype( n.ubLastQuoteSaid )>( o.ubLastQuoteSaid );
	n.bBaseMorale = static_cast<decltype( n.bBaseMorale )>( o.bBaseMorale );
	n.bTown = static_cast<decltype( n.bTown )>( o.bTown );
	n.bTownAttachment = static_cast<decltype( n.bTownAttachment )>( o.bTownAttachment );
	n.bApproached = static_cast<decltype( n.bApproached )>( o.bApproached );
	n.bMercStatus = static_cast<decltype( n.bMercStatus )>( o.bMercStatus );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.bHatedTime ), VR_OLD_COUNT( o.bHatedTime ) ); ++i ) n.bHatedTime[i] = static_cast<std::remove_reference<decltype( n.bHatedTime[0] )>::type>( o.bHatedTime[i] );
	n.bLearnToLikeTime = static_cast<decltype( n.bLearnToLikeTime )>( o.bLearnToLikeTime );
	n.bLearnToHateTime = static_cast<decltype( n.bLearnToHateTime )>( o.bLearnToHateTime );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.bHatedCount ), VR_OLD_COUNT( o.bHatedCount ) ); ++i ) n.bHatedCount[i] = static_cast<std::remove_reference<decltype( n.bHatedCount[0] )>::type>( o.bHatedCount[i] );
	n.bLearnToLikeCount = static_cast<decltype( n.bLearnToLikeCount )>( o.bLearnToLikeCount );
	n.bLearnToHateCount = static_cast<decltype( n.bLearnToHateCount )>( o.bLearnToHateCount );
	n.ubLastDateSpokenTo = static_cast<decltype( n.ubLastDateSpokenTo )>( o.ubLastDateSpokenTo );
	n.bLastQuoteSaidWasSpecial = static_cast<decltype( n.bLastQuoteSaidWasSpecial )>( o.bLastQuoteSaidWasSpecial );
	n.bSectorZ = static_cast<decltype( n.bSectorZ )>( o.bSectorZ );
	n.usStrategicInsertionData = static_cast<decltype( n.usStrategicInsertionData )>( o.usStrategicInsertionData );
	n.bFriendlyOrDirectDefaultResponseUsedRecently = static_cast<decltype( n.bFriendlyOrDirectDefaultResponseUsedRecently )>( o.bFriendlyOrDirectDefaultResponseUsedRecently );
	n.bRecruitDefaultResponseUsedRecently = static_cast<decltype( n.bRecruitDefaultResponseUsedRecently )>( o.bRecruitDefaultResponseUsedRecently );
	n.bThreatenDefaultResponseUsedRecently = static_cast<decltype( n.bThreatenDefaultResponseUsedRecently )>( o.bThreatenDefaultResponseUsedRecently );
	n.bNPCData = static_cast<decltype( n.bNPCData )>( o.bNPCData );
	n.iBalance = static_cast<decltype( n.iBalance )>( o.iBalance );
	n.sTrueSalary = static_cast<decltype( n.sTrueSalary )>( o.sTrueSalary );
	n.uiMoney = static_cast<decltype( n.uiMoney )>( o.uiMoney );
	n.bNPCData2 = static_cast<decltype( n.bNPCData2 )>( o.bNPCData2 );
	n.ubMiscFlags3 = static_cast<decltype( n.ubMiscFlags3 )>( o.ubMiscFlags3 );
	n.ubDaysOfMoraleHangover = static_cast<decltype( n.ubDaysOfMoraleHangover )>( o.ubDaysOfMoraleHangover );
	n.ubNumTimesDrugUseInLifetime = static_cast<decltype( n.ubNumTimesDrugUseInLifetime )>( o.ubNumTimesDrugUseInLifetime );
	n.uiPrecedentQuoteSaid = static_cast<decltype( n.uiPrecedentQuoteSaid )>( o.uiPrecedentQuoteSaid );
	n.uiProfileChecksum = static_cast<decltype( n.uiProfileChecksum )>( o.uiProfileChecksum );
	n._old_sPreCombatGridNo = static_cast<decltype( n._old_sPreCombatGridNo )>( o._old_sPreCombatGridNo );
	n.ubTimeTillNextHatedComplaint = static_cast<decltype( n.ubTimeTillNextHatedComplaint )>( o.ubTimeTillNextHatedComplaint );
	n.ubSuspiciousDeath = static_cast<decltype( n.ubSuspiciousDeath )>( o.ubSuspiciousDeath );
	n.iMercMercContractLength = static_cast<decltype( n.iMercMercContractLength )>( o.iMercMercContractLength );
	n.uiTotalCostToDate = static_cast<decltype( n.uiTotalCostToDate )>( o.uiTotalCostToDate );
	n.sGridNo = static_cast<decltype( n.sGridNo )>( o.sGridNo );
	n.sPreCombatGridNo = static_cast<decltype( n.sPreCombatGridNo )>( o.sPreCombatGridNo );
}

// The fields above that say who the character is, for one whose only record is the save.
inline void VRCopyOldMERCPROFILESTRUCTIdentity( const VROldMERCPROFILESTRUCT& o, MERCPROFILESTRUCT& n )
{
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.zName ), VR_OLD_COUNT( o.zName ) ); ++i ) n.zName[i] = static_cast<std::remove_reference<decltype( n.zName[0] )>::type>( o.zName[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.zNickname ), VR_OLD_COUNT( o.zNickname ) ); ++i ) n.zNickname[i] = static_cast<std::remove_reference<decltype( n.zNickname[0] )>::type>( o.zNickname[i] );
	n.ubFaceIndex = static_cast<decltype( n.ubFaceIndex )>( o.ubFaceIndex );
	static_assert( sizeof( n.PANTS ) == sizeof( o.PANTS ), "PANTS changed size" ); memcpy( &n.PANTS, &o.PANTS, sizeof( n.PANTS ) );
	static_assert( sizeof( n.VEST ) == sizeof( o.VEST ), "VEST changed size" ); memcpy( &n.VEST, &o.VEST, sizeof( n.VEST ) );
	static_assert( sizeof( n.SKIN ) == sizeof( o.SKIN ), "SKIN changed size" ); memcpy( &n.SKIN, &o.SKIN, sizeof( n.SKIN ) );
	static_assert( sizeof( n.HAIR ) == sizeof( o.HAIR ), "HAIR changed size" ); memcpy( &n.HAIR, &o.HAIR, sizeof( n.HAIR ) );
	n.bSex = static_cast<decltype( n.bSex )>( o.bSex );
	n.ubBodyType = static_cast<decltype( n.ubBodyType )>( o.ubBodyType );
	n.uiBodyTypeSubFlags = static_cast<decltype( n.uiBodyTypeSubFlags )>( o.uiBodyTypeSubFlags );
	n.ubCivilianGroup = static_cast<decltype( n.ubCivilianGroup )>( o.ubCivilianGroup );
	n.usEyesX = static_cast<decltype( n.usEyesX )>( o.usEyesX );
	n.usEyesY = static_cast<decltype( n.usEyesY )>( o.usEyesY );
	n.usMouthX = static_cast<decltype( n.usMouthX )>( o.usMouthX );
	n.usMouthY = static_cast<decltype( n.usMouthY )>( o.usMouthY );
	n.uiEyeDelay = static_cast<decltype( n.uiEyeDelay )>( o.uiEyeDelay );
	n.uiMouthDelay = static_cast<decltype( n.uiMouthDelay )>( o.uiMouthDelay );
	n.uiBlinkFrequency = static_cast<decltype( n.uiBlinkFrequency )>( o.uiBlinkFrequency );
	n.uiExpressionFrequency = static_cast<decltype( n.uiExpressionFrequency )>( o.uiExpressionFrequency );
	n.uiAttnSound = static_cast<decltype( n.uiAttnSound )>( o.uiAttnSound );
	n.uiCurseSound = static_cast<decltype( n.uiCurseSound )>( o.uiCurseSound );
	n.uiDieSound = static_cast<decltype( n.uiDieSound )>( o.uiDieSound );
	n.uiGoodSound = static_cast<decltype( n.uiGoodSound )>( o.uiGoodSound );
	n.uiGruntSound = static_cast<decltype( n.uiGruntSound )>( o.uiGruntSound );
	n.uiGrunt2Sound = static_cast<decltype( n.uiGrunt2Sound )>( o.uiGrunt2Sound );
	n.uiOkSound = static_cast<decltype( n.uiOkSound )>( o.uiOkSound );
	n.bNationality = static_cast<decltype( n.bNationality )>( o.bNationality );
	n.bHatedNationality = static_cast<decltype( n.bHatedNationality )>( o.bHatedNationality );
	n.bHatedNationalityCareLevel = static_cast<decltype( n.bHatedNationalityCareLevel )>( o.bHatedNationalityCareLevel );
	n.bRace = static_cast<decltype( n.bRace )>( o.bRace );
	n.bRacist = static_cast<decltype( n.bRacist )>( o.bRacist );
	n.bSexist = static_cast<decltype( n.bSexist )>( o.bSexist );
	n.bAppearance = static_cast<decltype( n.bAppearance )>( o.bAppearance );
	n.bAppearanceCareLevel = static_cast<decltype( n.bAppearanceCareLevel )>( o.bAppearanceCareLevel );
	n.bRefinement = static_cast<decltype( n.bRefinement )>( o.bRefinement );
	n.bRefinementCareLevel = static_cast<decltype( n.bRefinementCareLevel )>( o.bRefinementCareLevel );
	n.bCharacterTrait = static_cast<decltype( n.bCharacterTrait )>( o.bCharacterTrait );
	n.bDisability = static_cast<decltype( n.bDisability )>( o.bDisability );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.bSkillTraits ), VR_OLD_COUNT( o.bSkillTraits ) ); ++i ) n.bSkillTraits[i] = static_cast<std::remove_reference<decltype( n.bSkillTraits[0] )>::type>( o.bSkillTraits[i] );
	n.bAttitude = static_cast<decltype( n.bAttitude )>( o.bAttitude );
	n.bReputationTolerance = static_cast<decltype( n.bReputationTolerance )>( o.bReputationTolerance );
	n.bDeathRate = static_cast<decltype( n.bDeathRate )>( o.bDeathRate );
	n.bArmourAttractiveness = static_cast<decltype( n.bArmourAttractiveness )>( o.bArmourAttractiveness );
	n.bMainGunAttractiveness = static_cast<decltype( n.bMainGunAttractiveness )>( o.bMainGunAttractiveness );
	n.bScientific = static_cast<decltype( n.bScientific )>( o.bScientific );
	n.bVocalVolume = static_cast<decltype( n.bVocalVolume )>( o.bVocalVolume );
	n.ubNeedForSleep = static_cast<decltype( n.ubNeedForSleep )>( o.ubNeedForSleep );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.ubApproachMod ), VR_OLD_COUNT( o.ubApproachMod ) ); ++i ) for ( size_t j = 0; j < VR_OLD_MIN( VR_OLD_COUNT( n.ubApproachMod[0] ), VR_OLD_COUNT( o.ubApproachMod[0] ) ); ++j ) n.ubApproachMod[i][j] = static_cast<std::remove_reference<decltype( n.ubApproachMod[0][0] )>::type>( o.ubApproachMod[i][j] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.ubApproachVal ), VR_OLD_COUNT( o.ubApproachVal ) ); ++i ) n.ubApproachVal[i] = static_cast<std::remove_reference<decltype( n.ubApproachVal[0] )>::type>( o.ubApproachVal[i] );
	for ( size_t i = 0; i < VR_OLD_MIN( VR_OLD_COUNT( n.usApproachFactor ), VR_OLD_COUNT( o.usApproachFactor ) ); ++i ) n.usApproachFactor[i] = static_cast<std::remove_reference<decltype( n.usApproachFactor[0] )>::type>( o.usApproachFactor[i] );
}

#endif
