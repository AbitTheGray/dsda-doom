# `UMAPINFO` boss action thing names

The thing names that [`UMAPINFO`](umapinfo.md#bossaction) `bossaction` accepts, generated with a script from `actor_names_doom` and `actor_names_heretic` (`dsda/name.cpp`) and the order of `MobjType` (`info.hpp`).

## Lookup

- `dsda_ActorNameToType` compares the whole name with each entry, ignoring case (`stricmp`), and takes the first match. The scanner has already lowercased the name, as it is an identifier.
- Doom (and every game that is not Heretic) uses `actor_names_doom`: entry *i* is thing type *i* (`MobjType`), which is DeHackEd `Thing` *i* + 1.
- Heretic uses `actor_names_heretic`: entry *i* is thing type `HereticZero` + *i*.
- Either way the type then goes through `dsda_GetDehMobjIndex`, so a number past the built-in things refers to a thing that a [DSDHacked](../../../dsdhacked.md) patch adds.
- A name that is in neither column stops the game (`Unknown thing type ...`). Hexen never reads `UMAPINFO`.
- Every name below is a valid identifier (letters, digits and `_`), and none is `clear`, `true` or `false`, so all can be written unquoted as the parser requires.

## Doom

| Index | DeHackEd `Thing` | Name | `MobjType` |
| --- | --- | --- | --- |
| 0 | 1 | `DoomPlayer` | `Player` |
| 1 | 2 | `ZombieMan` | `Possessed` |
| 2 | 3 | `ShotgunGuy` | `Shotguy` |
| 3 | 4 | `Archvile` | `Vile` |
| 4 | 5 | `ArchvileFire` | `Fire` |
| 5 | 6 | `Revenant` | `Undead` |
| 6 | 7 | `RevenantTracer` | `Tracer` |
| 7 | 8 | `RevenantTracerSmoke` | `Smoke` |
| 8 | 9 | `Fatso` | `Fatso` |
| 9 | 10 | `FatShot` | `Fatshot` |
| 10 | 11 | `ChaingunGuy` | `Chainguy` |
| 11 | 12 | `DoomImp` | `Troop` |
| 12 | 13 | `Demon` | `Sergeant` |
| 13 | 14 | `Spectre` | `Shadows` |
| 14 | 15 | `Cacodemon` | `Head` |
| 15 | 16 | `BaronOfHell` | `Bruiser` |
| 16 | 17 | `BaronBall` | `Bruisershot` |
| 17 | 18 | `HellKnight` | `Knight` |
| 18 | 19 | `LostSoul` | `Skull` |
| 19 | 20 | `SpiderMastermind` | `Spider` |
| 20 | 21 | `Arachnotron` | `Baby` |
| 21 | 22 | `Cyberdemon` | `Cyborg` |
| 22 | 23 | `PainElemental` | `Pain` |
| 23 | 24 | `WolfensteinSS` | `Wolfss` |
| 24 | 25 | `CommanderKeen` | `Keen` |
| 25 | 26 | `BossBrain` | `Bossbrain` |
| 26 | 27 | `BossEye` | `Bossspit` |
| 27 | 28 | `BossTarget` | `Bosstarget` |
| 28 | 29 | `SpawnShot` | `Spawnshot` |
| 29 | 30 | `SpawnFire` | `Spawnfire` |
| 30 | 31 | `ExplosiveBarrel` | `Barrel` |
| 31 | 32 | `DoomImpBall` | `Troopshot` |
| 32 | 33 | `CacodemonBall` | `Headshot` |
| 33 | 34 | `Rocket` | `Rocket` |
| 34 | 35 | `PlasmaBall` | `Plasma` |
| 35 | 36 | `BFGBall` | `Bfg` |
| 36 | 37 | `ArachnotronPlasma` | `Arachplaz` |
| 37 | 38 | `BulletPuff` | `Puff` |
| 38 | 39 | `Blood` | `Blood` |
| 39 | 40 | `TeleportFog` | `Tfog` |
| 40 | 41 | `ItemFog` | `Ifog` |
| 41 | 42 | `TeleportDest` | `Teleportman` |
| 42 | 43 | `BFGExtra` | `Extrabfg` |
| 43 | 44 | `GreenArmor` | `Misc0` |
| 44 | 45 | `BlueArmor` | `Misc1` |
| 45 | 46 | `HealthBonus` | `Misc2` |
| 46 | 47 | `ArmorBonus` | `Misc3` |
| 47 | 48 | `BlueCard` | `Misc4` |
| 48 | 49 | `RedCard` | `Misc5` |
| 49 | 50 | `YellowCard` | `Misc6` |
| 50 | 51 | `YellowSkull` | `Misc7` |
| 51 | 52 | `RedSkull` | `Misc8` |
| 52 | 53 | `BlueSkull` | `Misc9` |
| 53 | 54 | `Stimpack` | `Misc10` |
| 54 | 55 | `Medikit` | `Misc11` |
| 55 | 56 | `Soulsphere` | `Misc12` |
| 56 | 57 | `InvulnerabilitySphere` | `Inv` |
| 57 | 58 | `Berserk` | `Misc13` |
| 58 | 59 | `BlurSphere` | `Ins` |
| 59 | 60 | `RadSuit` | `Misc14` |
| 60 | 61 | `Allmap` | `Misc15` |
| 61 | 62 | `Infrared` | `Misc16` |
| 62 | 63 | `Megasphere` | `Mega` |
| 63 | 64 | `Clip` | `Clip` |
| 64 | 65 | `ClipBox` | `Misc17` |
| 65 | 66 | `RocketAmmo` | `Misc18` |
| 66 | 67 | `RocketBox` | `Misc19` |
| 67 | 68 | `Cell` | `Misc20` |
| 68 | 69 | `CellPack` | `Misc21` |
| 69 | 70 | `Shell` | `Misc22` |
| 70 | 71 | `ShellBox` | `Misc23` |
| 71 | 72 | `Backpack` | `Misc24` |
| 72 | 73 | `BFG9000` | `Misc25` |
| 73 | 74 | `Chaingun` | `Chaingun` |
| 74 | 75 | `Chainsaw` | `Misc26` |
| 75 | 76 | `RocketLauncher` | `Misc27` |
| 76 | 77 | `PlasmaRifle` | `Misc28` |
| 77 | 78 | `Shotgun` | `Shotgun` |
| 78 | 79 | `SuperShotgun` | `Supershotgun` |
| 79 | 80 | `TechLamp` | `Misc29` |
| 80 | 81 | `TechLamp2` | `Misc30` |
| 81 | 82 | `Column` | `Misc31` |
| 82 | 83 | `TallGreenColumn` | `Misc32` |
| 83 | 84 | `ShortGreenColumn` | `Misc33` |
| 84 | 85 | `TallRedColumn` | `Misc34` |
| 85 | 86 | `ShortRedColumn` | `Misc35` |
| 86 | 87 | `SkullColumn` | `Misc36` |
| 87 | 88 | `HeartColumn` | `Misc37` |
| 88 | 89 | `EvilEye` | `Misc38` |
| 89 | 90 | `FloatingSkull` | `Misc39` |
| 90 | 91 | `TorchTree` | `Misc40` |
| 91 | 92 | `BlueTorch` | `Misc41` |
| 92 | 93 | `GreenTorch` | `Misc42` |
| 93 | 94 | `RedTorch` | `Misc43` |
| 94 | 95 | `ShortBlueTorch` | `Misc44` |
| 95 | 96 | `ShortGreenTorch` | `Misc45` |
| 96 | 97 | `ShortRedTorch` | `Misc46` |
| 97 | 98 | `Stalagtite` | `Misc47` |
| 98 | 99 | `TechPillar` | `Misc48` |
| 99 | 100 | `CandleStick` | `Misc49` |
| 100 | 101 | `Candelabra` | `Misc50` |
| 101 | 102 | `BloodyTwitch` | `Misc51` |
| 102 | 103 | `Meat2` | `Misc52` |
| 103 | 104 | `Meat3` | `Misc53` |
| 104 | 105 | `Meat4` | `Misc54` |
| 105 | 106 | `Meat5` | `Misc55` |
| 106 | 107 | `NonsolidMeat2` | `Misc56` |
| 107 | 108 | `NonsolidMeat4` | `Misc57` |
| 108 | 109 | `NonsolidMeat3` | `Misc58` |
| 109 | 110 | `NonsolidMeat5` | `Misc59` |
| 110 | 111 | `NonsolidTwitch` | `Misc60` |
| 111 | 112 | `DeadCacodemon` | `Misc61` |
| 112 | 113 | `DeadMarine` | `Misc62` |
| 113 | 114 | `DeadZombieMan` | `Misc63` |
| 114 | 115 | `DeadDemon` | `Misc64` |
| 115 | 116 | `DeadLostSoul` | `Misc65` |
| 116 | 117 | `DeadDoomImp` | `Misc66` |
| 117 | 118 | `DeadShotgunGuy` | `Misc67` |
| 118 | 119 | `GibbedMarine` | `Misc68` |
| 119 | 120 | `GibbedMarineExtra` | `Misc69` |
| 120 | 121 | `HeadsOnAStick` | `Misc70` |
| 121 | 122 | `Gibs` | `Misc71` |
| 122 | 123 | `HeadOnAStick` | `Misc72` |
| 123 | 124 | `HeadCandles` | `Misc73` |
| 124 | 125 | `DeadStick` | `Misc74` |
| 125 | 126 | `LiveStick` | `Misc75` |
| 126 | 127 | `BigTree` | `Misc76` |
| 127 | 128 | `BurningBarrel` | `Misc77` |
| 128 | 129 | `HangNoGuts` | `Misc78` |
| 129 | 130 | `HangBNoBrain` | `Misc79` |
| 130 | 131 | `HangTLookingDown` | `Misc80` |
| 131 | 132 | `HangTSkull` | `Misc81` |
| 132 | 133 | `HangTLookingUp` | `Misc82` |
| 133 | 134 | `HangTNoBrain` | `Misc83` |
| 134 | 135 | `ColonGibs` | `Misc84` |
| 135 | 136 | `SmallBloodPool` | `Misc85` |
| 136 | 137 | `BrainStem` | `Misc86` |
| 137 | 138 | `PointPusher` | `Push` |
| 138 | 139 | `PointPuller` | `Pull` |
| 139 | 140 | `MBFHelperDog` | `Dogs` |
| 140 | 141 | `PlasmaBall1` | `Plasma1` |
| 141 | 142 | `PlasmaBall2` | `Plasma2` |
| 142 | 143 | `EvilSceptre` | `Sceptre` |
| 143 | 144 | `UnholyBible` | `Bible` |
| 144 | 145 | `MusicChanger` | `Musicsource` |

Entries 145 to 249 are named `Deh_Actor_145` to `Deh_Actor_249` (the number in the name is the index): DeHackEd things 146 to 250, past `DoomCount`, which only a DSDHacked patch defines.

## Heretic

| Index | Name | `MobjType` |
| --- | --- | --- |
| 0 | `CrystalVial` | `HereticMisc0` |
| 1 | `SilverShield` | `HereticItemshield1` |
| 2 | `EnchantedShield` | `HereticItemshield2` |
| 3 | `BagOfHolding` | `HereticMisc1` |
| 4 | `SuperMap` | `HereticMisc2` |
| 5 | `ArtiInvisibility` | `HereticArtiinvisibility` |
| 6 | `ArtiHealth` | `HereticMisc3` |
| 7 | `ArtiFly` | `HereticArtifly` |
| 8 | `ArtiInvulnerability` | `HereticArtiinvulnerability` |
| 9 | `ArtiTomeOfPower` | `HereticArtitomeofpower` |
| 10 | `ArtiEgg` | `HereticArtiegg` |
| 11 | `EggFX` | `HereticEggfx` |
| 12 | `ArtiSuperHealth` | `HereticArtisuperheal` |
| 13 | `ArtiTorch` | `HereticMisc4` |
| 14 | `ArtiTimeBomb` | `HereticMisc5` |
| 15 | `ActivatedTimeBomb` | `HereticFirebomb` |
| 16 | `ArtiTeleport` | `HereticArtiteleport` |
| 17 | `Pod` | `HereticPod` |
| 18 | `PodGoo` | `HereticPodgoo` |
| 19 | `PodGenerator` | `HereticPodgenerator` |
| 20 | `WaterSplash` | `HereticSplash` |
| 21 | `WaterSplashBase` | `HereticSplashbase` |
| 22 | `LavaSplash` | `HereticLavasplash` |
| 23 | `LavaSmoke` | `HereticLavasmoke` |
| 24 | `SludgeChunk` | `HereticSludgechunk` |
| 25 | `SludgeSplash` | `HereticSludgesplash` |
| 26 | `SkullHang70` | `HereticSkullhang70` |
| 27 | `SkullHang60` | `HereticSkullhang60` |
| 28 | `SkullHang45` | `HereticSkullhang45` |
| 29 | `SkullHang35` | `HereticSkullhang35` |
| 30 | `Chandelier` | `HereticChandelier` |
| 31 | `SerpentTorch` | `HereticSerptorch` |
| 32 | `SmallPillar` | `HereticSmallpillar` |
| 33 | `StalagmiteSmall` | `HereticStalagmitesmall` |
| 34 | `StalagmiteLarge` | `HereticStalagmitelarge` |
| 35 | `StalactiteSmall` | `HereticStalactitesmall` |
| 36 | `StalactiteLarge` | `HereticStalactitelarge` |
| 37 | `FireBrazier` | `HereticMisc6` |
| 38 | `Barrel` | `HereticBarrel` |
| 39 | `BrownPillar` | `HereticMisc7` |
| 40 | `Moss1` | `HereticMisc8` |
| 41 | `Moss2` | `HereticMisc9` |
| 42 | `WallTorch` | `HereticMisc10` |
| 43 | `HangingCorpse` | `HereticMisc11` |
| 44 | `KeyGizmoBlue` | `HereticKeygizmoblue` |
| 45 | `KeyGizmoGreen` | `HereticKeygizmogreen` |
| 46 | `KeyGizmoYellow` | `HereticKeygizmoyellow` |
| 47 | `KeyGizmoFloat` | `HereticKeygizmofloat` |
| 48 | `Volcano` | `HereticMisc12` |
| 49 | `VolcanoBlast` | `HereticVolcanoblast` |
| 50 | `VolcanoTBlast` | `HereticVolcanotblast` |
| 51 | `TeleGlitterGenerator1` | `HereticTeleglitgen` |
| 52 | `TeleGlitterGenerator2` | `HereticTeleglitgen2` |
| 53 | `TeleGlitter1` | `HereticTeleglitter` |
| 54 | `TeleGlitter2` | `HereticTeleglitter2` |
| 55 | `TeleportFog` | `HereticTfog` |
| 56 | `TeleportDest` | `HereticTeleportman` |
| 57 | `StaffPuff` | `HereticStaffpuff` |
| 58 | `StaffPuff2` | `HereticStaffpuff2` |
| 59 | `BeakPuff` | `HereticBeakpuff` |
| 60 | `Gauntlets` | `HereticMisc13` |
| 61 | `GauntletPuff1` | `HereticGauntletpuff1` |
| 62 | `GauntletPuff2` | `HereticGauntletpuff2` |
| 63 | `Blaster` | `HereticMisc14` |
| 64 | `BlasterFX1` | `HereticBlasterfx1` |
| 65 | `BlasterSmoke` | `HereticBlastersmoke` |
| 66 | `Ripper` | `HereticRipper` |
| 67 | `BlasterPuff1` | `HereticBlasterpuff1` |
| 68 | `BlasterPuff2` | `HereticBlasterpuff2` |
| 69 | `MaceSpawner` | `HereticWmace` |
| 70 | `MaceFX1` | `HereticMacefx1` |
| 71 | `MaceFX2` | `HereticMacefx2` |
| 72 | `MaceFX3` | `HereticMacefx3` |
| 73 | `MaceFX4` | `HereticMacefx4` |
| 74 | `SkullRod` | `HereticWskullrod` |
| 75 | `HornRodFX1` | `HereticHornrodfx1` |
| 76 | `HornRodFX2` | `HereticHornrodfx2` |
| 77 | `RainPillar1` | `HereticRainplr1` |
| 78 | `RainPillar2` | `HereticRainplr2` |
| 79 | `RainPillar` | `HereticRainplr3` |
| 80 | `RainPillar4` | `HereticRainplr4` |
| 81 | `GoldWandFX1` | `HereticGoldwandfx1` |
| 82 | `GoldWandFX2` | `HereticGoldwandfx2` |
| 83 | `GoldWandPuff1` | `HereticGoldwandpuff1` |
| 84 | `GoldWandPuff2` | `HereticGoldwandpuff2` |
| 85 | `PhoenixRod` | `HereticWphoenixrod` |
| 86 | `PhoenixFX1` | `HereticPhoenixfx1` |
| 87 | `PhoenixFXUnknown` | `HereticPhoenixfxRemoved` |
| 88 | `PhoenixPuff` | `HereticPhoenixpuff` |
| 89 | `PhoenixFX2` | `HereticPhoenixfx2` |
| 90 | `Crossbow` | `HereticMisc15` |
| 91 | `CrossbowFX1` | `HereticCrbowfx1` |
| 92 | `CrossbowFX2` | `HereticCrbowfx2` |
| 93 | `CrossbowFX3` | `HereticCrbowfx3` |
| 94 | `CrossbowFX4` | `HereticCrbowfx4` |
| 95 | `Blood` | `HereticBlood` |
| 96 | `BloodSplatter` | `HereticBloodsplatter` |
| 97 | `HereticPlayer` | `HereticPlayer` |
| 98 | `BloodySkull` | `HereticBloodyskull` |
| 99 | `ChickenPlayer` | `HereticChicplayer` |
| 100 | `Chicken` | `HereticChicken` |
| 101 | `Feather` | `HereticFeather` |
| 102 | `Mummy` | `HereticMummy` |
| 103 | `MummyLeader` | `HereticMummyleader` |
| 104 | `MummyGhost` | `HereticMummyghost` |
| 105 | `MummyLeaderGhost` | `HereticMummyleaderghost` |
| 106 | `MummySoul` | `HereticMummysoul` |
| 107 | `MummyFX1` | `HereticMummyfx1` |
| 108 | `Beast` | `HereticBeast` |
| 109 | `BeastBall` | `HereticBeastball` |
| 110 | `BurnBall` | `HereticBurnball` |
| 111 | `BurnBallFB` | `HereticBurnballfb` |
| 112 | `Puffy` | `HereticPuffy` |
| 113 | `Snake` | `HereticSnake` |
| 114 | `SnakeProjA` | `HereticSnakeproA` |
| 115 | `SnakeProjB` | `HereticSnakeproB` |
| 116 | `Ironlich` | `HereticHead` |
| 117 | `HeadFX1` | `HereticHeadfx1` |
| 118 | `HeadFX2` | `HereticHeadfx2` |
| 119 | `HeadFX3` | `HereticHeadfx3` |
| 120 | `Whirlwind` | `HereticWhirlwind` |
| 121 | `Clink` | `HereticClink` |
| 122 | `Wizard` | `HereticWizard` |
| 123 | `WizardFX1` | `HereticWizfx1` |
| 124 | `HereticImp` | `HereticImp` |
| 125 | `HereticImpLeader` | `HereticImpleader` |
| 126 | `HereticImpChunk1` | `HereticImpchunk1` |
| 127 | `HereticImpChunk2` | `HereticImpchunk2` |
| 128 | `HereticImpBall` | `HereticImpball` |
| 129 | `Knight` | `HereticKnight` |
| 130 | `KnightGhost` | `HereticKnightghost` |
| 131 | `KnightAxe` | `HereticKnightaxe` |
| 132 | `RedAxe` | `HereticRedaxe` |
| 133 | `Sorcerer1` | `HereticSorcerer1` |
| 134 | `SorcererFX1` | `HereticSrcrfx1` |
| 135 | `Sorcerer2` | `HereticSorcerer2` |
| 136 | `Sorcerer2FX1` | `HereticSor2fx1` |
| 137 | `Sorcerer2FXSpark` | `HereticSor2fxspark` |
| 138 | `Sorcerer2FX2` | `HereticSor2fx2` |
| 139 | `Sorcerer2Telefade` | `HereticSor2telefade` |
| 140 | `Minotaur` | `HereticMinotaur` |
| 141 | `MinotaurFX1` | `HereticMntrfx1` |
| 142 | `MinotaurFX2` | `HereticMntrfx2` |
| 143 | `MinotaurFX3` | `HereticMntrfx3` |
| 144 | `KeyGreen` | `HereticAkyy` |
| 145 | `KeyBlue` | `HereticBkyy` |
| 146 | `KeyYellow` | `HereticCkey` |
| 147 | `GoldWandAmmo` | `HereticAmgwndwimpy` |
| 148 | `GoldWandHefty` | `HereticAmgwndhefty` |
| 149 | `MaceAmmo` | `HereticAmmacewimpy` |
| 150 | `MaceHefty` | `HereticAmmacehefty` |
| 151 | `CrossbowAmmo` | `HereticAmcbowwimpy` |
| 152 | `CrossbowHefty` | `HereticAmcbowhefty` |
| 153 | `SkullRodAmmo` | `HereticAmskrdwimpy` |
| 154 | `SkullRodHefty` | `HereticAmskrdhefty` |
| 155 | `PhoenixRodAmmo` | `HereticAmphrdwimpy` |
| 156 | `PhoenixRodHefty` | `HereticAmphrdhefty` |
| 157 | `BlasterAmmo` | `HereticAmblsrwimpy` |
| 158 | `BlasterHefty` | `HereticAmblsrhefty` |
| 159 | `SoundWind` | `HereticSoundwind` |
| 160 | `SoundWaterfall` | `HereticSoundwaterfall` |

Entries 161 to 248 are named `Deh_Actor_162` to `Deh_Actor_249` (here the number in the name is the index plus one): types past `HereticCount`, which only a DSDHacked patch defines.
