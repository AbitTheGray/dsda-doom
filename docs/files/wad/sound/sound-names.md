# Sound effect names

The lump name of every sound effect, as the code's sound tables give it.
The lists below were generated with a script from `doom_S_sfx` (`sounds.cpp`), `heretic_S_sfx` (`heretic/sounds.cpp`) and `hexen_S_sfx` (`hexen/sounds.cpp`); see [README.md](README.md#sound-effect-names) for how a name is looked up.

## Name and lookup

- `I_GetSfxLumpNum` (`SDL/i_sound.cpp`) looks each name up with `W_CheckNumForName`: the global namespace, the first 8 characters, case ignored, the last lump of the name wins. The tables are in lower case; the lumps may be in any case.
- A missing lump is not an error: the sound is silent.
- There are no markers: a sound lump is any global lump of that name. Its format is described in [sound-effect.md](sound-effect.md).
- A sound that is linked to another one (`link` in the table; listed separately below) plays the other sound's lump; a lump with its own name is never read.
- DEHACKED and BEX can rename Doom sounds, and the Doom and Heretic `SNDINFO` can add sounds with any lump name ([sndinfo.md](sndinfo.md)). In Hexen, `SNDINFO` gives every lump name.

## Doom

Sound numbers 1 to 127 hold these 113 sounds (in table order), the linked `dschgun` and the 13 menu sounds below:

`dspistol`, `dsshotgn`, `dssgcock`, `dsdshtgn`, `dsdbopn`, `dsdbcls`, `dsdbload`, `dsplasma`, `dsbfg`, `dssawup`, `dssawidl`, `dssawful`, `dssawhit`, `dsrlaunc`, `dsrxplod`, `dsfirsht`, `dsfirxpl`, `dspstart`, `dspstop`, `dsdoropn`, `dsdorcls`, `dsstnmov`, `dsswtchn`, `dsswtchx`, `dsplpain`, `dsdmpain`, `dspopain`, `dsvipain`, `dsmnpain`, `dspepain`, `dsslop`, `dsitemup`, `dswpnup`, `dsoof`, `dstelept`, `dsposit1`, `dsposit2`, `dsposit3`, `dsbgsit1`, `dsbgsit2`, `dssgtsit`, `dscacsit`, `dsbrssit`, `dscybsit`, `dsspisit`, `dsbspsit`, `dskntsit`, `dsvilsit`, `dsmansit`, `dspesit`, `dssklatk`, `dssgtatk`, `dsskepch`, `dsvilatk`, `dsclaw`, `dsskeswg`, `dspldeth`, `dspdiehi`, `dspodth1`, `dspodth2`, `dspodth3`, `dsbgdth1`, `dsbgdth2`, `dssgtdth`, `dscacdth`, `dsskldth`, `dsbrsdth`, `dscybdth`, `dsspidth`, `dsbspdth`, `dsvildth`, `dskntdth`, `dspedth`, `dsskedth`, `dsposact`, `dsbgact`, `dsdmact`, `dsbspact`, `dsbspwlk`, `dsvilact`, `dsnoway`, `dsbarexp`, `dspunch`, `dshoof`, `dsmetal`, `dstink`, `dsbdopn`, `dsbdcls`, `dsitmbk`, `dsflame`, `dsflamst`, `dsgetpow`, `dsbospit`, `dsboscub`, `dsbossit`, `dsbospn`, `dsbosdth`, `dsmanatk`, `dsmandth`, `dssssit`, `dsssdth`, `dskeenpn`, `dskeendt`, `dsskeact`, `dsskesit`, `dsskeatk`, `dsradio`, `dsdgsit`, `dsdgatk`, `dsdgact`, `dsdgdth`, `dsdgpain`, `dssecret`.

- `dschgun` is linked to `dspistol` and plays that lump.
- Numbers 500 to 699 are free slots for DEHEXTRA, named `dsfre000` to `dsfre199`.
- `dsdgsit`, `dsdgatk`, `dsdgact`, `dsdgdth`, `dsdgpain` (the dog, "killough 11/98: dog sounds" in `sounds.cpp`) and `dssecret` are in the engine WAD `dsda-doom.wad`.

## Heretic

134 sounds, with no `ds` prefix:

`gldhit`, `gntful`, `gnthit`, `gntpow`, `gntact`, `gntuse`, `phosht`, `phohit`, `lobsht`, `lobhit`, `lobpow`, `hrnsht`, `hrnhit`, `hrnpow`, `ramphit`, `ramrain`, `bowsht`, `stfhit`, `stfpow`, `stfcrk`, `impsit`, `impat1`, `impat2`, `impdth`, `imppai`, `mumsit`, `mumat1`, `mumat2`, `mumdth`, `mumpai`, `mumhed`, `bstsit`, `bstatk`, `bstdth`, `bstact`, `bstpai`, `clksit`, `clkatk`, `clkdth`, `clkact`, `clkpai`, `snksit`, `snkatk`, `snkdth`, `snkact`, `snkpai`, `kgtsit`, `kgtatk`, `kgtat2`, `kgtdth`, `kgtpai`, `wizsit`, `wizatk`, `wizdth`, `wizact`, `wizpai`, `minsit`, `minat1`, `minat2`, `minat3`, `mindth`, `minact`, `minpai`, `hedsit`, `hedat1`, `hedat2`, `hedat3`, `heddth`, `hedact`, `hedpai`, `sorzap`, `sorrise`, `sorsit`, `soratk`, `soract`, `sorpai`, `sordsph`, `sordexp`, `sordbon`, `sbtdth`, `sbtact`, `sbtpai`, `plroof`, `plrpai`, `plrdth`, `gibdth`, `plrwdth`, `plrcdth`, `itemup`, `wpnup`, `telept`, `doropn`, `dorcls`, `dormov`, `artiup`, `switch`, `pstart`, `pstop`, `stnmov`, `chicpai`, `chicatk`, `chicdth`, `chicact`, `chicpk1`, `chicpk2`, `chicpk3`, `keyup`, `ripslop`, `newpod`, `podexp`, `bounce`, `burn`, `splash`, `gloop`, `respawn`, `blssht`, `blshit`, `chat`, `artiuse`, `gfrag`, `waterfl`, `wind`, `amb1`, `amb2`, `amb3`, `amb4`, `amb5`, `amb6`, `amb7`, `amb8`, `amb9`, `amb10`, `amb11`, `secret`.

Linked sounds (the name in the table is not read):

| Table name | Plays the lump of |
| --- | --- |
| `-phopow` | `hedat1` |
| `-impact` | `impsit` |
| `-mumact` | `mumsit` |
| `-kgtact` | `kgtsit` |
| `-sbtsit` | `bstsit` |
| `-sbtatk` | `bstatk` |
| `-volsht` | `bstatk` |
| `-volhit` | `lobhit` |

`secret` is the dsda-doom secret sound (as in Hexen); the engine WAD has no lump of that name.

## Hexen

The table has tag names, not lump names: `SNDINFO` gives each tag its lump ([sndinfo.md](sndinfo.md#hexen)); a tag that `SNDINFO` does not name plays the lump `default`.
244 tags, compared case-sensitively in `SNDINFO` and without regard to case in `SNDSEQ`:

`PlayerFighterNormalDeath`, `PlayerFighterCrazyDeath`, `PlayerFighterExtreme1Death`, `PlayerFighterExtreme2Death`, `PlayerFighterExtreme3Death`, `PlayerFighterBurnDeath`, `PlayerClericNormalDeath`, `PlayerClericCrazyDeath`, `PlayerClericExtreme1Death`, `PlayerClericExtreme2Death`, `PlayerClericExtreme3Death`, `PlayerClericBurnDeath`, `PlayerMageNormalDeath`, `PlayerMageCrazyDeath`, `PlayerMageExtreme1Death`, `PlayerMageExtreme2Death`, `PlayerMageExtreme3Death`, `PlayerMageBurnDeath`, `PlayerFighterPain`, `PlayerClericPain`, `PlayerMagePain`, `PlayerFighterGrunt`, `PlayerClericGrunt`, `PlayerMageGrunt`, `PlayerLand`, `PlayerPoisonCough`, `PlayerFighterFallingScream`, `PlayerClericFallingScream`, `PlayerMageFallingScream`, `PlayerFallingSplat`, `PlayerFighterFailedUse`, `PlayerClericFailedUse`, `PlayerMageFailedUse`, `PlatformStart`, `PlatformStartMetal`, `PlatformStop`, `StoneMove`, `MetalMove`, `DoorOpen`, `DoorLocked`, `DoorOpenMetal`, `DoorCloseMetal`, `DoorCloseLight`, `DoorCloseHeavy`, `DoorCreak`, `PickupWeapon`, `PickupArtifact`, `PickupKey`, `PickupItem`, `PickupPiece`, `WeaponBuild`, `UseArtifact`, `BlastRadius`, `Teleport`, `ThunderCrash`, `FighterPunchMiss`, `FighterPunchHitThing`, `FighterPunchHitWall`, `FighterGrunt`, `FighterAxeHitThing`, `FighterHammerMiss`, `FighterHammerHitThing`, `FighterHammerHitWall`, `FighterHammerContinuous`, `FighterHammerExplode`, `FighterSwordFire`, `FighterSwordExplode`, `ClericCStaffFire`, `ClericCStaffExplode`, `ClericCStaffHitThing`, `ClericFlameFire`, `ClericFlameExplode`, `ClericFlameCircle`, `MageWandFire`, `MageLightningFire`, `MageLightningZap`, `MageLightningContinuous`, `MageLightningReady`, `MageShardsFire`, `MageShardsExplode`, `MageStaffFire`, `MageStaffExplode`, `Switch1`, `Switch2`, `SerpentSight`, `SerpentActive`, `SerpentPain`, `SerpentAttack`, `SerpentMeleeHit`, `SerpentDeath`, `SerpentBirth`, `SerpentFXContinuous`, `SerpentFXHit`, `PotteryExplode`, `Drip`, `CentaurSight`, `CentaurActive`, `CentaurPain`, `CentaurAttack`, `CentaurDeath`, `CentaurLeaderAttack`, `CentaurMissileExplode`, `Wind`, `BishopSight`, `BishopActive`, `BishopPain`, `BishopAttack`, `BishopDeath`, `BishopMissileExplode`, `BishopBlur`, `DemonSight`, `DemonActive`, `DemonPain`, `DemonAttack`, `DemonMissileFire`, `DemonMissileExplode`, `DemonDeath`, `WraithSight`, `WraithActive`, `WraithPain`, `WraithAttack`, `WraithMissileFire`, `WraithMissileExplode`, `WraithDeath`, `PigActive1`, `PigActive2`, `PigPain`, `PigAttack`, `PigDeath`, `MaulatorSight`, `MaulatorActive`, `MaulatorPain`, `MaulatorHamSwing`, `MaulatorHamHit`, `MaulatorMissileHit`, `MaulatorDeath`, `FreezeDeath`, `FreezeShatter`, `EttinSight`, `EttinActive`, `EttinPain`, `EttinAttack`, `EttinDeath`, `FireDemonSpawn`, `FireDemonActive`, `FireDemonPain`, `FireDemonAttack`, `FireDemonMissileHit`, `FireDemonDeath`, `IceGuySight`, `IceGuyActive`, `IceGuyAttack`, `IceGuyMissileExplode`, `SorcererSight`, `SorcererActive`, `SorcererPain`, `SorcererSpellCast`, `SorcererBallWoosh`, `SorcererDeathScream`, `SorcererBishopSpawn`, `SorcererBallPop`, `SorcererBallBounce`, `SorcererBallExplode`, `SorcererBigBallExplode`, `SorcererHeadScream`, `DragonSight`, `DragonActive`, `DragonWingflap`, `DragonAttack`, `DragonPain`, `DragonDeath`, `DragonFireballExplode`, `KoraxSight`, `KoraxActive`, `KoraxPain`, `KoraxAttack`, `KoraxCommand`, `KoraxDeath`, `KoraxStep`, `ThrustSpikeRaise`, `ThrustSpikeLower`, `GlassShatter`, `FlechetteBounce`, `FlechetteExplode`, `LavaMove`, `WaterMove`, `IceStartMove`, `EarthStartMove`, `WaterSplash`, `LavaSizzle`, `SludgeGloop`, `HolySymbolFire`, `SpiritActive`, `SpiritAttack`, `SpiritDie`, `ValveTurn`, `RopePull`, `FlyBuzz`, `Ignite`, `PuzzleSuccess`, `PuzzleFailFighter`, `PuzzleFailCleric`, `PuzzleFailMage`, `Earthquake`, `BellRing`, `TreeBreak`, `TreeExplode`, `SuitofArmorBreak`, `PoisonShroomPain`, `PoisonShroomDeath`, `Ambient1`, `Ambient2`, `Ambient3`, `Ambient4`, `Ambient5`, `Ambient6`, `Ambient7`, `Ambient8`, `Ambient9`, `Ambient10`, `Ambient11`, `Ambient12`, `Ambient13`, `Ambient14`, `Ambient15`, `StartupTick`, `SwitchOtherLevel`, `Respawn`, `KoraxVoiceGreetings`, `KoraxVoiceReady`, `KoraxVoiceBlood`, `KoraxVoiceGame`, `KoraxVoiceBoard`, `KoraxVoiceWorship`, `KoraxVoiceMaybe`, `KoraxVoiceStrong`, `KoraxVoiceFace`, `BatScream`, `Chat`, `MenuMove`, `ClockTick`, `Fireball`, `PuppyBeat`, `MysticIncant`.

Fourteen entries have a lump name in the code instead of a tag, and `SNDINFO` cannot change them: `secret` and the menu sounds below.

## Menu and intermission sounds

All three tables end with the same thirteen optional sounds, with the `ds` prefix in every game: `dsmnuopn`, `dsmnucls`, `dsmnuact`, `dsmnubak`, `dsmnumov`, `dsmnusli`, `dsmnusel`, `dsmnuerr`, `dsinttic`, `dsinttot`, `dsintnex`, `dsintnet`, `dsintdms`.
See [Optional sounds](../../../optional_sounds.md).
