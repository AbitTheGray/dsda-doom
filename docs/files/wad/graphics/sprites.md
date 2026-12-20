# Sprites

A sprite is the picture of a thing (monster, item, projectile) or of the player's weapon.
Each frame and view angle is one [patch](patch.md), stored between the `S_START` and `S_END` markers (see [README.md](README.md)).
The lump name says which sprite, frame and rotation it is.
The same naming is used by Doom, Heretic and Hexen.

## Read by / written by

| Function | File | Role |
| --- | --- | --- |
| `R_InitSpriteLumps` | `r_data.cpp` | Finds `S_START` and `S_END` (both required, fatal if missing). |
| `R_InitSprites`, `R_InitSpriteDefs`, `R_InstallSpriteLump` | `r_things.cpp` | Build the frame and rotation table of every sprite from the lump names. |
| `R_ProjectSprite`, `R_DrawPSprite` | `r_things.cpp` | Pick the lump to draw. |

The list of sprite names comes from the game's sprite table (`sprnames`, `dsda/sprite.cpp`), which DEHACKED can extend; see [../../../dsdhacked.md](../../../dsdhacked.md).

## Name and lookup

- Only lumps in the sprite block are read: after the markers of all WADs are merged, the lumps between `S_START` and `S_END` (or `SS_START`, `SS_END`; see [the WAD page](../README.md#namespaces-and-marker-lumps)). A sprite lump outside the markers is not seen. Lumps of 8 bytes or less are dropped from the block.
- `R_InitSpriteDefs` does not use the normal name lookup. It hashes the first four characters of every lump in the block and, for each sprite name, visits the lumps whose first four characters are byte for byte equal to it: **case matters**. The names in the code's tables (`doom_sprnames` in `info.cpp`, `heretic_sprnames`, `hexen_sprnames`) are upper case, so the lump names must be too.
- Characters 5 to 8 are read as frame and rotation characters (below); they must be upper case as well.
- Lumps in the block whose first four characters match no sprite name are ignored.
- When two lumps fill the same frame and rotation, the one later in the merged directory wins (see [Which lump wins](#which-lump-wins)).
- A few other readers look up single sprite lumps by full name with `W_CheckNumForName2(..., LumpNamespace::Sprites)` (case ignored), such as `TNT1A0` for PNG patches ([textures.md](textures.md#patches)) and `FBULA0` for the Hexen menu ([patch.md](patch.md#lumps-found-by-position)).

### Sprite names

The tables below are generated from `doom_sprnames` (`info.cpp`), `heretic_sprnames` (`heretic/info.cpp`) and `hexen_sprnames` (`hexen/info.cpp`), in their order; the number is the sprite number (`SpriteId`) that states refer to.
Doom's `SP00`...`SP99` are spare names for DEHACKED patches. A DEHACKED patch can rename sprites and add more (`dsda/sprite.cpp`; see [../../../dsdhacked.md](../../../dsdhacked.md)); the tables are the names before any patch.

#### Doom (245 names)

| Numbers | Names |
| --- | --- |
| 0...9 | `TROO` `SHTG` `PUNG` `PISG` `PISF` `SHTF` `SHT2` `CHGG` `CHGF` `MISG` |
| 10...19 | `MISF` `SAWG` `PLSG` `PLSF` `BFGG` `BFGF` `BLUD` `PUFF` `BAL1` `BAL2` |
| 20...29 | `PLSS` `PLSE` `MISL` `BFS1` `BFE1` `BFE2` `TFOG` `IFOG` `PLAY` `POSS` |
| 30...39 | `SPOS` `VILE` `FIRE` `FATB` `FBXP` `SKEL` `MANF` `FATT` `CPOS` `SARG` |
| 40...49 | `HEAD` `BAL7` `BOSS` `BOS2` `SKUL` `SPID` `BSPI` `APLS` `APBX` `CYBR` |
| 50...59 | `PAIN` `SSWV` `KEEN` `BBRN` `BOSF` `ARM1` `ARM2` `BAR1` `BEXP` `FCAN` |
| 60...69 | `BON1` `BON2` `BKEY` `RKEY` `YKEY` `BSKU` `RSKU` `YSKU` `STIM` `MEDI` |
| 70...79 | `SOUL` `PINV` `PSTR` `PINS` `MEGA` `SUIT` `PMAP` `PVIS` `CLIP` `AMMO` |
| 80...89 | `ROCK` `BROK` `CELL` `CELP` `SHEL` `SBOX` `BPAK` `BFUG` `MGUN` `CSAW` |
| 90...99 | `LAUN` `PLAS` `SHOT` `SGN2` `COLU` `SMT2` `GOR1` `POL2` `POL5` `POL4` |
| 100...109 | `POL3` `POL1` `POL6` `GOR2` `GOR3` `GOR4` `GOR5` `SMIT` `COL1` `COL2` |
| 110...119 | `COL3` `COL4` `CAND` `CBRA` `COL6` `TRE1` `TRE2` `ELEC` `CEYE` `FSKU` |
| 120...129 | `COL5` `TBLU` `TGRN` `TRED` `SMBT` `SMGT` `SMRT` `HDB1` `HDB2` `HDB3` |
| 130...139 | `HDB4` `HDB5` `HDB6` `POB1` `POB2` `BRS1` `TLMP` `TLP2` `TNT1` `DOGS` |
| 140...149 | `PLS1` `PLS2` `BON3` `BON4` `BLD2` `SP00` `SP01` `SP02` `SP03` `SP04` |
| 150...159 | `SP05` `SP06` `SP07` `SP08` `SP09` `SP10` `SP11` `SP12` `SP13` `SP14` |
| 160...169 | `SP15` `SP16` `SP17` `SP18` `SP19` `SP20` `SP21` `SP22` `SP23` `SP24` |
| 170...179 | `SP25` `SP26` `SP27` `SP28` `SP29` `SP30` `SP31` `SP32` `SP33` `SP34` |
| 180...189 | `SP35` `SP36` `SP37` `SP38` `SP39` `SP40` `SP41` `SP42` `SP43` `SP44` |
| 190...199 | `SP45` `SP46` `SP47` `SP48` `SP49` `SP50` `SP51` `SP52` `SP53` `SP54` |
| 200...209 | `SP55` `SP56` `SP57` `SP58` `SP59` `SP60` `SP61` `SP62` `SP63` `SP64` |
| 210...219 | `SP65` `SP66` `SP67` `SP68` `SP69` `SP70` `SP71` `SP72` `SP73` `SP74` |
| 220...229 | `SP75` `SP76` `SP77` `SP78` `SP79` `SP80` `SP81` `SP82` `SP83` `SP84` |
| 230...239 | `SP85` `SP86` `SP87` `SP88` `SP89` `SP90` `SP91` `SP92` `SP93` `SP94` |
| 240...244 | `SP95` `SP96` `SP97` `SP98` `SP99` |

#### Heretic (128 names)

| Numbers | Names |
| --- | --- |
| 0...9 | `IMPX` `ACLO` `PTN1` `SHLD` `SHD2` `BAGH` `SPMP` `INVS` `PTN2` `SOAR` |
| 10...19 | `INVU` `PWBK` `EGGC` `EGGM` `FX01` `SPHL` `TRCH` `FBMB` `XPL1` `ATLP` |
| 20...29 | `PPOD` `AMG1` `SPSH` `LVAS` `SLDG` `SKH1` `SKH2` `SKH3` `SKH4` `CHDL` |
| 30...39 | `SRTC` `SMPL` `STGS` `STGL` `STCS` `STCL` `KFR1` `BARL` `BRPL` `MOS1` |
| 40...49 | `MOS2` `WTRH` `HCOR` `KGZ1` `KGZB` `KGZG` `KGZY` `VLCO` `VFBL` `VTFB` |
| 50...59 | `SFFI` `TGLT` `TELE` `STFF` `PUF3` `PUF4` `BEAK` `WGNT` `GAUN` `PUF1` |
| 60...69 | `WBLS` `BLSR` `FX18` `FX17` `WMCE` `MACE` `FX02` `WSKL` `HROD` `FX00` |
| 70...79 | `FX20` `FX21` `FX22` `FX23` `GWND` `PUF2` `WPHX` `PHNX` `FX04` `FX08` |
| 80...89 | `FX09` `WBOW` `CRBW` `FX03` `BLOD` `PLAY` `FDTH` `BSKL` `CHKN` `MUMM` |
| 90...99 | `FX15` `BEAS` `FRB1` `SNKE` `SNFX` `HEAD` `FX05` `FX06` `FX07` `CLNK` |
| 100...109 | `WZRD` `FX11` `FX10` `KNIG` `SPAX` `RAXE` `SRCR` `FX14` `SOR2` `SDTH` |
| 110...119 | `FX16` `MNTR` `FX12` `FX13` `AKYY` `BKYY` `CKYY` `AMG2` `AMM1` `AMM2` |
| 120...127 | `AMC1` `AMC2` `AMS1` `AMS2` `AMP1` `AMP2` `AMB1` `AMB2` |

#### Hexen (300 names)

| Numbers | Names |
| --- | --- |
| 0...9 | `MAN1` `ACLO` `TLGL` `FBL1` `XPL1` `ARRW` `DART` `RIPP` `CFCF` `BLAD` |
| 10...19 | `SHRD` `FFSM` `FFLG` `PTN1` `PTN2` `SOAR` `INVU` `SUMN` `TSPK` `TELO` |
| 20...29 | `TRNG` `ROCK` `FOGS` `FOGM` `FOGL` `SGSA` `SGSB` `PORK` `EGGM` `FHFX` |
| 30...39 | `SPHL` `STWN` `GMPD` `ASKU` `ABGM` `AGMR` `AGMG` `AGG2` `AGMB` `AGB2` |
| 40...49 | `ABK1` `ABK2` `ASK2` `AFWP` `ACWP` `AMWP` `AGER` `AGR2` `AGR3` `AGR4` |
| 50...59 | `TRCH` `PSBG` `ATLP` `THRW` `SPED` `BMAN` `BRAC` `BLST` `HRAD` `SPSH` |
| 60...69 | `LVAS` `SLDG` `STTW` `RCK1` `RCK2` `RCK3` `RCK4` `CDLR` `TRE1` `TRDT` |
| 70...79 | `TRE2` `TRE3` `STM1` `STM2` `STM3` `STM4` `MSH1` `MSH2` `MSH3` `MSH4` |
| 80...89 | `MSH5` `MSH6` `MSH7` `MSH8` `SGMP` `SGM1` `SGM2` `SGM3` `SLC1` `SLC2` |
| 90...99 | `SLC3` `MSS1` `MSS2` `SWMV` `CPS1` `CPS2` `TMS1` `TMS2` `TMS3` `TMS4` |
| 100...109 | `TMS5` `TMS6` `TMS7` `CPS3` `STT2` `STT3` `STT4` `STT5` `GAR1` `GAR2` |
| 110...119 | `GAR3` `GAR4` `GAR5` `GAR6` `GAR7` `GAR8` `GAR9` `BNR1` `TRE4` `TRE5` |
| 120...129 | `TRE6` `TRE7` `LOGG` `ICT1` `ICT2` `ICT3` `ICT4` `ICM1` `ICM2` `ICM3` |
| 130...139 | `ICM4` `RKBL` `RKBS` `RKBK` `RBL1` `RBL2` `RBL3` `VASE` `POT1` `POT2` |
| 140...149 | `POT3` `PBIT` `CPS4` `CPS5` `CPS6` `CPB1` `CPB2` `CPB3` `CPB4` `BDRP` |
| 150...159 | `BDSH` `BDPL` `CNDL` `LEF1` `LEF3` `LEF2` `TWTR` `WLTR` `BARL` `SHB1` |
| 160...169 | `SHB2` `BCKT` `SHRM` `FBUL` `FSKL` `BRTR` `SUIT` `BBLL` `CAND` `IRON` |
| 170...179 | `XMAS` `CDRN` `CHNS` `TST1` `TST2` `TST3` `TST4` `TST5` `TST6` `TST7` |
| 180...189 | `TST8` `TST9` `TST0` `TELE` `TSMK` `FPCH` `WFAX` `FAXE` `WFHM` `FHMR` |
| 190...199 | `FSRD` `FSFX` `CMCE` `WCSS` `CSSF` `WCFM` `CFLM` `CFFX` `CHLY` `SPIR` |
| 200...209 | `MWND` `WMLG` `MLNG` `MLFX` `MLF2` `MSTF` `MSP1` `MSP2` `WFR1` `WFR2` |
| 210...219 | `WFR3` `WCH1` `WCH2` `WCH3` `WMS1` `WMS2` `WMS3` `WPIG` `WMCS` `CONE` |
| 220...229 | `SHEX` `BLOD` `GIBS` `PLAY` `FDTH` `BSKL` `ICEC` `CLER` `MAGE` `PIGY` |
| 230...239 | `CENT` `CTXD` `CTFX` `CTDP` `DEMN` `DEMA` `DEMB` `DEMC` `DEMD` `DEME` |
| 240...249 | `DMFX` `DEM2` `DMBA` `DMBB` `DMBC` `DMBD` `DMBE` `D2FX` `WRTH` `WRT2` |
| 250...259 | `WRBL` `MNTR` `FX12` `FX13` `MNSM` `SSPT` `SSDV` `SSXD` `SSFX` `BISH` |
| 260...269 | `BPFX` `DRAG` `DRFX` `ARM1` `ARM2` `ARM3` `ARM4` `MAN2` `MAN3` `KEY1` |
| 270...279 | `KEY2` `KEY3` `KEY4` `KEY5` `KEY6` `KEY7` `KEY8` `KEY9` `KEYA` `KEYB` |
| 280...289 | `ETTN` `ETTB` `FDMN` `FDMB` `ICEY` `ICPR` `ICWS` `SORC` `SBMP` `SBS4` |
| 290...299 | `SBMB` `SBS3` `SBMG` `SBS1` `SBS2` `SBFX` `RADE` `WATR` `KORX` `ABAT` |

## Lump names

| Characters | Meaning |
| --- | --- |
| 1...4 | Sprite name, as in the sprite table (for example `DOGS`). |
| 5 | Frame letter: `A` is frame 0. |
| 6 | Rotation of that frame. |
| 7 (optional) | A second frame letter: the same picture, mirrored, is also used for this frame ... |
| 8 (optional) | ... at this rotation. |

The first four characters are compared byte for byte, so case matters here, unlike most lump lookups.
A lump of 8 bytes or less is dropped from the sprite namespace when the markers are merged.

### Frames

The frame number is character 5 minus `A`.
It must be from 0 to 29 (`MAX_SPRITE_FRAMES` is 30): `A`...`Z`, then `[`, `\`, `]` and `^`.
Anything else stops the game with `R_InstallSpriteLump: Bad frame characters in lump N`.

### Rotations

| Character | Rotation | Slot in the frame |
| --- | --- | --- |
| `0` | 0: the same picture from every angle | Every free even slot (0, 2, ..., 14); later all 16 slots |
| `1`...`8` | 1...8 | (rotation − 1) × 2: slots 0, 2, ..., 14 |
| `9` | 9 | 1 |
| `A`...`G` | 10...16 | (rotation − 9) × 2 + 1: slots 3, 5, ..., 15 |

Rotation 1 is drawn when the thing faces the viewer; the even slots hold the eight main directions and the odd slots the directions between them.
Any other character (a punctuation mark below `A`, a letter after `G`, a lower-case letter) stops the game with the same "Bad frame characters" message.

## How frames are completed

`R_InitSpriteDefs` collects all lumps whose first four characters match a sprite name, then checks each frame up to the highest one found:

| Frame state | Result |
| --- | --- |
| Only rotation 0 | Slot 0 is copied to all 16 slots. If slot 0 is mirrored, all are. |
| Rotations 1...16 | A missing odd slot takes the even slot before it (and its mirroring), and a missing even slot takes the odd slot after it. If a slot is still empty, the game stops with `R_InitSprites: Sprite NAME frame F is missing rotations`. |
| No lump at all (a gap in the frame letters) | Not an error: the frame gets lump 0 of the sprite namespace, not mirrored, in every slot. |

The number of frames of a sprite is the highest frame found plus one.
A sprite with no lumps has no frames; drawing one stops the game with `R_ProjectSprite: Missing spriteframes`.

If a frame has both rotation 0 and other rotations, the last lump processed that filled a slot decides whether the frame rotates (lumps are processed from the end of the directory backwards, see below).

## Which lump wins

The lumps of a sprite are visited from the last in the directory to the first, and a slot is only filled while it is empty.
So a later lump (a PWAD's) wins over an earlier one for each slot separately.
A mirrored use (characters 7 and 8) fills a slot the same way as a plain one.

## Drawing

`R_ProjectSprite` divides the angle between the viewer and the thing into 16 sectors and draws the lump in that slot, mirrored if the slot's flip bit is set.
When slots 0 and 1 hold the same lump (an eight-rotation sprite), the sector boundaries are shifted by half a sector, so each of the eight pictures covers 45° centred on its direction.
Weapon sprites (`R_DrawPSprite`) always use slot 0.

## Variants

The naming rules are the same in Doom, Heretic and Hexen; only the list of sprite names differs.

## Limits and validation

| Case | Result |
| --- | --- |
| Frame character not `A`...`^` | Fatal: `R_InstallSpriteLump: Bad frame characters in lump N`. |
| Rotation character not `0`...`9` or `A`...`G` | The same fatal error. |
| A lump whose first four characters match a sprite name, but whose name is shorter than 6 characters or exactly 7 | The same fatal error: the missing character is read as a zero byte. |
| A rotating frame with a direction missing after the pairs are filled | Fatal: `R_InitSprites: Sprite NAME frame F is missing rotations`. |
| A frame letter with no lump below the highest letter | Not checked; lump 0 of the namespace is used. |
| A sprite name with no lumps | Not checked at start-up; fatal when a thing using it is drawn. |
| The pictures | Checked as patches only when first drawn (see [patch.md](patch.md)). |

## Checked against

`dsda-doom.wad`, between `SS_START` and `SS_END`: `DOGS` has frames `A`...`H` with rotations 1...8 and frames `I`...`N` with rotation 0; `PLS1` (frames `A`...`G`), `PLS2` (`A`...`E`), `BON3`, `BON4` (the beta version's bonus items) and `TNT1` (`A` each) use rotation 0 only. No lump there uses characters 7 and 8.
