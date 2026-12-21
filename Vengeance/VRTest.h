#ifndef VR_TEST_H
#define VR_TEST_H

// Test driver: lets the game play a short script by itself, so that a test run needs
// nobody at the keyboard and no fixed waiting times.
//
// Start the game with   -VRTEST:<script file>   (path relative to the game folder).
// The driver then presses keys through the game's own keyboard code, waits for the
// game to reach a given state instead of waiting for a fixed time, writes what it
// sees to a log file next to the script (<script>.log), and closes the game at the end.
// Without that argument the driver does nothing.
//
// The script holds one step per line; empty lines and lines starting with # are skipped.
//
//   wait <state> [timeout <seconds>]             wait until the game is in that state
//   try <state> [timeout <seconds>]              the same, but running out of time is not a failure
//   until <state> key <key> [every <ms>] [timeout <seconds>]
//                                                press the key again and again until then
//   if <state> key <key>                         press the key only if in that state now
//   key <key>                                    press and release a key
//   sleep <ms>                                   let the game run for that long
//   report <label>                               write the facts about the game to the log
//   shot <label>                                 write "SHOT <label>" to the log and wait a moment: the outside
//                                                script that watches the log takes a picture of the window
//   profiles <label>                             write every soldier in the sector who has a profile to the log:
//                                                number, nickname, team, group, side, life, face number
//   civs <label>                                 write the civilian groups in the sector to the log: members
//                                                alive, how many are hostile, their side
//   civhostile <group> / civfriendly <group>     turn a civilian group hostile or neutral, as a quest would
//   civmove <group> <tile>                       put the members of a civilian group on free tiles near a tile,
//                                                to bring two groups within sight of each other
//   vehicles <label>                             write every vehicle to the log: sector, who sits where and who drives,
//                                                how well each drives and flies, the minutes its group needs to each
//                                                neighbouring sector, the fuel it burns per minute
//   board <profile> <vehicle>|heli               a merc gets into a vehicle (its number from "vehicles") or into the
//                                                helicopter, as assigning him to it on the map screen does
//   heli <label>                                 write the helicopter to the log: where it is, whether it may fly, who is
//                                                aboard, who flies it, what the pilot is owed
//   helisetup                                    start the helicopter service in the first merc's sector
//   files <label>                                write the laptop's files to the log, and for each file with a picture
//                                                its name in the list, where its text starts, whose picture it shows
//                                                and whether that picture exists
//   helihome <label>                             write to the log the sector the helicopter stands in at first, who holds
//                                                it, and whether the helicopter has become the player's
//   sectorowner <column> <row> player|enemy|flag a sector changes hands as the game does it ("player" is refused while
//   sectorowner helihome player|enemy|flag       enemies are in it), or with "flag" only counts as the player's, for a
//                                                test; "helihome" stands for the helicopter's first sector
//   heliair <0|1>                                for a test: the helicopter counts as on the ground, or as in the air
//   helienter <column> <row> <times>             let the game work out the helicopter flying into a sector, that many
//                                                times (missiles, and V:R's rules for its pilot)
//   helibill <sum>                               a flight that has cost this much is paid for
//   pilotline <quote>                            ask for a helicopter line; the log says whether anyone spoke it
//   pilotrules <profile>                         write to the log what a merc may not do while he flies
//   teamtalk <profile>                           the player talks to a character of his own team: V:R's answer only
//                                                (Skyrider beside his helicopter); the click itself is not made
//   spoken                                       write to the log every line anyone has begun to speak (the last 32), as
//                                                profile/line/how shown: a character's own script records that are not
//                                                marked as said leave no other trace
//   teamlines                                    write to the log the lines that characters on the team have begun to
//                                                speak from their NPC-style sets (helicopter lines, Skyrider's arrival)
//   unboard <profile>                            a merc gets out of his vehicle
//   asleep <profile> <0|1>                       wake a merc, or put him to sleep
//   trait <profile> <trait> <level>              for this run: a character has a new-system trait at this level (0 to 2);
//                                                Driver is 24, Pilot 25
//   mines <label>                                write every mine to the log: sector, whether the player has it, its head
//                                                miner, what V:R's manager rule gives, the whole income percentage and
//                                                the day's income with and without it
//   bosslists <label>                            write V:R's two lists of bosses and their slot-mates to the log: alive or
//                                                dead, home sector, whether one counts as a hitman and is disguised, and
//                                                how many of the gear the survivors are given each has
//   bossdied <profile>                           a character of one of the two lists is dead: the others of his list get
//                                                tougher, as when he is killed in the game
//   panels <profile>                             write the extended panels to the log: the layout as read, how many
//                                                panels fit beside the squad, and every row with its label, value,
//                                                colours and place for that merc
//   phosphorus <item> [mark|unmark]              write to the log whether an item burns through armour (V:R's item tag),
//                                                which items do, and what that makes of a blast for the first merc;
//                                                "mark" gives the item the tag for this run
//   blastat <profile> <item>                     the item goes off on the tile the character stands on
//   clearenemies                                 for a test: the army's garrison of the loaded sector is gone, on the map
//                                                and in the strategic numbers, so that the sector can become the player's
//   takemine                                     the loaded sector becomes the player's, and its mine counts as arranged
//                                                with the head miner
//   background <profile> [<background>]          write a character's background and its worth at a mine and at an oil rig
//                                                to the log; with a number, give him that background for this run
//                                                (then every property of that background that is not 0, by 1.13's
//                                                name; and the character's traits 1 to 4, disability, character,
//                                                nationality and hated nationality; for anybody, hired or not)
//   backgrounduse <profile> [<other profile>]    what 1.13's own functions make of the background of a merc on the
//                                                team: water snakes, disease diagnosis, administration, hacking; with
//                                                a second merc, what each thinks of the other (smokers)
//   staff <profile> <facility type>              a merc takes the staff job of a facility in his sector (the manager's
//                                                job at a mine or an oil rig), if the game lets him
//   voices <label>                               write the voices of the generated people in the sector to the log: per
//                                                kind of person the battle sound sets, the folder of the voice taunts
//                                                and the civilian quote file; per set how many recordings exist
//   taunt militia place                          eight militia of each rank join the squad's sector (1.13's own
//                                                StrategicAddMilitiaToSector and ResetMilitia); the log counts them
//   taunt army|militia|<group> killexplosion     the shout for a kill by an explosion: per voice of that kind the name
//                                                asked for; then a soldier whose voice has the recording and one whose
//                                                voice has not shout over the nearest merc, last hurt by an explosion
//                                                and then by gunfire
//   taunt army|militia|<group> [woman|friendly|personalities|written]  the generated soldier of that kind nearest to a merc shouts "alert" as a
//                                                voice taunt; the log says whether a recording was found and whether
//                                                the team heard it played (rather than shown as text). "woman": a man
//                                                of that kind is a woman for the step (battle sound set and voice);
//                                                "friendly": no shout, the log says at whom a friendly member may shout;
//                                                "personalities": no shout, the log lists every one of that kind with
//                                                attitude, personality, new voice and how many written lines are his;
//                                                "written": one soldier of each new voice in the sector says the first
//                                                of his written lines recorded in it, played straight to the speakers,
//                                                and the log gives the line, the recording and the words shown
//   intoroom <profile> <group>                   put a merc on a room tile within sight of a member of a civilian
//                                                group, who is turned to face him
//   covert <profile>                             make a merc count as disguised as a civilian
//   doormess <profile>                           let the game work out who minds a merc forcing a lock where he stands
//   blowwall <item>                              set this explosive off on a wall of a room, far from everyone
//   npcquests <profile>                          write the quest conditions of a profile's NPC script to the log, as
//                                                the game reads them, and whether each holds now
//   quest <number> start|end                     start or end a quest, as a script would
//   questtext <number>                           write a quest's name, state and its two texts to the log
//   questmap <label>                             write the strategic map's intel and quest markers (key q on the map
//                                                screen shows them): a line per sector with its symbols and text, worked
//                                                out anew, then how many sectors; from the map or the tactical screen
//   dealers                                      write the shopkeeper profile of every arms dealer to the log
//   escort <profile>                             take a character along as an escort, as answering "yes" does
//   kill <profile>                               deal a character a deadly wound
//   address <profile> <merc>                     the merc addresses a character, as a click on him with the talk cursor
//                                                does once the merc stands near enough (eight tiles)
//   recruit <profile>                            a character who stands in the sector joins the team as one hired in
//                                                conversation does (1.13's RecruitRPC), so that he speaks his merc lines
//   sightings <label>                            write the civilians' sighting lists to the log: the team's own and
//                                                one per civilian side of its own, each with its members and whom it knows
//   attack <profile>                             let the game work out what follows when a merc attacks a character
//                                                (hostility, a plea, combat); no shot is fired
//   morning                                      run the game's early-morning events once (1.13's script and V:R's part)
//   victory <column> <row>                       let the game work out a won fight in a surface sector for its characters
//                                                (F10 is "victory 10 6")
//   dealervalue <dealer> <item>                  write what a shop offers for an item to the log (0: it will not buy it)
//   shop <profile>                               ask whether a dealer has closed his shop, as starting a trade does
//   profiledead <profile>                        mark a character who is not in the sector as dead (the profile only)
//   givemoney <profile> <sum>                    let the game work out a merc handing a character this much money,
//                                                and play the record of his script that answers
//   converse <profile> <approach> [<merc>]       a merc talks to a character: 1 friendly, 2 direct, 3 threaten,
//                                                4 recruit; the first merc in the sector unless one is named
//   handover <profile> <sum>                     the first merc hands a character this much money, as giving it by hand
//                                                does: the game looks for a record of his script that takes it
//   patient <profile> <life>                     put the first merc next to a character and set his life to that, so
//                                                that a doctor has someone to treat
//   townloyalty <profile> [<percent>]            write the loyalty of the town a character's profile names to the log;
//                                                with a number, set it first
//   place <profile> <column> <row> <tile>        before the sector is entered: have a character stand there at that
//                                                tile, as one who has walked over from another sector does
//   talkfacts <character> <talker>               write V:R's facts 510 to 515 to the log as the character's script would get
//                                                them if the other one had just started talking to him
//   talknear <who> <talker>                      write to the log whether a character counts as "talking or near" when
//                                                the other one talks (the rule behind V:R's facts 510 and 515)
//   buddy <profile> <place> <buddy>              for this run: put someone at a place (0 to 4) of a character's buddies
//   historytext <code>                           write what the laptop's history page shows for a line with this code
//   merge <item> <item>                          the first merc merges two items; write the result to the log
//   teamturn <team>                              let V:R's rules for the beginning of a team's turn act (1.13's own
//                                                do not run): 0 the player's, 1 the army's
//   drink <profile>                              the merc with this profile drinks a bottle of alcohol
//   consume <profile> <item>                     the merc with this profile takes an item (a drug, a drink)
//   consume <profile> <item> asks                the same, but he may refuse, as when the player gives it to him by hand;
//                                                writes taken or refused and his morale before and after
//   drugstate <profile>                          write to the log the disabilities drugs have given a merc: the one in
//                                                1.13's place, V:R's list beside it, and for every disability whether
//                                                the game says he has it
//                                                (a second line: 1.13's effects that are running, as kind(turns, size),
//                                                and the effects that wait to start)
//   druglater <profile> effect|disability <which> <delay> <turns> <size>
//                                                put an effect on a merc's waiting list as a drug with a <delay>
//                                                would: one of 1.13's DRUG_EFFECT kinds (0 AP, 1 BP, 2 morale, 3 HP,
//                                                ...) with a size, or a disability (size 0)
//   drugdata <drug>                              write to the log what Drugs.xml gives a drug: every effect and
//                                                disability with its delay
//   hand <profile> <item> [<attached item> ...]  put a new item into a merc's hand, with the items named attached to
//                                                it in their order (a launcher with its missile; a gun, its grenade
//                                                launcher, then the grenade), each said in the log; what he held goes
//                                                elsewhere on him or to the ground, and his figure follows (a gun
//                                                raised or lowered takes a moment)
//   photo <profile> <tile>                       the merc takes a photo of a tile with what he holds, as a click with a
//                                                camera does
//   sandbag <profile> <0|1> <pile>               the merc gets <pile> empty sandbags in his main hand and a shovel (1) or
//                                                nothing (0) in the other, and uses the bags on the tile east of him, as
//                                                a click with them does (VRSandbags.h)
//   commontiles <profile> [keep]                 for the sandbags and the wire, which every map has through the tile pool: where the loaded
//                                                map's tileset has the picture, which slot the game's search finds, then
//                                                the merc builds each on a free tile near him and takes it down again
//                                                through the game's own building (VRTilePool.h); with "keep" he
//                                                leaves them standing
//   samterminal                                  the control terminal of the SAM sites (VRSamTerminal.h): every SAM's sector,
//                                                tileset and the terminal's tile type (the tileset's own slot or the tile
//                                                pool's); for the loaded sector's SAM what stands on its two tiles and
//                                                the SAM's condition
//   samterminal look                             the view goes to the loaded sector's terminal, its room without the roof
//   samterminal blast <item>                     this explosive goes off on the terminal's tile
//   samterminal repair                           the SAM's condition is set to 100 and the game's own repair step runs
//                                                (UpdateSAMDoneRepair), then the report as above
//   samterminal hack <skill>                     what a click on each of the terminal's two tiles offers (the row of
//                                                InteractiveActions.xml the game finds), then the end of a finished hack
//                                                with this skill (the script's branch for the row's action), and the
//                                                SAM's hack status before and after
//   snitch table                                 a snitch's report (VRSnitchLines.h): for every voice set with a snitch text
//                                                file and every line, which variants have a text (T) and a recording (R),
//                                                how many are counted and how many can be picked
//   snitch pick <voice> <line> <times>           pick the line's variant that many times; the log counts each variant
//   snitch say <merc> <voice> <line> <target> [<target2>]
//                                                the merc on the team gives the report with that voice set (for this run),
//                                                about these profiles; from then on every report writes to the log the
//                                                variant picked, its recording, the second name's file, and when each part
//                                                started, how long it is and when the next is due
//   sandbags <profile> [<label>]                 write what he holds, the empty and filled sandbags on him and the filled
//                                                ones at his feet, his action points and the shovel setting
//   militia <what> ...                           militia command (VRMilitiaCommand.h):
//       report <column> <row> [<label>]              write the militia standing in the sector, the enemies there and
//                                                    what the player knows of them, who is in control (how, leadership,
//                                                    the most per order, the delay, a refusal that holds), whether the
//                                                    game lets the player order them, and every militia group there
//       add <column> <row> <green> <regular> <elite> the sector gets militia
//       enemies <column> <row> <count>               for this run: the sector's garrison is this many troops and nothing else,
//                                                    no enemy group stands in it, and the map shows it
//       order <column> <row> <column> <row> <count>  the leader in control sends militia from the first sector to the
//                                                    second, as an order on the map does; writes whether they obey
//       lead <profile> <leadership>                  for this run: a merc's leadership
//       radio <profile>                              the merc carries a radio set where 1.13 looks for it (he needs the
//                                                    radio operator trait as well: trait <profile> 21 1)
//       hq <profile> <0|1>                           for this run: the merc has (1) or leaves (0) the headquarters job
//       roll <0..99|-1>                              the next refusals are decided by this roll; -1 gives the dice back
//       numbers <leadership> <enemies> <militia>     write what the three rules give for these numbers
//     the militia commander (VRMilitiaCommander.h):
//       stance <profile> [<0..3>]                    set how the merc commands the militia (0 not at all, 1 defensive,
//                                                    2 balanced, 3 aggressive) and write it, with his next look
//       look <profile>                               the commander looks at the map now, whatever the hour; writes
//                                                    what he weighs and every order he gives
//       view <column> <row> [<label>]                write what a commander sees of the sector: held or not, its town
//                                                    and what each behaviour keeps there, militia standing and coming,
//                                                    the enemies the map shows there and marching on it, whether it is
//                                                    a picket, who decides for its militia and how many he can send away
//       hold <column> <row> <0|1>                    for this run: the sector is in our hands (1) or the enemy's (0),
//                                                    on paper only
//       error <-100..100|off>                        the commanders misjudge enemies by this many per cent (held to what
//                                                    their leadership allows) instead of the dice; off gives the dice back
//       commanders                                   write who commands, how, his next look and his groups on the move
//       march <column> <row> <column> <row> <count>  for this run: an enemy group sets off from the first sector to the
//                                                    one next to it, and the map shows its number and where it goes
//   vehiclelist <what> ...                       the vehicle list and its limits (VRVehicleList.h):
//       state <label>                                write the limits, every vehicle with its soldier and travel group,
//                                                    and whether list and table agree ("ok" or "FAULT")
//       spawn <profile> ...                          each vehicle profile is put on the loaded map near the first merc,
//                                                    as a map placement of that profile would be (a civilian's until a
//                                                    merc gets in)
//       take <merc profile>                          the merc gets into every vehicle on the map that is not the player's
//                                                    and out again, as on the map screen: each becomes the player's, until
//                                                    MAX_NUMBER_PLAYER_VEHICLES refuses the next one
//       fill                                         vehicles without soldiers are added to the list until it refuses one,
//                                                    then taken out again: how many fitted and why the next did not
//   missing <what> ...                           A.I.M. and M.E.R.C. mercs missing in action (VRMissing.h):
//       report [<label>]                             write the settings, the count of mercs dead or missing toward the
//                                                    cap, and every A.I.M. and M.E.R.C. merc who is not available: his
//                                                    state, days left, whether he can be hired and sent on a new job
//       elsewhere <count>                            the first available A.I.M. mercs go to work elsewhere for 5 days
//       set <profile> ok|elsewhere|alive|dead|forever  put a merc in that state (alive, dead, forever: missing)
//       chances <base> <alive> <found> <dies> <forever> <dead found> <dead forever>
//                                                    for this run: the eight settings but the switch, in the order of
//                                                    Ja2_Options.ini (base out of 1000, the others per cent)
//       on 0|1                                       for this run: MERCS_CAN_GET_MIA_ON_ASSIGNMENT
//       die 0|1                                      for this run: 1.13's MERCS_CAN_DIE_ON_ASSIGNMENT
//       cap <count>                                  how many count as dead or missing so far
//       days <n>                                     run the mercs' daily update n times; every change of state is
//                                                    written
//       mail                                         every missing-in-action email in the inbox, with its text as the
//                                                    email viewer builds it (the merc's name put in)
//   bubba <what> ...                             Bubba, the jailer of Tixa (VRBubba.h):
//       report [<label>]                             write his talk's facts, his profile (kind, status, stats, home,
//                                                    friends), whether he has the bosses' bonuses, his M.E.R.C. entry
//                                                    (listed, missing, hireable, offered by Speck, whether his death
//                                                    counts as M.E.R.C.'s), the line Speck has due about him, his
//                                                    soldier, and the loyalty of every town that has loyalty
//       answer <n>                                   answer the open question box as a click on its nth button does
//                                                    (his offer: 1 hire, 2 let go, 3 fight, 4 not now; 99 is ESC)
//       speck                                        the lines Speck says about him at the next opening of the
//                                                    M.E.R.C. site, said as the opening says them (each only once)
//   ported <what> ...                            features ported after the completeness check (VRPortedTest.h):
//       keepson <profile>                            what the profile keeps on (VRKeepsOn.h): its row of the table
//       keepson <profile> put <slot> <item>          create the item in that slot of the soldier with that profile
//       keepson <profile> <slot> <item>              whether he refuses to have the slot's item taken off (item 0) or
//                                                    swapped for that item; no line is said
//       profilestats <profile>                       the profile's eleven stats as stat/change on the team/subpoints, and
//                                                    its salaries
//       grow <profile> <points> <subpoints> [<salary>]  for a test: as if every stat had grown that much on the team
//       soldierstats <profile>                       the stats of the soldier with that profile
//       itemdesc <width> <lines> [gun|other]         every item whose description needs more lines than that at that width
//                                                    in the description font (VRInterface.h), the 30 longest named
//       deathmail <profile>                          A.I.M.'s email about the merc's death on another job, sent as the
//                                                    game sends it (with a cause and a place, VRMissing.h); "missing mail"
//                                                    writes its text
//       startcamo <profile>                          the profile's starting paint (VRStartCamo.h: jungle urban desert snow)
//                                                    and the paint the soldier with that profile has now
//       lastshot <item>                              the gun's last-round sound files (VRItems.h), silenced too, and
//                                                    whether each is there
//       fortsounds                                   the sound table's numbers of V:R's four fortification sounds
//                                                    (VRSandbags.h; -1: not in the table)
//   sweep <what> ...                             checks of the test sweep of 14 December 2026 (VRSweepTest.h):
//       music [<label>] [lists]                      the music mode, whether a song plays, creature music; with "lists"
//                                                    every list's songs as 1.13 found them and one of V:R's credits songs
//       impcode <text>                               the text typed on the I.M.P. home page and confirmed (1.13's
//                                                    ProcessPlayerInputActivationString): the page it leads to
//       impcap <count>                               for this run: the cap on I.M.P. characters (0: none)
//       impmake <nickname>                           an I.M.P. character with the pages' starting values, made, paid for
//                                                    and hired as the confirm page's "Yes" does
//       hire <profile>|first|first254 [<days>]       hire a merc as A.I.M.'s contract page does, with his kit; "first":
//                                                    the first A.I.M. merc who can be hired, "first254": above 254
//       inv <profile>                                what the merc carries, and the Mission Briefing and used parachutes
//       kit <profile> [<kit 1 to 5>]                 the starting kits as read from the data, one line per item: slot,
//                                                    item, number, condition ("ZERO" at 0%), then the kit's name and
//                                                    price as A.I.M.'s page works it out; all five without a number
//       wear <profile> <item>...|none                put a new item of each number on the merc, in the first slot the
//                                                    game lets it be worn in (armour, face, vest, thighs right first,
//                                                    combat pack, backpack); what was worn there is gone; "none"
//                                                    empties these slots and both hands; FAULT where no slot takes the item
//       worn <profile>                               what he wears: condition, whether it wears out, action points and
//                                                    stealth of each piece, then what all of it costs him
//       drawn <profile>                              the pictures the game lays over each other for his figure now, one
//                                                    "DRAWN <layer> <name> <file>" line a layer ("-": none, "NOT
//                                                    LOADED": chosen, but its file could not be loaded)
//       giveitem <profile> <item>                    the merc who carries the item hands it to the character (the game
//                                                    looks for a record of his script that takes it)
//       quest <number>                               a quest's state
//       exists <file>...                             whether the game finds each file
//       facefile <file>...                           whether the face code finds a face picture, .sti or .jpc.7z
//       noroom                                       ask whether a tile is in a room while no map is loaded
//       options                                      V:R's settings of the completeness check as read
//       texts                                        V:R's wedding prompt and mines button text as the game gives them
//       merc <profile>                               the character's M.E.R.C. entry and what the site makes of it, and
//                                                    M.E.R.C.'s bill
//       dismiss <profile>                            the merc leaves the team as one fired does
//       approach <profile>                           the profile's talk values
//       create <item>                                the item as the game creates it, with its attachments
//       systems                                      the inventory and attachment systems, and V:R's rules for them
//       tohit <item>...                              each gun as created: its own to-hit bonus, the parts mounted on it
//                                                    with theirs, and the sum
//       stock <dealer profile> <item>...             how many of each item the dealer's shop may hold and holds now
//       bobbyray <item>...                           how many of each item Bobby Ray's new and used lists may hold and
//                                                    hold now
//       build <profile> <item>                       the merc builds what the item builds (StructureConstruct.xml) on a
//                                                    free tile east of him, through the game's own building
//       paint <profile> <jungle> <urban> <desert> <snow>  the merc's face paint set, and his face made again as a
//                                                    camouflage kit does, so the panel shows the face it picks
//       misstiles                                    the animated tiles of a missed bullet and of a breaking window:
//                                                    their numbers, their animation data, each started once beside the
//                                                    first merc as a missed bullet starts it
//       window                                       the intact window nearest the first merc is hit as a bullet hits
//                                                    it, with large force (cracked, shattered, the shatter animation)
//       seats <vehicle profile>                      the vehicle's seats as read from Vehicles.xml (name, driver, view and
//                                                    shots blocked, rotation, offsets, compartment) and who sits where
//       seatboard <profile> <vehicle profile> <seat> the merc gets into that seat of the vehicle
//       seat <profile> <seat> [combat]               the merc changes seat as the vehicle menu does; "combat": the game
//                                                    counts as in combat for this change (compartments, action points)
//       faceoff around|into                          forced: two civilians stand face to face, each in the other's way, and the
//                                                    first asks whether his next tile is clear (1.13's TileIsClear); he is
//                                                    going past the other one, or to the very tile the other stands on
//       faceoff report                               where the two are now
//       unjam <what> <profile> ...                   unjamming a gun by hand (VRUnjam.h), the gun in the merc's main hand:
//         load / jam [<condition>] / unchamber         a full magazine and a round chambered / it jams (and has that
//                                                    condition) / the chambered round is gone
//         select                                     he becomes the selected merc, for the u key ("key u")
//         try [<times>]                              what the u key does, again while it stays jammed; each try's outcome
//         menu [choose]                              the item description box's entry: its text, whether it is available;
//                                                    "choose": what choosing it does
//         state [<label>]                            jammed, rounds, chambered, condition, reliability, the cost, his action
//                                                    points, breath, mechanical and dexterity, combat or not
//   overview on|off                             open the sector's overview as the Insert key does in the tactical
//                                                view, or leave it; writes whether it is open and how much address
//                                                space is free (the figure is from before the step acts)
//   arrival [<label>]                            write what kind of drop is set up (by parachute or by the helicopter's
//                                                rope), and for every merc his animation, the picture it is drawn from
//                                                and the used parachutes he carries (VRArrival.h)
//   intel [<label>]                              write the intel pool, the R.I.S. bookmark, the photo facts that are not
//                                                0, the R.I.S. page's lists of photos to upload and paid for, everything
//                                                R.I.S. could offer now (by number, with its price) and the wanted men's
//                                                hideouts (VRIntel.h)
//   upload <photo fact>                          what the R.I.S. page's Upload button does for a taken photo
//   buyintel <offer>|all                         buy one of the offers "intel" lists, or all of them, as a click on it does
//   ris <what> [<number>]                        the screens of the intel feature, through the callbacks of their own
//                                                buttons and links (VRIntel.h):
//       mail                                     on the laptop: the e-mail button at its left
//       email                                    on its e-mail page: open The Agency's email "Intelligence", as a click on it does
//       page buy|sell|about                      on the laptop: the R.I.S. site by its bookmark (refused without one), or by
//                                                the links at its top
//       press previous|next|upload               on its photo page: the buttons beside the photo to upload
//       offer <place>                            on its first page: the link of the offer at that place of the list (0 on)
//       region [detailed]                        on its first page: buy the map region the drop-down list shows
//       restock                                  in tactical: the shops' daily update; what one run orders, the next brings
//       dealer <dealer>                          in tactical: the shop of a trader without a profile, as talking to him does,
//                                                for the squad's nearest merc
//       wares                                    in the shop: everything he has out, with its number on his table
//       take <number>                            in the shop, his first page: a click on that ware
//       pay                                      in the shop: the transaction button
//   enemyheli <column> <row>                     for a test: an enemy helicopter that the player knows of is over a
//                                                sector (the army's own ones are bought by its strategic AI)
//   enemyhelis                                   write the enemy's helicopters to the log: sector, hit points, flags
//   armyhelis <what> ...                         the enemy's helicopters (VREnemyHeliTest.h; "heli" steps are the
//                                                player's own). FAULT in the log: the step did not work.
//                                                "Forced": for this run, not the game's own doing:
//       report                                       unlocked or not, ordered, money, fuel, the base, and every helicopter:
//                                                    where it is and goes, hit points, fuel, troops, what it is doing
//       unlock                                       forced: as if the progress had reached the minimum
//       base <count>                                 forced: this many (0 to 2) stand at Burton Airport, whole, full and unknown to the
//                                                    player, and no others exist; drawn if the base is the loaded sector;
//                                                    1.13's mini events are called off for the run
//       deliver                                      forced: a bought helicopter comes to the base in use (Burton
//                                                    Airport, or Tracona's once Burton has fallen: VREnemyHeli.h)
//       set <n> <hit points> <fuel> <0|1>            forced: a helicopter's state; 1: the player knows of it
//       raid <n> <column> <row>                      forced: sent with its troops as the strategic AI sends one, which would
//                                                    choose the sector itself and leave a strong squad alone
//       run <minutes>                                the clock in steps of five minutes, every change of a helicopter
//                                                    written; stops when enemies come into the loaded sector or the
//                                                    pre-battle panel comes up, or after three days
//       sam <n>                                      the player's SAM sites (and mercs' missiles) fire at it, as when it
//                                                    moves
//       look <n> / blast <n> <item>                  at the base: the view goes to its parking tile; forced: the explosive
//                                                    goes off there
//       pilot                                        forced: the pilot of a helicopter shot down over the loaded sector appears
//   minievent <what> ...                         1.13's mini events with V:R's script (VRMiniEventTest.h); they must be on
//                                                in the setup. FAULT in the log: the step did not work
//       fire <number>                                an event of the script's open list (Events) comes up now
//       follow <number>                              one of its follow-ups (HiddenEvents) comes up now
//       answer top|bottom                            press that button; the result is an OK box (key ENTER)
//       clear                                        forced: no mini event is queued any more
//       report <label>                               money, intel, militia, loyalty; every merc's stats, traits (the
//                                                    soldier's against his profile's), hours away; what is queued
//   unseen <what> ...                            1.13's features nobody had seen in V:R (VRUnseenTest.h). FAULT in the
//                                                log: the step did not work. "Forced": not the game's own doing:
//       state <profile>|enemies [<label>]            one line each: tile, facing, life, breath, action points, what is in
//                                                    his hands and how whole, a shield up, collapsed, at the wheel, disguise;
//                                                    a second line with what is attached to the item in his hand
//       enemy <merc> <near> <far> [<n>]              forced: the army's n-th soldier on the map stands in sight of the merc
//       face <profile> <profile> to|away             the first one turns to the second, or his back on him
//       fire <merc> <profile>|enemy [gl]             one aimed shot with the gun in his hand; with "gl" the grenade
//                                                    launcher on the gun fires its grenade (launcher and grenade logged)
//       bare <merc>                                  forced: all he carries lies at his feet
//       down <merc>                                  forced: he collapses from loss of blood, 10 life left; "kill" then
//                                                    leaves a body (a merc who dies standing of a bare wound leaves none)
//       clothes <merc> <item>                        he puts on clothes, and whom they disguise him as
//       assign <merc> doctor|patient|diagnose|treat|bury|fortify|squad
//                                                    the assignment, if the game lets him ("treat": the sector's disease)
//       go <profile>|enemy planted|enemy|far|<tile> [ram]
//                                                    a merc walks or the player's vehicle drives there; "ram": as with Shift
//       fight                                        turn-based combat begins with the player's turn
//       disease report [<label>]                     every merc's illnesses, the sector's disease and corpses, the W.H.O.
//       disease odds <merc> [<times>]                the game's check for handling a corpse that many times, per illness
//       disease infect <merc> <disease>              forced: he catches it (numbers of Disease.xml)
//       disease points <merc> <disease> <points>     forced: so many points more, or fewer
//       disease age <hours>                          forced: the corpses on the map are that much older
//       who main|link <n>|press                      on the laptop: the W.H.O.'s site by its bookmark, its links (0 to 2), the
//                                                    subscription's button
//       melody main|link <n>                         the same for MeLoDY's site (0 to 3)
//       opinion <merc> <merc> [<label>]              what each thinks of the other, by birth, by day and by event
//       weather report [<label>]                     the loaded sector's weather, what it takes, every merc's sight and hearing
//       weather forecast                             the weather the game has queued, by sector
//       weather set none|rain|thunderstorm|sandstorm|snow
//                                                    forced: this weather in the loaded sector
//       plant <merc> <item> <for profile> [hidden]   he lays a mine or trap on a clear tile the other one can reach;
//                                                    "hidden": forced: his side forgets it and nobody finds it (a merc
//                                                    stops before a trap his side knows of)
//       aside <merc> [<merc> ...]                    forced: they stand 14 to 24 tiles away from that tile
//       planted [<label>]                            what is on that tile now
//       turncoat report [<label>]                    every enemy here, who is a turncoat, the militia
//       turncoat ask <merc>                          he talks to the nearest soldier; the log foretells the answer; then
//       turncoat choose <1 to 4>                     recruit, seduce, money, intel: the box's list and its button
//       turncoat switch <merc>                       he gives the nearest turncoat the sign to change sides
//       use <merc> <tile>                            he walks to a computer, a shelf or a tap and uses it, as by a click
//       kit save <merc> <name>                       a gear template of what he carries
//       kit open <merc>                              on the map screen: the sector's inventory and his
//       kit strip <merc>                             forced: all he carries goes into the sector's inventory
//       kit load <merc> <name>                       he takes up the template from the sector's inventory
//       kit compare <merc> [<label>]                 what he carries against what was saved
//       plan add <merc> <item> <count>               a row of what is built with the item goes on the sector's plan
//       plan supply <merc> <item> <count>            forced: so many of them lie at his feet
//       plan take <item>                             forced: every one of these lying in the sector is gone
//       plan clear|demolish|report [<label>]         the plan emptied; all of it to be taken down; every tile of it
//   office <what> ...                            the Arulco War Office on the laptop (VRCommandOfficeTest.h). FAULT in the
//                                                log: the step did not work. "Forced": not the game's own doing:
//       report                                       open or not, supplies, directive, every region with its policies,
//                                                    missions and what they change, mercs away on one
//       page                                         on the laptop: go to the site by its bookmark
//       buttons                                      the buttons of the page shown
//       press <n> <text>                             press the page's n-th button with this text, or one that begins so;
//                                                    a question it asks is answered with "key ENTER" (yes)
//       directive <n>                                choose a directive in the page's list, if it is offered
//       supplies <n> / loyalty <town> <percent>      forced: the office's supplies, a town's loyalty
//       offer <n> <n>                                forced: these two missions are on offer
//       sure                                         forced: every mission sent from now on succeeds
//   computer <tile> [<skill>]                    computers to hack and papers to read (VRComputerTest.h): what a click on
//                                                that tile offers, by which row of InteractiveActions.xml; with a skill,
//                                                also the end of a finished hack or read with it (the script's answer)
//   computer below <column> <row> <level> <tile> forced, on the strategic map: the squads in that sector are on one of its
//                                                lower levels, near that tile, and the army has nobody there; ESC
//                                                then enters it
//   sectorval <what> ...                         values per sector and facility (VRSectorTest.h). FAULT in the log: the
//                                                step did not work. "Forced": for this run, not the game's own doing:
//       pmc                                          the private army Kerberus: people to hire, money, the booked
//                                                    transports and, with its contract page open, the arrival places
//       pmc page main|contract                       on the laptop: go to the site (with or without a bookmark), then
//                                                    to its contract page by its own link
//       pmc order <regulars> <veterans> <column> <row>choose the place and press the page's own buttons; forced: that
//                                                    many people are there to hire
//       cells                                        the prison cells and the capacity of every sector; for the loaded
//                                                    one, the free tiles of every cell
//       prisoners <n>                                forced: so many soldiers more are held in the loaded sector; the
//                                                    game puts them on the map; every one's tile and room
//       capture <profile> [<profile>] [<profile>]    these mercs of the loaded sector are captured as in a lost battle,
//                                                    quest and all; not in the prison sector itself
//       captives                                     every captured merc: where, in which room, whether he can walk to
//                                                    a get-free tile of Tixa; the items on the gear tiles
//       opendoor <tile>                              forced: the door's lock is open and a free merc opens the door from
//                                                    where he stands; the game frees who can get out, then as "captives"
//       squadto <column> <row>                       forced, on the strategic map: every squad stands in that sector, as
//                                                    with the cheat Ctrl+T; ESC then enters it
//       snakes / wealth                              every sector with snakes, or with something to steal
//       snakebite <times>                            the game's check for snakes that many times: per merc the bites, the
//                                                    snakes beaten off and his life
//       thief <profile> <times>                      on the strategic map: the game's hourly thefts that many times;
//       raids                                        night raids: what is on, the raiders ready, every target and
//                                                    the ones no raid can reach
//       raid bloodcats|zombies|bandits <column> <row>
//                                                    forced: fifty raiders are ready and raid that sector now, by the
//                                                    game's own rules; whether it happened, who met it, the loyalty
//       workers [<column> <row> <number>]            the mines' workers, per sector and per mine; with a town's sector
//                                                    forced: so many more (or fewer) at once
//       volunteers [<hours>]                         the people in the player's sectors, the volunteers an hour and the
//                                                    pool; with hours, that many hourly gains at once
//       factories                                    every production line: where, on, off or closed by the script,
//                                                    progress, price, tile, loyalty, and its items in the sector
//       factory <column> <row> <type> <line> on|off
//                                                    a line switched as on the laptop page, or refused as there
//       factoryhours <number>                        the factories' hourly work that many times; the money
//       stock <item> <number> <tile>                 forced: things on the ground of the loaded sector, for a line to
//                                                    use up
//                                                    forced: he is a thief; money and loyalty before and after
//   manpads <helicopter>                         let the mercs near an enemy helicopter fire their shoulder-launched
//                                                missiles at it, as the game does when it moves
//   convoy [report]                              write the enemy's supply convoys (VRConvoys.h) to the log: the settings,
//                                                V:R's bases and which the enemy holds, the sector a convoy would leave
//                                                from now, the enemy's money, fuel, stock and reinforcement pool, every
//                                                mine and whether it is a destination now, and every convoy on the map
//   convoy send [<column> <row>]                 wake the strategic AI (without its mass fortification of the towns), then
//                                                send a convoy as the strategic AI sends one, or to that sector as Rebel
//                                                Command's forged orders send one
//   convoy watch <minutes>                       run the clock on five minutes at a time, at most this long, and write
//                                                every change of a convoy (new, moved, called home, gone) with what the
//                                                enemy has then; ends early when the convoys there were at the start are
//                                                gone, or when a convoy or any enemy stands in the loaded sector
//   convoy loot                                  write what every enemy on the loaded map carries and what of it would
//                                                not drop
//   convoy kill                                  deal every enemy on the loaded map a deadly wound
//   convoy floor                                 write what lies on the loaded map's floor, item by item
//   convoy progress <0-100>                      for a test: the player's highest progress, which sets a convoy's size
//                                                and vehicles
//   convoy lootprogress <0-100>                  for a test: the progress a convoy's loot is chosen by, in place of the
//                                                player's current progress (VRConvoyLootProgress; not saved)
//   asd [report]                                 write the enemy's strategic deployment (Strategic/ASD.cpp) to the log:
//                                                what is unlocked and handed to groups, money, fuel, its stock of jeeps,
//                                                tanks and robots and what it has ordered, the highest progress, and
//                                                whether the supply sector is the enemy's
//   asd unlock                                   for a test: jeeps, tanks and robots unlocked, as if the progress had
//                                                reached their minimum
//   asd stock <jeeps> <tanks> <robots>           for a test: the deployment's stock set to these numbers (0 to 99)
//   asd buy                                      let the deployment order what it wants now, as its 90-minute update
//                                                does, and write what it ordered
//   asd drive on|off                             let enemy tanks and jeeps drive in tactical, or not (1.13's
//                                                FF_ENEMY_VEHICLES_CAN_MOVE, for the whole game)
//   asdgroup <column> <row> <size>               an attack group made up as the strategic AI makes one, with the
//                                                vehicles it takes from the deployment's stock, leaves that sector for
//                                                the loaded one
//   asdarrive <minutes>                          run the clock on five minutes at a time, at most this long, until
//                                                enemies stand on the loaded map
//   autoresolvedone                              what the auto-resolve screen's Done button does (give the battle
//                                                time to end first)
//   enemyunits                                   write every enemy tank, jeep and robot on the map: tile, facing, life,
//                                                weapon and its shots, what it last aimed at, the path cost to the
//                                                nearest merc; then the sector's counts and the squad's life, and
//                                                which side's saved edge point each enemy on the map stands on
//   garrison <troops> <tanks> <jeeps>            for a test: the loaded surface sector's garrison is this many troops,
//                                                tanks and jeeps, put on the map as the game does it when a sector with
//                                                enemies is entered (PrepareEnemyForSectorBattle); the log says where
//                                                each tank and jeep went: a mappers' tank place, a written one, a place
//                                                found by the rules (VRTankPlaces.h) or 1.13's own pass
//   movesee <profile> <other profile> [<near> <far>] put the first within sight of the second: on the nearest free
//                                                tile, two to five tiles away unless <near> and <far> are given, from which each tile sees the other; both
//                                                are turned to face each other and look. (`move` puts a character
//                                                near a tile whatever stands between.)
//   oldsave copy <file> <slot>                   copy oldsaves\<file> of the test install (old V:R saves, kept out of git)
//                                                into save slot <slot> (1 to 18, as saveslot numbers them), before the
//                                                load screen opens (VROldSaveTest.h)
//   oldsave header <slot>                        write what the load screen reads from that slot's header, and
//                                                whether the game loads it or why not
//   oldsave version <slot> <1.13 version> <V:R version>
//                                                rewrite the versions in the header of a save in the slot (to see the
//                                                refusals)
//   oldsave enter <column> <row> <level>         on the strategic map: load that sector as "enter sector" does; SPACE
//                                                then goes to the tactical screen
//   oldsave report                               after an old V:R save is loaded: where its blocks began and what
//                                                came across (team, quests, facts, groups, militia, options)
//   gunpicture <gun> [<part> ...] [expect <file> ...|expect plain]
//                                                a new gun with those parts attached (default attachments
//                                                too): which parts are on and which pictures it is drawn from
//                                                in the description box and the zoomed sector inventory
//                                                (VRGunPictures.h), "plain" for 1.13's picture. FAULT in the
//                                                log: a part that does not attach, or not the pictures expected
//   itemfeatures <item>                          write to the log what an item has of the features 1.13 added after
//                                                V:R's branch: what it gives the robot, fire resistance, climbing with
//                                                it on the back, an explosion-proof pouch, a bloodied version,
//                                                cigarette, burial, hacking and administration modifiers, riot shield,
//                                                disease gear, traps, blood bags, the splint, soda, camera, missile;
//                                                also every default attachment and whether the attachment table lets
//                                                it on the item, what the item turns into (a folded stock), and the
//                                                values a built-in stock, foregrip or bipod carries
//   growth <profile> [<rolls>]                   write what the profile needs for a point of each stat and for its
//                                                next level (with 1.13's growth modifiers and V:R's level growth,
//                                                VRGrowth.h), then roll one chance at a time, 20000 times unless told
//                                                otherwise, for strength, marksmanship and the level, putting the gain
//                                                back after each roll: how often a roll succeeds, the rolls a point
//                                                costs now, and what it cost in the old game at the same chance
//   traitvalues                                  write the trait settings that V:R's Ranger and Demolitions numbers
//                                                went to: [Ranger], [Survival], [Throwing], [Demolitions], [Driver]
//   lua <chunk>                                  run a piece of Lua in the state of 1.13's tactical script
//                                                (Overhead.lua), as that script could, and write what it returns to
//                                                the log; e.g. "lua return ClosestPC(640)". The state exists once a
//                                                soldier has taken a step in the sector
//   drugsenses <profile>                         write to the log what V:R's kinds of drug effect do to a merc now:
//                                                sight range, tunnel vision (and the game's total), interrupts (and
//                                                the game's total), stealth, and how many turns he is blind
//   drugturns <profile> <turns>                  let drugs wear off as that many turns of the merc's would
//   drinkhours <hours>                           let 1.13's hourly look for drink and drugs run that many times
//   swapstate <profile>                          for a merc with two profiles: which one the soldier has, his partner
//                                                profile, the one the A.I.M. pages show, and how far gone he is
//   npcevents                                    write what the NPC system has asked to happen later to the log
//   placements                                   write the loaded map's placements that name a character to the log, with
//                                                whether a soldier stands for each and where the character's profile is
//   owners                                       write the sector's ownership markers to the log: tile, owner, group
//   armyelite                                    let the game create an elite soldier's entry as for a fight, and write
//                                                to the log whether a named character takes his place
//   npcevent <number>                            let such an event happen now (a fact, or 10000 + an action)
//   warp <minutes>                               move the game clock on; everything due in between happens
//   setfact <number> <0|1>                       set or clear a fact
//   mayuse <profile>                             write whether mercs may get into this vehicle
//   whereis <profile>                            write a profile's home sector, counter, last talk and life to the log
//   civlist                                      write every living civilian in the sector to the log, one line each
//   leaks <frequency> <maximum progress>         set the two Weekly Leaks options for this run (VRMendax.h)
//   special <profile>                            write what the special-enemy list gives a character to the log, with his
//                                                action points and damage resistance if he is in the sector
//   quicksave                                    quick-save, as alt+s does (the key is swallowed while a message
//                                                lies over the tactical screen, as at the start of a turn)
//   saveslot <slot> <description...>             save as SaveGame<slot>.sav (1 to 18; on the load screen key 9 picks slot 1) under that description
//   startbutton                                  press the start button of the "Initial Game Settings" screen as a mouse
//                                                click does (key ENTER starts the game without the screen's questions)
//   move <profile> <tile>                        put a character on a free tile near a tile
//   door <tile>                                  write to the log the door at this tile or beside it (as a scheduled
//                                                character looks for it): where it is, open or closed, locked or not,
//                                                which lock, and whether it is busy
//   path <profile> <tile>                        write to the log whether the game has a path for a character to a
//                                                tile, and its cost; nobody is moved
//   walk <profile> <tile>                        tell a character to walk to a tile, as a click sends a merc there
//   npcrecord <profile> <record>                 trigger a record of a character's NPC script
//   npcaction <profile> <action>                 carry out an NPC action code for a character
//   fact <number>                                write a fact's value to the log
//   morris                                       write Morris's scene in I10 to the log: its facts, Morris, and who stands
//                                                on the squad's and the prisoners' places (VRMorris.h)
//   hitat <tile> <life>                          whoever stands on the tile takes a gunshot wound of that size from the
//                                                first merc, without a shot being fired (no noise, no fight over it)
//   npcsaid <profile>                            write which records of a character's NPC script have been played
//   checkhour                                    make the current hour the one at which V:R's daily checks run
//   hourly                                       run V:R's hourly update once
//   emails                                       write the inbox to the log
//   viewdrag <dx> <dy> [<dx2> <dy2>]             a drag of the tactical view with the middle mouse button (VRViewDrag.h),
//                                                played through its own decisions instead of the mouse: a press in the
//                                                middle of the view, the mouse moved by dx, dy in ten frames (and on to
//                                                dx2, dy2 in ten more), the release; writes the view's centre before and
//                                                after, where it should be, whether the press became a drag and whether
//                                                1.13's middle click (Look) would follow
//   viewzoom <step>|check                        the zoom of the tactical view (VRZoom.h): set the step (1 to 3, held
//                                                to what the screen allows) with the view's centre kept, and write the
//                                                factor, the centre before and after and the part of the world shown;
//                                                "check": for the selected merc, his tile's screen point as 1.13's helper
//                                                gives it, the tile found back at that point, and his own screen point
//   quit                                         close the game
//
// <state> is one of
//   screen <NAME>[|<NAME>...]   that screen is shown (MAINMENU, INIT_OPTIONS, INTRO, LAPTOP, MAP,
//                               GAME, SAVE_LOAD, MSG_BOX, ... - see the table in VRTest.cpp)
//   msgbox / nomsgbox           a message box is open / none is open
//   flying                      the helicopter that brings the squad is on screen
//   landed                      on the tactical screen, and that helicopter has come and gone
//                               (holding ESC ends its run at once: until landed key ESC)
//   saveable                    on the map or tactical screen, and the game allows saving
//   compressing                 the player has time compression switched on
//   combat                      turn-based combat is on
//   ourturn                     turn-based combat is on and it is the player's turn (key d ends it)
//   theirturn                   turn-based combat is on and it is another team's turn
//   notalk                      no talk panel and no message box is open (key ESC closes a talk panel)
//   nospeech                    nobody is speaking and no line waits to be spoken (a merc's own lines open no
//                               talk panel, so "notalk" does not see them)
//
// <key> is a letter, a digit, or ENTER ESC SPACE TAB UP DOWN LEFT RIGHT PLUS MINUS F1..F12,
// optionally with alt+ ctrl+ or shift+ in front (alt+s).
//
// While a script runs, the log also gets a line for every hit and death in which a civilian is the
// victim or the attacker.
//
// A wait that runs out of time ends the test: the log gets a FAIL line and the game closes
// a few seconds later (the pause lets an outside script take a picture of the window).
// The last line of the log is "END ok" or "END fail".

// Called once per frame from GameLoop() (Ja2/gameloop.cpp).
void VRTestTick( void );

#endif
