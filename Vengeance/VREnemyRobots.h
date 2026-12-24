#ifndef VR_ENEMY_ROBOTS_H
#define VR_ENEMY_ROBOTS_H

// The queen's robots (1.13's Strategic/ASD.cpp) come only in a campaign started as sci-fi.

#include "types.h"

BOOLEAN	VREnemyRobotsAllowed( void );
// realistic: robots she still has in stock, ordered or unlocked (a save from before the rule) are dropped
void	VREnemyRobotsDropStock( void );

#endif
