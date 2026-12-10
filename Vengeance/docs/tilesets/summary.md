# V:R's tilesets and maps, measured (tileset_survey.py)

Stack: `vfs_config.VengeanceFixed.ini` (tileset table from the layer "Test Fixes"). Types a map can hold: 120 (0 to FIRSTSWITCHES), holding 2480 tiles in all.

## Tilesets

- Tilesets in the table: 61.
- Slots filled by a set's own file: 2701 of 7320 (the rest fall back to tileset 0).
- Distinct graphics by content: **643** (distinct file names: 643). Images in them: 13890; tiles the game can show of them (cut at each type's limit): **13791**.
- Their size: **14.8 MB** on disk; structure files: 326 distinct, 0.4 MB.
- One tileset today loads between 95 and 115 graphics, 1.9 to 2.7 MB (median 2.2 MB).
- Same graphic with different structure data in different sets: 20. Same name with different graphic: 6 names. Same graphic in type slots of different kinds: 40. Files named by the table and missing: 0.
- Tile index today: 42857 tiles in the database with NUM_P_ITEMS = 7 (40377 of them item, pointer and other non-map tiles). A merged set's 13791 map tiles plus those: **54168**, against 65,535 (and 64,000 is the code's "no tile" value).

| kind | type slots | tiles per slot | distinct graphics | most in one set | tiles | MB |
|---|---|---|---|---|---|---|
| ground texture | 9 | 35/37/49/50 | 74 | 9 | 2666 | 1.1 |
| cliff | 3 | 17 | 3 | 3 | 51 | 0.2 |
| object | 11 | 12/20 | 78 | 11 | 698 | 1.6 |
| object (tree) | 4 | 2/12 | 20 | 3 | 216 | 0.4 |
| object shadow | 10 | 12 | 71 | 10 | 609 | 0.4 |
| object shadow (tree) | 4 | 2/12 | 20 | 3 | 216 | 0.2 |
| wall | 4 | 65 | 47 | 4 | 2962 | 4.0 |
| door | 4 | 20 | 29 | 4 | 580 | 0.7 |
| door shadow | 4 | 20 | 27 | 4 | 540 | 0.1 |
| other | 2 | 2 | 2 | 2 | 3 | 0.0 |
| ground debris | 8 | 10 | 41 | 8 | 340 | 0.2 |
| road | 2 | 35/400 | 11 | 2 | 2006 | 1.4 |
| decoration | 4 | 10 | 13 | 4 | 115 | 0.2 |
| wall decal | 8 | 10 | 39 | 8 | 345 | 0.2 |
| floor | 5 | 1/8 | 24 | 5 | 185 | 0.1 |
| flat roof | 4 | 14 | 12 | 4 | 148 | 0.2 |
| slanted roof | 2 | 20 | 14 | 2 | 168 | 0.7 |
| on roof | 2 | 12 | 9 | 2 | 92 | 0.1 |
| interior furniture | 8 | 24 | 53 | 8 | 981 | 1.6 |
| interior (cave) | 1 | 24 | 17 | 1 | 293 | 0.5 |
| fence | 1 | 23 | 12 | 1 | 246 | 0.3 |
| fence shadow | 1 | 23 | 10 | 1 | 202 | 0.1 |
| vehicle | 2 | 12 | 16 | 2 | 166 | 0.8 |
| vehicle shadow | 2 | 12 | 15 | 2 | 160 | 0.2 |
| wreck | 2 | 10 | 2 | 2 | 20 | 0.0 |
| wreck shadow | 2 | 10 | 2 | 2 | 20 | 0.0 |
| blast debris | 4 | 10/40 | 14 | 4 | 168 | 0.5 |
| blast debris shadow | 2 | 10 | 11 | 2 | 105 | 0.1 |
| high roof | 2 | 15 | 1 | 1 | 14 | 0.0 |
| blood | 2 | 16 | 2 | 2 | 32 | 0.0 |
| switches | 1 | 21 | 1 | 1 | 21 | 0.0 |

## Maps

- Maps read: 278 (unreadable: 0).
- Tilesets used by at least one map: 54 of 61; unused: 15, 53, 55, 56, 57, 58, 59.
- Maps that use at least one tile whose type their tileset leaves to tileset 0: 257 of 278.
- Maps with tiles outside their graphic (a subindex above the images or the type's limit): 10; with a type that has no graphic at all: 2.
- Distinct graphics used by maps: 479 of 643; never used by any map: 164 (2.1 MB). Distinct tiles used: 8966.
- Most types used by one map: 73; most distinct tiles: 1052.
- Maps by the data layer that supplies them: Vengeance Core 275, Test Fixes 2, SLF Libs 1.
