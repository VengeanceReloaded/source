#ifndef VR_TEXT_H
#define VR_TEXT_H

// Text that only V:R has. 1.13's text tables (i18n/) are positional, so adding to
// them makes every merge from upstream collide; V:R's own strings live here.
// A language without a translation falls back to English.

#include "types.h"

enum VRTextId
{
	VR_TEXT_DIE_HARD_TITLE,		// start screen: title of the Die Hard setting; also the line shown when such a game starts

	VR_TEXT_COUNT
};

const CHAR16* VRText( VRTextId id );

#endif
