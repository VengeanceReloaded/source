#include "VRText.h"
#include "language.hpp"

// One row per text, one column per language, in the order of i18n::Lang.
// NULL means "not translated": English is used.
struct VRTextRow
{
	const CHAR16* en;
	const CHAR16* de;
	const CHAR16* ru;
	const CHAR16* nl;
	const CHAR16* pl;
	const CHAR16* fr;
	const CHAR16* it;
	const CHAR16* zh;
};

static const VRTextRow gVRText[ VR_TEXT_COUNT ] =
{
	// VR_TEXT_DIE_HARD_TITLE
	{ L"Die Hard Mode", NULL, NULL, NULL, L"Tryb Szklanej Pułapki", NULL, NULL, L"绝地模式" },
	// VR_TEXT_QUEST_ESCORT_CONMAN
	{ L"Escort the Conman", NULL, NULL, NULL, NULL, NULL, NULL, NULL },
	// VR_TEXT_QUEST_RETURN_BUYER_MONEY
	{ L"Return the Buyer's Money", NULL, NULL, NULL, NULL, NULL, NULL, NULL },
	// VR_TEXT_QUEST_SELL_FAKE_SAMPLE
	{ L"Sell the Fake Sample", NULL, NULL, NULL, NULL, NULL, NULL, NULL },
	// VR_TEXT_QUEST_CALM_DOWN_GORDON
	{ L"Calm Down Gordon", NULL, NULL, NULL, NULL, NULL, NULL, NULL },
};

const CHAR16* VRText( VRTextId id )
{
	if ( id < 0 || id >= VR_TEXT_COUNT )
		return( L"" );

	const VRTextRow& row = gVRText[ id ];
	const CHAR16* text = NULL;

	switch ( g_lang )
	{
		case i18n::Lang::de: text = row.de; break;
		case i18n::Lang::ru: text = row.ru; break;
		case i18n::Lang::nl: text = row.nl; break;
		case i18n::Lang::pl: text = row.pl; break;
		case i18n::Lang::fr: text = row.fr; break;
		case i18n::Lang::it: text = row.it; break;
		case i18n::Lang::zh: text = row.zh; break;
		case i18n::Lang::en: break;
	}

	return( text ? text : row.en );
}
