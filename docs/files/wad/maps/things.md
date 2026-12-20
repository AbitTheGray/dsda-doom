# THINGS

The map's objects: player starts, monsters, items, decorations, polyobject spots.
Each record gives a position, an angle, a type (the "doomednum") and spawn flags; the Hexen format adds a thing ID, a height and a special with five arguments.
The lump is an array of fixed-size records with no header; the record size depends on the [map format](README.md#map-format-detection).

Read by: `P_LoadThings` (`p_setup.cpp`), which converts each record to the internal `mapthing_t` and hands it to `P_SpawnMapThing` (`p_mobj.cpp`); `PO_LoadThings` (`hexen/po_man.cpp`) reads the lump again for polyobjects.
UDMF maps have no `THINGS` lump: `P_LoadUDMFThings` reads the `thing` blocks of [TEXTMAP](textmap.md).

## Name and lookup

- Conventional name `THINGS`; found **by position**, marker +1, in the merged lump directory. The loader does not compare the name and, unlike `LINEDEFS` to `SECTORS`, does not check that the lump is in the marker's file.
- The name matters elsewhere: a lump at +1 named `TEXTMAP` (any case) in the marker's file makes the map UDMF, and `W_PWADMapsExist` and `dsda_CreateWadStats` find maps by a lump named `THINGS` (case ignored). Write `THINGS` in upper case.
- Duplicates: none possible. The marker found by name decides the file, and this lump is the one at its position.
- See [README.md](README.md#name-and-lookup).

## Layout: Doom format

`doom_mapthing_t` (`doomdata.hpp`), 10 bytes.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | int16 | `x`: map units. |
| 2 | 2 | int16 | `y`: map units. |
| 4 | 2 | int16 | `angle`: facing, in degrees: 0 faces +x, 90 faces +y (movement adds `finecosine` to x and `finesine` to y, `P_CompatiblePlayerThrust`, `p_user.cpp`). Cut to a multiple of 45 by integer division, towards zero (`Angle45 * (angle / 45)`, `P_SpawnMapThing`). |
| 6 | 2 | int16 | `type`: thing type number (doomednum), which selects the object; see [Variants](#variants). |
| 8 | 2 | int16 | `options`: spawn flags, `MapThingFlag` (below). |

## Layout: Hexen format

`hexen_mapthing_t` (`doomdata.hpp`), 20 bytes. Used for Hexen and for "Doom in Hexen" maps.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 2 | int16 | `tid`: thing ID, for scripts and specials. |
| 2 | 2 | int16 | `x`: map units. |
| 4 | 2 | int16 | `y`: map units. |
| 6 | 2 | int16 | `height`: map units above the floor (or below the ceiling, for things that spawn on the ceiling). In the Hexen game a thing with `FloatBob` is also spawned this high above the floor (`P_SpawnMobj`), and the value is kept in `special1`. |
| 8 | 2 | int16 | `angle`: facing, in degrees, as in the Doom format. Things that count as kills are cut to a multiple of 45 the same way; other things keep 256 steps (`((angle << 8) / 360) << 24`). For polyobject spots, the polyobject number. |
| 10 | 2 | int16 | `type`: thing type number. |
| 12 | 2 | int16 | `options`: spawn flags, `MapThingFlag` (below). |
| 14 | 1 | uint8 | `special`: line special run when the thing triggers it. |
| 15 | 5 | uint8 x 5 | `arg1` to `arg5`: the special's arguments. |

The lump record count is `lump length / record size`, rounded down; a trailing partial record is ignored.
`P_LoadThings` hands the records to `P_SpawnMapThing` one by one, in lump order.

## Types the loader handles itself

`P_SpawnMapThing` (`p_mobj.cpp`) tests these type numbers before it looks a type up in the thing table (`P_FindDoomedNum`).
All but the last four are tested **before** the skill and game-mode check (`P_ShouldSpawnMapThing`), so the spawn flags do not filter them.

| Type | Where | What happens |
| --- | --- | --- |
| 0 | not the Hexen game | Skipped. |
| 4001 to 4004 (`DoomEdNumPlayer5` to `DoomEdNumPlayer8`) | not the Hexen game | Skipped: player 5 to 8 starts. |
| 11 | all | Deathmatch start: stored, not spawned (see below). |
| 3000 | Hexen game (`hexen_map_format`; `dn_polyanchor` in `dsda/map_format.cpp`) | Polyobject anchor; the angle is the polyobject number. Not spawned; `PO_LoadThings` reads it. |
| 3001, 3002 | Hexen game | Polyobject spawn spot: 3001 plain, 3002 crushing. Counted (`PO_Detect`), not spawned. |
| 9300 | Doom in Hexen (`zdoom_map_format`) | Polyobject anchor, as 3000. |
| 9301 to 9303 | Doom in Hexen | Polyobject spawn spot: 9301 plain, 9302 crushing, 9303 crushing and hurting. |
| 1 to 4 | all | Player 1 to 4 start. |
| 9100 to 9103 | `map_format.hexen`: `hexen_map_format` and `zdoom_map_format`, so the Hexen game and Doom in Hexen | Player 5 to 8 start. Only the Hexen game has more than 4 players (`g_maxplayers` 8). |
| 1200 to 1299 | Heretic | Ambient sound number `type - 1200` (`P_AddAmbientSfx`); not spawned. |
| 56 | Heretic | Boss spot (`P_AddBossSpot`), with the angle cut to a multiple of 45; not spawned. |
| 1400 to 1409 | `map_format.hexen` (the Hexen game and Doom in Hexen) | Sets the sound sequence of the sector under the thing to `type - 1400`; not spawned. |
| 14001 to 14064 | not Heretic or Hexen; after the flag check | Spawned as type 14064 (ambient sound) with sound number `type - 14000`. |
| 14065 | the same | Spawned as type 14064 with sound number `arg1`. |
| 14100 to 14164 | the same | Spawned as type 14164 (music changer) with music number `type - 14100`. |
| 14165 | the same, Doom in Hexen only | Spawned as type 14164 with music number `arg1`, clamped to 0...64. |

Polyobject types are recognised only where `map_format.polyobjs` is set: 3000 to 3002 with `hexen_map_format`, 9300 to 9303 with `zdoom_map_format`. Elsewhere these numbers are ordinary thing types; in Doom, 3001 and 3002 are the imp and the demon (`MobjType::Troop`, `MobjType::Sergeant`; `mobjinfo` in `info.cpp`).

### Player starts

A player start is stored in `playerstarts[arg1][player]` (`P_TrySpawnPlayer`; a start with an `arg1` outside 0...7 is not stored, see [Compatibility.md](../../../../Compatibility.md)); the stored copy is used to spawn the player again (rebirth in co-op, `G_DoReborn` and `Hexen_G_DoReborn` in `g_game.cpp`).
In the Doom format `arg1` is always 0.
In Hexen a level exit names the `arg1` to arrive at; one outside 0...7 arrives at 0 (`G_DoTeleportNewMap`, `g_game.cpp`).

Unless the game is deathmatch, the start also spawns the player at once (`P_SpawnPlayer`), if:

- that player is in the game (`playeringame`); and
- `arg1` is 0 (Doom and Hexen formats), or equals the position the previous map was left with (`leave_data.position`, Doom in Hexen).

**Two starts for the same player:** each one met in the lump spawns that player again, and each one overwrites the stored start.
So, among the starts with the same `arg1`, the **last** one in the lump wins: the player is controlled through the object spawned last (`player->mo`) and is reborn there.
The objects spawned by the earlier starts stay in the map, still linked to the same player (`mobj->player`).

Helper dogs: in a single-player game with `dogs` helpers (the `player_helpers` option), the first start of players 2 to 1 + `dogs` spawns a friendly helper instead (`MobjType::Dogs`, or the DEHACKED helper type); that start is not stored.

**Deathmatch:** no start spawns a player. After all things are loaded, `G_DeathMatchSpawnPlayer` (`g_game.cpp`) puts each player at a random deathmatch start (type 11) that is free, trying 20 times and then falling back to the player's own start. Fewer deathmatch starts than `g_maxplayers` (4, or 8 in Hexen) is fatal: `G_DeathMatchSpawnPlayer: Only N deathmatch spots, M required`.

## Spawn flags (`options`)

The 16-bit field is read as a **signed** `short` and widened to the 32-bit `MapThingFlag` (`doomdata.hpp`), so bit 15 also sets bits 16 to 31 (as upstream's `int` did).
Bits 4 to 8 mean different things in the two formats, so the enum has two names for some values.

| Bit | `MapThingFlag` (Doom format) | `MapThingFlag` (Hexen format) |
| --- | --- | --- |
| 0 | `Easy` | `Easy` |
| 1 | `Normal` | `Normal` |
| 2 | `Hard` | `Hard` |
| 3 | `Ambush` | `Ambush` |
| 4 | `NotSingle` | `Dormant` |
| 5 | `NotDm` | `Fighter` |
| 6 | `NotCoop` | `Cleric` |
| 7 | `Friend` | `Mage` |
| 8 | `Reserved` | `GSingle` |
| 9 | - | `GCoop` |
| 10 | - | `GDeathmatch` |
| 11 | - | `Translucent` (Doom in Hexen only) |
| 12 | - | `Invisible` (Doom in Hexen only) |
| 13 | - | `Friendly` (Doom in Hexen only) |
| 14 | - | `StandStill` (never read) |
| 15 | - | `CountSecret` (Doom in Hexen only) |

Bits 16 to 20 (`Skill1` to `Skill5`) are not lump bits, but the sign extension above sets them (and bits 21 to 31) whenever bit 15 is set; that thing then passes every skill check. Otherwise `P_LoadThings` sets them from bits 0 to 2: `Easy` -> `Skill1` and `Skill2`, `Normal` -> `Skill3`, `Hard` -> `Skill4` and `Skill5`.
The spawn check (`P_ShouldSpawnMapThing`, `p_mobj.cpp`) tests the `SkillN` bit of the current skill, not bits 0 to 2.

How the other bits are used:

- Doom format: `NotSingle`, `NotDm` and `NotCoop` keep the thing out of that game mode. `Friend` is the MBF friend flag (its use in `P_SpawnMapThing` was not checked in detail).
- Hexen format: the thing spawns only if one of `GSingle`, `GCoop`, `GDeathmatch` matches the game mode; in the Hexen game it also needs the bit of the player's class (`Fighter`, `Cleric`, `Mage`). `Dormant` spawns it dormant.
- Doom in Hexen (`map_format.zdoom`): `Translucent`, `Invisible`, `CountSecret` and `Friendly` (instead of `Friend`) are applied by `P_SpawnMapThing`. `StandStill` is not supported (see [doom_in_hexen.md](../../../doom_in_hexen.md)).

## Variants

| Game / format | Record | Notes |
| --- | --- | --- |
| Doom, Heretic (Doom format) | `doom_mapthing_t` | `tid`, `height`, `special` and the arguments are 0. |
| Hexen (always Hexen format) | `hexen_mapthing_t` | Polyobject anchor 3000, spawn spots 3001 and 3002. |
| Doom with `BEHAVIOR` ("Doom in Hexen") | `hexen_mapthing_t` | Polyobject anchor 9300, spawn spots 9301 to 9303. |
| UDMF | none | See [textmap.md](textmap.md); flags come from UDMF keys. |

Which type numbers exist: [things_and_specials.md](../../../things_and_specials.md#thing-types).

## Limits and validation

- An empty lump (less than one record) is fatal: `P_LoadThings: no things in level`.
- Positions, angles and types are not range-checked by the loader.
- Doom format only (`!map_format.hexen`): when `demo_compatibility` is on, or the complevel is at least `Lxdoom1` and the `Reserved` bit (8) is set, `P_SpawnMapThing` keeps only `Skill1` to `Skill5`, `Ambush` and `NotSingle` and drops every other bit. Skill bits set by a sign-extended bit 15 survive this. Outside `demo_compatibility` it logs `P_SpawnMapThing: correcting bad flags`. This is the MBF rule for editors that wrote garbage in the unused bits.
- Doom and Heretic (not the Hexen game): type 0 and player starts 5 to 8 (`DoomEdNumPlayer5` to `DoomEdNumPlayer8`) are skipped.
- Types 64 to 69, 71, 84, 88 and 89 are skipped outside Doom II (`P_IsDoomnumAllowed`).
- Deathmatch starts (type 11): no limit, except that with `compatibility` on only the first 10 are kept.
- A player in the game with no start is fatal after all things are spawned: `P_SetupLevel: missing player N start`.

## Quirks

- In the BFG Edition, with `allow_incompatibility`, a Wolfenstein SS (84) is replaced by a Former Human (3004) (`P_PostProcessMapThing`).
- Polyobject things are read twice: `P_LoadThings` does not spawn them but counts the spawn spots (`PO_Detect`); then `PO_LoadThings` reads the lump again as 20-byte records and builds the polyobjects.
