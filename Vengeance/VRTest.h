#ifndef VR_TEST_H
#define VR_TEST_H

// Test driver: the game plays a script by itself. Start with -VRTEST:<script file> (path relative to
// the game folder); without it the driver does nothing. Log: <script>.log beside the script.
//
// One step per line; empty lines and lines starting with # are skipped. Steps that look at something
// write what they find to the log. [forced]: set for the test, not the game's own doing. "FAULT" in
// the log: the step did not work. <label> only marks the log entry.
//
// wait <state> [timeout <seconds>]         wait for a state; running out of time fails the test
// try <state> [timeout <seconds>]          the same, but running out of time is no failure
// until <state> key <key> [every <ms>] [timeout <seconds>]
//                                          press the key again and again until then
// if <state> key <key>                     press the key only if in that state now
// key <key>                                press and release a key
// sleep <ms>                               let the game run that long
// report <label>                           general facts about the game
// shot <label>                             logs "SHOT <label>" and pauses, for an outside script to take a picture
// profiles <label>                         every soldier in the sector who has a profile
// civs <label>                             civilian groups in the sector: alive, hostile, side
// civhostile <group> / civfriendly <group> turn a civilian group hostile or neutral
// civmove <group> <tile>                   put a civilian group near a tile
// vehicles <label>                         every vehicle: sector, seats, driving, travel minutes, fuel
// board <profile> <vehicle>|heli           get into a vehicle (number from "vehicles") or the helicopter
// heli <label>                             the helicopter: place, may it fly, who is aboard, pilot's pay
// helisetup                                start the helicopter service in the first merc's sector
// files <label>                            the laptop's files and their pictures
// helihome <label>                         the helicopter's first sector, who holds it, is it the player's
// sectorowner <column> <row> player|enemy|flag
//                                          a sector changes hands; "flag": only counts as the player's
// sectorowner helihome player|enemy|flag   the same for the helicopter's first sector
//                                          "player" is refused while enemies are there
// heliair <0|1>                            [forced] the helicopter counts as on the ground / in the air
// helienter <column> <row> <times>         the helicopter flies into a sector that many times
// helibill <sum>                           a flight that cost this much is paid for
// pilotline <quote>                        ask for a helicopter line; logs whether anyone spoke it
// pilotrules <profile>                     what a merc may not do while he flies
// teamtalk <profile>                       V:R's answer to talking to a team member (Skyrider)
// spoken                                   the last 32 lines begun, as profile/line/how shown
// teamlines                                lines team members began to speak from their NPC-style sets
// unboard <profile>                        get out of the vehicle
// asleep <profile> <0|1>                   wake a merc, or put him to sleep
// trait <profile> <trait> <level>          [forced] a new-system trait, level 0 to 2; Driver 24, Pilot 25
// mines <label>                            every mine: owner, head miner, manager rule, income
// bosslists <label>                        V:R's two lists of bosses: alive, home, hitman, disguise, gear
// bossdied <profile>                       a boss of those lists died: the others of his list get tougher
// panels <profile>                         the extended panels: layout, how many fit, every row
// phosphorus <item> [mark|unmark]          does the item burn through armour; "mark" tags it for this run
// blastat <profile> <item>                 the item goes off on the character's tile
// clearenemies                             [forced] the loaded sector's garrison is gone
// takemine                                 the loaded sector and its mine become the player's
// background <profile> [<background>]      background, its worth at mine and oil rig; a number sets it
// backgrounduse <profile> [<other profile>]  what 1.13 makes of it; two mercs: mutual opinion
// staff <profile> <facility type>          take a facility's staff job (manager at a mine or oil rig)
// voices <label>                           voices of the sector's generated people, and their recordings
// taunt militia place                      eight militia of each rank join the squad's sector
// taunt army|militia|<group> killexplosion the shout for a kill by explosion, then by gunfire
// taunt army|militia|<group> [woman|friendly|personalities|written]
//                                          the nearest one shouts "alert"; logs whether the recording played
//   woman                                  the man counts as a woman for this step
//   friendly                               no shout: at whom a friendly member may shout
//   personalities                          no shout: attitude, personality, voice, written lines of each
//   written                                one soldier per new voice says his first recorded written line
// intoroom <profile> <group>               put a merc in a room in sight of a group's member
// covert <profile>                         [forced] disguised as a civilian
// doormess <profile>                       who minds the merc forcing a lock where he stands
// blowwall <item>                          the explosive goes off on a room's wall, far from everyone
// npcquests <profile>                      quest conditions of the NPC script, and whether each holds
// quest <number> start|end                 start or end a quest
// questtext <number>                       a quest's name, state and texts
// questmap <label>                         the strategic map's intel and quest markers (key q)
// dealers                                  every arms dealer's shopkeeper profile
// escort <profile>                         take a character along as an escort
// kill <profile>                           deal a deadly wound
// address <profile> <merc>                 the merc talks to a character, as by a click (within eight tiles)
// recruit <profile>                        a character in the sector joins as if hired in conversation
// sightings <label>                        the civilians' sighting lists: members and whom they know
// attack <profile>                         what follows when a merc attacks a character; no shot is fired
// morning                                  the early-morning events once
// victory <column> <row>                   a won fight in a surface sector, for its characters (F10: 10 6)
// dealervalue <dealer> <item>              what a shop pays for an item; 0: will not buy
// shop <profile>                           has the dealer closed his shop
// profiledead <profile>                    a character outside the sector is dead (profile only)
// givemoney <profile> <sum>                a merc hands over money; plays the script record that answers
// converse <profile> <approach> [<merc>]   1 friendly, 2 direct, 3 threaten, 4 recruit
// handover <profile> <sum>                 the first merc gives money by hand; the script needs a record for it
// patient <profile> <life>                 the first merc next to a character, whose life is set
// townloyalty <profile> [<percent>]        loyalty of the profile's town; a number sets it first
// place <profile> <column> <row> <tile>    before the sector is entered: the character stands there
// talkfacts <character> <talker>           facts 510 to 515 as if the talker had just started talking to him
// talknear <who> <talker>                  does he count as "talking or near" (facts 510 and 515)
// buddy <profile> <place> <buddy>          [forced] a place (0 to 4) in his buddies
// historytext <code>                       the history page's text for a code
// merge <item> <item>                      the first merc merges two items
// teamturn <team>                          V:R's (not 1.13's) start-of-turn rules: 0 player, 1 army
// drink <profile>                          drink a bottle of alcohol
// consume <profile> <item> [asks]          take a drug or drink; "asks": he may refuse, logs morale too
// drugstate <profile>                      disabilities from drugs, 1.13's running and waiting effects
// druglater <profile> effect|disability <which> <delay> <turns> <size>
//                                          queue a DRUG_EFFECT (0 AP, 1 BP, 2 morale, 3 HP, ...) or a disability (size 0)
// drugdata <drug>                          what Drugs.xml gives a drug, with the delays
// hand <profile> <item> [<attached item> ...]  new item in hand, attachments in order
//                                          (a gun: its grenade launcher, then the grenade)
// photo <profile> <tile>                   photograph a tile with the camera in hand
// sandbag <profile> <0|1> <pile>           gets empty sandbags (1: and a shovel), uses them on the tile east
// commontiles <profile> [keep]             sandbags and wire: find, build, take down; "keep": leave standing
// samterminal                              SAM control terminals: sector, tileset, tile type, condition
// samterminal look                         the view goes to the loaded sector's terminal
// samterminal blast <item>                 the explosive goes off on the terminal
// samterminal damage <points>             blast damage to the terminal's tile, without the blast's roll
// samterminal repair                       condition 100, then the game's own repair step
// samterminal hack <skill>                 what a click on each tile offers, then the end of a hack
// snitch table                             which report variants have text (T) and recording (R), per voice set
// snitch pick <voice> <line> <times>       pick a variant that many times, count each
// snitch say <merc> <voice> <line> <target> [<target2>]
//                                          gives that report; from then on every report logs its timing
// sandbags <profile> [<label>]             in hand, bags on him and at his feet, action points, shovel setting
// militia <what> ...                       militia command (VRMilitiaCommand.h):
//   report <column> <row> [<label>]        militia, enemies, who is in control, militia groups
//   add <column> <row> <green> <regular> <elite>  militia join the sector
//   enemies <column> <row> <count>         [forced] the garrison is this many troops, shown on the map
//   order <column> <row> <column> <row> <count>  send militia from the first sector to the second
//   lead <profile> <leadership>            [forced] leadership
//   radio <profile>                        gets a radio set; also needs trait <profile> 21 1
//   hq <profile> <0|1>                     [forced] leaves / has the headquarters job
//   roll <0..99|-1>                        refusals use this roll; -1: dice again
//   numbers <leadership> <enemies> <militia>  what the three rules give
//   stance <profile> [<0..3>]              command: 0 none, 1 defensive, 2 balanced, 3 aggressive
//   look <profile>                         the commander looks at the map now and gives orders
//   view <column> <row> [<label>]          what a commander sees of the sector
//   hold <column> <row> <0|1>              [forced] the sector is the enemy's / ours, on paper only
//   error <-100..100|off>                  commanders misjudge enemies by this per cent; off: dice again
//   commanders                             who commands, how, next look, groups on the move
//   march <column> <row> <column> <row> <count>  [forced] an enemy group sets off to the next sector
// vehiclelist <what> ...                   the vehicle list and its limits (VRVehicleList.h):
//   state <label>                          limits, every vehicle; do list and table agree ("ok" or "FAULT")
//   spawn <profile> ...                    put vehicles on the map near the first merc
//   take <merc profile>                    he makes every vehicle on the map the player's, up to the limit
//   fill                                   add vehicles until the list refuses, then remove them
// missing <what> ...                       A.I.M. and M.E.R.C. mercs missing in action (VRMissing.h):
//   report [<label>]                       settings, the count toward the cap, every merc not available
//   elsewhere <count>                      the first available A.I.M. mercs work elsewhere for 5 days
//   set <profile> ok|elsewhere|alive|dead|forever  alive, dead, forever: missing
//   chances <base> <alive> <found> <dies> <forever> <dead found> <dead forever>
//                                          until the game next saves (saving reads Ja2_Options.ini again), its order; base out of 1000, others per cent
//   on 0|1                                 MERCS_CAN_GET_MIA_ON_ASSIGNMENT until the game next saves
//   die 0|1                                1.13's MERCS_CAN_DIE_ON_ASSIGNMENT until the game next saves
//   cap <count>                            how many count as dead or missing so far
//   days <n>                               the mercs' daily update n times
//   mail                                   every missing-in-action email in the inbox
//   aim [<label>]                          A.I.M.'s member list: each member's row, what his page shows
//   lost [<label>]                         the same for the lost mercs only (VRLostMercOnAim), with the biography
//   member <profile>                       the same for one member of the list
//   site open                              the laptop goes to A.I.M.'s site (the laptop must be open)
//   site sort <0-12> up|down               on the sorting page: press a sort box (0 price, 1 experience, 12 name) and ascending or descending
//   site state [<label>]                   laptop page, still loading, members, sort, and the member list in its present order
// bubba <what> ...                         Bubba, the jailer of Tixa (VRBubba.h):
//   report [<label>]                       facts, profile, bonuses, M.E.R.C. entry, soldier, town loyalties
//   answer <n>                             answer his offer: 1 hire, 2 let go, 3 fight, 4 not now, 99 ESC
//   speck                                  Speck's lines about him at the next opening of the site (each once)
// ported <what> ...                        ported features (VRPortedTest.h):
//   keepson <profile>                      what the profile keeps on (VRKeepsOn.h)
//   keepson <profile> put <slot> <item>    create the item in his slot
//   keepson <profile> <slot> <item>        does he refuse to take it off (item 0) or swap it for that item
//   profilestats <profile>                 eleven stats as stat/change on the team/subpoints, and salaries
//   grow <profile> <points> <subpoints> [<salary>]  [forced] every stat grown that much on the team
//   soldierstats <profile>                 the soldier's stats
//   itemdesc <width> <lines> [gun|other]   items whose description needs more lines than that
//   deathmail <profile>                    A.I.M.'s email about a death on another job ("missing mail" shows it)
//   startcamo <profile>                    starting paint and paint now: jungle urban desert snow
//   lastshot <item>                        the gun's last-round sound files, and whether each is there
//   fortsounds                             numbers of the four fortification sounds; -1: not in the table
// sweep <what> ...                         assorted checks (VRSweepTest.h):
//   music [<label>] [lists]                mode, is a song playing; "lists": every list's songs
//   impcode <text>                         type a code on the I.M.P. home page
//   impcap <count>                         for this run: cap on I.M.P. characters, 0 none
//   impmake <nickname>                     make and hire an I.M.P. character with the starting values
//   hire <profile>|first|first254 [<days>] hire from A.I.M. with kit; "first254": the first above 254
//   inv <profile>                          what he carries
//   kit <profile> [<kit 1 to 5>]           starting kits by slot, name, price; "ZERO": condition 0%
//   wear <profile> <item>...|none          replace what is worn; "none": empty these slots and both hands
//   worn <profile>                         what he wears: condition, wear, action points, stealth
//   drawn <profile>                        his figure's picture layers; "-" none, "NOT LOADED" file failed
//   giveitem <profile> <item>              the merc carrying the item gives it to the character
//   quest <number>                         a quest's state
//   exists <file>...                       does the game find each file
//   facefile <file>...                     does the face code find it as .sti or .jpc.7z
//   noroom                                 ask whether a tile is in a room with no map loaded
//   options                                V:R's settings as read
//   texts                                  the wedding prompt and the mines button
//   merc <profile>                         the M.E.R.C. entry and the bill
//   dismiss <profile>                      the merc leaves the team as if fired
//   approach <profile>                     the profile's talk values
//   create <item>                          the item as created, with attachments
//   systems                                the inventory and attachment systems
//   tohit <item>...                        each gun's to-hit bonus, own and from parts
//   stock <dealer profile> <item>...       how many the shop may hold, and holds
//   bobbyray <item>...                     the same for Bobby Ray's new and used lists
//   build <profile> <item>                 build it (StructureConstruct.xml) on a free tile to the east
//   paint <profile> <jungle> <urban> <desert> <snow>  set the face paint and remake the face
//   misstiles                              the animated tiles of a missed bullet and a breaking window
//   window                                 a bullet hits the intact window nearest the first merc
//   seats <vehicle profile>                seats as in Vehicles.xml, and who sits where
//   seatboard <profile> <vehicle profile> <seat>  get into that seat
//   seat <profile> <seat> [combat]         change seat; "combat": as if in combat
//   faceoff around|into                    [forced] two civilians face to face; TileIsClear past / onto the other
//   faceoff report                         where the two are now
//   unjam <what> <profile> ...             unjamming by hand, the gun in the main hand (VRUnjam.h):
//     load / jam [<condition>] / unchamber full and chambered / jammed / no chambered round
//     select                               select the merc, for "key u"
//     try [<times>]                        the u key's action, again while still jammed
//     menu [choose]                        the item description box's entry; "choose": choose it
//     state [<label>]                      gun, cost, the merc's points and skills
// overview on|off                          the sector overview (Insert); free address space, from before the step
// arrival [<label>]                        kind of drop, every merc's animation, used parachutes (VRArrival.h)
// intel [<label>]                          intel pool, photo facts, R.I.S. offers by number, hideouts (VRIntel.h)
// upload <photo fact>                      upload a taken photo, as on the R.I.S. page
// buyintel <offer>|all                     buy offers that "intel" lists
// ris <what> [<number>]                    the intel screens through their own buttons (VRIntel.h):
//   mail                                   laptop: the e-mail button
//   email                                  e-mail page: open The Agency's "Intelligence"
//   page buy|sell|about                    laptop: the R.I.S. site by bookmark (needs one) or its top links
//   press previous|next|upload             photo page: the buttons beside the photo
//   offer <place>                          first page: the offer at that place of the list, from 0
//   region [detailed]                      first page: buy the map region chosen in the list
//   restock                                tactical: the shops' daily update; one run orders, the next delivers
//   dealer <dealer>                        tactical: open the shop of a trader without a profile
//   wares                                  shop: everything he has out, numbered
//   take <number>                          shop, first page: click that ware
//   pay                                    shop: the transaction button
// enemyheli <column> <row>                 [forced] a known enemy helicopter over a sector
// enemyhelis                               the enemy's helicopters: sector, hit points, flags
// armyhelis <what> ...                     the enemy's helicopters (VREnemyHeliTest.h); "heli" is the player's:
//   report                                 unlocked, orders, money, fuel, base, every helicopter
//   unlock                                 [forced] as if progress had reached the minimum
//   base <count>                           [forced] only these (0 to 2) exist, at Burton Airport; no mini events
//   deliver                                [forced] a bought one comes to the base in use
//   set <n> <hit points> <fuel> <0|1>      [forced] its state; 1: the player knows of it
//   raid <n> <column> <row>                [forced] sent there with troops
//   run <minutes>                          the clock in 5-minute steps, logging changes; stops when enemies
//                                          arrive, at the pre-battle panel, or after three days
//   sam <n>                                SAM sites and mercs' missiles fire at it
//   look <n> / blast <n> <item>            view to its parking tile / [forced] explosive goes off there
//   pilot                                  [forced] the pilot of a helicopter shot down here appears
// minievent <what> ...                     1.13's mini events (VRMiniEventTest.h); must be on in the setup:
//   fire <number>                          an event of the script's Events list
//   follow <number>                        a follow-up (HiddenEvents)
//   answer top|bottom                      press that button; an OK box follows (key ENTER)
//   clear                                  [forced] empty the queue
//   report <label>                         money, intel, militia, loyalty, mercs, queue
// unseen <what> ...                        more 1.13 features (VRUnseenTest.h):
//   state <profile>|enemies [<label>]      tile, facing, life, points, item in hand and its attachments
//   enemy <merc> <near> <far> [<n>]        [forced] the army's n-th soldier stands in the merc's sight
//   face <profile> <profile> to|away       the first turns to the second, or his back
//   fire <merc> <profile>|enemy [gl]       one aimed shot; "gl": the gun's grenade launcher
//   bare <merc>                            [forced] drops all he carries
//   down <merc>                            [forced] collapses with 10 life left; "kill" then leaves a body
//   clothes <merc> <item>                  put on clothes; whom they disguise him as
//   assign <merc> doctor|patient|diagnose|treat|bury|fortify|squad
//                                          the assignment, if allowed; "treat": the sector's disease
//   go <profile>|enemy planted|enemy|far|<tile> [ram]
//                                          walk or drive there; "ram": as with Shift
//   fight                                  combat begins with the player's turn
//   disease report [<label>]               illnesses, the sector's disease and corpses, W.H.O.
//   disease odds <merc> [<times>]          check for handling a corpse that many times
//   disease infect <merc> <disease>        [forced] number as in Disease.xml
//   disease points <merc> <disease> <points>  [forced] add or take points
//   disease age <hours>                    [forced] corpses get older
//   who main|link <n>|press                the W.H.O. site: bookmark, links 0 to 2, subscription
//   melody main|link <n>                   MeLoDY's site: bookmark, links 0 to 3
//   opinion <merc> <merc> [<label>]        mutual opinion: by birth, day and event
//   weather report [<label>]               the sector's weather and its effect on sight and hearing
//   weather forecast                       queued weather by sector
//   weather set none|rain|thunderstorm|sandstorm|snow
//                                          [forced] in the loaded sector
//   plant <merc> <item> <for profile> [hidden]  lay a mine or trap where the other can reach;
//                                          "hidden": his side forgets it (mercs stop before known traps)
//   aside <merc> [<merc> ...]              [forced] 14 to 24 tiles away from that tile
//   planted [<label>]                      what is on that tile now
//   turncoat report [<label>]              every enemy, the turncoats, the militia
//   turncoat ask <merc>                    talk to the nearest soldier; the log foretells the answer
//   turncoat choose <1 to 4>               then: recruit, seduce, money, intel
//   turncoat switch <merc>                 tell the nearest turncoat to change sides
//   use <merc> <tile>                      walk to a computer, shelf or tap and use it
//   kit save <merc> <name>                 save a gear template of what he carries
//   kit open <merc>                        map screen: the sector's inventory and his
//   kit strip <merc>                       [forced] all he carries goes to the sector's inventory
//   kit load <merc> <name>                 take up the template from there
//   kit compare <merc> [<label>]           carried against saved
//   plan add <merc> <item> <count>         put a row built with the item on the sector's plan
//   plan supply <merc> <item> <count>      [forced] items at his feet
//   plan take <item>                       [forced] all of these lying in the sector are gone
//   plan clear|demolish|report [<label>]   empty it; take all down; list its tiles
// oldcombat <what> ...                     old V:R's combat and interface rules (VROldCombatTest.h):
//   options                                their settings as read
//   chip find <merc>                       the nearest structure he sees whose armour is under 75; he faces it
//   chip roll <impact> <times>             how often a bullet of that impact may damage it
//   chip fire <merc> / chip look [<label>] an aimed shot at its tile / is it still there, its hit points
//   noise <merc> <volume> [reach]          [forced] the nearest enemy, near the merc, out of the squad's sight and not
//                                          known to it this turn, makes a noise; "reach": that loud for the merc
//                                          who hears it loudest (he reports it); refused on the squad's turn in combat
//   aid on|off                             [forced] every merc of the squad wears an Extended Ear (210), or not
//   calm                                   [forced] every enemy goes 12 to 30 tiles away out of the squad's sight,
//                                          unalerted, both sides forget each other; combat ends
//   locator                                soldiers with a noise locator now
//   cover <merc> [hover] [spot <tiles>]    his view of the tiles around him, counted by stance; "hover": [forced]
//                                          the mouse over the nearest seen enemy; "spot": [forced] Shift with the
//                                          cursor on a tile that far away; also how many opponents enemy view counts
//   coverview merc|enemy|off               the cover display on the screen
//   tank place <merc> [<minutes ago>]      [forced] a destroyed tank near him
//   tank state [<label>] / tank tick       every tank wreck and the light on its tile / the end-of-turn rule once
//   senses <profile> [<label>] / clearsenses <profile>  blinded and deafened / [forced] neither
//   blastfront <profile> <item> <tiles>    [forced] the explosive goes off that far in front of him
//   hurt <profile> <damage> <times>        [forced] wounded by gunfire, life given back each time; does the hand item stay
//   attach <item> <attachment>             does it go on: by the rule, and on a new item under the game's system
//   bundle <profile> <tiles>               [forced] what he holds goes off that far away, with what is bound to it
// office <what> ...                        the Arulco War Office (VRCommandOfficeTest.h):
//   report                                 supplies, directive, regions with policies and missions, mercs away
//   page                                   laptop: go to the site by bookmark
//   buttons                                the buttons of the page shown
//   press <n> <text>                       the n-th button whose text begins so; "key ENTER" says yes
//   directive <n>                          choose an offered directive
//   supplies <n> / loyalty <town> <percent>  [forced] set them
//   offer <n> <n>                          [forced] these two missions are on offer
//   sure                                   [forced] missions sent from now on succeed
// computer <tile> [<skill>]                what a click there offers (InteractiveActions.xml, VRComputerTest.h);
//                                          with a skill also the end of a hack or read
// computer below <column> <row> <level> <tile>
//                                          [forced] strategic map: the squads there are on a lower level near that
//                                          tile, no army; ESC then enters
// sectorval <what> ...                     values per sector and facility (VRSectorTest.h):
//   pmc                                    Kerberus: people to hire, money, transports, arrival places
//   pmc page main|contract                 laptop: the site, then its contract page
//   pmc order <regulars> <veterans> <column> <row>
//                                          order them there; [forced] that many are for hire
//   cells                                  prison cells and capacity; free tiles in the loaded sector
//   prisoners <n>                          [forced] more prisoners in the loaded sector
//   capture <profile> [<profile>] [<profile>]  as in a lost battle; not in the prison sector
//   captives                               captured mercs: place, way to a get-free tile of Tixa, their gear
//   opendoor <tile>                        [forced] unlocked and opened by a free merc, then as "captives"
//   squadto <column> <row>                 [forced] strategic map: all squads there; ESC then enters
//   snakes / wealth                        sectors with snakes / with something to steal
//   snakebite <times>                      the snake check that many times
//   thief <profile> <times>                [forced] strategic map: he is a thief; hourly thefts
//   raids                                  night raids: raiders ready, targets, sectors out of reach
//   raid bloodcats|zombies|bandits <column> <row>
//                                          [forced] fifty raid that sector now
//   workers [<column> <row> <number>]      mine workers; with a town's sector [forced] more or fewer
//   volunteers [<hours>]                   volunteer pool and gain; with hours, that many gains
//   factories                              every production line and its state
//   factory <column> <row> <type> <line> on|off
//                                          switch a line, or be refused, as on the laptop
//   factoryhours <number>                  the factories' hourly work that many times
//   stock <item> <number> <tile>           [forced] things on the ground, for a line to use up
// manpads <helicopter>                     mercs near an enemy helicopter fire their missiles at it
// convoy [report]                          supply convoys (VRConvoys.h): settings, bases, stock, mines, convoys
// convoy send [<column> <row>]             as the strategic AI sends one; to a sector: as forged orders do
// convoy watch <minutes>                   the clock in 5-minute steps, logging changes; ends early when the
//                                          convoys are gone or enemies stand in the loaded sector
// convoy loot                              what every enemy on the map carries, and what would not drop
// convoy kill                              every enemy on the map gets a deadly wound
// convoy floor                             what lies on the map's floor
// convoy progress <0-100>                  [forced] highest progress: a convoy's size and vehicles
// convoy lootprogress <0-100>              [forced] progress for a convoy's loot (not saved)
// asd [report]                             the enemy's strategic deployment (Strategic/ASD.cpp): stock, money, orders
// asd unlock                               [forced] jeeps, tanks and robots unlocked
// asd stock <jeeps> <tanks> <robots>       [forced] its stock, 0 to 99
// asd buy                                  it orders what it wants now, as its 90-minute update does
// asd drive on|off                         FF_ENEMY_VEHICLES_CAN_MOVE, for the whole game
// asd style scifi|realistic               [forced] the campaign's game style from now on (robots: VREnemyRobots.h)
// asdgroup <column> <row> <size>           an attack group with vehicles leaves there for the loaded sector
// asdarrive <minutes>                      the clock in 5-minute steps, at most this long, until enemies arrive
// autoresolvedone                          auto-resolve's Done button (let the battle end first)
// enemyunits                               enemy tanks, jeeps, robots: state, last target, path cost; edge points
// garrison <troops> <tanks> <jeeps>        [forced] the loaded surface sector's garrison, placed as on entering;
//                                          logs which rule placed each tank and jeep (VRTankPlaces.h)
// movesee <profile> <other profile> [<near> <far>]
//                                          put the first in sight of the second, 2 to 5 tiles away by default
// oldsave copy <file> <slot>               copy oldsaves\<file> into slot 1 to 18, before the load screen opens
// oldsave header <slot>                    the header, and whether the game loads it or why not
// oldsave version <slot> <1.13 version> <V:R version>
//                                          rewrite the header's versions, to see the refusals
// oldsave enter <column> <row> <level>     strategic map: load that sector; SPACE then goes to tactical
// oldsave report                           after loading: where the blocks began, what came across
// gunpicture <gun> [<part> ...] [expect <file> ...|expect plain]
//                                          pictures of a new gun with these parts (VRGunPictures.h); "plain": 1.13's
// itemfeatures <item>                      what it has of the features 1.13 added after V:R's branch
// growth <profile> [<rolls>]               rolls a stat point or level costs (default 20000 rolls; VRGrowth.h)
// traitvalues                              [Ranger], [Survival], [Throwing], [Demolitions], [Driver] settings
// lua <chunk>                              run Lua in Overhead.lua's state, e.g. "lua return ClosestPC(640)";
//                                          the state exists only once a soldier has taken a step
// drugsenses <profile>                     drug effects on sight, tunnel vision, interrupts, stealth, blindness
// drugturns <profile> <turns>              drugs wear off as in that many turns
// drinkhours <hours>                       1.13's hourly look for drink and drugs that many times
// swapstate <profile>                      a merc with two profiles: which is active, partner, how far gone
// npcevents                                what the NPC system has scheduled
// placements                               the map's placements that name a character
// owners                                   the sector's ownership markers: tile, owner, group
// armyelite                                create an elite soldier's entry; does a named character take it
// npcevent <number>                        such an event now (a fact, or 10000 + an action)
// warp <minutes>                           move the clock on; everything due happens
// setfact <number> <0|1>                   set or clear a fact
// mayuse <profile>                         may mercs get into this vehicle
// whereis <profile>                        home sector, counter, last talk, life
// civlist                                  every living civilian in the sector
// leaks <frequency> <maximum progress>     the two Weekly Leaks options for this run (VRMendax.h)
// special <profile>                        what the special-enemy list gives him
// quicksave                                like alt+s, which is swallowed while a message shows
// saveslot <slot> <description...>         SaveGame<slot>.sav, 1 to 18; load screen key 9 picks slot 1
// startbutton                              button of the "Initial Game Settings" screen (key ENTER skips its questions)
// move <profile> <tile>                    put a character on a free tile near a tile
// door <tile>                              the door at or beside this tile: open, locked, which lock, busy
// path <profile> <tile>                    is there a path, and its cost; nobody moves
// walk <profile> <tile>                    walk there, as by a click
// npcrecord <profile> <record>             trigger a record of the NPC script
// npcaction <profile> <action>             carry out an NPC action code
// fact <number>                            a fact's value
// morris                                   Morris's scene in I10: facts and who stands where (VRMorris.h)
// hitat <tile> <life>                      whoever stands there takes that wound; no shot, no noise
// npcsaid <profile>                        which records of the NPC script have been played
// checkhour                                make this the hour of V:R's daily checks
// hourly                                   V:R's hourly update once
// emails                                   the inbox
// viewdrag <dx> <dy> [<dx2> <dy2>]         a middle-button drag of the view, ten frames each (VRViewDrag.h)
// viewzoom <step>|check                    zoom step 1 to 3 (VRZoom.h); "check": the selected merc's tile
//                                          to screen point and back
// quit                                     close the game
//
// <state> is one of
// screen <NAME>[|<NAME>...]                that screen is shown: MAINMENU, INIT_OPTIONS, INTRO, LAPTOP, MAP, GAME,
//                                          SAVE_LOAD, MSG_BOX, ... (table in the .cpp)
// msgbox / nomsgbox                        a message box is open / none is
// flying                                   the helicopter bringing the squad is on screen
// landed                                   it has come and gone (ESC ends its run: until landed key ESC)
// saveable                                 map or tactical screen, and saving is allowed
// compressing                              the player has time compression on
// combat                                   turn-based combat is on
// ourturn                                  combat, the player's turn (key d ends it)
// theirturn                                combat, another team's turn
// notalk                                   no talk panel or message box (key ESC closes a talk panel)
// nospeech                                 nobody speaks and no line waits; mercs' own lines open no talk panel
//
// <key>: a letter, a digit, or ENTER ESC SPACE TAB UP DOWN LEFT RIGHT PLUS MINUS F1..F12, optionally
// with alt+ ctrl+ or shift+ in front (alt+s).
//
// The log also gets every hit and death that involves a civilian. A wait that runs out of time ends
// the test: a FAIL line, and the game closes a few seconds later. Last line: "END ok" or "END fail".

void VRTestTick( void );

#endif
