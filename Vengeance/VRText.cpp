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
	// VR_TEXT_PILOT_PAID
	{ L"%s was paid $%d", NULL, NULL, NULL, L"%s otrzymał %d$", NULL, NULL, L"付给 %s $%d" },
	// VR_TEXT_PILOT_OWED
	{ L"%s is still owed $%d", NULL, NULL, NULL, L"%s jest wciąż winien %d$", NULL, NULL, L"还欠 %s $%d" },
	// VR_TEXT_HELI_NO_PILOT
	{ L"Helicopter ain't gonna fly itself. Assign pilot to Vehicle/Helicopter first.", NULL, NULL, NULL, L"Helikopter nie poleci bez pilota. Przydziel go poprzez POJAZD/HELIKOPTER.", NULL, NULL, NULL },
	// VR_TEXT_HELI_PILOT_IN_AIR
	{ L"Yeah, sure, and chopper will just float by itself. You can't reassign pilot while helicopter is in the air!", NULL, NULL, NULL,
	  L"Tak, a helikopter będzie się unosił w powietrzu sam bez niczyjej pomocy. Nie możesz zmienić przydziału pilota, gdy ten jest w powietrzu!", NULL, NULL, NULL },
	// VR_TEXT_HELI_READY
	{ L"Helicopter is ready to fly once more.", NULL, NULL, NULL, L"Helikopter jest gotów do kolejnego lotu.", NULL, NULL, L"Helicopter 已作好再次飞行的准备。" },
	// VR_TEXT_HELI_NO_PASSENGERS
	{ L"Chopper has no passengers.  If it is your intention to transport mercs in this sector, assign them to Vehicle/Helicopter first.", NULL, NULL, NULL,
	  L"Helikopter nie ma pasażerów. Jeśli chcesz przetransportować najemników, zmień ich przydział na POJAZD/HELIKOPTER.", NULL, NULL,
	  L"Helicopter 没有乘客。如果你试图运送这个分区的佣兵，首先要分配他们进入“交通工具”－>“直升飞机”。" },
	// VR_TEXT_PILOT_EXHAUSTED
	{ L"Exhausted %s passed out and lost control of the chopper! Who could expect that to happen?", NULL, NULL, NULL,
	  L"Wyczerpany %s stracił przytomność i kontrolę nad helikopterem. Któż by się spodziewał?", NULL, NULL, NULL },
	// VR_TEXT_PILOT_DRUNK
	{ L"Drunken %s lost control of the helicopter and crashed! Who could expect that to happen?", NULL, NULL, NULL,
	  L"Schlany %s stracił kontrolę nad śmigłowcem! Któż by się spodziewał?", NULL, NULL, NULL },
	// VR_TEXT_PILOT_SLEEP_IN_AIR
	{ L"Putting pilot to sleep while in the air? Not the best idea.", NULL, NULL, NULL, L"Śpioch za sterami? Nie najlepszy pomysł.", NULL, NULL, NULL },
	// VR_TEXT_ACCIDENT_ROOF
	{ L"%s was flying too low, poked the building rooftop and damaged the helicopter.", NULL, NULL, NULL, L"%s leciał za nisko i zahaczył o dach, uszkadzając helikopter.", NULL, NULL, NULL },
	// VR_TEXT_ACCIDENT_TREE
	{ L"%s scratched the helicopter on a treetop!", NULL, NULL, NULL, L"%s zahaczył o czubek drzewa!", NULL, NULL, NULL },
	// VR_TEXT_ACCIDENT_DUNE
	{ L"%s was flying too low over a dune and sand got inside the engine.", NULL, NULL, NULL, L"%s przelatywał zbyt nisko nad wydmą i piach dostał się do silnika.", NULL, NULL, NULL },
	// VR_TEXT_ACCIDENT_WATER
	{ L"%s was flying too low over water and it got inside the engine.", NULL, NULL, NULL, L"%s przelatywał zbyt nisko nad wodą i zalał silnik.", NULL, NULL, NULL },
	// VR_TEXT_ACCIDENT_PEAK
	{ L"%s wasn't paying enough attention and scratched the mountain peak, damaging the chopper.", NULL, NULL, NULL,
	  L"%s nie zachował należytej ostrożności i zahaczył o szczyt pagórka, uszkadzajac śmigłowiec.", NULL, NULL, NULL },
	// VR_TEXT_ACCIDENT_WIND
	{ L"Strong wind shear caught the helicopter, and %s nearly lost control.", NULL, NULL, NULL,
	  L"Silny podmuch wiatru porwał helikopter i %s niemal stracił kontrolę nad sterami.", NULL, NULL, NULL },
	// VR_TEXT_ACCIDENT_SAM
	{ L"%s was flying over SAM launcher and caught the end of a missile with helicopter skid!", NULL, NULL, NULL,
	  L"%s przelatywał nad wyrzutnią SAM i zahaczył płozą o czubek rakiety!", NULL, NULL, NULL },
	// VR_TEXT_HELI_TAKEN_OVER (new in this version; the Polish is new too)
	{ L"The helicopter in sector %s is yours now. Assign a pilot to Vehicle/Helicopter to fly it.", NULL, NULL, NULL,
	  L"Helikopter w sektorze %s jest teraz twój. Przydziel pilota poprzez POJAZD/HELIKOPTER, aby nim latać.", NULL, NULL, NULL },
	// VR_TEXT_PRISONERS_SAVED (new in this version; the Polish is new too)
	{ L"Prisoners saved from the firing squad: %d. Word of it spreads through the region.", NULL, NULL, NULL,
	  L"Więźniowie uratowani przed plutonem egzekucyjnym: %d. Wieść o tym rozchodzi się po okolicy.", NULL, NULL, NULL },
	// VR_TEXT_SANDBAG_NEEDS_SHOVEL (new in this version; the Polish is new too)
	{ L"%s needs a shovel in the other hand to fill sandbags.", NULL, NULL, NULL,
	  L"%s potrzebuje łopaty w drugiej ręce, żeby napełniać worki.", NULL, NULL, NULL },
	// VR_TEXT_SANDBAG_NO_EARTH
	{ L"Sandbags can only be filled on bare ground, a dirt road or low grass.", NULL, NULL, NULL,
	  L"Worki można napełniać tylko na gołej ziemi, drodze gruntowej albo niskiej trawie.", NULL, NULL, NULL },
	// VR_TEXT_SANDBAG_FILLED
	{ L"%s fills a sandbag.", NULL, NULL, NULL,
	  L"%s napełnia worek.", NULL, NULL, NULL },
	// VR_TEXT_IMP_PRICE_TITLE
	{ L"I.M.P. Price", NULL, NULL, NULL, L"Cena I.M.P.", NULL, NULL, NULL },
	// VR_TEXT_IMP_PRICE_CONSTANT
	{ L"Constant", NULL, NULL, NULL, L"Stała", NULL, NULL, NULL },
	// VR_TEXT_IMP_PRICE_INCREMENTAL
	{ L"Incremental", NULL, NULL, NULL, L"Rosnąca", NULL, NULL, NULL },

	// VR_TEXT_MILITIA_NO_REACH
	{ L"No one can reach the militia in %s: no merc there, no radio operator in range, no one at the headquarters.", NULL, NULL, NULL, L"Nikt nie ma łączności z milicją w %s: nie ma tam najemnika, w zasięgu nie ma radiooperatora, nikogo nie ma w sztabie.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_NO_REACH_ASLEEP
	{ L"No one awake can reach the militia in %s.", NULL, NULL, NULL, L"Nikt z czuwających nie ma łączności z milicją w %s.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_ORDER
	{ L"%s orders %d militia from %s to %s.", NULL, NULL, NULL, L"%s wysyła milicję (%d) z %s do %s.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_ORDER_DELAYED
	{ L"%s orders %d militia from %s to %s. They set off in %d h.", NULL, NULL, NULL, L"%s wysyła milicję (%d) z %s do %s. Wyruszą za %d godz.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_REFUSE
	{ L"Militia in %s refuse %s's order: too many enemies.", NULL, NULL, NULL, L"Milicja w %s odmawia wykonania rozkazu, który wydaje %s: zbyt wielu wrogów.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_REFUSE_AGAIN
	{ L"Militia in %s will not go against the enemy on %s's word for another %d h.", NULL, NULL, NULL, L"Milicja w %s nie pójdzie na wroga, gdy rozkazuje %s, jeszcze przez %d godz.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_TOO_MANY
	{ L"%s can send no more than %d militia with one order.", NULL, NULL, NULL, L"%s może wysłać jednym rozkazem najwyżej tylu milicjantów: %d.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_LINE_IN_PERSON
	{ L"%s (%d), in person", NULL, NULL, NULL, L"%s (%d), osobiście", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_LINE_RADIO
	{ L"%s (%d), by radio from %s", NULL, NULL, NULL, L"%s (%d), przez radio z %s", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_LINE_HQ
	{ L"%s (%d), from the headquarters", NULL, NULL, NULL, L"%s (%d), ze sztabu", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_LINE_LIMITS
	{ L"Up to %d per order, sets off in %d h", NULL, NULL, NULL, L"Najwyżej %d na rozkaz, wymarsz za %d godz.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_LINE_LIMITS_AT_ONCE
	{ L"Up to %d per order, sets off at once", NULL, NULL, NULL, L"Najwyżej %d na rozkaz, wymarsz od razu", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_LINE_WAITING
	{ L"Group %d sets off in %d h", NULL, NULL, NULL, L"Grupa %d wyrusza za %d godz.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_MENU_NONE
	{ L"Command: none", NULL, NULL, NULL, L"Dowodzenie: brak", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_MENU_DEFENSIVE
	{ L"Command: defensive", NULL, NULL, NULL, L"Dowodzenie: obronne", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_MENU_BALANCED
	{ L"Command: balanced", NULL, NULL, NULL, L"Dowodzenie: wyważone", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_MENU_AGGRESSIVE
	{ L"Command: aggressive", NULL, NULL, NULL, L"Dowodzenie: zaczepne", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_HELP_NONE
	{ L"Gives the militia no orders of their own, but still passes on yours: in person, by the squad's radio, or anywhere from the headquarters.", NULL, NULL, NULL, L"Nie wydaje milicji własnych rozkazów, ale nadal przekazuje twoje: osobiście, przez radio oddziału albo wszędzie ze sztabu.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_HELP_DEFENSIVE
	{ L"Commands the militia in reach: keeps every garrison full, sends help where the enemy is heading, attacks only at two to one and never away from held towns.", NULL, NULL, NULL, L"Dowodzi milicją w zasięgu: utrzymuje pełne garnizony, wysyła pomoc tam, dokąd zmierza wróg, atakuje tylko przy przewadze dwa do jednego i nigdy poza utrzymywanymi miastami.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_HELP_BALANCED
	{ L"Commands the militia in reach: keeps three quarters of every garrison, attacks at three to two up to one sector from held towns, pickets the main roads.", NULL, NULL, NULL, L"Dowodzi milicją w zasięgu: zostawia trzy czwarte każdego garnizonu, atakuje przy przewadze trzy do dwóch do jednego sektora od utrzymywanych miast, obsadza główne drogi.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_HELP_AGGRESSIVE
	{ L"Commands the militia in reach: keeps half of every garrison, attacks at even numbers up to three sectors from held towns, pickets widely.", NULL, NULL, NULL, L"Dowodzi milicją w zasięgu: zostawia połowę każdego garnizonu, atakuje przy równych siłach do trzech sektorów od utrzymywanych miast, szeroko rozstawia posterunki.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_NOW_COMMANDS
	{ L"%s now commands the militia.", NULL, NULL, NULL, L"%s dowodzi teraz milicją.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_NO_LONGER_COMMANDS
	{ L"%s no longer commands the militia.", NULL, NULL, NULL, L"%s nie dowodzi już milicją.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_CMD_GARRISON
	{ L"%s sends %d militia from %s to %s to strengthen the garrison.", NULL, NULL, NULL, L"%s wysyła milicję (%d) z %s do %s, by wzmocnić garnizon.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_CMD_REINFORCE
	{ L"%s sends %d militia from %s to %s: the enemy is heading there.", NULL, NULL, NULL, L"%s wysyła milicję (%d) z %s do %s: zmierza tam wróg.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_CMD_ATTACK
	{ L"%s sends %d militia from %s to attack the enemy in %s.", NULL, NULL, NULL, L"%s wysyła milicję (%d) z %s do ataku na wroga w %s.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_CMD_PATROL
	{ L"%s sends %d militia from %s to keep watch in %s.", NULL, NULL, NULL, L"%s wysyła milicję (%d) z %s na posterunek w %s.", NULL, NULL, NULL },
	// VR_TEXT_MILITIA_CMD_SET_OFF
	{ L"They set off in %d h.", NULL, NULL, NULL, L"Wyruszą za %d godz.", NULL, NULL, NULL },
	// VR_TEXT_MISSING_IN_ACTION (old V:R had "Missed In Action"; Andrzej, 13 December 2026: "Yes, change both")
	{ L"Missing in Action", NULL, NULL, NULL, L"Zaginiony w akcji", NULL, NULL, NULL },
	// VR_TEXT_MISSING_IN_ACTION_SHORT
	{ L"MIA", NULL, NULL, NULL, L"Zaginiony", NULL, NULL, NULL },
	// VR_TEXT_ASSIST_PROMPT (old V:R's English, Andrzej, 13 December 2026: "Keep 'assist' for now."; the Polish is new)
	{ L"Agree to assist %s?", NULL, NULL, NULL, L"Zgodzić się pomóc %s?", NULL, NULL, NULL },
	// VR_TEXT_MAP_BUTTON_MINES (old V:R's English, 3191e7d; the Polish is new, after 1.13's "Pokaż kopalnie (|M)")
	{ L"Show |Mines & Oil Rigs", NULL, NULL, NULL, L"Pokaż kopalnie i szyby naftowe (|M)", NULL, NULL, NULL },
	// VR_TEXT_VEHICLE_LIST_FULL
	{ L"A vehicle could not be created: %d vehicles exist already, the most the game holds at once.", NULL, NULL, NULL,
	  L"Nie można utworzyć pojazdu: istnieje już %d pojazdów, a gra nie obsługuje więcej naraz.", NULL, NULL, NULL },
	// VR_TEXT_VEHICLE_NO_TRAVEL_GROUP
	{ L"A vehicle could not be created: all %d travel group numbers are in use.", NULL, NULL, NULL,
	  L"Nie można utworzyć pojazdu: wszystkie numery grup podróżnych (%d) są zajęte.", NULL, NULL, NULL },
	// VR_TEXT_VEHICLE_NO_SQUAD
	{ L"Nobody can get into this vehicle: it needs a squad of its own and all %d squads are in use.", NULL, NULL, NULL,
	  L"Nikt nie może wsiąść do tego pojazdu: potrzebuje on własnego oddziału, a wszystkie oddziały (%d) są zajęte.", NULL, NULL, NULL },
	// VR_TEXT_BUBBA_OFFER
	{ L"%s stands down and offers to work for you, for %s a day. What do you do?", NULL, NULL, NULL,
	  L"%s ustępuje i proponuje, że będzie dla ciebie pracował za %s dziennie. Co robisz?", NULL, NULL, NULL },
	// VR_TEXT_BUBBA_HIRE
	{ L"Hire him", NULL, NULL, NULL, L"Zatrudnij go", NULL, NULL, NULL },
	// VR_TEXT_BUBBA_LET_GO
	{ L"Let him go", NULL, NULL, NULL, L"Puść go wolno", NULL, NULL, NULL },
	// VR_TEXT_BUBBA_FIGHT
	{ L"Fight him", NULL, NULL, NULL, L"Walcz z nim", NULL, NULL, NULL },
	// VR_TEXT_BUBBA_NOT_NOW
	{ L"Not now", NULL, NULL, NULL, L"Nie teraz", NULL, NULL, NULL },
	// VR_TEXT_ENEMY_HELI_CAPTURED
	{ L"Enemy helicopter captured in %s!", NULL, NULL, NULL, L"Wrogi śmigłowiec przejęty w %s!", NULL, NULL, NULL },
	// VR_TEXT_MINE_WORKERS
	{ L"%d/%d workers", NULL, NULL, NULL, L"%d/%d robotników", NULL, NULL, NULL },
	// VR_TEXT_LOYALTY_LIMIT
	{ L"Loyalty Limit", NULL, NULL, NULL, L"Limit lojalności", NULL, NULL, NULL },
	// VR_TEXT_LOYALTY_AT_LIMIT_EARLY
	{ L"%s: loyalty has reached its limit of %d percent. People here will not trust the government further until it brings them supplies. Someone in Omerta may know how.",
	  NULL, NULL, NULL,
	  L"%s: lojalność osiągnęła limit %d procent. Ludzie nie zaufają rządowi bardziej, dopóki ten nie dostarczy im zaopatrzenia. Ktoś w Omercie może wiedzieć, jak to zrobić.", NULL, NULL, NULL },
	// VR_TEXT_LOYALTY_AT_LIMIT
	{ L"%s: loyalty has reached its limit of %d percent. A Supply Line raises it (War Office, regional page).",
	  NULL, NULL, NULL,
	  L"%s: lojalność osiągnęła limit %d procent. Podnosi go Supply Line (War Office, strona regionalna).", NULL, NULL, NULL },
	// VR_TEXT_UNJAM
	{ L"Unjam", NULL, NULL, NULL, L"Odblokuj", NULL, NULL, NULL },
	// VR_TEXT_UNJAM_AP
	{ L"Unjam (%d AP)", NULL, NULL, NULL, L"Odblokuj (%d PA)", NULL, NULL, NULL },

	// VR_TEXT_SAVE_OLD_VR_NOT_YET (new in this version; the Polish is new too)
	{ L"This campaign was saved by the old Vengeance: Reloaded. This version cannot load it yet: loading old campaigns is still being built.", NULL, NULL, NULL,
	  L"Ta kampania została zapisana w starej wersji Vengeance: Reloaded. Ta wersja nie potrafi jej jeszcze wczytać: wczytywanie starych kampanii jest dopiero budowane.", NULL, NULL, NULL },
	// VR_TEXT_SAVE_OLD_VR_UNREADABLE
	{ L"This campaign was saved by the old Vengeance: Reloaded, but part of it cannot be read. The file is left as it is.", NULL, NULL, NULL,
	  L"Ta kampania została zapisana w starej wersji Vengeance: Reloaded, ale części zapisu nie da się odczytać. Plik pozostaje nietknięty.", NULL, NULL, NULL },
	// VR_TEXT_SAVE_PLAIN_113
	{ L"This game was not saved by Vengeance: Reloaded (it may come from plain 1.13). It cannot be loaded here.", NULL, NULL, NULL,
	  L"Ta gra nie została zapisana w Vengeance: Reloaded (być może pochodzi z czystego 1.13). Nie można jej tu wczytać.", NULL, NULL, NULL },
	// VR_TEXT_SAVE_PORT_VERSION
	{ L"This game was saved by an unreleased test build of Vengeance: Reloaded. It cannot be loaded here.", NULL, NULL, NULL,
	  L"Ta gra została zapisana w niewydanej wersji testowej Vengeance: Reloaded. Nie można jej tu wczytać.", NULL, NULL, NULL },
	// VR_TEXT_SAVE_NEWER
	{ L"This game was saved by a newer version of Vengeance: Reloaded. Update the game to load it.", NULL, NULL, NULL,
	  L"Ta gra została zapisana w nowszej wersji Vengeance: Reloaded. Zaktualizuj grę, aby ją wczytać.", NULL, NULL, NULL },

	// VR_TEXT_OLD_SETTINGS_DIFFER (new in this version; the Polish is new too)
	{ L"This campaign was begun in the old Vengeance: Reloaded with %s. These settings are now made in the settings file, for every game, and that is what counts here too.", NULL, NULL, NULL,
	  L"Ta kampania zaczęła się w starej wersji Vengeance: Reloaded z ustawieniami: %s. Te ustawienia są teraz w pliku ustawień, wspólne dla wszystkich gier, i to one tu obowiązują.", NULL, NULL, NULL },
	// VR_TEXT_SETTING_NCTH
	{ L"the new chance-to-hit system", NULL, NULL, NULL, L"nowy system szansy trafienia", NULL, NULL, NULL },
	// VR_TEXT_SETTING_INTERRUPTS
	{ L"the improved interrupt system", NULL, NULL, NULL, L"ulepszony system przerwań", NULL, NULL, NULL },
	// VR_TEXT_SETTING_BACKGROUNDS
	{ L"backgrounds", NULL, NULL, NULL, L"pochodzenie postaci", NULL, NULL, NULL },
	// VR_TEXT_SETTING_FOOD
	{ L"food and water", NULL, NULL, NULL, L"jedzenie i woda", NULL, NULL, NULL },
	// VR_TEXT_SETTING_INVENTORY_AP
	{ L"action points for handling the inventory", NULL, NULL, NULL, L"punkty akcji za ekwipunek", NULL, NULL, NULL },
	// VR_TEXT_SETTING_ENEMIES_DROP_ALL
	{ L"enemies dropping all their items", NULL, NULL, NULL, L"wrogowie upuszczający cały ekwipunek", NULL, NULL, NULL },
	// VR_TEXT_SETTING_ON
	{ L"on", NULL, NULL, NULL, L"włączone", NULL, NULL, NULL },
	// VR_TEXT_SETTING_OFF
	{ L"off", NULL, NULL, NULL, L"wyłączone", NULL, NULL, NULL },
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
