# DEHACKED strings and music names

The names a [DEHACKED or BEX patch](dehacked.md) can use to change texts and music, with the original values that a `Text` block matches.
The tables below were generated with a script from `DehNames` (`d_deh.cpp`), `English` (`d_englsh.hpp`), the order of `GameTextId` (`dstrings.hpp`) and `doom_S_music` (`sounds.cpp`).
Sprite and sound names are not repeated here: see [sound-names.md](../sound/sound-names.md) for the sounds, and `doom_sprnames` in `info.cpp` for the sprites.

## How the tables are used

| Block | Matches | Against |
| --- | --- | --- |
| `[STRINGS]` | The key, whole, ignoring case (`stricmp`, `deh_procStringSub`). | The **Key** column below, then the rows of `deh_strlookup` on [dehacked.md](dehacked.md#strings). |
| `Text FROM TO`, when the old text is not a sprite, sound or music name (those are tried first) | The old text, whole, ignoring case (`stricmp`, `deh_procStringSub`). | The **Original text** column below, then the defaults of `deh_strlookup`. |
| `[MUSIC]` | The key's first 6 characters, ignoring case (`dsda_GetOriginalMusicIndex`). | The **Name** column of [Music names](#music-names). |
| `Text FROM TO` (both lengths 6 or less) | The old text, whole, ignoring case, if no sound matched first (`dsda_GetDehMusicIndex`); a name already renamed by an earlier `Text` block is skipped. | The music's **current** name: the **Name** column of [Music names](#music-names), or the new name if a `[MUSIC]` block renamed it earlier. |

- The original text is always the English one from `English`, whatever earlier patches changed. A later `Text` block with the same old text therefore replaces the same text again; the last one wins.
- In the original texts below, `\n` stands for a line break. In a `Text` block it is a real line break (one LF character, counted in `FROM`); `\n` written as two characters does not match it. In `[STRINGS]` and in the new text of a `Text` block, `\n` (or `\N`) is turned into a line break.

## Texts

285 keys; 10 texts have no key (listed after the table).
The rows are in `GameTextId` order.

| Key | Text (`GameTextId`) | Original text |
| --- | --- | --- |
| `PRESSKEY` | `PressKey` | `press a key.` |
| `PRESSYN` | `PressYesNo` | `press y or n.` |
| `QUITMSG` | `QuitMessage` | `are you sure you want to\nquit this great game?` |
| `QUITMSG1` | `QuitMessage1` | `please don't leave, there's more\ndemons to toast!` |
| `QUITMSG2` | `QuitMessage2` | `let's beat it -- this is turning\ninto a bloodbath!` |
| `QUITMSG3` | `QuitMessage3` | `i wouldn't leave if i were you.\ndos is much worse.` |
| `QUITMSG4` | `QuitMessage4` | `you're trying to say you like dos\nbetter than me, right?` |
| `QUITMSG5` | `QuitMessage5` | `don't leave yet -- there's a\ndemon around that corner!` |
| `QUITMSG6` | `QuitMessage6` | `ya know, next time you come in here\ni'm gonna toast ya.` |
| `QUITMSG7` | `QuitMessage7` | `go ahead and leave. see if i care.` |
| `QUITMSG8` | `QuitMessage8` | `you want to quit?\nthen, thou hast lost an eighth!` |
| `QUITMSG9` | `QuitMessage9` | `don't go now, there's a \ndimensional shambler waiting\nat the dos prompt!` |
| `QUITMSG10` | `QuitMessage10` | `get outta here and go back\nto your boring programs.` |
| `QUITMSG11` | `QuitMessage11` | `if i were your boss, i'd \n deathmatch ya in a minute!` |
| `QUITMSG12` | `QuitMessage12` | `look, bud. you leave now\nand you forfeit your body count!` |
| `QUITMSG13` | `QuitMessage13` | `just leave. when you come\nback, i'll be waiting with a bat.` |
| `QUITMSG14` | `QuitMessage14` | `you're lucky i don't smack\nyou for thinking about leaving.` |
| `QSAVESPOT` | `QuickSaveSpot` | `you haven't picked a quicksave slot yet!\n\npress a key.` |
| `SAVEDEAD` | `SaveDead` | `you can't save if you aren't playing!\n\npress a key.` |
| `NEWGAME` | `NewGame` | `you can't start a new game\nwhile in a network game.\n\npress a key.` |
| `RESTARTLEVEL` | `RestartLevel` | `restart the level?\n\npress y or n.` |
| `NIGHTMARE` | `Nightmare` | `are you sure? this skill level\nisn't even remotely fair.\n\npress y or n.` |
| `SWSTRING` | `SharewareString` | `this is the shareware version of doom.\n\nyou need to order the entire trilogy.\n\npress a key.` |
| `MSGOFF` | `MessagesOff` | `Messages OFF` |
| `MSGON` | `MessagesOn` | `Messages ON` |
| `NETEND` | `NetEnd` | `you can't end a netgame!\n\npress a key.` |
| `ENDGAME` | `EndGame` | `are you sure you want to end the game?\n\npress y or n.` |
| `DOSY` | `DosY` | `(press y to quit)` |
| `DETAILHI` | `DetailHigh` | `High detail` |
| `DETAILLO` | `DetailLow` | `Low detail` |
| `GAMMALVL0` | `GammaLevel0` | `Gamma correction OFF` |
| `GAMMALVL1` | `GammaLevel1` | `Gamma correction level 1` |
| `GAMMALVL2` | `GammaLevel2` | `Gamma correction level 2` |
| `GAMMALVL3` | `GammaLevel3` | `Gamma correction level 3` |
| `GAMMALVL4` | `GammaLevel4` | `Gamma correction level 4` |
| `EMPTYSTRING` | `EmptyString` | `empty slot` |
| `GOTARMOR` | `GotArmor` | `Picked up the armor.` |
| `GOTMEGA` | `GotMega` | `Picked up the MegaArmor!` |
| `GOTHTHBONUS` | `GotHealthBonus` | `Picked up a health bonus.` |
| `GOTARMBONUS` | `GotArmorBonus` | `Picked up an armor bonus.` |
| `GOTSTIM` | `GotStimpack` | `Picked up a stimpack.` |
| `GOTMEDINEED` | `GotMedikitNeeded` | `Picked up a medikit that you REALLY need!` |
| `GOTMEDIKIT` | `GotMedikit` | `Picked up a medikit.` |
| `GOTSUPER` | `GotSuper` | `Supercharge!` |
| `GOTBLUECARD` | `GotBlueCard` | `Picked up a blue keycard.` |
| `GOTYELWCARD` | `GotYellowCard` | `Picked up a yellow keycard.` |
| `GOTREDCARD` | `GotRedCard` | `Picked up a red keycard.` |
| `GOTBLUESKUL` | `GotBlueSkull` | `Picked up a blue skull key.` |
| `GOTYELWSKUL` | `GotYellowSkull` | `Picked up a yellow skull key.` |
| `GOTREDSKULL` | `GotRedSkull` | `Picked up a red skull key.` |
| `GOTINVUL` | `GotInvulnerability` | `Invulnerability!` |
| `GOTBERSERK` | `GotBerserk` | `Berserk!` |
| `GOTINVIS` | `GotInvisibility` | `Partial Invisibility` |
| `GOTSUIT` | `GotSuit` | `Radiation Shielding Suit` |
| `GOTMAP` | `GotMap` | `Computer Area Map` |
| `GOTVISOR` | `GotVisor` | `Light Amplification Visor` |
| `GOTMSPHERE` | `GotMegaSphere` | `MegaSphere!` |
| `GOTCLIP` | `GotClip` | `Picked up a clip.` |
| `GOTCLIPBOX` | `GotClipBox` | `Picked up a box of bullets.` |
| `GOTROCKET` | `GotRocket` | `Picked up a rocket.` |
| `GOTROCKBOX` | `GotRocketBox` | `Picked up a box of rockets.` |
| `GOTCELL` | `GotCell` | `Picked up an energy cell.` |
| `GOTCELLBOX` | `GotCellBox` | `Picked up an energy cell pack.` |
| `GOTSHELLS` | `GotShells` | `Picked up 4 shotgun shells.` |
| `GOTSHELLBOX` | `GotShellBox` | `Picked up a box of shotgun shells.` |
| `GOTBACKPACK` | `GotBackpack` | `Picked up a backpack full of ammo!` |
| `GOTBFG9000` | `GotBfg9000` | `You got the BFG9000!  Oh, yes.` |
| `GOTCHAINGUN` | `GotChaingun` | `You got the chaingun!` |
| `GOTCHAINSAW` | `GotChainsaw` | `A chainsaw!  Find some meat!` |
| `GOTLAUNCHER` | `GotLauncher` | `You got the rocket launcher!` |
| `GOTPLASMA` | `GotPlasma` | `You got the plasma gun!` |
| `GOTSHOTGUN` | `GotShotgun` | `You got the shotgun!` |
| `GOTSHOTGUN2` | `GotShotgun2` | `You got the super shotgun!` |
| `BETA_BONUS3` | `BetaBonus3` | `Picked up an evil sceptre.` |
| `BETA_BONUS4` | `BetaBonus4` | `Picked up an unholy bible.` |
| `PD_BLUEO` | `DoorBlueObject` | `You need a blue key to activate this object` |
| `PD_REDO` | `DoorRedObject` | `You need a red key to activate this object` |
| `PD_YELLOWO` | `DoorYellowObject` | `You need a yellow key to activate this object` |
| `PD_BLUEK` | `DoorBlueKey` | `You need a blue key to open this door` |
| `PD_REDK` | `DoorRedKey` | `You need a red key to open this door` |
| `PD_YELLOWK` | `DoorYellowKey` | `You need a yellow key to open this door` |
| `PD_BLUEC` | `DoorBlueCard` | `You need a blue card to open this door` |
| `PD_REDC` | `DoorRedCard` | `You need a red card to open this door` |
| `PD_YELLOWC` | `DoorYellowCard` | `You need a yellow card to open this door` |
| `PD_BLUES` | `DoorBlueSkull` | `You need a blue skull to open this door` |
| `PD_REDS` | `DoorRedSkull` | `You need a red skull to open this door` |
| `PD_YELLOWS` | `DoorYellowSkull` | `You need a yellow skull to open this door` |
| `PD_ANY` | `DoorAny` | `Any key will open this door` |
| `PD_ALL3` | `DoorAll3` | `You need all three keys to open this door` |
| `PD_ALL6` | `DoorAll6` | `You need all six keys to open this door` |
| `GGSAVED` | `GameSaved` | `game saved.` |
| `HUSTR_MSGU` | `HudStringMessageUnsent` | `[Message unsent]` |
| `HUSTR_E1M1` | `HudStringE1M1` | `E1M1: Hangar` |
| `HUSTR_E1M2` | `HudStringE1M2` | `E1M2: Nuclear Plant` |
| `HUSTR_E1M3` | `HudStringE1M3` | `E1M3: Toxin Refinery` |
| `HUSTR_E1M4` | `HudStringE1M4` | `E1M4: Command Control` |
| `HUSTR_E1M5` | `HudStringE1M5` | `E1M5: Phobos Lab` |
| `HUSTR_E1M6` | `HudStringE1M6` | `E1M6: Central Processing` |
| `HUSTR_E1M7` | `HudStringE1M7` | `E1M7: Computer Station` |
| `HUSTR_E1M8` | `HudStringE1M8` | `E1M8: Phobos Anomaly` |
| `HUSTR_E1M9` | `HudStringE1M9` | `E1M9: Military Base` |
| `HUSTR_E2M1` | `HudStringE2M1` | `E2M1: Deimos Anomaly` |
| `HUSTR_E2M2` | `HudStringE2M2` | `E2M2: Containment Area` |
| `HUSTR_E2M3` | `HudStringE2M3` | `E2M3: Refinery` |
| `HUSTR_E2M4` | `HudStringE2M4` | `E2M4: Deimos Lab` |
| `HUSTR_E2M5` | `HudStringE2M5` | `E2M5: Command Center` |
| `HUSTR_E2M6` | `HudStringE2M6` | `E2M6: Halls of the Damned` |
| `HUSTR_E2M7` | `HudStringE2M7` | `E2M7: Spawning Vats` |
| `HUSTR_E2M8` | `HudStringE2M8` | `E2M8: Tower of Babel` |
| `HUSTR_E2M9` | `HudStringE2M9` | `E2M9: Fortress of Mystery` |
| `HUSTR_E3M1` | `HudStringE3M1` | `E3M1: Hell Keep` |
| `HUSTR_E3M2` | `HudStringE3M2` | `E3M2: Slough of Despair` |
| `HUSTR_E3M3` | `HudStringE3M3` | `E3M3: Pandemonium` |
| `HUSTR_E3M4` | `HudStringE3M4` | `E3M4: House of Pain` |
| `HUSTR_E3M5` | `HudStringE3M5` | `E3M5: Unholy Cathedral` |
| `HUSTR_E3M6` | `HudStringE3M6` | `E3M6: Mt. Erebus` |
| `HUSTR_E3M7` | `HudStringE3M7` | `E3M7: Limbo` |
| `HUSTR_E3M8` | `HudStringE3M8` | `E3M8: Dis` |
| `HUSTR_E3M9` | `HudStringE3M9` | `E3M9: Warrens` |
| `HUSTR_E4M1` | `HudStringE4M1` | `E4M1: Hell Beneath` |
| `HUSTR_E4M2` | `HudStringE4M2` | `E4M2: Perfect Hatred` |
| `HUSTR_E4M3` | `HudStringE4M3` | `E4M3: Sever The Wicked` |
| `HUSTR_E4M4` | `HudStringE4M4` | `E4M4: Unruly Evil` |
| `HUSTR_E4M5` | `HudStringE4M5` | `E4M5: They Will Repent` |
| `HUSTR_E4M6` | `HudStringE4M6` | `E4M6: Against Thee Wickedly` |
| `HUSTR_E4M7` | `HudStringE4M7` | `E4M7: And Hell Followed` |
| `HUSTR_E4M8` | `HudStringE4M8` | `E4M8: Unto The Cruel` |
| `HUSTR_E4M9` | `HudStringE4M9` | `E4M9: Fear` |
| `HUSTR_1` | `HudString1` | `level 1: entryway` |
| `HUSTR_2` | `HudString2` | `level 2: underhalls` |
| `HUSTR_3` | `HudString3` | `level 3: the gantlet` |
| `HUSTR_4` | `HudString4` | `level 4: the focus` |
| `HUSTR_5` | `HudString5` | `level 5: the waste tunnels` |
| `HUSTR_6` | `HudString6` | `level 6: the crusher` |
| `HUSTR_7` | `HudString7` | `level 7: dead simple` |
| `HUSTR_8` | `HudString8` | `level 8: tricks and traps` |
| `HUSTR_9` | `HudString9` | `level 9: the pit` |
| `HUSTR_10` | `HudString10` | `level 10: refueling base` |
| `HUSTR_11` | `HudString11` | `level 11: 'o' of destruction!` |
| `HUSTR_12` | `HudString12` | `level 12: the factory` |
| `HUSTR_13` | `HudString13` | `level 13: downtown` |
| `HUSTR_14` | `HudString14` | `level 14: the inmost dens` |
| `HUSTR_15` | `HudString15` | `level 15: industrial zone` |
| `HUSTR_16` | `HudString16` | `level 16: suburbs` |
| `HUSTR_17` | `HudString17` | `level 17: tenements` |
| `HUSTR_18` | `HudString18` | `level 18: the courtyard` |
| `HUSTR_19` | `HudString19` | `level 19: the citadel` |
| `HUSTR_20` | `HudString20` | `level 20: gotcha!` |
| `HUSTR_21` | `HudString21` | `level 21: nirvana` |
| `HUSTR_22` | `HudString22` | `level 22: the catacombs` |
| `HUSTR_23` | `HudString23` | `level 23: barrels o' fun` |
| `HUSTR_24` | `HudString24` | `level 24: the chasm` |
| `HUSTR_25` | `HudString25` | `level 25: bloodfalls` |
| `HUSTR_26` | `HudString26` | `level 26: the abandoned mines` |
| `HUSTR_27` | `HudString27` | `level 27: monster condo` |
| `HUSTR_28` | `HudString28` | `level 28: the spirit world` |
| `HUSTR_29` | `HudString29` | `level 29: the living end` |
| `HUSTR_30` | `HudString30` | `level 30: icon of sin` |
| `HUSTR_31` | `HudString31` | `level 31: wolfenstein` |
| `HUSTR_32` | `HudString32` | `level 32: grosse` |
| `HUSTR_33` | `HudString33` | `level 33: betray` |
| `PHUSTR_1` | `PlutoniaHudString1` | `level 1: congo` |
| `PHUSTR_2` | `PlutoniaHudString2` | `level 2: well of souls` |
| `PHUSTR_3` | `PlutoniaHudString3` | `level 3: aztec` |
| `PHUSTR_4` | `PlutoniaHudString4` | `level 4: caged` |
| `PHUSTR_5` | `PlutoniaHudString5` | `level 5: ghost town` |
| `PHUSTR_6` | `PlutoniaHudString6` | `level 6: baron's lair` |
| `PHUSTR_7` | `PlutoniaHudString7` | `level 7: caughtyard` |
| `PHUSTR_8` | `PlutoniaHudString8` | `level 8: realm` |
| `PHUSTR_9` | `PlutoniaHudString9` | `level 9: abattoire` |
| `PHUSTR_10` | `PlutoniaHudString10` | `level 10: onslaught` |
| `PHUSTR_11` | `PlutoniaHudString11` | `level 11: hunted` |
| `PHUSTR_12` | `PlutoniaHudString12` | `level 12: speed` |
| `PHUSTR_13` | `PlutoniaHudString13` | `level 13: the crypt` |
| `PHUSTR_14` | `PlutoniaHudString14` | `level 14: genesis` |
| `PHUSTR_15` | `PlutoniaHudString15` | `level 15: the twilight` |
| `PHUSTR_16` | `PlutoniaHudString16` | `level 16: the omen` |
| `PHUSTR_17` | `PlutoniaHudString17` | `level 17: compound` |
| `PHUSTR_18` | `PlutoniaHudString18` | `level 18: neurosphere` |
| `PHUSTR_19` | `PlutoniaHudString19` | `level 19: nme` |
| `PHUSTR_20` | `PlutoniaHudString20` | `level 20: the death domain` |
| `PHUSTR_21` | `PlutoniaHudString21` | `level 21: slayer` |
| `PHUSTR_22` | `PlutoniaHudString22` | `level 22: impossible mission` |
| `PHUSTR_23` | `PlutoniaHudString23` | `level 23: tombstone` |
| `PHUSTR_24` | `PlutoniaHudString24` | `level 24: the final frontier` |
| `PHUSTR_25` | `PlutoniaHudString25` | `level 25: the temple of darkness` |
| `PHUSTR_26` | `PlutoniaHudString26` | `level 26: bunker` |
| `PHUSTR_27` | `PlutoniaHudString27` | `level 27: anti-christ` |
| `PHUSTR_28` | `PlutoniaHudString28` | `level 28: the sewers` |
| `PHUSTR_29` | `PlutoniaHudString29` | `level 29: odyssey of noises` |
| `PHUSTR_30` | `PlutoniaHudString30` | `level 30: the gateway of hell` |
| `PHUSTR_31` | `PlutoniaHudString31` | `level 31: cyberden` |
| `PHUSTR_32` | `PlutoniaHudString32` | `level 32: go 2 it` |
| `THUSTR_1` | `TntHudString1` | `level 1: system control` |
| `THUSTR_2` | `TntHudString2` | `level 2: human bbq` |
| `THUSTR_3` | `TntHudString3` | `level 3: power control` |
| `THUSTR_4` | `TntHudString4` | `level 4: wormhole` |
| `THUSTR_5` | `TntHudString5` | `level 5: hanger` |
| `THUSTR_6` | `TntHudString6` | `level 6: open season` |
| `THUSTR_7` | `TntHudString7` | `level 7: prison` |
| `THUSTR_8` | `TntHudString8` | `level 8: metal` |
| `THUSTR_9` | `TntHudString9` | `level 9: stronghold` |
| `THUSTR_10` | `TntHudString10` | `level 10: redemption` |
| `THUSTR_11` | `TntHudString11` | `level 11: storage facility` |
| `THUSTR_12` | `TntHudString12` | `level 12: crater` |
| `THUSTR_13` | `TntHudString13` | `level 13: nukage processing` |
| `THUSTR_14` | `TntHudString14` | `level 14: steel works` |
| `THUSTR_15` | `TntHudString15` | `level 15: dead zone` |
| `THUSTR_16` | `TntHudString16` | `level 16: deepest reaches` |
| `THUSTR_17` | `TntHudString17` | `level 17: processing area` |
| `THUSTR_18` | `TntHudString18` | `level 18: mill` |
| `THUSTR_19` | `TntHudString19` | `level 19: shipping/respawning` |
| `THUSTR_20` | `TntHudString20` | `level 20: central processing` |
| `THUSTR_21` | `TntHudString21` | `level 21: administration center` |
| `THUSTR_22` | `TntHudString22` | `level 22: habitat` |
| `THUSTR_23` | `TntHudString23` | `level 23: lunar mining project` |
| `THUSTR_24` | `TntHudString24` | `level 24: quarry` |
| `THUSTR_25` | `TntHudString25` | `level 25: baron's den` |
| `THUSTR_26` | `TntHudString26` | `level 26: ballistyx` |
| `THUSTR_27` | `TntHudString27` | `level 27: mount pain` |
| `THUSTR_28` | `TntHudString28` | `level 28: heck` |
| `THUSTR_29` | `TntHudString29` | `level 29: river styx` |
| `THUSTR_30` | `TntHudString30` | `level 30: last call` |
| `THUSTR_31` | `TntHudString31` | `level 31: pharaoh` |
| `THUSTR_32` | `TntHudString32` | `level 32: caribbean` |
| `AMSTR_FOLLOWON` | `AutomapStringFollowOn` | `Follow Mode ON` |
| `AMSTR_FOLLOWOFF` | `AutomapStringFollowOff` | `Follow Mode OFF` |
| `AMSTR_GRIDON` | `AutomapStringGridOn` | `Grid ON` |
| `AMSTR_GRIDOFF` | `AutomapStringGridOff` | `Grid OFF` |
| `AMSTR_MARKEDSPOT` | `AutomapStringMarkedSpot` | `Marked Spot` |
| `AMSTR_MARKSCLEARED` | `AutomapStringMarksCleared` | `All Marks Cleared` |
| `STSTR_MUS` | `StatusStringMusic` | `Music Change` |
| `STSTR_NOMUS` | `StatusStringNoMusic` | `IMPOSSIBLE SELECTION` |
| `STSTR_DQDON` | `StatusStringDqdOn` | `Degreelessness Mode On` |
| `STSTR_DQDOFF` | `StatusStringDqdOff` | `Degreelessness Mode Off` |
| `STSTR_KFAADDED` | `StatusStringKfaAdded` | `Very Happy Ammo Added` |
| `STSTR_FAADDED` | `StatusStringFaAdded` | `Ammo (no keys) Added` |
| `STSTR_NCON` | `StatusStringNoClipOn` | `No Clipping Mode ON` |
| `STSTR_NCOFF` | `StatusStringNoClipOff` | `No Clipping Mode OFF` |
| `STSTR_BEHOLD` | `StatusStringBehold` | `inVuln, Str, Inviso, Rad, Allmap, or Lite-amp` |
| `STSTR_BEHOLDX` | `StatusStringBeholdX` | `Power-up Toggled` |
| `STSTR_CHOPPERS` | `StatusStringChoppers` | `... doesn't suck - GM` |
| `STSTR_CLEV` | `StatusStringChangeLevel` | `Changing Level...` |
| `STSTR_COMPON` | `StatusStringCompatibilityOn` | `Compatibility Mode On` |
| `STSTR_COMPOFF` | `StatusStringCompatibilityOff` | `Compatibility Mode Off` |
| `E1TEXT` | `Episode1Text` | `Once you beat the big badasses and\nclean out the moon base you're supposed\nto win, aren't you? Aren't you? Where's\nyour fat reward and ticket home? What\nthe hell is this? It's not supposed to\nend this way!\n\nIt stinks like rotten meat, but looks\nlike the lost Deimos base.  Looks like\nyou're stuck on The Shores of Hell.\nThe only way out is through.\n\nTo continue the DOOM experience, play\nThe Shores of Hell and its amazing\nsequel, Inferno!\n` |
| `E2TEXT` | `Episode2Text` | `You've done it! The hideous cyber-\ndemon lord that ruled the lost Deimos\nmoon base has been slain and you\nare triumphant! But ... where are\nyou? You clamber to the edge of the\nmoon and look down to see the awful\ntruth.\n\nDeimos floats above Hell itself!\nYou've never heard of anyone escaping\nfrom Hell, but you'll make the bastards\nsorry they ever heard of you! Quickly,\nyou rappel down to  the surface of\nHell.\n\nNow, it's on to the final chapter of\nDOOM! -- Inferno.` |
| `E3TEXT` | `Episode3Text` | `The loathsome spiderdemon that\nmasterminded the invasion of the moon\nbases and caused so much death has had\nits ass kicked for all time.\n\nA hidden doorway opens and you enter.\nYou've proven too tough for Hell to\ncontain, and now Hell at last plays\nfair -- for you emerge from the door\nto see the green fields of Earth!\nHome at last.\n\nYou wonder what's been happening on\nEarth while you were battling evil\nunleashed. It's good that no Hell-\nspawn could have come through that\ndoor with you ...` |
| `E4TEXT` | `Episode4Text` | `the spider mastermind must have sent forth\nits legions of hellspawn before your\nfinal confrontation with that terrible\nbeast from hell.  but you stepped forward\nand brought forth eternal damnation and\nsuffering upon the horde as a true hero\nwould in the face of something so evil.\n\nbesides, someone was gonna pay for what\nhappened to daisy, your pet rabbit.\n\nbut now, you see spread before you more\npotential pain and gibbitude as a nation\nof demons run amok among our cities.\n\nnext stop, hell on earth!` |
| `C1TEXT` | `Commercial1Text` | `YOU HAVE ENTERED DEEPLY INTO THE INFESTED\nSTARPORT. BUT SOMETHING IS WRONG. THE\nMONSTERS HAVE BROUGHT THEIR OWN REALITY\nWITH THEM, AND THE STARPORT'S TECHNOLOGY\nIS BEING SUBVERTED BY THEIR PRESENCE.\n\nAHEAD, YOU SEE AN OUTPOST OF HELL, A\nFORTIFIED ZONE. IF YOU CAN GET PAST IT,\nYOU CAN PENETRATE INTO THE HAUNTED HEART\nOF THE STARBASE AND FIND THE CONTROLLING\nSWITCH WHICH HOLDS EARTH'S POPULATION\nHOSTAGE.` |
| `C2TEXT` | `Commercial2Text` | `YOU HAVE WON! YOUR VICTORY HAS ENABLED\nHUMANKIND TO EVACUATE EARTH AND ESCAPE\nTHE NIGHTMARE.  NOW YOU ARE THE ONLY\nHUMAN LEFT ON THE FACE OF THE PLANET.\nCANNIBAL MUTATIONS, CARNIVOROUS ALIENS,\nAND EVIL SPIRITS ARE YOUR ONLY NEIGHBORS.\nYOU SIT BACK AND WAIT FOR DEATH, CONTENT\nTHAT YOU HAVE SAVED YOUR SPECIES.\n\nBUT THEN, EARTH CONTROL BEAMS DOWN A\nMESSAGE FROM SPACE: "SENSORS HAVE LOCATED\nTHE SOURCE OF THE ALIEN INVASION. IF YOU\nGO THERE, YOU MAY BE ABLE TO BLOCK THEIR\nENTRY.  THE ALIEN BASE IS IN THE HEART OF\nYOUR OWN HOME CITY, NOT FAR FROM THE\nSTARPORT." SLOWLY AND PAINFULLY YOU GET\nUP AND RETURN TO THE FRAY.` |
| `C3TEXT` | `Commercial3Text` | `YOU ARE AT THE CORRUPT HEART OF THE CITY,\nSURROUNDED BY THE CORPSES OF YOUR ENEMIES.\nYOU SEE NO WAY TO DESTROY THE CREATURES'\nENTRYWAY ON THIS SIDE, SO YOU CLENCH YOUR\nTEETH AND PLUNGE THROUGH IT.\n\nTHERE MUST BE A WAY TO CLOSE IT ON THE\nOTHER SIDE. WHAT DO YOU CARE IF YOU'VE\nGOT TO GO THROUGH HELL TO GET TO IT?` |
| `C4TEXT` | `Commercial4Text` | `THE HORRENDOUS VISAGE OF THE BIGGEST\nDEMON YOU'VE EVER SEEN CRUMBLES BEFORE\nYOU, AFTER YOU PUMP YOUR ROCKETS INTO\nHIS EXPOSED BRAIN. THE MONSTER SHRIVELS\nUP AND DIES, ITS THRASHING LIMBS\nDEVASTATING UNTOLD MILES OF HELL'S\nSURFACE.\n\nYOU'VE DONE IT. THE INVASION IS OVER.\nEARTH IS SAVED. HELL IS A WRECK. YOU\nWONDER WHERE BAD FOLKS WILL GO WHEN THEY\nDIE, NOW. WIPING THE SWEAT FROM YOUR\nFOREHEAD YOU BEGIN THE LONG TREK BACK\nHOME. REBUILDING EARTH OUGHT TO BE A\nLOT MORE FUN THAN RUINING IT WAS.\n` |
| `C5TEXT` | `Commercial5Text` | `CONGRATULATIONS, YOU'VE FOUND THE SECRET\nLEVEL! LOOKS LIKE IT'S BEEN BUILT BY\nHUMANS, RATHER THAN DEMONS. YOU WONDER\nWHO THE INMATES OF THIS CORNER OF HELL\nWILL BE.` |
| `C6TEXT` | `Commercial6Text` | `CONGRATULATIONS, YOU'VE FOUND THE\nSUPER SECRET LEVEL!  YOU'D BETTER\nBLAZE THROUGH THIS ONE!\n` |
| `P1TEXT` | `Plutonia1Text` | `You gloat over the steaming carcass of the\nGuardian.  With its death, you've wrested\nthe Accelerator from the stinking claws\nof Hell.  You relax and glance around the\nroom.  Damn!  There was supposed to be at\nleast one working prototype, but you can't\nsee it. The demons must have taken it.\n\nYou must find the prototype, or all your\nstruggles will have been wasted. Keep\nmoving, keep fighting, keep killing.\nOh yes, keep living, too.` |
| `P2TEXT` | `Plutonia2Text` | `Even the deadly Arch-Vile labyrinth could\nnot stop you, and you've gotten to the\nprototype Accelerator which is soon\nefficiently and permanently deactivated.\n\nYou're good at that kind of thing.` |
| `P3TEXT` | `Plutonia3Text` | `You've bashed and battered your way into\nthe heart of the devil-hive.  Time for a\nSearch-and-Destroy mission, aimed at the\nGatekeeper, whose foul offspring is\ncascading to Earth.  Yeah, he's bad. But\nyou know who's worse!\n\nGrinning evilly, you check your gear, and\nget ready to give the bastard a little Hell\nof your own making!` |
| `P4TEXT` | `Plutonia4Text` | `The Gatekeeper's evil face is splattered\nall over the place.  As its tattered corpse\ncollapses, an inverted Gate forms and\nsucks down the shards of the last\nprototype Accelerator, not to mention the\nfew remaining demons.  You're done. Hell\nhas gone back to pounding bad dead folks \ninstead of good live ones.  Remember to\ntell your grandkids to put a rocket\nlauncher in your coffin. If you go to Hell\nwhen you die, you'll need it for some\nfinal cleaning-up ...` |
| `P5TEXT` | `Plutonia5Text` | `You've found the second-hardest level we\ngot. Hope you have a saved game a level or\ntwo previous.  If not, be prepared to die\naplenty. For master marines only.` |
| `P6TEXT` | `Plutonia6Text` | `Betcha wondered just what WAS the hardest\nlevel we had ready for ya?  Now you know.\nNo one gets out alive.` |
| `T1TEXT` | `Tnt1Text` | `You've fought your way out of the infested\nexperimental labs.   It seems that UAC has\nonce again gulped it down.  With their\nhigh turnover, it must be hard for poor\nold UAC to buy corporate health insurance\nnowadays..\n\nAhead lies the military complex, now\nswarming with diseased horrors hot to get\ntheir teeth into you. With luck, the\ncomplex still has some warlike ordnance\nlaying around.` |
| `T2TEXT` | `Tnt2Text` | `You hear the grinding of heavy machinery\nahead.  You sure hope they're not stamping\nout new hellspawn, but you're ready to\nream out a whole herd if you have to.\nThey might be planning a blood feast, but\nyou feel about as mean as two thousand\nmaniacs packed into one mad killer.\n\nYou don't plan to go down easy.` |
| `T3TEXT` | `Tnt3Text` | `The vista opening ahead looks real damn\nfamiliar. Smells familiar, too -- like\nfried excrement. You didn't like this\nplace before, and you sure as hell ain't\nplanning to like it now. The more you\nbrood on it, the madder you get.\nHefting your gun, an evil grin trickles\nonto your face. Time to take some names.` |
| `T4TEXT` | `Tnt4Text` | `Suddenly, all is silent, from one horizon\nto the other. The agonizing echo of Hell\nfades away, the nightmare sky turns to\nblue, the heaps of monster corpses start \nto evaporate along with the evil stench \nthat filled the air. Jeeze, maybe you've\ndone it. Have you really won?\n\nSomething rumbles in the distance.\nA blue light begins to glow inside the\nruined skull of the demon-spitter.` |
| `T5TEXT` | `Tnt5Text` | `What now? Looks totally different. Kind\nof like King Tut's condo. Well,\nwhatever's here can't be any worse\nthan usual. Can it?  Or maybe it's best\nto let sleeping gods lie..` |
| `T6TEXT` | `Tnt6Text` | `Time for a vacation. You've burst the\nbowels of hell and by golly you're ready\nfor a break. You mutter to yourself,\nMaybe someone else can kick Hell's ass\nnext time around. Ahead lies a quiet town,\nwith peaceful flowing water, quaint\nbuildings, and presumably no Hellspawn.\n\nAs you step off the transport, you hear\nthe stomp of a cyberdemon's iron shoe.` |
| `CC_ZOMBIE` | `CastCallZombie` | `ZOMBIEMAN` |
| `CC_SHOTGUN` | `CastCallShotgun` | `SHOTGUN GUY` |
| `CC_HEAVY` | `CastCallHeavy` | `HEAVY WEAPON DUDE` |
| `CC_IMP` | `CastCallImp` | `IMP` |
| `CC_DEMON` | `CastCallDemon` | `DEMON` |
| `CC_LOST` | `CastCallLostSoul` | `LOST SOUL` |
| `CC_CACO` | `CastCallCacodemon` | `CACODEMON` |
| `CC_HELL` | `CastCallHellKnight` | `HELL KNIGHT` |
| `CC_BARON` | `CastCallBaron` | `BARON OF HELL` |
| `CC_ARACH` | `CastCallArachnotron` | `ARACHNOTRON` |
| `CC_PAIN` | `CastCallPain` | `PAIN ELEMENTAL` |
| `CC_REVEN` | `CastCallRevenant` | `REVENANT` |
| `CC_MANCU` | `CastCallMancubus` | `MANCUBUS` |
| `CC_ARCH` | `CastCallArchVile` | `ARCH-VILE` |
| `CC_SPIDER` | `CastCallSpider` | `THE SPIDER MASTERMIND` |
| `CC_CYBER` | `CastCallCyberdemon` | `THE CYBERDEMON` |
| `CC_HERO` | `CastCallHero` | `OUR HERO` |
| `HUSTR_SECRETFOUND` | `HudStringSecretFound` | `A secret is revealed!` |

Texts with no key (`""` in `DehNames`), which neither `[STRINGS]` nor `Text` can change: `LoadNetgame`, `QuickLoadNetgame`, `QuickSavePrompt`, `QuickLoadPrompt`, `AutomapStringRotateOn`, `AutomapStringRotateOff`, `AutomapStringOverlayOn`, `AutomapStringOverlayOff`, `AutomapStringTexturedOn`, `AutomapStringTexturedOff`.

## Music names

Doom's music table (`doom_S_music`), by index (index 0 is empty).
The lump is `D_` and the name (`dsda_LegacyMusicIndexToLumpNum`); a rename changes the name, so `RUNNIN = MESSAG` makes MAP01 play `D_MESSAG`.

| Index | Name | Lump |
| --- | --- | --- |
| 1 | `e1m1` | `D_E1M1` |
| 2 | `e1m2` | `D_E1M2` |
| 3 | `e1m3` | `D_E1M3` |
| 4 | `e1m4` | `D_E1M4` |
| 5 | `e1m5` | `D_E1M5` |
| 6 | `e1m6` | `D_E1M6` |
| 7 | `e1m7` | `D_E1M7` |
| 8 | `e1m8` | `D_E1M8` |
| 9 | `e1m9` | `D_E1M9` |
| 10 | `e2m1` | `D_E2M1` |
| 11 | `e2m2` | `D_E2M2` |
| 12 | `e2m3` | `D_E2M3` |
| 13 | `e2m4` | `D_E2M4` |
| 14 | `e2m5` | `D_E2M5` |
| 15 | `e2m6` | `D_E2M6` |
| 16 | `e2m7` | `D_E2M7` |
| 17 | `e2m8` | `D_E2M8` |
| 18 | `e2m9` | `D_E2M9` |
| 19 | `e3m1` | `D_E3M1` |
| 20 | `e3m2` | `D_E3M2` |
| 21 | `e3m3` | `D_E3M3` |
| 22 | `e3m4` | `D_E3M4` |
| 23 | `e3m5` | `D_E3M5` |
| 24 | `e3m6` | `D_E3M6` |
| 25 | `e3m7` | `D_E3M7` |
| 26 | `e3m8` | `D_E3M8` |
| 27 | `e3m9` | `D_E3M9` |
| 28 | `inter` | `D_INTER` |
| 29 | `intro` | `D_INTRO` |
| 30 | `bunny` | `D_BUNNY` |
| 31 | `victor` | `D_VICTOR` |
| 32 | `introa` | `D_INTROA` |
| 33 | `runnin` | `D_RUNNIN` |
| 34 | `stalks` | `D_STALKS` |
| 35 | `countd` | `D_COUNTD` |
| 36 | `betwee` | `D_BETWEE` |
| 37 | `doom` | `D_DOOM` |
| 38 | `the_da` | `D_THE_DA` |
| 39 | `shawn` | `D_SHAWN` |
| 40 | `ddtblu` | `D_DDTBLU` |
| 41 | `in_cit` | `D_IN_CIT` |
| 42 | `dead` | `D_DEAD` |
| 43 | `stlks2` | `D_STLKS2` |
| 44 | `theda2` | `D_THEDA2` |
| 45 | `doom2` | `D_DOOM2` |
| 46 | `ddtbl2` | `D_DDTBL2` |
| 47 | `runni2` | `D_RUNNI2` |
| 48 | `dead2` | `D_DEAD2` |
| 49 | `stlks3` | `D_STLKS3` |
| 50 | `romero` | `D_ROMERO` |
| 51 | `shawn2` | `D_SHAWN2` |
| 52 | `messag` | `D_MESSAG` |
| 53 | `count2` | `D_COUNT2` |
| 54 | `ddtbl3` | `D_DDTBL3` |
| 55 | `ampie` | `D_AMPIE` |
| 56 | `theda3` | `D_THEDA3` |
| 57 | `adrian` | `D_ADRIAN` |
| 58 | `messg2` | `D_MESSG2` |
| 59 | `romer2` | `D_ROMER2` |
| 60 | `tense` | `D_TENSE` |
| 61 | `shawn3` | `D_SHAWN3` |
| 62 | `openin` | `D_OPENIN` |
| 63 | `evil` | `D_EVIL` |
| 64 | `ultima` | `D_ULTIMA` |
| 65 | `read_m` | `D_READ_M` |
| 66 | `dm2ttl` | `D_DM2TTL` |
| 67 | `dm2int` | `D_DM2INT` |
| 68 | `musinfo` | none: the placeholder for music started by `MUSINFO` |

- `[MUSIC]` compares only the first 6 characters of the key, so `MUSINF` (or any longer key starting with it) renames the `musinfo` placeholder.
- Heretic's names (`MUS_E1M1`, ...) have 8 characters, so a `Text` block (6 at most) cannot match them.
- In Heretic and Hexen, `dsda_InitializeSFX` and `dsda_InitializeMusic` return before they build the lists of original names and the "renamed" marks. So any `[SOUNDS]` or `[MUSIC]` line, or a `Text` block of 6 characters or less that matches a sound or music name (Heretic sound names without their first two characters; Hexen music `HEXEN`, `HUB`, `HALL`, `ORB`, `CHESS`), reads through a null pointer; Hexen's empty sound names are also read past their end (`S_sfx[i].name + 2`). From the code; not checked at runtime.

## Checked against

The engine's built-in patches (sources in `prboom2/data/lumps/`), with a script:

- Every `[STRINGS]` key of `BFGBEX` (2) and `NERVEBEX` (10) is in the Key column, and every `[MUSIC]` key of `NERVEBEX` (8) in the Name column.
- Of the 132 `Text` blocks of `CHEXDEH`, 85 have an old text equal to an original text here. The other 47 are texts of the original executable that this engine's `English` table does not have (start-up banners and messages, separator lines, chat macros, savegame file names, a few messages such as `You mumble to yourself`) or texts with no key (`QuickSavePrompt`, `QuickLoadPrompt`, `LoadNetgame`, `QuickLoadNetgame`); they are logged as not found and ignored. Each of the first group was checked against `d_englsh.hpp`: none is there. None of its `Text` blocks is a sprite, sound or music rename.
