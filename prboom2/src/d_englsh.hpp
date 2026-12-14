// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *  Printed strings for translation.
 *  English language support (default).
 *  See dstrings.h for suggestions about foreign language BEX support
 */

#pragma once

#include <algorithm>

#include "dstrings.hpp"

inline constexpr GameText English{
	/* m_menu.c */
	{At(GameTextId::PressKey), "press a key."},
	{At(GameTextId::PressYesNo), "press y or n."},
	{At(GameTextId::QuitMessage), "are you sure you want to\nquit this great game?"},
	{At(GameTextId::QuitMessage1), "please don't leave, there's more\ndemons to toast!"},
	{At(GameTextId::QuitMessage2), "let's beat it -- this is turning\ninto a bloodbath!"},
	{At(GameTextId::QuitMessage3), "i wouldn't leave if i were you.\ndos is much worse."},
	{At(GameTextId::QuitMessage4), "you're trying to say you like dos\nbetter than me, right?"},
	{At(GameTextId::QuitMessage5), "don't leave yet -- there's a\ndemon around that corner!"},
	{At(GameTextId::QuitMessage6), "ya know, next time you come in here\ni'm gonna toast ya."},
	{At(GameTextId::QuitMessage7), "go ahead and leave. see if i care."},
	{At(GameTextId::QuitMessage8), "you want to quit?\nthen, thou hast lost an eighth!"},
	{At(GameTextId::QuitMessage9), "don't go now, there's a \ndimensional shambler waiting\nat the dos prompt!"},
	{At(GameTextId::QuitMessage10), "get outta here and go back\nto your boring programs."},
	{At(GameTextId::QuitMessage11), "if i were your boss, i'd \n deathmatch ya in a minute!"},
	{At(GameTextId::QuitMessage12), "look, bud. you leave now\nand you forfeit your body count!"},
	{At(GameTextId::QuitMessage13), "just leave. when you come\nback, i'll be waiting with a bat."},
	{At(GameTextId::QuitMessage14), "you're lucky i don't smack\nyou for thinking about leaving."},
	{At(GameTextId::LoadNetgame), "you can't do load while in a net game!\n\npress a key."},
	{At(GameTextId::QuickLoadNetgame), "you can't quickload during a netgame!\n\npress a key."},
	{At(GameTextId::QuickSaveSpot), "you haven't picked a quicksave slot yet!\n\npress a key."},
	{At(GameTextId::SaveDead), "you can't save if you aren't playing!\n\npress a key."},
	{At(GameTextId::QuickSavePrompt), "quicksave over your game named\n\n'%s'?\n\npress y or n."},
	{At(GameTextId::QuickLoadPrompt), "do you want to quickload the game named\n\n'%s'?\n\npress y or n."},

	{At(GameTextId::NewGame),
		"you can't start a new game\n"
		"while in a network game.\n\npress a key."},

	{At(GameTextId::Nightmare),
		"are you sure? this skill level\n"
		"isn't even remotely fair.\n\npress y or n."},

	{At(GameTextId::SharewareString),
		"this is the shareware version of doom.\n\n"
		"you need to order the entire trilogy.\n\npress a key."},

	{At(GameTextId::MessagesOff), "Messages OFF"},
	{At(GameTextId::MessagesOn), "Messages ON"},
	{At(GameTextId::NetEnd), "you can't end a netgame!\n\npress a key."},
	{At(GameTextId::EndGame), "are you sure you want to end the game?\n\npress y or n."},
	{At(GameTextId::RestartLevel), "restart the level?\n\npress y or n."},

	{At(GameTextId::DosY), "(press y to quit)"},

	{At(GameTextId::DetailHigh), "High detail"},
	{At(GameTextId::DetailLow), "Low detail"},
	{At(GameTextId::GammaLevel0), "Gamma correction OFF"},
	{At(GameTextId::GammaLevel1), "Gamma correction level 1"},
	{At(GameTextId::GammaLevel2), "Gamma correction level 2"},
	{At(GameTextId::GammaLevel3), "Gamma correction level 3"},
	{At(GameTextId::GammaLevel4), "Gamma correction level 4"},
	{At(GameTextId::EmptyString), "empty slot"},

	/* p_inter.c */
	{At(GameTextId::GotArmor), "Picked up the armor."},
	{At(GameTextId::GotMega), "Picked up the MegaArmor!"},
	{At(GameTextId::GotHealthBonus), "Picked up a health bonus."},
	{At(GameTextId::GotArmorBonus), "Picked up an armor bonus."},
	{At(GameTextId::GotStimpack), "Picked up a stimpack."},
	{At(GameTextId::GotMedikitNeeded), "Picked up a medikit that you REALLY need!"},
	{At(GameTextId::GotMedikit), "Picked up a medikit."},
	{At(GameTextId::GotSuper), "Supercharge!"},

	{At(GameTextId::GotBlueCard), "Picked up a blue keycard."},
	{At(GameTextId::GotYellowCard), "Picked up a yellow keycard."},
	{At(GameTextId::GotRedCard), "Picked up a red keycard."},
	{At(GameTextId::GotBlueSkull), "Picked up a blue skull key."},
	{At(GameTextId::GotYellowSkull), "Picked up a yellow skull key."},
	{At(GameTextId::GotRedSkull), "Picked up a red skull key."},

	{At(GameTextId::GotInvulnerability), "Invulnerability!"},
	{At(GameTextId::GotBerserk), "Berserk!"},
	{At(GameTextId::GotInvisibility), "Partial Invisibility"},
	{At(GameTextId::GotSuit), "Radiation Shielding Suit"},
	{At(GameTextId::GotMap), "Computer Area Map"},
	{At(GameTextId::GotVisor), "Light Amplification Visor"},
	{At(GameTextId::GotMegaSphere), "MegaSphere!"},

	{At(GameTextId::GotClip), "Picked up a clip."},
	{At(GameTextId::GotClipBox), "Picked up a box of bullets."},
	{At(GameTextId::GotRocket), "Picked up a rocket."},
	{At(GameTextId::GotRocketBox), "Picked up a box of rockets."},
	{At(GameTextId::GotCell), "Picked up an energy cell."},
	{At(GameTextId::GotCellBox), "Picked up an energy cell pack."},
	{At(GameTextId::GotShells), "Picked up 4 shotgun shells."},
	{At(GameTextId::GotShellBox), "Picked up a box of shotgun shells."},
	{At(GameTextId::GotBackpack), "Picked up a backpack full of ammo!"},

	{At(GameTextId::GotBfg9000), "You got the BFG9000!  Oh, yes."},
	{At(GameTextId::GotChaingun), "You got the chaingun!"},
	{At(GameTextId::GotChainsaw), "A chainsaw!  Find some meat!"},
	{At(GameTextId::GotLauncher), "You got the rocket launcher!"},
	{At(GameTextId::GotPlasma), "You got the plasma gun!"},
	{At(GameTextId::GotShotgun), "You got the shotgun!"},
	{At(GameTextId::GotShotgun2), "You got the super shotgun!"},

	{At(GameTextId::BetaBonus3), "Picked up an evil sceptre."},
	{At(GameTextId::BetaBonus4), "Picked up an unholy bible."},

	/* p_doors.c */
	{At(GameTextId::DoorBlueObject), "You need a blue key to activate this object"},
	{At(GameTextId::DoorRedObject), "You need a red key to activate this object"},
	{At(GameTextId::DoorYellowObject), "You need a yellow key to activate this object"},
	{At(GameTextId::DoorBlueKey), "You need a blue key to open this door"},
	{At(GameTextId::DoorRedKey), "You need a red key to open this door"},
	{At(GameTextId::DoorYellowKey), "You need a yellow key to open this door"},
	/* jff 02/05/98 Create messages specific to card and skull keys */
	{At(GameTextId::DoorBlueCard), "You need a blue card to open this door"},
	{At(GameTextId::DoorRedCard), "You need a red card to open this door"},
	{At(GameTextId::DoorYellowCard), "You need a yellow card to open this door"},
	{At(GameTextId::DoorBlueSkull), "You need a blue skull to open this door"},
	{At(GameTextId::DoorRedSkull), "You need a red skull to open this door"},
	{At(GameTextId::DoorYellowSkull), "You need a yellow skull to open this door"},
	{At(GameTextId::DoorAny), "Any key will open this door"},
	{At(GameTextId::DoorAll3), "You need all three keys to open this door"},
	{At(GameTextId::DoorAll6), "You need all six keys to open this door"},

	/* g_game.c */
	{At(GameTextId::GameSaved), "game saved."},

	/* hu_stuff.c */
	{At(GameTextId::HudStringMessageUnsent), "[Message unsent]"},

	{At(GameTextId::HudStringE1M1), "E1M1: Hangar"},
	{At(GameTextId::HudStringE1M2), "E1M2: Nuclear Plant"},
	{At(GameTextId::HudStringE1M3), "E1M3: Toxin Refinery"},
	{At(GameTextId::HudStringE1M4), "E1M4: Command Control"},
	{At(GameTextId::HudStringE1M5), "E1M5: Phobos Lab"},
	{At(GameTextId::HudStringE1M6), "E1M6: Central Processing"},
	{At(GameTextId::HudStringE1M7), "E1M7: Computer Station"},
	{At(GameTextId::HudStringE1M8), "E1M8: Phobos Anomaly"},
	{At(GameTextId::HudStringE1M9), "E1M9: Military Base"},

	{At(GameTextId::HudStringE2M1), "E2M1: Deimos Anomaly"},
	{At(GameTextId::HudStringE2M2), "E2M2: Containment Area"},
	{At(GameTextId::HudStringE2M3), "E2M3: Refinery"},
	{At(GameTextId::HudStringE2M4), "E2M4: Deimos Lab"},
	{At(GameTextId::HudStringE2M5), "E2M5: Command Center"},
	{At(GameTextId::HudStringE2M6), "E2M6: Halls of the Damned"},
	{At(GameTextId::HudStringE2M7), "E2M7: Spawning Vats"},
	{At(GameTextId::HudStringE2M8), "E2M8: Tower of Babel"},
	{At(GameTextId::HudStringE2M9), "E2M9: Fortress of Mystery"},

	{At(GameTextId::HudStringE3M1), "E3M1: Hell Keep"},
	{At(GameTextId::HudStringE3M2), "E3M2: Slough of Despair"},
	{At(GameTextId::HudStringE3M3), "E3M3: Pandemonium"},
	{At(GameTextId::HudStringE3M4), "E3M4: House of Pain"},
	{At(GameTextId::HudStringE3M5), "E3M5: Unholy Cathedral"},
	{At(GameTextId::HudStringE3M6), "E3M6: Mt. Erebus"},
	{At(GameTextId::HudStringE3M7), "E3M7: Limbo"},
	{At(GameTextId::HudStringE3M8), "E3M8: Dis"},
	{At(GameTextId::HudStringE3M9), "E3M9: Warrens"},

	{At(GameTextId::HudStringE4M1), "E4M1: Hell Beneath"},
	{At(GameTextId::HudStringE4M2), "E4M2: Perfect Hatred"},
	{At(GameTextId::HudStringE4M3), "E4M3: Sever The Wicked"},
	{At(GameTextId::HudStringE4M4), "E4M4: Unruly Evil"},
	{At(GameTextId::HudStringE4M5), "E4M5: They Will Repent"},
	{At(GameTextId::HudStringE4M6), "E4M6: Against Thee Wickedly"},
	{At(GameTextId::HudStringE4M7), "E4M7: And Hell Followed"},
	{At(GameTextId::HudStringE4M8), "E4M8: Unto The Cruel"},
	{At(GameTextId::HudStringE4M9), "E4M9: Fear"},

	{At(GameTextId::HudString1), "level 1: entryway"},
	{At(GameTextId::HudString2), "level 2: underhalls"},
	{At(GameTextId::HudString3), "level 3: the gantlet"},
	{At(GameTextId::HudString4), "level 4: the focus"},
	{At(GameTextId::HudString5), "level 5: the waste tunnels"},
	{At(GameTextId::HudString6), "level 6: the crusher"},
	{At(GameTextId::HudString7), "level 7: dead simple"},
	{At(GameTextId::HudString8), "level 8: tricks and traps"},
	{At(GameTextId::HudString9), "level 9: the pit"},
	{At(GameTextId::HudString10), "level 10: refueling base"},
	{At(GameTextId::HudString11), "level 11: 'o' of destruction!"},

	{At(GameTextId::HudString12), "level 12: the factory"},
	{At(GameTextId::HudString13), "level 13: downtown"},
	{At(GameTextId::HudString14), "level 14: the inmost dens"},
	{At(GameTextId::HudString15), "level 15: industrial zone"},
	{At(GameTextId::HudString16), "level 16: suburbs"},
	{At(GameTextId::HudString17), "level 17: tenements"},
	{At(GameTextId::HudString18), "level 18: the courtyard"},
	{At(GameTextId::HudString19), "level 19: the citadel"},
	{At(GameTextId::HudString20), "level 20: gotcha!"},

	{At(GameTextId::HudString21), "level 21: nirvana"},
	{At(GameTextId::HudString22), "level 22: the catacombs"},
	{At(GameTextId::HudString23), "level 23: barrels o' fun"},
	{At(GameTextId::HudString24), "level 24: the chasm"},
	{At(GameTextId::HudString25), "level 25: bloodfalls"},
	{At(GameTextId::HudString26), "level 26: the abandoned mines"},
	{At(GameTextId::HudString27), "level 27: monster condo"},
	{At(GameTextId::HudString28), "level 28: the spirit world"},
	{At(GameTextId::HudString29), "level 29: the living end"},
	{At(GameTextId::HudString30), "level 30: icon of sin"},

	{At(GameTextId::HudString31), "level 31: wolfenstein"},
	{At(GameTextId::HudString32), "level 32: grosse"},
	{At(GameTextId::HudString33), "level 33: betray"},

	{At(GameTextId::PlutoniaHudString1), "level 1: congo"},
	{At(GameTextId::PlutoniaHudString2), "level 2: well of souls"},
	{At(GameTextId::PlutoniaHudString3), "level 3: aztec"},
	{At(GameTextId::PlutoniaHudString4), "level 4: caged"},
	{At(GameTextId::PlutoniaHudString5), "level 5: ghost town"},
	{At(GameTextId::PlutoniaHudString6), "level 6: baron's lair"},
	{At(GameTextId::PlutoniaHudString7), "level 7: caughtyard"},
	{At(GameTextId::PlutoniaHudString8), "level 8: realm"},
	{At(GameTextId::PlutoniaHudString9), "level 9: abattoire"},
	{At(GameTextId::PlutoniaHudString10), "level 10: onslaught"},
	{At(GameTextId::PlutoniaHudString11), "level 11: hunted"},

	{At(GameTextId::PlutoniaHudString12), "level 12: speed"},
	{At(GameTextId::PlutoniaHudString13), "level 13: the crypt"},
	{At(GameTextId::PlutoniaHudString14), "level 14: genesis"},
	{At(GameTextId::PlutoniaHudString15), "level 15: the twilight"},
	{At(GameTextId::PlutoniaHudString16), "level 16: the omen"},
	{At(GameTextId::PlutoniaHudString17), "level 17: compound"},
	{At(GameTextId::PlutoniaHudString18), "level 18: neurosphere"},
	{At(GameTextId::PlutoniaHudString19), "level 19: nme"},
	{At(GameTextId::PlutoniaHudString20), "level 20: the death domain"},

	{At(GameTextId::PlutoniaHudString21), "level 21: slayer"},
	{At(GameTextId::PlutoniaHudString22), "level 22: impossible mission"},
	{At(GameTextId::PlutoniaHudString23), "level 23: tombstone"},
	{At(GameTextId::PlutoniaHudString24), "level 24: the final frontier"},
	{At(GameTextId::PlutoniaHudString25), "level 25: the temple of darkness"},
	{At(GameTextId::PlutoniaHudString26), "level 26: bunker"},
	{At(GameTextId::PlutoniaHudString27), "level 27: anti-christ"},
	{At(GameTextId::PlutoniaHudString28), "level 28: the sewers"},
	{At(GameTextId::PlutoniaHudString29), "level 29: odyssey of noises"},
	{At(GameTextId::PlutoniaHudString30), "level 30: the gateway of hell"},

	{At(GameTextId::PlutoniaHudString31), "level 31: cyberden"},
	{At(GameTextId::PlutoniaHudString32), "level 32: go 2 it"},

	{At(GameTextId::TntHudString1), "level 1: system control"},
	{At(GameTextId::TntHudString2), "level 2: human bbq"},
	{At(GameTextId::TntHudString3), "level 3: power control"},
	{At(GameTextId::TntHudString4), "level 4: wormhole"},
	{At(GameTextId::TntHudString5), "level 5: hanger"},
	{At(GameTextId::TntHudString6), "level 6: open season"},
	{At(GameTextId::TntHudString7), "level 7: prison"},
	{At(GameTextId::TntHudString8), "level 8: metal"},
	{At(GameTextId::TntHudString9), "level 9: stronghold"},
	{At(GameTextId::TntHudString10), "level 10: redemption"},
	{At(GameTextId::TntHudString11), "level 11: storage facility"},

	{At(GameTextId::TntHudString12), "level 12: crater"},
	{At(GameTextId::TntHudString13), "level 13: nukage processing"},
	{At(GameTextId::TntHudString14), "level 14: steel works"},
	{At(GameTextId::TntHudString15), "level 15: dead zone"},
	{At(GameTextId::TntHudString16), "level 16: deepest reaches"},
	{At(GameTextId::TntHudString17), "level 17: processing area"},
	{At(GameTextId::TntHudString18), "level 18: mill"},
	{At(GameTextId::TntHudString19), "level 19: shipping/respawning"},
	{At(GameTextId::TntHudString20), "level 20: central processing"},

	{At(GameTextId::TntHudString21), "level 21: administration center"},
	{At(GameTextId::TntHudString22), "level 22: habitat"},
	{At(GameTextId::TntHudString23), "level 23: lunar mining project"},
	{At(GameTextId::TntHudString24), "level 24: quarry"},
	{At(GameTextId::TntHudString25), "level 25: baron's den"},
	{At(GameTextId::TntHudString26), "level 26: ballistyx"},
	{At(GameTextId::TntHudString27), "level 27: mount pain"},
	{At(GameTextId::TntHudString28), "level 28: heck"},
	{At(GameTextId::TntHudString29), "level 29: river styx"},
	{At(GameTextId::TntHudString30), "level 30: last call"},

	{At(GameTextId::TntHudString31), "level 31: pharaoh"},
	{At(GameTextId::TntHudString32), "level 32: caribbean"},

	/* am_map.c */

	{At(GameTextId::AutomapStringFollowOn), "Follow Mode ON"},
	{At(GameTextId::AutomapStringFollowOff), "Follow Mode OFF"},

	{At(GameTextId::AutomapStringGridOn), "Grid ON"},
	{At(GameTextId::AutomapStringGridOff), "Grid OFF"},

	{At(GameTextId::AutomapStringMarkedSpot), "Marked Spot"},
	{At(GameTextId::AutomapStringMarksCleared), "All Marks Cleared"},

	{At(GameTextId::AutomapStringRotateOn), "Rotate Mode ON"},
	{At(GameTextId::AutomapStringRotateOff), "Rotate Mode OFF"},

	{At(GameTextId::AutomapStringOverlayOn), "Overlay Mode ON"},
	{At(GameTextId::AutomapStringOverlayOff), "Overlay Mode OFF"},

	{At(GameTextId::AutomapStringTexturedOn), "Textured Mode ON"},
	{At(GameTextId::AutomapStringTexturedOff), "Textured Mode OFF"},

	/* st_stuff.c */

	{At(GameTextId::StatusStringMusic), "Music Change"},
	{At(GameTextId::StatusStringNoMusic), "IMPOSSIBLE SELECTION"},
	{At(GameTextId::StatusStringDqdOn), "Degreelessness Mode On"},
	{At(GameTextId::StatusStringDqdOff), "Degreelessness Mode Off"},

	{At(GameTextId::StatusStringKfaAdded), "Very Happy Ammo Added"},
	{At(GameTextId::StatusStringFaAdded), "Ammo (no keys) Added"},

	{At(GameTextId::StatusStringNoClipOn), "No Clipping Mode ON"},
	{At(GameTextId::StatusStringNoClipOff), "No Clipping Mode OFF"},

	{At(GameTextId::StatusStringBehold), "inVuln, Str, Inviso, Rad, Allmap, or Lite-amp"},
	{At(GameTextId::StatusStringBeholdX), "Power-up Toggled"},

	{At(GameTextId::StatusStringChoppers), "... doesn't suck - GM"},
	{At(GameTextId::StatusStringChangeLevel), "Changing Level..."},

	{At(GameTextId::StatusStringCompatibilityOn), "Compatibility Mode On"}, /* phares */
	{At(GameTextId::StatusStringCompatibilityOff), "Compatibility Mode Off"}, /* phares */

	// secret messages
	{At(GameTextId::HudStringSecretFound), "A secret is revealed!"},

	/* f_finale.c */

	{At(GameTextId::Episode1Text),
		"Once you beat the big badasses and\n"
		"clean out the moon base you're supposed\n"
		"to win, aren't you? Aren't you? Where's\n"
		"your fat reward and ticket home? What\n"
		"the hell is this? It's not supposed to\n"
		"end this way!\n"
		"\n"
		"It stinks like rotten meat, but looks\n"
		"like the lost Deimos base.  Looks like\n"
		"you're stuck on The Shores of Hell.\n"
		"The only way out is through.\n"
		"\n"
		"To continue the DOOM experience, play\n"
		"The Shores of Hell and its amazing\n"
		"sequel, Inferno!\n"},


	{At(GameTextId::Episode2Text),
		"You've done it! The hideous cyber-\n"
		"demon lord that ruled the lost Deimos\n"
		"moon base has been slain and you\n"
		"are triumphant! But ... where are\n"
		"you? You clamber to the edge of the\n"
		"moon and look down to see the awful\n"
		"truth.\n"
		"\n"
		"Deimos floats above Hell itself!\n"
		"You've never heard of anyone escaping\n"
		"from Hell, but you'll make the bastards\n"
		"sorry they ever heard of you! Quickly,\n"
		"you rappel down to  the surface of\n"
		"Hell.\n"
		"\n"
		"Now, it's on to the final chapter of\n"
		"DOOM! -- Inferno."},


	{At(GameTextId::Episode3Text),
		"The loathsome spiderdemon that\n"
		"masterminded the invasion of the moon\n"
		"bases and caused so much death has had\n"
		"its ass kicked for all time.\n"
		"\n"
		"A hidden doorway opens and you enter.\n"
		"You've proven too tough for Hell to\n"
		"contain, and now Hell at last plays\n"
		"fair -- for you emerge from the door\n"
		"to see the green fields of Earth!\n"
		"Home at last.\n"
		"\n"
		"You wonder what's been happening on\n"
		"Earth while you were battling evil\n"
		"unleashed. It's good that no Hell-\n"
		"spawn could have come through that\n"
		"door with you ..."},


	{At(GameTextId::Episode4Text),
		"the spider mastermind must have sent forth\n"
		"its legions of hellspawn before your\n"
		"final confrontation with that terrible\n"
		"beast from hell.  but you stepped forward\n"
		"and brought forth eternal damnation and\n"
		"suffering upon the horde as a true hero\n"
		"would in the face of something so evil.\n"
		"\n"
		"besides, someone was gonna pay for what\n"
		"happened to daisy, your pet rabbit.\n"
		"\n"
		"but now, you see spread before you more\n"
		"potential pain and gibbitude as a nation\n"
		"of demons run amok among our cities.\n"
		"\n"
		"next stop, hell on earth!"},


	/* after level 6, put this: */

	{At(GameTextId::Commercial1Text),
		"YOU HAVE ENTERED DEEPLY INTO THE INFESTED\n"
		"STARPORT. BUT SOMETHING IS WRONG. THE\n"
		"MONSTERS HAVE BROUGHT THEIR OWN REALITY\n"
		"WITH THEM, AND THE STARPORT'S TECHNOLOGY\n"
		"IS BEING SUBVERTED BY THEIR PRESENCE.\n"
		"\n"
		"AHEAD, YOU SEE AN OUTPOST OF HELL, A\n"
		"FORTIFIED ZONE. IF YOU CAN GET PAST IT,\n"
		"YOU CAN PENETRATE INTO THE HAUNTED HEART\n"
		"OF THE STARBASE AND FIND THE CONTROLLING\n"
		"SWITCH WHICH HOLDS EARTH'S POPULATION\n"
		"HOSTAGE."},

	/* After level 11, put this: */

	{At(GameTextId::Commercial2Text),
		"YOU HAVE WON! YOUR VICTORY HAS ENABLED\n"
		"HUMANKIND TO EVACUATE EARTH AND ESCAPE\n"
		"THE NIGHTMARE.  NOW YOU ARE THE ONLY\n"
		"HUMAN LEFT ON THE FACE OF THE PLANET.\n"
		"CANNIBAL MUTATIONS, CARNIVOROUS ALIENS,\n"
		"AND EVIL SPIRITS ARE YOUR ONLY NEIGHBORS.\n"
		"YOU SIT BACK AND WAIT FOR DEATH, CONTENT\n"
		"THAT YOU HAVE SAVED YOUR SPECIES.\n"
		"\n"
		"BUT THEN, EARTH CONTROL BEAMS DOWN A\n"
		"MESSAGE FROM SPACE: \"SENSORS HAVE LOCATED\n"
		"THE SOURCE OF THE ALIEN INVASION. IF YOU\n"
		"GO THERE, YOU MAY BE ABLE TO BLOCK THEIR\n"
		"ENTRY.  THE ALIEN BASE IS IN THE HEART OF\n"
		"YOUR OWN HOME CITY, NOT FAR FROM THE\n"
		"STARPORT.\" SLOWLY AND PAINFULLY YOU GET\n"
		"UP AND RETURN TO THE FRAY."},


	/* After level 20, put this: */

	{At(GameTextId::Commercial3Text),
		"YOU ARE AT THE CORRUPT HEART OF THE CITY,\n"
		"SURROUNDED BY THE CORPSES OF YOUR ENEMIES.\n"
		"YOU SEE NO WAY TO DESTROY THE CREATURES'\n"
		"ENTRYWAY ON THIS SIDE, SO YOU CLENCH YOUR\n"
		"TEETH AND PLUNGE THROUGH IT.\n"
		"\n"
		"THERE MUST BE A WAY TO CLOSE IT ON THE\n"
		"OTHER SIDE. WHAT DO YOU CARE IF YOU'VE\n"
		"GOT TO GO THROUGH HELL TO GET TO IT?"},


	/* After level 29, put this: */

	{At(GameTextId::Commercial4Text),
		"THE HORRENDOUS VISAGE OF THE BIGGEST\n"
		"DEMON YOU'VE EVER SEEN CRUMBLES BEFORE\n"
		"YOU, AFTER YOU PUMP YOUR ROCKETS INTO\n"
		"HIS EXPOSED BRAIN. THE MONSTER SHRIVELS\n"
		"UP AND DIES, ITS THRASHING LIMBS\n"
		"DEVASTATING UNTOLD MILES OF HELL'S\n"
		"SURFACE.\n"
		"\n"
		"YOU'VE DONE IT. THE INVASION IS OVER.\n"
		"EARTH IS SAVED. HELL IS A WRECK. YOU\n"
		"WONDER WHERE BAD FOLKS WILL GO WHEN THEY\n"
		"DIE, NOW. WIPING THE SWEAT FROM YOUR\n"
		"FOREHEAD YOU BEGIN THE LONG TREK BACK\n"
		"HOME. REBUILDING EARTH OUGHT TO BE A\n"
		"LOT MORE FUN THAN RUINING IT WAS.\n"},

	/* Before level 31, put this: */

	{At(GameTextId::Commercial5Text),
		"CONGRATULATIONS, YOU'VE FOUND THE SECRET\n"
		"LEVEL! LOOKS LIKE IT'S BEEN BUILT BY\n"
		"HUMANS, RATHER THAN DEMONS. YOU WONDER\n"
		"WHO THE INMATES OF THIS CORNER OF HELL\n"
		"WILL BE."},


	/* Before level 32, put this: */

	{At(GameTextId::Commercial6Text),
		"CONGRATULATIONS, YOU'VE FOUND THE\n"
		"SUPER SECRET LEVEL!  YOU'D BETTER\n"
		"BLAZE THROUGH THIS ONE!\n"},

	/*** Plutonia ***/
	/* after map 06 */

	{At(GameTextId::Plutonia1Text),
		"You gloat over the steaming carcass of the\n"
		"Guardian.  With its death, you've wrested\n"
		"the Accelerator from the stinking claws\n"
		"of Hell.  You relax and glance around the\n"
		"room.  Damn!  There was supposed to be at\n"
		"least one working prototype, but you can't\n"
		"see it. The demons must have taken it.\n"
		"\n"
		"You must find the prototype, or all your\n"
		"struggles will have been wasted. Keep\n"
		"moving, keep fighting, keep killing.\n"
		"Oh yes, keep living, too."},


	/* after map 11 */

	{At(GameTextId::Plutonia2Text),
		"Even the deadly Arch-Vile labyrinth could\n"
		"not stop you, and you've gotten to the\n"
		"prototype Accelerator which is soon\n"
		"efficiently and permanently deactivated.\n"
		"\n"
		"You're good at that kind of thing."},


	/* after map 20 */

	{At(GameTextId::Plutonia3Text),
		"You've bashed and battered your way into\n"
		"the heart of the devil-hive.  Time for a\n"
		"Search-and-Destroy mission, aimed at the\n"
		"Gatekeeper, whose foul offspring is\n"
		"cascading to Earth.  Yeah, he's bad. But\n"
		"you know who's worse!\n"
		"\n"
		"Grinning evilly, you check your gear, and\n"
		"get ready to give the bastard a little Hell\n"
		"of your own making!"},

	/* after map 30 */

	{At(GameTextId::Plutonia4Text),
		"The Gatekeeper's evil face is splattered\n"
		"all over the place.  As its tattered corpse\n"
		"collapses, an inverted Gate forms and\n"
		"sucks down the shards of the last\n"
		"prototype Accelerator, not to mention the\n"
		"few remaining demons.  You're done. Hell\n"
		"has gone back to pounding bad dead folks \n"
		"instead of good live ones.  Remember to\n"
		"tell your grandkids to put a rocket\n"
		"launcher in your coffin. If you go to Hell\n"
		"when you die, you'll need it for some\n"
		"final cleaning-up ..."},

	/* before map 31 */

	{At(GameTextId::Plutonia5Text),
		"You've found the second-hardest level we\n"
		"got. Hope you have a saved game a level or\n"
		"two previous.  If not, be prepared to die\n"
		"aplenty. For master marines only."},

	/* before map 32 */

	{At(GameTextId::Plutonia6Text),
		"Betcha wondered just what WAS the hardest\n"
		"level we had ready for ya?  Now you know.\n"
		"No one gets out alive."},

	/*** TNT: Evilution ***/

	{At(GameTextId::Tnt1Text),
		"You've fought your way out of the infested\n"
		"experimental labs.   It seems that UAC has\n"
		"once again gulped it down.  With their\n"
		"high turnover, it must be hard for poor\n"
		"old UAC to buy corporate health insurance\n"
		"nowadays..\n"
		"\n"
		"Ahead lies the military complex, now\n"
		"swarming with diseased horrors hot to get\n"
		"their teeth into you. With luck, the\n"
		"complex still has some warlike ordnance\n"
		"laying around."},


	{At(GameTextId::Tnt2Text),
		"You hear the grinding of heavy machinery\n"
		"ahead.  You sure hope they're not stamping\n"
		"out new hellspawn, but you're ready to\n"
		"ream out a whole herd if you have to.\n"
		"They might be planning a blood feast, but\n"
		"you feel about as mean as two thousand\n"
		"maniacs packed into one mad killer.\n"
		"\n"
		"You don't plan to go down easy."},


	{At(GameTextId::Tnt3Text),
		"The vista opening ahead looks real damn\n"
		"familiar. Smells familiar, too -- like\n"
		"fried excrement. You didn't like this\n"
		"place before, and you sure as hell ain't\n"
		"planning to like it now. The more you\n"
		"brood on it, the madder you get.\n"
		"Hefting your gun, an evil grin trickles\n"
		"onto your face. Time to take some names."},

	{At(GameTextId::Tnt4Text),
		"Suddenly, all is silent, from one horizon\n"
		"to the other. The agonizing echo of Hell\n"
		"fades away, the nightmare sky turns to\n"
		"blue, the heaps of monster corpses start \n"
		"to evaporate along with the evil stench \n"
		"that filled the air. Jeeze, maybe you've\n"
		"done it. Have you really won?\n"
		"\n"
		"Something rumbles in the distance.\n"
		"A blue light begins to glow inside the\n"
		"ruined skull of the demon-spitter."},


	{At(GameTextId::Tnt5Text),
		"What now? Looks totally different. Kind\n"
		"of like King Tut's condo. Well,\n"
		"whatever's here can't be any worse\n"
		"than usual. Can it?  Or maybe it's best\n"
		"to let sleeping gods lie.."},


	{At(GameTextId::Tnt6Text),
		"Time for a vacation. You've burst the\n"
		"bowels of hell and by golly you're ready\n"
		"for a break. You mutter to yourself,\n"
		"Maybe someone else can kick Hell's ass\n"
		"next time around. Ahead lies a quiet town,\n"
		"with peaceful flowing water, quaint\n"
		"buildings, and presumably no Hellspawn.\n"
		"\n"
		"As you step off the transport, you hear\n"
		"the stomp of a cyberdemon's iron shoe."},



	/*
	 * Character cast strings F_FINALE.C
	 */
	{At(GameTextId::CastCallZombie), "ZOMBIEMAN"},
	{At(GameTextId::CastCallShotgun), "SHOTGUN GUY"},
	{At(GameTextId::CastCallHeavy), "HEAVY WEAPON DUDE"},
	{At(GameTextId::CastCallImp), "IMP"},
	{At(GameTextId::CastCallDemon), "DEMON"},
	{At(GameTextId::CastCallLostSoul), "LOST SOUL"},
	{At(GameTextId::CastCallCacodemon), "CACODEMON"},
	{At(GameTextId::CastCallHellKnight), "HELL KNIGHT"},
	{At(GameTextId::CastCallBaron), "BARON OF HELL"},
	{At(GameTextId::CastCallArachnotron), "ARACHNOTRON"},
	{At(GameTextId::CastCallPain), "PAIN ELEMENTAL"},
	{At(GameTextId::CastCallRevenant), "REVENANT"},
	{At(GameTextId::CastCallMancubus), "MANCUBUS"},
	{At(GameTextId::CastCallArchVile), "ARCH-VILE"},
	{At(GameTextId::CastCallSpider), "THE SPIDER MASTERMIND"},
	{At(GameTextId::CastCallCyberdemon), "THE CYBERDEMON"},
	{At(GameTextId::CastCallHero), "OUR HERO"},
};
static_assert(std::ranges::all_of(English, [](const char* text) { return text != nullptr; }), "every GameTextId needs an English text");
