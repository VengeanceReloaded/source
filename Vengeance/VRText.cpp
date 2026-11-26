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
	// VR_TEXT_DIE_HARD_WARNING
	{ L"You have chosen DIE HARD mode. With this setting AIM and MERC no longer offer their services - forcing you to rely on yourself and whomever you'll manage to recruit in Arulco. Needless to say, this setting will heavily affect the difficulty of the game. Are you sure you want to play in DIE HARD mode?",
	  NULL, NULL, NULL,
	  L"Wybrałeś tryb SZKLANEJ PUŁAPKI. Z tą opcją AIM i MERC nie będą oferować swoich usług - zmuszony będziesz polegać na sobie i kimkolwiek kogo zdołasz zrekrutować na miejscu. Opcja ta znacząco podnosi poziom trudności. Czy na pewno chcesz grać w trybie SZKLANEJ PUŁAPKI?",
	  NULL, NULL,
	  L"你选择了“绝地模式”。在这个设置下，AIM 和 MERC 将不再提供服务——这迫使你依靠自己以及你在阿鲁尔科招募到的任何人。无需多言，这个设置将大大增加游戏的难度。你确定要在“绝地模式”中游玩吗？" },
	// VR_TEXT_QUEST_ESCORT_CONMAN
	{ L"Escort the Conman", NULL, NULL, NULL, NULL, NULL, NULL, NULL },
	// VR_TEXT_QUEST_RETURN_BUYER_MONEY
	{ L"Return the Buyer's Money", NULL, NULL, NULL, NULL, NULL, NULL, NULL },
	// VR_TEXT_QUEST_SELL_FAKE_SAMPLE
	{ L"Sell the Fake Sample", NULL, NULL, NULL, NULL, NULL, NULL, NULL },
	// VR_TEXT_QUEST_CALM_DOWN_GORDON
	{ L"Calm Down Gordon", NULL, NULL, NULL, NULL, NULL, NULL, NULL },
	// VR_TEXT_QUEST_HANKS_NEIGHBOURS
	{ L"Hank's Neighbours", NULL, NULL, NULL, NULL, NULL, NULL, NULL },
	// VR_TEXT_QUEST_RUNAWAY_BOY (1.13's quest 5 is "Runaway Joey")
	{ L"Runaway Pacos", NULL, NULL, NULL, NULL, NULL, NULL, NULL },
	// VR_TEXT_QUEST_FREE_CHILDREN (1.13's quest 20 is "Doreen")
	{ L"Cockeye", NULL, NULL, NULL, NULL, NULL, NULL, NULL },
	// VR_TEXT_SPARE_MENDAX
	{ L"Spare Mendax?", NULL, NULL, NULL, L"Oszczędzić Mendaksa?", NULL, NULL, NULL },
	// VR_TEXT_FOREMAN
	{ L"Foreman", NULL, NULL, NULL, NULL, NULL, NULL, L"领班" },
	// VR_TEXT_MINING_FOREMAN
	{ L"Mining Foreman", NULL, NULL, NULL, NULL, NULL, NULL, L"矿长" },
	// VR_TEXT_DRILLING_FOREMAN
	{ L"Drilling Foreman", NULL, NULL, NULL, NULL, NULL, NULL, L"钻井领班" },
	// VR_TEXT_ALREADY_HAS_FOREMAN
	{ L"%s already has a foreman.", NULL, NULL, NULL, NULL, NULL, NULL, L"%s已经有一个领班。" },
	// VR_TEXT_BACKGROUND_MINE_INCOME
	{ L" %s%d%% to mine income when assigned as mining foreman\n", NULL, NULL, NULL, NULL, NULL, NULL, L" %s%d%%分配给采矿领班时对我的收入\n" },
	// VR_TEXT_BACKGROUND_OIL_RIG_INCOME
	{ L" %s%d%% to oil rig income when assigned as drilling foreman\n", NULL, NULL, NULL, NULL, NULL, NULL, L" %s%d%%分配给钻井领班时对石油钻塔收入的增加\n" },
	// VR_TEXT_TRAIT_DRIVER_SPEED
	{ L"+%d%s group traveling speed between sectors if traveling in vehicle (except helicopter)\n", NULL, NULL, NULL, NULL, NULL, NULL, L"如果乘坐车辆（不包括直升机），则在区域之间的团队移动速度增加 %+d%s\n" },
	// VR_TEXT_TRAIT_DRIVER_FUEL
	{ L"-%d%s fuel consumption when traveling in vehicle (except helicopter)\n", NULL, NULL, NULL, NULL, NULL, NULL, L"乘坐车辆（不包括直升机）时，燃料消耗减少 %+d%s\n" },
	// VR_TEXT_TRAIT_PILOT_FLYBOY
	{ L"Can pilot aircraft\n", NULL, NULL, NULL, NULL, NULL, NULL, L"可以驾驶飞机\n" },
	// VR_TEXT_TRAIT_PILOT_ACE
	{ L"Can pilot aircraft like a pro\n", NULL, NULL, NULL, NULL, NULL, NULL, L"能像专业飞行员一样驾驶飞机\n" },
	// VR_TEXT_TRAIT_PILOT_SAM
	{ L"+%d%s chance to dodge incoming enemy AA missile\n", NULL, NULL, NULL, NULL, NULL, NULL, L"+%d%s几率躲避敌方来袭的AA导弹\n" },
	// VR_TEXT_TRAIT_PILOT_ACCIDENT
	{ L"+%d%s chance of accidently damaging piloted aircraft\n", NULL, NULL, NULL, NULL, NULL, NULL, L"+%d%s几率意外损坏载人飞机\n" },
	// VR_TEXT_TRAIT_PILOT_NOTICE
	{ L"+%d%s chance to notice enemies while flying over the sector\n", NULL, NULL, NULL, NULL, NULL, NULL, L"+%d%s几率在飞越区域时发现敌人\n" },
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
