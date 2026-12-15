#ifndef VR_CONVOYS_H
#define VR_CONVOYS_H

// Enemy supply convoys in V:R: 1.13's strategic transport groups (Strategic/Strategic Transport Groups.cpp, by rftr),
// switched on for V:R on 14 December 2026 (Andrzej: "Enemy supply convoys - like story, to be introduced.").
//
// What 1.13 does: when the strategic AI makes its decisions, it may send a convoy from its headquarters to an
// enemy-held town with a working mine; the convoy waits there six hours, goes home and is taken off the map, paying
// the enemy's strategic deployment money, fuel and men for the reinforcement pool. Its soldiers drop everything and
// carry supplies besides.
//
// What V:R changes here:
//
// 1. Where a convoy starts and ends. 1.13 uses the strategic AI's headquarters, the sector every enemy group comes
//    from (Mod_Settings.ini, STRATEGIC_AI_SPAWN_SECTOR_X/Y; P3 in V:R). V:R's convoys have bases of their own, a list
//    read in order, Ja2_Options.ini [Strategic Gameplay Settings] STRATEGIC_TRANSPORT_GROUPS_BASES. Andrzej, 14 December
//    2026, offered "N3, then N16" (Burton Airport while the enemy holds it, then the Airfield): "N3, then N16." The
//    test sweep of 15 December showed that no convoy can leave N16: in the travel table (MovementCosts.xml) it is
//    joined by land only to N15, O15 and O14, a pocket closed off from the rest of the map, so the strategic AI
//    finds no route and the convoys stood there. Asked where convoys should come from once the player holds Burton
//    Airport, Andrzej, 15 December 2026: "From P3". The bases are now N3, then P3 (Burton town, which is also the
//    strategic AI's headquarters; from it every mine town can be reached without crossing N3). A
//    convoy leaves from the first base the enemy holds; with none held, no convoy leaves. My choices: a convoy goes
//    home to the base it left from (each group keeps the sector it was made in, ubCreatedSectorID, saved with it), or,
//    if the enemy has lost that one meanwhile, to the first base it still holds, or, with none left, to the strategic
//    AI's headquarters. One that reaches a home the enemy no longer holds goes on to the next home, or is broken up
//    without paying anything. One that gets home is taken off the map there, its men going to the reinforcement pool
//    and its vehicles back to the deployment's stock; 1.13 did that only at the headquarters and sent a group that
//    got home anywhere else on to it as reinforcements. With the key empty, the bases are 1.13's headquarters alone.
//    The other enemy groups still come from the headquarters.
//
// 2. Two faults of 1.13, also fixed here (both mine, candidates for 1.13):
//    - 1.13 took a convoy for home when it reached a town in neither the headquarters' row nor its column
//      (`x != home x && y != home y`). A convoy reaching Doran's oil rig, I3, in P3's column, counted as home: it paid
//      the enemy and vanished there. Here a convoy is outward bound by its own flag (GROUPFLAG_TRANSPORT_ENROUTE, set
//      when it is sent and cleared when it is called home).
//    - 1.13 sent convoys from the headquarters even when the player held it (reinforcements check this, convoys did
//      not). Here they leave only from a base the enemy holds.
//
// 3. Convoys keep to their route. In 1.13 an enemy group that enters a sector looks at the four next to it, and on
//    seeing the player's squad, militia or an important undefended sector there it turns aside to attack
//    (StrategicAILookForAdjacentGroups). A convoy did the same and became a pursuit group: no convoy loot any more,
//    not counted as a convoy caught, and never home to pay (seen in the test run of 14 December 2026, a convoy turning
//    on the squad in A9 from B9). Asked whether convoys should keep to their route instead, Andrzej, 14 December
//    2026: "Keep to route". A convoy still fights wherever its road takes it into the player.

#include "types.h"

struct GROUP;

// read the bases from Ja2_Options.ini (called from VRLoadExternalOptions)
void VRLoadConvoyBases( void );

// The sector a new convoy leaves from: the first base the enemy holds; 255 when it holds none.
// Hooks: DeployTransportGroup and ForceDeployTransportGroup.
UINT8 VRConvoyDepartureSector( void );

// The sector a convoy goes home to. Hook: ReturnTransportGroup.
UINT8 VRConvoyHomeSector( GROUP* pGroup );

// TRUE while the convoy is on its way to its town; FALSE once it has been called home.
// Hook: ProcessTransportGroupReachedDestination.
BOOLEAN VRConvoyOutbound( GROUP* pGroup );

// A convoy has reached its home. If the enemy no longer holds it, the convoy is sent on to the next home or broken
// up, and TRUE is returned so that the enemy is paid nothing. Hook: ProcessTransportGroupReachedDestination.
BOOLEAN VRConvoyHomeLost( GROUP** ppGroup );

// A convoy that got home is taken off the map where it stands. Hook: ProcessTransportGroupReachedDestination, in
// place of SendGroupToPool.
void VRConvoyEnds( GROUP** ppGroup );

// TRUE for a convoy, which never turns aside to attack what it sees in a sector next to it.
// Hook: StrategicAILookForAdjacentGroups (Strategic AI.cpp).
BOOLEAN VRConvoyKeepsToRoute( GROUP* pGroup );

// The progress a convoy's loot is chosen by: the player's current progress, as in 1.13, unless the test driver has set
// one ("convoy lootprogress", not saved). Hook: UpdateTransportGroupInventory.
UINT8 VRConvoyLootProgress( void );
void VRConvoySetTestLootProgress( UINT8 ubProgress );	// 255: the player's own again

// for the test step "convoy": the bases as read
UINT8 VRConvoyBaseCount( void );
UINT8 VRConvoyBase( UINT8 ubIndex );

#endif
