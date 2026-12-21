# What the port leaves out

What the 2014 build of Vengeance: Reloaded (V:R) had and this port does not. The rule: V:R follows 1.13, except for its own traits, characters and story. A feature comes back only where 1.13 has nothing in its place and it is worth the code. For what is in the port see [overview.md](overview.md).

## Planned to return

| Old V:R | Now |
|---|---|
| Maria's rescue from the brothel | Retired. She stands in Angel's shop from the start and can be hired there. A new quest is to replace the rescue |
| Kingpin's bounty on Maria and Angel | Cannot start, because the rescue set it off. Depends on her new quest |
| Map changes made by the story, in campaigns loaded from the 2014 build | Lost when a visited sector loads from today's map. Those that matter are to be made again from the state of the quests |

## Replaced by 1.13's version

| Old V:R | In its place | Why |
|---|---|---|
| Mobile militia: training, roaming, upkeep | 1.13's militia command. V:R adds limits by leadership and mercs who command by themselves | 1.13 removed mobile militia |
| Enemy paratroopers dropping on towns | 1.13's enemy helicopters | more believable |
| Poison: weapons, zombies, spoilt food, resistance | 1.13's diseases. Poison resistance became disease resistance | 1.13 removed poison |
| Weapon dirt (switched off in V:R) | 1.13's dirt | 1.13's rule |
| V:R's changes to the tactical AI | 1.13's AI, which has since taken over part of them | 1.13's rule |
| Covert operations rework: suspicion counter, automatic disguise | 1.13's covert operations | 1.13's rule |
| Stat growth slowing with height (`NEW_STAT_GAIN_MODE`) | 1.13's growth. Slow learners stay, through 1.13's modifiers and V:R's `<VRLevelGrowth>` | 1.13's rule |
| Shadows at night (`FORCE_SHADOWS_EVEN_IN_DARKNESS`) | 1.13's shadows and lighting | 1.13's rule |
| Ranger's travel, energy, weather and camouflage bonuses | 1.13's Survival trait | 1.13's trait split |
| Demolitions' grenade throwing bonuses | 1.13's Throwing trait | 1.13's trait split |
| Three times the gun wear (`BASIC_DEPRECIATE_CHANCE` 45) | 1.13's 15 | 1.13's rule |
| Only the best of scope, binoculars and head gear counts for sight | 1.13 adds them up | 1.13's rule |
| Shadow, Monk and Tex always camouflaged | 1.13's slower loss of camouflage with the trait. A profile tag can still start a merc camouflaged | no profile numbers in code |
| Drug rules on items both games have: weakening boosters, M99 overdose, hangover penalty, interrupts from Reflex, crash after a boost | 1.13's drug rules. V:R's effects stay on V:R's own drugs | shared items behave as in 1.13 |
| Radio sets needing a battery | They work without one. The item stays, without use | 1.13 dropped its own rule |
| Full bullet damage to jeeps and robots | 1.13's factors per ammunition type | 1.13's rule |
| Interrogation revealing enemy groups on the map | 1.13's intel points | same knowledge, bought |
| Six choices at the start of a game: new chance to hit, improved interrupts, backgrounds, food, inventory costs, enemies drop all | 1.13's settings files, the same for every game | 1.13 moved them |
| 24 of V:R's 30 written enemy taunts | 1.13's wording of the same lines | duplicates |

## Dropped

No return is planned.

| Old V:R | Why |
|---|---|
| Up to four extra aiming clicks for pistols and SMGs (`IMPROVED_AIM_LEVELS`) | balance; 1.13's rule |
| Corrections to the old chance-to-hit formula (`OCTH_NEW_CODE`) | balance; 1.13's formula |
| Extra smoke, flares, grenades and kits on enemies (`EXTRA_ITEMS`) | 1.13's gear tables are the place for it |
| Markers on loud noises without a hearing aid (`SHOW_NOISE_LOCATOR`) | 1.13 keeps the hearing-aid marker |
| X-ray detector as a short sweep that costs health (`SHOW_XRAY_LOCATOR`) | 1.13's detector |
| Red tracers (`RED_TRACER`) | look only |
| Level at which clothes take camouflage colours, 65 (`CHANGE_PALETTE_LEVEL`) | fixed at 50 in 1.13 |
| A map's tank coming back as a soldier in a sector once held | workaround from before tanks were an enemy type of their own |
| Burning death from flamethrowers; thermal sights counting only in their scope mode; repairs as a finance line of their own; left-aligned mine labels; wording of one background line | 1.13's stand |
| Food morale for people without a profile | 1.13 keeps it per profile |
| Skyrider's escort to the helicopter | he is hired where he is found |
| John and Mary Kulba as tourists, with their escort | that story is over; John is a M.E.R.C. merc from the start |
| Annie, Chris and Tiffany as wanted men | died in the original game's story; V:R's are Slay, Mendax, the Dentist and Morris |
| Iggy, Morris and Colonel Ayala as Kingpin's hitmen | only a side effect of the slots they sat in |
| Death of mercs away on other work | off by default; they go missing instead. `MERCS_CAN_DIE_ON_ASSIGNMENT` turns it on |

## Left out for now

Features of old V:R that never reached 1.13. None is ported; they may be looked at again.

| Subject | Features |
|---|---|
| Sight | New Vision Mode; binoculars and scopes that work only when raised; smoke cutting sight step by step |
| Interrupts | none under fire or when cowering; bonus for a raised weapon; only seen opponents interrupt |
| Weapons | any bullet can chip weak structures; changed fragments, bullet drop and overheating; tape, string and rubber band on explosives |
| Enemies | more mortars and launcher rounds with difficulty; better camouflage with progress; slower change from administrators to troops |
| Rules | capped camouflage from kits; flashbang protection from head and ear gear; canteen limits; lighter backpack costs; loyalty lost in a retreat only if the enemy was alerted |
| Interface | wider cover display; lights on burning tanks; small changes to backpacks, radios and civilians |

## Not kept from 2014 campaigns

Old campaigns load, but these are not carried over: the exact places of enemies and townspeople in the sector of the save, a fight in progress, corpses, broken walls and built things, locks and traps of doors, smoke, poison, dirt, drug effects in progress, and paratroopers on the way. Mobile militia become ordinary militia where they stand.
