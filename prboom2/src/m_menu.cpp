// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *  DOOM selection menu, options, episode etc. (aka Big Font menus)
 *  Sliders and icons. Kinda widget stuff.
 *  Setup Menus.
 *  Extended HELP screens.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef _MSC_VER
#include <io.h>
#else
#include <unistd.h>
#endif

#include <stdio.h>
#include <time.h>

#include <array>
#include <format>
#include <optional>
#include <string>
#include <utility>

#include "SDL.h"

#include "doomdef.hpp"
#include "doomstat.hpp"
#include "dstrings.hpp"
#include "d_main.hpp"
#include "v_video.hpp"
#include "w_wad.hpp"
#include "r_main.hpp"
#include "hu_stuff.hpp"
#include "st_stuff.hpp"
#include "g_game.hpp"
#include "s_sound.hpp"
#include "sounds.hpp"
#include "m_menu.hpp"
#include "cpp/EnumArray.hpp"
#include "d_deh.hpp"
#include "m_file.hpp"
#include "m_misc.hpp"
#include "lprintf.hpp"
#include "am_map.hpp"
#include "i_glob.hpp"
#include "i_main.hpp"
#include "i_system.hpp"
#include "i_video.hpp"
#include "i_sound.hpp"
#include "smooth.hpp"
#include "r_fps.hpp"
#include "r_main.hpp"
#include "r_patch.hpp"
#include "r_segs.hpp"
#include "f_finale.hpp"
#include "e6y.hpp"//e6y

#include "cpp/Util.hpp"

#include "dsda/episode.hpp"
#include "dsda/exhud.hpp"
#include "dsda/features.hpp"
#include "dsda/font.hpp"
#include "dsda/game_controller.hpp"
#include "dsda/global.hpp"
#include "dsda/mapinfo.hpp"
#include "dsda/messenger.hpp"
#include "dsda/settings.hpp"
#include "dsda/key_frame.hpp"
#include "dsda/input.hpp"
#include "dsda/palette.hpp"
#include "dsda/save.hpp"
#include "dsda/skill_info.hpp"
#include "dsda/skip.hpp"
#include "dsda/time.hpp"
#include "dsda/console.hpp"
#include "dsda/stretch.hpp"
#include "dsda/text_color.hpp"
#include "dsda/utility.hpp"
#include "dsda/wad_stats.hpp"

#include "heretic/mn_menu.hpp"
#include "heretic/sb_bar.hpp"
#include "heretic/dstrings.hpp"

/////////////////////////////
//
// booleans for setup screens
// these tell you what state the setup screens are in, and whether any of
// the overlay screens (automap colors, reset button message) should be
// displayed

static dboolean setup_active = false; // in one of the setup screens
static dboolean set_general_active = false;
static dboolean set_keybnd_active = false; // in key binding setup screens
static dboolean set_display_active = false;
static dboolean set_demos_active = false; // in demos setup screen
static dboolean set_compatibility_active = false;
static dboolean set_skill_builder_active = false;
static dboolean set_weapon_active = false; // in weapons setup screen
static dboolean set_auto_active = false;   // in automap setup screen
static dboolean level_table_active = false;
static dboolean setup_select = false;    // changing an item
static dboolean setup_gather = false;    // gathering keys for value
static dboolean colorbox_active = false; // color palette being shown


static constexpr int32_t QuickSaveSlot = 0;

static int messageToPrint; // 1 = message to be printed

// CPhipps - static const
static const char* messageString; // ...and here is the message string!

static MenuActive messageLastMenuActive;

static dboolean messageNeedsInput; // timed message = no input from user

enum struct Confirmation : int32_t
{
	Null = -1,
	No   = 0,
	Yes  = 1,
};
static void (*messageRoutine)(Confirmation response);

static void M_DrawBackground(const char* flat, int scrn)
{
	if(dsda_IntConfig(ConfigId::MenuBackground) == 2)
		V_DrawBackground(flat, scrn);
}

// we are going to be entering a savegame string

int saveStringEnter;
int saveSlot;      // which slot to save in
static int saveCharIndex; // which char we're editing
// old save description before edit
static char saveOldString[SaveStringSize];

dboolean inhelpscreens; // indicates we are in or just left a help screen

dboolean BorderNeedRefresh;

MenuActive menuactive; // The menus are up

static constexpr int32_t SkullXOffset = -32;
static constexpr int32_t LineHeight = 16;

char savegamestrings[10][SaveStringSize];

short itemOn;                  // menu item skull is on (for Big Font menus)
static short skullAnimCounter; // skull animation counter
static short whichSkull;       // which skull to draw (he blinks)

// graphic name of skulls

static const char skullName[2][/*8*/9] = {"M_SKULL1", "M_SKULL2"};

menu_t* currentMenu; // current menudef

static int current_page;

//
// PROTOTYPES
//
static void M_Episode(int choice);
static void M_ChooseSkill(int choice);
static void M_EndGame(int choice);
static void M_ReadThis(int choice);
static void M_ReadThis2(int choice);

static void M_SfxVol(int choice);
static void M_MusicVol(int choice);
static void M_SizeDisplay(int choice);
static void M_Sound(int choice);

static void M_FinishReadThis(int choice);
static void M_FinishHelp(int choice); // killough 10/98
static void M_LoadSelect(int choice);
static void M_SaveSelect(int choice);
static void M_ReadSaveStrings();
static void M_QuickSave();
static void M_QuickLoad();

static void M_DrawMainMenu();
static void M_DrawReadThis1();
static void M_DrawReadThis2();
static void M_DrawSkillMenu();
static void M_DrawEpisode();
static void M_DrawOptions();
static void M_DrawSound();
static void M_DrawLoad();
static void M_DrawSave();
static void M_DrawHelp(); // phares 5/04/98
static void M_DrawAd();

static void M_DrawSaveLoadBorder(int x, int y, dboolean selected);
static void M_DrawThermo(int x, int y, int thermWidth, int thermRange, int thermDot, ColorRange color);
static void M_DrawThermoSmall(int x, int y, int thermWidth, int thermRange, int thermDot, const setup_menu_t* setup_item);
static void M_DrawEmptyCell(menu_t* menu, int item);
static void M_DrawSelCell(menu_t* menu, int item);
static void M_WriteText(int x, int y, const char* string, ColorRange cm);
static int M_StringWidth(const char* string);
static int M_StringHeight(const char* string);
static void M_DrawTitle(int y, const char* text, ColorRange cm);
static dboolean M_MenuHasMissingRequiredLumps(const menu_t* menu);
static void M_StartMessage(const char* string, void (*routine)(Confirmation response), dboolean input);
static void M_StopMessage();

static dboolean M_MouseTabHovered(int page);

// phares 3/30/98
// prototypes added to support Setup Menus and Extended HELP screens

static void M_General(int); // killough 10/98
static void M_KeyBindings(int choice);
static void M_Display(int);
static void M_Demos(int);
static void M_Compatibility(int);
static void M_Weapons(int);
static void M_Automap(int);
static void M_LevelTable(int);
static void M_DrawGeneral(); // killough 10/98
static void M_DrawKeybnd();
static void M_DrawDisplay();
static void M_DrawDemos();
static void M_DrawCompatibility();
static void M_DrawSkillBuilder();
static void M_DrawWeapons();
static void M_DrawAutoMap();
static void M_DrawLevelTable();
static void M_DrawExtHelp();

static void CSNewGame();
static void CSPistolStart();
static void CSCurrentLoadout();

static int M_GetPixelWidth(const char*);
static void M_DrawString(int cx, int cy, ColorRange color, const char* ch);
static void M_DrawMenuString(int, int, ColorRange);
static void M_DrawStringCentered(int, int, ColorRange, const char*);

static void M_InitExtendedHelp();
static void M_ExtHelpNextScreen(int);
static void M_ExtHelp(int);
static int M_GetKeyString(KeyCode, int);

// end of prototypes added to support Setup Menus and Extended HELP screens

static constexpr EnumArray<char, KeyCode, KeyCode::AsciiCount> shiftxform =
{
	0,
	1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
	11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
	21, 22, 23, 24, 25, 26, 27, 28, 29, 30,
	31,
	' ', '!', '"', '#', '$', '%', '&',
	'"', // shift-'
	'(', ')', '*', '+',
	'<', // shift-,
	'_', // shift--
	'>', // shift-.
	'?', // shift-/
	')', // shift-0
	'!', // shift-1
	'@', // shift-2
	'#', // shift-3
	'$', // shift-4
	'%', // shift-5
	'^', // shift-6
	'&', // shift-7
	'*', // shift-8
	'(', // shift-9
	';',
	':', // shift-;
	'<',
	'+', // shift-=
	'>', '?', '@',
	'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N',
	'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
	'{', // shift-[
	'|', // shift-backslash
	'}', // shift-]
	'"', '_',
	'~', // shift-`
	'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N',
	'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
	'{', '|', '}', '~', 127
};

static ColorRange cr_title;
static ColorRange cr_tab;
static ColorRange cr_tab_highlight;
static ColorRange cr_label;
static ColorRange cr_label_highlight;
static ColorRange cr_label_edit;
static ColorRange cr_value;
static ColorRange cr_value_highlight;
static ColorRange cr_value_edit;
static ColorRange cr_info_highlight;
static ColorRange cr_info_edit;
static ColorRange cr_warning;
static ColorRange cr_scrollbar;

static void M_LoadTextColors()
{
	cr_title = dsda_TextCR(TextColorIndex::MenuTitle);
	cr_tab = dsda_TextCR(TextColorIndex::MenuTab);
	cr_tab_highlight = dsda_TextCR(TextColorIndex::MenuTabHighlight);
	cr_label = dsda_TextCR(TextColorIndex::MenuLabel);
	cr_label_highlight = dsda_TextCR(TextColorIndex::MenuLabelHighlight);
	cr_label_edit = dsda_TextCR(TextColorIndex::MenuLabelEdit);
	cr_value = dsda_TextCR(TextColorIndex::MenuValue);
	cr_value_highlight = dsda_TextCR(TextColorIndex::MenuValueHighlight);
	cr_value_edit = dsda_TextCR(TextColorIndex::MenuValueEdit);
	cr_info_highlight = dsda_TextCR(TextColorIndex::MenuInfoHighlight);
	cr_info_edit = dsda_TextCR(TextColorIndex::MenuInfoEdit);
	cr_warning = dsda_TextCR(TextColorIndex::MenuWarning);
	cr_scrollbar = dsda_TextCR(TextColorIndex::MenuScrollbar);
}

static const dsda_font_t* menu_font;

static void M_LoadMenuFont()
{
	menu_font = &hud_font;
}

/////////////////////////////////////////////////////////////////////////////
//
// DOOM MENUS
//

/////////////////////////////
//
// The menu_buffer is used to construct strings for display on the screen.

static constexpr int32_t MenuBufferSize = 128;

static char menu_buffer[MenuBufferSize];

/////////////////////////////
//
// MAIN MENU
//

// MainItem provides numerical values for which Big Font screen you're on

enum struct MainItem : int32_t
{
	NewGame = 0,
	LoadGame,
	SaveGame,
	Options,
	ReadThis,
	QuitDoom,
	End
};

//
// MainMenu is the definition of what the main menu Screen should look
// like. Each entry shows that the cursor can land on each item (1), the
// built-in graphic lump (i.e. "M_NGAME") that should be displayed,
// the program which takes over when an item is selected, and the hotkey
// associated with the item.
//

static menuitem_t MainMenu[] =
{
	{MenuItemType::Action, "M_NGAME", M_NewGame, KeyCode::N, "NEW GAME"},
	{MenuItemType::Action, "M_OPTION", M_Options, KeyCode::O, "OPTIONS"},
	{MenuItemType::Action, "M_LOADG", M_LoadGame, KeyCode::L, "LOAD GAME"},
	{MenuItemType::Action, "M_SAVEG", M_SaveGame, KeyCode::S, "SAVE GAME"},
	{MenuItemType::Action, "M_RDTHIS", M_ReadThis, KeyCode::R, "READ THIS"},
	{MenuItemType::Action, "M_QUITG", M_QuitDOOM, KeyCode::Q, "QUIT GAME"}
};

menu_t MainDef =
{
	std::to_underlying(MainItem::End), // number of menu items
	nullptr,               // previous menu screen
	MainMenu,       // table that defines menu items
	M_DrawMainMenu, // drawing routine
	97, 64,         // initial cursor position
	0               // last menu item the user was on
};

//
// M_DrawMainMenu
//

static void M_DrawMainMenu()
{
	if(raven) return MN_DrawMainMenu();

	// CPhipps - patch drawing updated
	V_DrawNamePatch(94, 2, 0, "M_DOOM", ColorRange::Default, PatchTranslation::Stretch);
}

/////////////////////////////
//
// Read This! MENU 1 & 2
//

// There are no menu items on the Read This! screens, so ReadThis1Item just
// provides a placeholder to maintain structure.

enum struct ReadThis1Item : int32_t
{
	Empty,
	End
};

enum struct ReadThis2Item : int32_t
{
	Empty,
	End
};

enum struct HelpItem : int32_t // killough 10/98
{
	Empty,
	End
};


// The definitions of the Read This! screens

static menuitem_t ReadMenu1[] =
{
	{MenuItemType::Action, "", M_ReadThis2, KeyCode::None}
};

static menuitem_t ReadMenu2[] =
{
	{MenuItemType::Action, "", M_FinishReadThis, KeyCode::None}
};

static menuitem_t HelpMenu[] = // killough 10/98
{
	{MenuItemType::Action, "", M_FinishHelp, KeyCode::None}
};

static menu_t ReadDef1 =
{
	std::to_underlying(ReadThis1Item::End),
	&MainDef,
	ReadMenu1,
	M_DrawReadThis1,
	330, 175,
	//280,185,              // killough 2/21/98: fix help screens
	0
};

static menu_t ReadDef2 =
{
	std::to_underlying(ReadThis2Item::End),
	&ReadDef1,
	ReadMenu2,
	M_DrawReadThis2,
	330, 175,
	0
};

static menu_t HelpDef = // killough 10/98
{
	std::to_underlying(HelpItem::End),
	&HelpDef,
	HelpMenu,
	M_DrawHelp,
	330, 175,
	0
};

//
// M_ReadThis
//

static void M_ReadThis(int choice)
{
	M_SetupNextMenu(&ReadDef1);
}

static void M_ReadThis2(int choice)
{
	M_SetupNextMenu(&ReadDef2);
}

static void M_FinishReadThis(int choice)
{
	M_SetupNextMenu(&MainDef);
}

static void M_FinishHelp(int choice) // killough 10/98
{
	M_SetupNextMenu(&MainDef);
}

//
// Read This Menus
// Had a "quick hack to fix romero bug"
//
// killough 10/98: updated with new screens

static void M_DrawReadThis1()
{
	inhelpscreens = true;

	if(pwad_help2_check || gamemode == GameMode::Shareware)
		M_DrawAd();
	else
		M_DrawCredits();
}

//
// Read This Menus - optional second page.
//
// killough 10/98: updated with new screens

static void M_DrawReadThis2()
{
	const char* helplump = (gamemode == GameMode::Commercial) ? "HELP" : "HELP1";
	int pwadmaps = W_PWADMapsExist(); // show help screen for IWAD

	inhelpscreens = true;

	if(W_PWADLumpNameExists(helplump) || !pwadmaps)
		M_DrawHelp();
	else if(W_PWADLumpNameExists("CREDIT"))
		M_DrawCredits();
	else
		M_DrawCreditsDynamic();
}

/////////////////////////////
//
// EPISODE SELECT
//

// The definitions of the Episodes menu

menu_t EpiDef =
{
	.prevMenu = &MainDef,
	.routine = M_DrawEpisode,
	.x = 48,
	.y = 63,
};

//
//    M_Episode
//

static int chosen_episode;

static void M_DrawEpisode()
{
	if(raven) return MN_DrawEpisode();

	// CPhipps - patch drawing updated
	V_DrawNamePatch(54, EpiDef.y - 25, 0, "M_EPISOD", ColorRange::Default, PatchTranslation::Stretch);
}

static void M_Episode(int choice)
{
	if(gamemode == GameMode::Shareware && choice && !episodes[choice].vanilla)
	{
		M_StartMessage(current_game_text[GameTextId::SharewareString], nullptr, false); // Ty 03/27/98 - externalized
		M_SetupNextMenu(&ReadDef1);
		return;
	}

	// Heretic shareware is different than Doom shareware in that it shows
	// the episode select, but will display a message when selecting
	// other episodes. This code shows that message and avoids a crash.
	//
	if(heretic && gamemode == GameMode::Shareware && choice && episodes[choice].vanilla)
	{
		M_StartMessage(HereticSharewareString, nullptr, false); // externalized
		M_SetupNextMenu(&InfoDef1);
		return;
	}

	chosen_episode = choice;

	if(hexen) // hack hexen class as "episode menu"
		MN_UpdateClass(chosen_episode);

	M_SetupNextMenu(&SkillDef);
}

/////////////////////////////
//
// SKILL SELECT
//

// The definitions of the Skill Select menu

menu_t SkillDef =
{
	.prevMenu = &EpiDef,
	.routine = M_DrawSkillMenu,
	.x = 48,
	.y = 63,
};

//
// M_NewGame
//

static void M_DrawSkillMenu()
{
	if(raven) return MN_DrawSkillMenu();

	// CPhipps - patch drawing updated
	V_DrawNamePatch(96, 14, 0, "M_NEWG", ColorRange::Default, PatchTranslation::Stretch);
	V_DrawNamePatch(54, 38, 0, "M_SKILL", ColorRange::Default, PatchTranslation::Stretch);
}

void M_NewGame(int choice)
{
	if(demorecording)
	{
		/* killough 5/26/98: exclude during demo recordings */
		M_StartMessage("you can't start a new game\n"
			"while recording a demo!\n\npress a key.",
			nullptr, false); // killough 5/26/98: not externalized
		return;
	}

	// Chex Quest disabled the episode select screen, as did Doom II.
	if(num_episodes <= 1 && !hexen)
		M_SetupNextMenu(&SkillDef);
	else
		M_SetupNextMenu(&EpiDef);
}

static int chosen_skill;

static void M_FinishGameSelection()
{
	int episode, map;

	if(num_episodes)
	{
		episode = episodes[chosen_episode].start_episode;
		map = episodes[chosen_episode].start_map;
	}
	else
	{
		episode = 1;
		map = 1;
	}

	G_DeferedInitNew(chosen_skill, episode, map);

	if(hexen)
		SB_SetClassData();

	M_ClearMenus();
}

// CPhipps - static
static void M_VerifySkill(const Confirmation response)
{
	if(response != Confirmation::No)
		M_FinishGameSelection();
}

static void M_ChooseSkill(int choice)
{
	chosen_skill = choice;

	if(choice < num_skills && (skill_infos[choice].flags & SkillFlag::MustConfirm) != SkillFlag{})
	{
		const char* message;

		if(skill_infos[choice].must_confirm)
			message = skill_infos[choice].must_confirm;
		else
			message = current_game_text[GameTextId::Nightmare]; // Ty 03/27/98 - externalized

		M_StartMessage(message, M_VerifySkill, true);
		M_SetupNextMenu(&ReadDef1); // Clear in-menu variables when "no" or "ESC"

		return;
	}

	M_FinishGameSelection();
}

/////////////////////////////
//
// LOAD GAME MENU
//

// numerical values for the Load Game slots

enum struct LoadItem : int32_t
{
	Slot1,
	Slot2,
	Slot3,
	Slot4,
	Slot5,
	Slot6,
	Slot7,
	End
};

static int current_save_page = 1; // 0 is the quicksaves page
static int current_save_item = 0;

const int save_page_limit = 17;
const char* saves_pages[] =
{
	"Q", "1", "2", "3",
	"4", "5", "6", "7",
	"8", "9", "10", "11",
	"12", "13", "14", "15",
	"16", nullptr
};

// The definitions of the Load Game screen

static menuitem_t LoadMenue[] =
{
	{MenuItemType::Action, "", M_LoadSelect, KeyCode::Digit1},
	{MenuItemType::Action, "", M_LoadSelect, KeyCode::Digit2},
	{MenuItemType::Action, "", M_LoadSelect, KeyCode::Digit3},
	{MenuItemType::Action, "", M_LoadSelect, KeyCode::Digit4},
	{MenuItemType::Action, "", M_LoadSelect, KeyCode::Digit5},
	{MenuItemType::Action, "", M_LoadSelect, KeyCode::Digit6},
	{MenuItemType::Action, "", M_LoadSelect, KeyCode::Digit7}, //jff 3/15/98 extend number of slots
	{MenuItemType::Action, "", M_LoadSelect, KeyCode::Digit8},
};

menu_t LoadDef =
{
	std::to_underlying(LoadItem::End),
	&MainDef,
	LoadMenue,
	M_DrawLoad,
	80, 34, //jff 3/15/98 move menu up
	0
};

static constexpr int32_t LoadGraphicY = 8;

// [FG] delete a savegame

dboolean delete_verify = false;

static void M_DeleteSaveGame(int slot)
{
	char* name;

	if(dsda_LastSaveSlot() == slot)
		dsda_ResetLastSaveSlot();

	name = dsda_SaveGameName(slot, false);
	remove(name);
	Z_Free(name);

	M_ReadSaveStrings();
}

//
// Load/Save Highlight
//

static dboolean M_FileSlotEnabled(SaveOrLoadMenu menu, int item)
{
	// Disable unsaved slots
	if(menu == SaveOrLoadMenu::Load)
		return LoadMenue[item].status == MenuItemType::Action;

	// Disable quicksave page items
	if(menu == SaveOrLoadMenu::Save)
		return current_page != 0;

	return false;
}

dboolean M_FileBoxSelected(SaveOrLoadMenu menu, int item)
{
	// Disabled slots -> never highlight
	if(!M_FileSlotEnabled(menu, item))
		return false;

	// Mouse highlight
	if(M_MouseHovered(item))
		return true;

	return false;
}

ColorRange M_FileTextColor(SaveOrLoadMenu menu, int item)
{
	return M_FileSlotEnabled(menu, item) ? ColorRange::Default : ColorRange::Darken;
}

//
// Highlight functions
//

ColorRange M_HighlightColor(dboolean highlight, ColorRange color)
{
	if(highlight &&
		color >= ColorRange::Default && color < ColorRange::HudLimit)
		return static_cast<ColorRange>(std::to_underlying(ColorRange::Bright) + std::to_underlying(color));

	return color;
}

PatchTranslation M_AddColorFlag(ColorRange color)
{
	return color != ColorRange::Default ? PatchTranslation::Trans : PatchTranslation::None;
}

//
// M_LoadGame & Cie.
//

static void M_DrawLoad()
{
	int i;
	current_save_page = current_page;
	current_save_item = itemOn;

	if(raven) return MN_DrawLoad();

	//jff 3/15/98 use symbolic load position
	// CPhipps - patch drawing updated
	V_DrawNamePatch(72, LoadGraphicY, 0, "M_LOADG", ColorRange::Default, PatchTranslation::Stretch);
	for(i = 0; i < std::to_underlying(LoadItem::End); i++)
	{
		dboolean selected = M_FileBoxSelected(SaveOrLoadMenu::Load, i);
		ColorRange textcolor = M_HighlightColor(selected, M_FileTextColor(SaveOrLoadMenu::Load, i));

		M_DrawSaveLoadBorder(LoadDef.x, LoadDef.y + LineHeight * i, selected);
		M_WriteText(LoadDef.x, LoadDef.y + LineHeight * i, savegamestrings[i], textcolor);
	}

	M_DrawTabs(saves_pages, 5, 145);

	if(delete_verify)
		M_DrawDelVerify();
}

//
// Draw border for the savegame description
//

static void M_DrawSaveLoadBorder(int x, int y, dboolean selected)
{
	int i;
	ColorRange color = M_HighlightColor(selected, ColorRange::Default);
	PatchTranslation flags = PatchTranslation::Stretch | M_AddColorFlag(color);

	V_DrawNamePatch(x-8, y+7, 0, "M_LSLEFT", color, static_cast<PatchTranslation>(flags));

	for(i = 0; i < 24; i++)
	{
		V_DrawNamePatch(x, y+7, 0, "M_LSCNTR", color, static_cast<PatchTranslation>(flags));
		x += 8;
	}

	V_DrawNamePatch(x, y+7, 0, "M_LSRGHT", color, static_cast<PatchTranslation>(flags));
}

//
// User wants to load this game
//

void M_LoadSelect(int choice)
{
	if(!dsda_AllowMenuLoad(choice + current_page * g_menu_save_page_size))
	{
		M_StartMessage(
			"you can't load this game\n"
			"under these conditions!\n\npress a key.",
			nullptr, false); // killough 5/26/98: not externalized
		return;
	}

	// CPhipps - Modified so savegame filename is worked out only internal
	//  to g_game.c, this only passes the slot.

	// killough 3/16/98, 5/15/98: add slot, cmd
	G_LoadGame(choice + current_page * g_menu_save_page_size, false);
	M_ClearMenus();
}

//
// killough 5/15/98: add forced loadgames
//

static char* forced_loadgame_message;

static void M_VerifyForcedLoadGame(const Confirmation response)
{
	if(response != Confirmation::No)
		G_ForcedLoadGame();
	Z_Free(forced_loadgame_message); // free the message Z_Strdup()'ed below
	M_ClearMenus();
}

void M_ForcedLoadGame(const char* msg)
{
	forced_loadgame_message = Z_Strdup(msg); // Z_Free()'d above
	M_StartMessage(forced_loadgame_message, M_VerifyForcedLoadGame, true);
}

//
// Selected from DOOM menu
//

void M_LoadGame(int choice)
{
	delete_verify = false;

	if(!dsda_AllowAnyMenuLoad())
	{
		M_StartMessage(
			"you can't load a game\n"
			"under these conditions!\n\npress a key.",
			nullptr, false); // killough 5/26/98: not externalized
		return;
	}

	M_SetupNextMenu(&LoadDef);
	current_page = current_save_page;
	itemOn = current_save_item;
	M_ReadSaveStrings();
}

/////////////////////////////
//
// SAVE GAME MENU
//

// The definitions of the Save Game screen

static menuitem_t SaveMenu[] =
{
	{MenuItemType::Action, "", M_SaveSelect, KeyCode::Digit1},
	{MenuItemType::Action, "", M_SaveSelect, KeyCode::Digit2},
	{MenuItemType::Action, "", M_SaveSelect, KeyCode::Digit3},
	{MenuItemType::Action, "", M_SaveSelect, KeyCode::Digit4},
	{MenuItemType::Action, "", M_SaveSelect, KeyCode::Digit5},
	{MenuItemType::Action, "", M_SaveSelect, KeyCode::Digit6},
	{MenuItemType::Action, "", M_SaveSelect, KeyCode::Digit7}, //jff 3/15/98 extend number of slots
	{MenuItemType::Action, "", M_SaveSelect, KeyCode::Digit8},
};

menu_t SaveDef =
{
	std::to_underlying(LoadItem::End), // same number of slots as the Load Game screen
	&MainDef,
	SaveMenu,
	M_DrawSave,
	80, 34, //jff 3/15/98 move menu up
	0
};

//
// M_ReadSaveStrings
//  read the strings from the savegame files
//
static void M_ReadSaveStrings()
{
	int i;

	for(i = 0; i < std::to_underlying(LoadItem::End); i++)
	{
		char* name; // killough 3/22/98
		FILE* fp;   // killough 11/98: change to use stdio

		// killough 3/22/98
		name = dsda_SaveGameName(i + current_page * g_menu_save_page_size, false);

		fp = M_OpenFile(name, "rb");
		Z_Free(name);

		if(!fp || !fread(&savegamestrings[i], SaveStringSize, 1, fp))
		{
			strcpy(&savegamestrings[i][0], current_game_text[GameTextId::EmptyString]); // Ty 03/27/98 - externalized
			LoadMenue[i].status = MenuItemType::Inactive;
		}
		else
		{
			LoadMenue[i].status = MenuItemType::Action;
		}

		if(fp)
		{
			fclose(fp);
		}
	}
}

static constexpr int32_t SlotScanMax = 112;

static int M_AutoSaveSlot(const char* target_name)
{
	char name_in_file[SaveStringSize];
	char slots[SlotScanMax] = {0};
	int return_slot = -1;
	glob_t* glob;
	FILE* fp;
	const char* file_name;
	int i;

	// First page is reserved to quicksaves
	for(i = 0; i < g_menu_save_page_size; i++)
		slots[i] = 1;

	glob = I_StartGlob(dsda_SaveDir(), "*savegame*.dsg", GlobFlag{});
	while(return_slot < 0)
	{
		file_name = I_NextGlob(glob);
		if(!file_name)
			break;

		fp = M_OpenFile(file_name, "rb");
		if(fp)
		{
			int slot;

			if(sscanf(dsda_BaseName(file_name), "%*[^0-9]%d.dsg", &slot))
			{
				if(slot < SlotScanMax)
					slots[slot] = 1;

				if(fread(name_in_file, SaveStringSize, 1, fp) && !strcmp(name_in_file, target_name))
				{
					return_slot = slot;
					slots[slot] = 0;
				}
			}

			fclose(fp);
		}
	}

	I_EndGlob(glob);

	if(return_slot < 0)
		return_slot = strnlen(slots, SlotScanMax);

	if(slots[return_slot] == 1)
		return_slot = -1;

	return return_slot;
}

void M_AutoSave()
{
	int slot;
	char target_name[SaveStringSize];

	FormatTo(target_name, "auto-{}", dsda_MapLumpName(gameepisode, gamemap));

	slot = M_AutoSaveSlot(target_name);
	G_SaveGame(slot, target_name);
	Message::Add("autosave");
}

//
//  M_SaveGame & Cie.
//
static void M_DrawSave()
{
	int i;
	current_save_page = current_page;
	current_save_item = itemOn;

	if(raven) return MN_DrawSave();

	//jff 3/15/98 use symbolic load position
	// CPhipps - patch drawing updated
	V_DrawNamePatch(72, LoadGraphicY, 0, "M_SAVEG", ColorRange::Default, PatchTranslation::Stretch);
	for(i = 0; i < std::to_underlying(LoadItem::End); i++)
	{
		dboolean selected = M_FileBoxSelected(SaveOrLoadMenu::Save, i);
		ColorRange textcolor = M_HighlightColor(selected, M_FileTextColor(SaveOrLoadMenu::Save, i));

		M_DrawSaveLoadBorder(SaveDef.x, SaveDef.y + LineHeight * i, selected);
		M_WriteText(SaveDef.x, SaveDef.y + LineHeight * i, savegamestrings[i], textcolor);
	}

	M_DrawTabs(saves_pages, 5, 145);

	if(saveStringEnter)
	{
		i = M_StringWidth(savegamestrings[saveSlot]);
		M_WriteText(SaveDef.x + i, SaveDef.y + LineHeight * saveSlot, "_", ColorRange::Default);
	}

	if(delete_verify)
		M_DrawDelVerify();
}

//
// M_Responder calls this when user is finished
//
static void M_DoSave(int choice)
{
	G_SaveGame(choice + current_page * g_menu_save_page_size, savegamestrings[choice]);
	M_ClearMenus();
}

//
// User wants to save. Start string input for M_Responder
//
static inline dboolean IsMapName(char* str)
{
	if(strlen(str) == 4 &&
		str[0] == 'E' && isdigit(str[1]) &&
		str[2] == 'M' && isdigit(str[3]))
	{
		return true;
	}

	if(strlen(str) == 5 &&
		str[0] == 'M' && str[1] == 'A' && str[2] == 'P' &&
		isdigit(str[3]) && isdigit(str[4]))
	{
		return true;
	}

	return false;
}

static void M_SaveSelect(int choice)
{
	if(current_save_page == 0)
		return;

	// we are going to be intercepting all chars
	saveStringEnter = 1;

	saveSlot = choice;
	strcpy(saveOldString, savegamestrings[choice]);
	if(!strcmp(savegamestrings[choice], current_game_text[GameTextId::EmptyString]) || // Ty 03/27/98 - externalized
		IsMapName(savegamestrings[choice]))
	{
		FormatTo(savegamestrings[choice], "{}", dsda_MapLumpName(gameepisode, gamemap));
	}
	saveCharIndex = strlen(savegamestrings[choice]);
}

//
// Selected from DOOM menu
//
void M_SaveGame(int choice)
{
	delete_verify = false;

	if(gamestate != GameState::Level)
		return;

	if(!dsda_AllowAnyMenuSave())
	{
		M_StartMessage(
			"you can't save the game\n"
			"under these conditions!\n\npress a key.",
			nullptr, false); // killough 5/26/98: not externalized
		return;
	}

	M_SetupNextMenu(&SaveDef);
	current_page = current_save_page;
	itemOn = current_save_item;
	M_ReadSaveStrings();
}

/////////////////////////////
//
// OPTIONS MENU
//

// numerical values for the Options menu items

enum struct OptionsItem : int32_t
{
	General, // killough 10/98
	Bindings,
	Display,
	Demos,
	Compatibility,
	Weapons,
	Automap,
	// SoundVol,
	LevelTable,
	End
};

// The definitions of the Options menu

static menuitem_t OptionsMenu[] =
{
	{MenuItemType::Action, "M_GENERL", M_General, KeyCode::G, "GENERAL"}, // killough 10/98
	{MenuItemType::Action, "M_KEYBND", M_KeyBindings, KeyCode::K, "KEY BINDINGS"},
	{MenuItemType::Action, "M_DSPLAY", M_Display, KeyCode::D, "DISPLAY"},
	{MenuItemType::Action, "M_DEMOS", M_Demos, KeyCode::M, "DEMOS"},
	{MenuItemType::Action, "M_COMP", M_Compatibility, KeyCode::C, "COMPATIBILITY"},
	{MenuItemType::Action, "M_WEAP", M_Weapons, KeyCode::W, "WEAPONS"},
	{MenuItemType::Action, "M_AUTO", M_Automap, KeyCode::A, "AUTOMAP"},
	// { M_ITEM_ACTION, "M_SVOL", M_Sound, KeyCode::S, "SOUND VOLUME" }, only available using the keybind
	{MenuItemType::Action, "M_LVLTBL", M_LevelTable, KeyCode::L, "LEVEL TABLE"},
};

menu_t OptionsDef =
{
	std::to_underlying(OptionsItem::End),
	&MainDef,
	OptionsMenu,
	M_DrawOptions,
	60, 37,
	0
};

//
// M_Options
//

static void M_DrawOptions()
{
	if(raven) return MN_DrawOptions();

	// CPhipps - patch drawing updated
	// proff/nicolas 09/20/98 -- changed for hi-res
	V_DrawNamePatch(108, 15, 0, "M_OPTTTL", ColorRange::Default, PatchTranslation::Stretch);
}

void M_Options(int choice)
{
	M_SetupNextMenu(&OptionsDef);
}

/////////////////////////////
//
// M_QuitDOOM
//
static SfxId quitsounds[8] =
{
	SfxId::Pldeth,
	SfxId::Dmpain,
	SfxId::Popain,
	SfxId::Slop,
	SfxId::Telept,
	SfxId::Posit1,
	SfxId::Posit3,
	SfxId::Sgtatk
};

static SfxId quitsounds2[8] =
{
	SfxId::Vilact,
	SfxId::Getpow,
	SfxId::Boscub,
	SfxId::Slop,
	SfxId::Skeswg,
	SfxId::Kntdth,
	SfxId::Bspact,
	SfxId::Sgtatk
};

static void M_QuitResponse(const Confirmation response)
{
	if(response == Confirmation::No)
		return;

	if(!netgame // killough 12/98
		&& !nosfxparm
		&& dsda_IntConfig(ConfigId::QuitSounds))
	{
		int i;

		if(gamemode == GameMode::Commercial)
			S_StartOptionalSound(quitsounds2[(gametic >> 2) & 7], SfxId::NoFallback, true);
		else
			S_StartOptionalSound(quitsounds[(gametic >> 2) & 7], SfxId::NoFallback, true);

		// wait till all sounds stopped or 3 seconds are over
		i = 30;
		while(i > 0)
		{
			I_uSleep(100000); // CPhipps - don't thrash cpu in this loop
			if(!I_AnySoundStillPlaying())
				break;
			i--;
		}
	}

	//e6y: I_SafeExit instead of exit - prevent recursive exits
	I_SafeExit(0); // killough
}

void M_QuitDOOM(int choice)
{
	static char endstring[160];
	setup_active = false;
	currentMenu = nullptr;

	// We pick index 0 which is language sensitive,
	// or one at random, between 1 and maximum number.
	// Ty 03/27/98 - externalized DOSY as a string (GameTextId::DosY) that's in the sprintf
	if(language != Language::English)
		snprintf(endstring, sizeof(endstring), "%s\n\n%s", current_game_text[GameTextId::DosY], *endmsg[0]);
	else // killough 1/18/98: fix endgame message calculation:
		snprintf(endstring, sizeof(endstring), "%s\n\n%s", *endmsg[gametic % (NUM_QUITMESSAGES - 1) + 1], current_game_text[GameTextId::DosY]);

	if(dsda_SkipQuitPrompt())
		M_QuitResponse(Confirmation::Yes);
	else
		M_StartMessage(endstring, M_QuitResponse,true);
}

/////////////////////////////
//
// SOUND VOLUME MENU
//

// numerical values for the Sound Volume menu items
// The 'empty' slots are where the sliding scales appear.

enum struct SoundItem : int32_t
{
	SfxVol,
	SfxEmpty1,
	MusicVol,
	SfxEmpty2,
	End
};

// The definitions of the Sound Volume menu

menuitem_t SoundMenu[] =
{
	{MenuItemType::Thermo, "M_SFXVOL", M_SfxVol, KeyCode::S},
	{MenuItemType::Skip, "", nullptr},
	{MenuItemType::Thermo, "M_MUSVOL", M_MusicVol, KeyCode::M},
	{MenuItemType::Skip, "", nullptr}
};

menu_t SoundDef =
{
	std::to_underlying(SoundItem::End),
	&OptionsDef,
	SoundMenu,
	M_DrawSound,
	80, 64,
	0
};

//
// Change Sfx & Music volumes
//

static void M_DrawSound()
{
	char num[4];

	if(raven) return MN_DrawSound();

	// CPhipps - patch drawing updated
	V_DrawNamePatch(60, 38, 0, "M_SVOL", ColorRange::Default, PatchTranslation::Stretch);

	M_DrawThermoBig(SoundDef.x, SoundDef.y + LineHeight * (std::to_underlying(SoundItem::SfxVol) + 1), 16, 16, snd_SfxVolume, std::to_underlying(SoundItem::SfxVol));
	snprintf(num, sizeof(num), "%3d", snd_SfxVolume);
	strcpy(menu_buffer, num);
	M_DrawMenuString(SoundDef.x + 150, SoundDef.y + LineHeight * (std::to_underlying(SoundItem::SfxVol) + 1) + 3, cr_value_edit);

	M_DrawThermoBig(SoundDef.x, SoundDef.y + LineHeight * (std::to_underlying(SoundItem::MusicVol) + 1), 16, 16, snd_MusicVolume, std::to_underlying(SoundItem::MusicVol));
	snprintf(num, sizeof(num), "%3d", snd_MusicVolume);
	strcpy(menu_buffer, num);
	M_DrawMenuString(SoundDef.x + 150, SoundDef.y + LineHeight * (std::to_underlying(SoundItem::MusicVol) + 1) + 3, cr_value_edit);
}

static void M_Sound(int choice)
{
	M_SetupNextMenu(&SoundDef);
}

static void M_SfxVol(int choice)
{
	switch(choice)
	{
		case 0:
			if(dsda_IntConfig(ConfigId::SfxVolume) > 0)
				dsda_DecrementIntConfig(ConfigId::SfxVolume, true);
			break;
		case 1:
			dsda_IncrementIntConfig(ConfigId::SfxVolume, true);
			break;
	}

	// Unmute the sfx if we are adjusting the volume
	if(dsda_IntConfig(ConfigId::MuteSfx))
		dsda_ToggleConfig(ConfigId::MuteSfx, true);
}

static void M_MusicVol(int choice)
{
	switch(choice)
	{
		case 0:
			if(dsda_IntConfig(ConfigId::MusicVolume) > 0)
				dsda_DecrementIntConfig(ConfigId::MusicVolume, true);
			break;
		case 1:
			dsda_IncrementIntConfig(ConfigId::MusicVolume, true);
			break;
	}

	// Unmute the music if we are adjusting the volume
	if(dsda_IntConfig(ConfigId::MuteMusic))
		dsda_ToggleConfig(ConfigId::MuteMusic, true);
}

/////////////////////////////
//
//    M_QuickSave
//

static void M_QuickSave()
{
	int i;
	char description[SaveStringSize];
	time_t now;
	struct tm* timeinfo;

	if(gamestate != GameState::Level)
		return;

	if(!dsda_AllowAnyMenuSave())
	{
		M_StartMessage(
			"you can't save the game\n"
			"under these conditions!\n\npress a key.",
			nullptr, false); // killough 5/26/98: not externalized
		return;
	}

	// Move all quicksaves downwards to make space for a new one
	M_DeleteSaveGame(g_menu_save_page_size - 1);
	for(i = g_menu_save_page_size - 2; i >= 0; i--)
	{
		char* oldname = dsda_SaveGameName(i, false);
		char* newname = dsda_SaveGameName(i + 1, false);

		rename(oldname, newname);

		Z_Free(oldname);
		Z_Free(newname);
	}

	time(&now);
	timeinfo = localtime(&now);

	strftime(description, sizeof(description), "%x %X", timeinfo);

	G_SaveGame(QuickSaveSlot, description);
	Message::Add("{}", std::string_view(description));

	M_ReadSaveStrings();
}

/////////////////////////////
//
// M_QuickLoad
//

static void M_QuickLoad()
{
	char* name;

	if(!dsda_AllowAnyMenuLoad())
	{
		M_StartMessage(
			"you can't load a game\n"
			"under these conditions!\n\npress a key.",
			nullptr, false); // killough 5/26/98: not externalized
		return;
	}

	if(!dsda_AllowMenuLoad(QuickSaveSlot))
	{
		M_StartMessage(
			"you can't load this game\n"
			"under these conditions!\n\npress a key.",
			nullptr, false); // killough 5/26/98: not externalized
		return;
	}

	name = dsda_SaveGameName(QuickSaveSlot, false);

	if(M_FileExists(name))
	{
		G_LoadGame(QuickSaveSlot, false);
		Message::Add("quickload");
	}
	else
	{
		Message::Add("no save file");
	}

	Z_Free(name);
}

/////////////////////////////
//
// M_EndGame
//

static void M_EndGameResponse(const Confirmation confirmation)
{
	if(confirmation == Confirmation::No)
		return;

	// killough 5/26/98: make endgame quit if recording or playing back demo
	if(demorecording || userplayback)
		G_CheckDemoStatus();

	currentMenu->lastOn = itemOn;
	M_ClearMenus();
	D_StartTitle();
}

static void M_EndGame(int choice)
{
	if(netgame)
	{
		M_StartMessage(current_game_text[GameTextId::NetEnd], nullptr,false); // Ty 03/27/98 - externalized
		return;
	}
	M_StartMessage(current_game_text[GameTextId::EndGame], M_EndGameResponse,true); // Ty 03/27/98 - externalized
}

void M_ChangeMessages()
{
	if(!dsda_ShowMessages())
		dsda_AddUnblockableMessage(current_game_text[GameTextId::MessagesOff]);
	else
		dsda_AddMessage(current_game_text[GameTextId::MessagesOn]);
}

/////////////////////////////
//
// CHANGE DISPLAY SIZE
//
// jff 2/23/98 restored to pre-HUD state
// hud_active controlled soley by F5=key_detail (key_hud)
// hud_displayed is toggled by + or = in fullscreen
// hud_displayed is cleared by -

static void M_SizeDisplay(int choice)
{
	switch(choice)
	{
		case 0:
			if(R_FullView())
				dsda_DecrementIntConfig(ConfigId::Screenblocks, true);
			break;
		case 1:
			if(R_PartialView())
				dsda_IncrementIntConfig(ConfigId::Screenblocks, true);
			else
				dsda_ToggleConfig(ConfigId::HudDisplayed, true);
			break;
		case 2:
			if(R_PartialView())
			{
				dsda_UpdateIntConfig(ConfigId::Screenblocks, 11, true);
				dsda_UpdateIntConfig(ConfigId::HudDisplayed, true, true);
			}
			else
			{
				dsda_ToggleConfig(ConfigId::HudDisplayed, true);
				if(dsda_IntConfig(ConfigId::HudDisplayed))
					dsda_DecrementIntConfig(ConfigId::Screenblocks, true);
			}
			break;
	}
}

//
// End of Original Menus
//
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
//
// SETUP MENU (phares)
//
// We've added a set of Setup Screens from which you can configure a number
// of variables w/o having to restart the game. There are 7 screens:
//
//    Key Bindings
//    Weapons
//    Status Bar / HUD
//    Automap
//
// killough 10/98: added Compatibility and General menus
//

/////////////////////////////
//
// set_menu_itemon is an index that starts at zero, and tells you which
// item on the current screen the cursor is sitting on.
//
// current_setup_menu is a pointer to the current setup menu table.

static int set_menu_itemon;              // which setup item is selected?   // phares 3/98
static setup_menu_t* current_setup_menu; // points to current setup menu table

// Negative keeps the selection-driven scroll used by keyboard navigation.
static constexpr int32_t KeyboardNavigation = -1;
static int menu_mouse_setup_scroll = KeyboardNavigation;

typedef struct
{
	const char** labels;
	int visible_tabs;
	setup_menu_t** pages;
} setup_page_context_t;

static setup_page_context_t setup_page_context;

static void M_ClearSetupPageContext()
{
	setup_page_context.labels = nullptr;
	setup_page_context.visible_tabs = 0;
	setup_page_context.pages = nullptr;
}

static void M_SetSetupPageContext(const char** labels, int visible_tabs,
	setup_menu_t** pages)
{
	setup_page_context.labels = labels;
	setup_page_context.visible_tabs = visible_tabs;
	setup_page_context.pages = pages;
}

// save the setup menu's itemon value in the SetupFlag::End element's x coordinate

static int M_GetSetupMenuItemOn()
{
	const setup_menu_t* menu = current_setup_menu;

	if(menu)
	{
		while((menu->m_flags & SetupFlag::End) == SetupFlag{})
			menu++;

		return menu->m_x;
	}

	return 0;
}

static void M_SetSetupMenuItemOn(const int x)
{
	setup_menu_t* menu = current_setup_menu;

	if(menu)
	{
		while((menu->m_flags & SetupFlag::End) == SetupFlag{})
			menu++;

		menu->m_x = x;
	}
}

static void M_UpdateSetupMenu(setup_menu_t* new_setup_menu)
{
	menu_mouse_setup_scroll = KeyboardNavigation;
	current_setup_menu = new_setup_menu;
	set_menu_itemon = M_GetSetupMenuItemOn();
	if((current_setup_menu[set_menu_itemon].m_flags & SetupFlag::NoSelect) != SetupFlag{})
		return;
	while((current_setup_menu[set_menu_itemon++].m_flags & SetupFlag::Skip) != SetupFlag{});
	current_setup_menu[--set_menu_itemon].m_flags |= SetupFlag::Highlight;
}

/////////////////////////////
//
// M_DoNothing does just that: nothing. Just a placeholder.

static void M_DoNothing(int choice)
{
}

/////////////////////////////
//
// Items needed to satisfy the 'Big Font' menu structures:
//
// the GenericSetupItem enum mimics the 'Big Font' menu structures, but
// means nothing to the Setup Menus.

enum struct GenericSetupItem : int32_t
{
	Empty,
	End
};

// Generic_Setup is a do-nothing definition that the mainstream Menu code
// can understand, while the Setup Menu code is working. Another placeholder.

static menuitem_t Generic_Setup[] =
{
	{MenuItemType::Action, "", M_DoNothing, KeyCode::None}
};

static menu_t GeneralDef = // killough 10/98
{
	std::to_underlying(GenericSetupItem::End),
	&OptionsDef,
	Generic_Setup,
	M_DrawGeneral,
	34, 5, // skull drawn here
	0
};

static menu_t KeybndDef =
{
	std::to_underlying(GenericSetupItem::End),
	&OptionsDef,
	Generic_Setup,
	M_DrawKeybnd,
	34, 5, // skull drawn here
	0
};

static menu_t DisplayDef = // killough 10/98
{
	std::to_underlying(GenericSetupItem::End),
	&OptionsDef,
	Generic_Setup,
	M_DrawDisplay,
	34, 5, // skull drawn here
	0
};

static menu_t DemosDef =
{
	std::to_underlying(GenericSetupItem::End),
	&OptionsDef,
	Generic_Setup,
	M_DrawDemos,
	34, 5, // skull drawn here
	0
};

static menu_t CompatibilityDef = // killough 10/98
{
	std::to_underlying(GenericSetupItem::End),
	&OptionsDef,
	Generic_Setup,
	M_DrawCompatibility,
	34, 5, // skull drawn here
	0
};

static menu_t SkillBuilderDef =
{
	std::to_underlying(GenericSetupItem::End),
	&SkillDef,
	Generic_Setup,
	M_DrawSkillBuilder,
	34, 5, // skull drawn here
	0
};

static menu_t WeaponDef =
{
	std::to_underlying(GenericSetupItem::End),
	&OptionsDef,
	Generic_Setup,
	M_DrawWeapons,
	34, 5, // skull drawn here
	0
};

static menu_t AutoMapDef =
{
	std::to_underlying(GenericSetupItem::End),
	&OptionsDef,
	Generic_Setup,
	M_DrawAutoMap,
	34, 5, // skull drawn here
	0
};

static menu_t LevelTableDef =
{
	std::to_underlying(GenericSetupItem::End),
	&OptionsDef,
	Generic_Setup,
	M_DrawLevelTable,
	34, 5, // skull drawn here
	0
};

// Data used by the Automap color selection code

static constexpr int32_t ChipSize = 8; // size of color block for colored items

static constexpr int32_t ColorPaletteXOrigin = (320 - 16 * ChipSize) / 2;
static constexpr int32_t ColorPaletteYOrigin = (200 - 16 * ChipSize) / 2;

static constexpr int32_t TabsY = 20;
static constexpr int32_t DefaultListY = TabsY + 14;

// Data used by the string editing code

static constexpr int32_t EntryStringBufferSize = 128;

// strings must fit in this screen space
// killough 10/98: reduced, for more general uses
static constexpr int32_t MaxEntryWidth = 272;

static int entry_index;
static char entry_string_index[EntryStringBufferSize]; // points to new strings while editing
static int choice_value;

//
// Main Disable Function
//

static dboolean M_ItemDisabled(const setup_menu_t* s)
{
	// Strict Mode
	if(dsda_StrictMode() && dsda_IsStrictConfig(s->config_id))
		return true;

	// Hexen doesn't allow pistolstart + loadout doesn't work due to key management
	if(hexen && (s->action == CSPistolStart || s->action == CSCurrentLoadout))
		return true;

	return false;
}

//
// Check item selection
//

static dboolean M_ItemSelected(const setup_menu_t* s)
{
	const SetupFlag flags = s->m_flags;

	if(s == current_setup_menu + set_menu_itemon && whichSkull && (flags & SetupFlag::NoSelect) == SetupFlag{})
		return true;

	return false;
}

//
// Main text functions
//

static void M_CopyText(char* dest, size_t dest_size, const char* src)
{
	if(dest_size)
		snprintf(dest, dest_size, "%s", src ? src : "");
}

static void M_AppendText(char* dest, size_t dest_size, const char* src)
{
	size_t len;

	if(!dest_size || !src)
		return;

	len = strlen(dest);
	if(len < dest_size)
		snprintf(dest + len, dest_size - len, "%s", src);
}

// Cuts the text off with "..." if it is wider than `max_width`.
static void M_TruncateTextToWidth(char* text, const size_t text_size, const int32_t max_width)
{
	size_t len = strlen(text);

	if(len == 0 || M_GetPixelWidth(text) <= max_width)
		return;

	while(len > 0 && M_GetPixelWidth(text) + M_GetPixelWidth("...") > max_width)
		text[--len] = 0;

	if(len > 0)
		M_AppendText(text, text_size, "...");
}

static void M_TrimSetupString(char* text, dboolean update_entry_index)
{
	while(text[0] && M_GetPixelWidth(text) >= MaxEntryWidth)
	{
		int len = strlen(text);

		text[--len] = 0;
		if(update_entry_index && entry_index > len)
			entry_index--;
	}
}

//
// Blinking arrow
//

static dboolean M_ShowBlinkingArrowRight(const setup_menu_t* s)
{
	return M_ItemSelected(s) && !setup_select;
}

static void M_BlinkingArrowRight(const setup_menu_t* s, char* text, size_t text_size)
{
	if(M_ShowBlinkingArrowRight(s))
		M_AppendText(text, text_size, " <");
}

/////////////////////////////
//
// Menu Color Item Functions
//
//

static ColorRange GetItemColor(const SetupFlag flags)
{
	return ((flags & SetupFlag::Title) != SetupFlag{} && (flags & SetupFlag::Disabled) != SetupFlag{}) ? static_cast<ColorRange>(std::to_underlying(cr_title) + std::to_underlying(ColorRange::Darken)) : (flags & SetupFlag::Disabled) != SetupFlag{} ? static_cast<ColorRange>(std::to_underlying(cr_label) + std::to_underlying(ColorRange::Darken)) : (flags & (SetupFlag::Select | SetupFlag::SelectedColor)) != SetupFlag{} ? cr_label_edit : (flags & SetupFlag::Highlight) != SetupFlag{} ? cr_label_highlight : (flags & (SetupFlag::Title | SetupFlag::Next | SetupFlag::Prev)) != SetupFlag{} ? cr_title : cr_label; // killough 10/98
}

static ColorRange GetOptionColor(const SetupFlag flags)
{
	return (flags & SetupFlag::Disabled) != SetupFlag{} ? static_cast<ColorRange>(std::to_underlying(cr_value) + std::to_underlying(ColorRange::Darken)) : (flags & SetupFlag::Select) != SetupFlag{} ? cr_value_edit : (flags & SetupFlag::Highlight) != SetupFlag{} ? cr_value_highlight : cr_value;
}

/////////////////////////////
//
// phares 4/18/98:
// Consolidate Item drawing code
//
// M_DrawItem draws the description of the provided item (the left-hand
// part). A different color is used for the text depending on whether the
// item is selected or not, or whether it's about to change.

// CPhipps - static, hanging else removed, const parameter
static void M_DrawItem(const setup_menu_t* s, int y)
{
	int x = s->m_x;
	SetupFlag flags = s->m_flags;
	char *p, *t;
	ColorRange color;

	if(M_ItemDisabled(s))
		flags |= SetupFlag::Disabled;

	color = GetItemColor(flags);

	/* killough 10/98:
	* Enhance to support multiline text separated by newlines.
	* This supports multiline items on horizontally-crowded menus.
	*/

	const bool isFunction = (flags & SetupFlag::Function) != SetupFlag{};
	const std::string text = std::format("{}{}", s->m_text, isFunction ? ". . ." : "");

	for(p = t = Z_Strdup(text.c_str()); (p = strtok(p, "\n")); y += 8, p = nullptr)
	{
		/* killough 10/98: support left-justification: */
		int w = M_GetPixelWidth(p);
		int offset = 0;

		if((flags & SetupFlag::Center) != SetupFlag{})
			offset = x - (BaseWidth - w) / 2;
		else if((flags & SetupFlag::LeftJustify) == SetupFlag{})
			offset = w + 4;

		M_DrawString(x - offset, y, color, p);

		// print a blinking "arrow" next to the currently highlighted menu item
		if(M_ItemSelected(s))
			M_DrawString(x - offset - 8, y, color, ">");

		// print a blinking right "arrow" after highlighted function
		if(isFunction && M_ItemSelected(s) && !setup_select)
			M_DrawString(x - offset + w, y, color, " <");
	}
	Z_Free(t);
}

// If a number item is being changed, allow up to N keystrokes to 'gather'
// the value. Gather_count tells you how many you have so far. The legality
// of what is gathered is determined by the low/high settings for the item.

static constexpr int32_t MaxGather = 5;
static int gather_count;
static char gather_buffer[MaxGather + 1]; // killough 10/98: make input character-based

/////////////////////////////
//
// phares 4/18/98:
// Consolidate Item Setting drawing code
//
// M_DrawSetting draws the setting of the provided item (the right-hand
// part. It determines the text color based on whether the item is
// selected or being changed. Then, depending on the type of item, it
// displays the appropriate setting value: yes/no, a key binding, a number,
// a paint chip, etc.

static void M_SetupInputText(const setup_menu_t* s,
	char* text, size_t text_size)
{
	int i;
	int offset = 0;
	const char* format;
	dboolean any_input = false;
	dsda_input_t* input = dsda_Input(s->input);

	menu_buffer[0] = '\0';

	for(i = 0; i < input->num_keys; ++i)
	{
		if(any_input)
		{
			menu_buffer[offset++] = '/';
			menu_buffer[offset] = '\0';
		}

		offset = M_GetKeyString(input->key[i], offset);
		any_input = true;
	}

	if(input->mouseb != -1)
	{
		format = any_input ? "/MB%d" : "MB%d";
		snprintf(menu_buffer + strlen(menu_buffer),
			sizeof(menu_buffer) - strlen(menu_buffer),
			format, input->mouseb + 1);
		any_input = true;
	}

	if(input->joyb != -1)
	{
		format = any_input ? "/%s" : "%s";
		snprintf(menu_buffer + strlen(menu_buffer),
			sizeof(menu_buffer) - strlen(menu_buffer),
			format, dsda_GameControllerButtonName(input->joyb));
		any_input = true;
	}

	if(!any_input)
		M_GetKeyString(KeyCode::None, 0);

	M_CopyText(text, text_size, menu_buffer);
}

static dboolean M_SetupSettingText(const setup_menu_t* s,
	char* text, size_t text_size,
	dboolean update_entry_index)
{
	const SetupFlag flags = s->m_flags;

	if(!text_size)
		return false;

	text[0] = '\0';

	if((flags & SetupFlag::YesNo) != SetupFlag{})
		M_CopyText(text, text_size,
			dsda_IntConfig(s->config_id) ? "YES" : "NO");
	else if((flags & (SetupFlag::Number | SetupFlag::Weapon | SetupFlag::TextColor)) != SetupFlag{})
	{
		if((flags & (SetupFlag::Highlight | SetupFlag::Select)) != SetupFlag{} && setup_gather)
		{
			gather_buffer[gather_count] = 0;
			M_CopyText(text, text_size, gather_buffer);
		}
		else
			snprintf(text, text_size, "%d", dsda_IntConfig(s->config_id));
	}
	else if((flags & SetupFlag::Input) != SetupFlag{})
		M_SetupInputText(s, text, text_size);
	else if((flags & SetupFlag::String) != SetupFlag{})
	{
		dboolean editing = setup_select && (flags & (SetupFlag::Highlight | SetupFlag::Select)) != SetupFlag{};

		M_CopyText(text, text_size,
			editing ? entry_string_index : dsda_StringConfig(s->config_id));
		if(editing)
			M_TrimSetupString(text, update_entry_index);
	}
	else if((flags & SetupFlag::Choice) != SetupFlag{})
	{
		if((flags & SetupFlag::StringChoice) != SetupFlag{})
		{
			M_CopyText(text, text_size,
				setup_select && (flags & (SetupFlag::Highlight | SetupFlag::Select)) != SetupFlag{} ? entry_string_index : dsda_StringConfig(s->config_id));
		}
		else
		{
			int value = setup_select && (flags & (SetupFlag::Highlight | SetupFlag::Select)) != SetupFlag{} ? choice_value : dsda_IntConfig(s->config_id);

			if(s->selectstrings == nullptr)
				snprintf(text, text_size, "%d", value);
			else
				M_CopyText(text, text_size, s->selectstrings[value]);
		}
	}
	else if((flags & SetupFlag::Thermo) != SetupFlag{})
		snprintf(text, text_size, "%d", dsda_IntConfig(s->config_id));
	else
		return false;

	M_BlinkingArrowRight(s, text, text_size);

	return text[0] != '\0';
}

static ColorRange M_SetupSettingColor(const setup_menu_t* s, const SetupFlag flags)
{
	ColorRange color = GetOptionColor(flags);
	dboolean editing = setup_gather && (flags & (SetupFlag::Highlight | SetupFlag::Select)) != SetupFlag{};

	if((flags & SetupFlag::TextColor) != SetupFlag{} && !editing)
	{
		color = static_cast<ColorRange>(dsda_IntConfig(s->config_id));

		if((flags & SetupFlag::Disabled) != SetupFlag{})
			color = static_cast<ColorRange>(std::to_underlying(color) + std::to_underlying(ColorRange::Darken));
	}

	return color;
}

static void M_DrawSetupStringCursor(int x, int y, char* text)
{
	int cursor_start, char_width;
	char c[2];

	*c = text[entry_index]; // hold temporarily
	c[1] = 0;
	char_width = M_GetPixelWidth(c);
	if(char_width == 1)
		char_width = 7;    // default for end of line
	text[entry_index] = 0; // NULL to get cursor position
	cursor_start = M_GetPixelWidth(text);
	text[entry_index] = *c; // replace stored char

	// Now draw the cursor
	// proff 12/6/98: Drawing of cursor changed for hi-res
	// e6y: wide-res
	if(x + cursor_start + char_width < BaseWidth)
	{
		int xx = x + cursor_start - 1, yy = y, ww = char_width, hh = 9;

		V_GetWideRect(&xx, &yy, &ww, &hh, PatchTranslation::Stretch);
		V_FillRect(0, xx, yy, ww, hh, playpal_lightest);
	}
}

static void M_DrawSetting(const setup_menu_t* s, int y)
{
	int x = s->m_x;
	SetupFlag flags = s->m_flags;
	ColorRange color;
	char text[MenuBufferSize];

	if(M_ItemDisabled(s))
		flags |= SetupFlag::Disabled;

	// Determine color of the text. This may or may not be used later,
	// depending on whether the item is a text string or not.

	color = M_SetupSettingColor(s, flags);

	// Is the item a paint chip?

	if((flags & SetupFlag::Color) != SetupFlag{}) // Automap paint chip
	{
		int ch;

		ch = dsda_IntConfig(s->config_id);
		// proff 12/6/98: Drawing of colorchips completly changed for hi-res, it now uses a patch
		// draw the paint chip
		// e6y: wide-res
		{
			int xx = x, yy = y - 1, ww = 8, hh = 8;
			V_GetWideRect(&xx, &yy, &ww, &hh, PatchTranslation::Stretch);
			V_FillRect(0, xx, yy, ww, hh, playpal_darkest);
			xx = x + 1, yy = y, ww = 6, hh = 6;
			V_GetWideRect(&xx, &yy, &ww, &hh, PatchTranslation::Stretch);
			V_FillRect(0, xx, yy, ww, hh, (byte)ch);
		}

		if(!ch) // don't show this item in automap mode
			V_DrawNamePatch(x+1, y, 0, "M_PALNO", ColorRange::Default, PatchTranslation::Stretch);
		if(M_ItemSelected(s) && !setup_select)
			M_DrawString(x + 8, y, color, " <");
		return;
	}

	if((flags & SetupFlag::Thermo) != SetupFlag{})
	{
		M_DrawThermoSmall(x, y, 8, 16, dsda_IntConfig(s->config_id), s);

		x += 80;
		y += 3;
	}

	if(!M_SetupSettingText(s, text, sizeof(text), true))
		return;

	// The names of audio output devices can be longer than the screen: cut them off, but keep the arrow at the end.
	if((flags & SetupFlag::Choice) != SetupFlag{} && (flags & SetupFlag::StringChoice) != SetupFlag{})
	{
		constexpr std::string_view arrow = " <";

		if(std::string_view(text).ends_with(arrow))
		{
			text[strlen(text) - arrow.size()] = 0;
			M_TruncateTextToWidth(text, sizeof(text), BaseWidth - x - M_GetPixelWidth(arrow.data()));
			M_AppendText(text, sizeof(text), arrow.data());
		}
		else
			M_TruncateTextToWidth(text, sizeof(text), BaseWidth - x);
	}

	if((flags & SetupFlag::String) != SetupFlag{} && setup_select && (flags & (SetupFlag::Highlight | SetupFlag::Select)) != SetupFlag{})
		M_DrawSetupStringCursor(x, y, text);

	M_CopyText(menu_buffer, sizeof(menu_buffer), text);
	M_DrawMenuString(x, y, color);
}

/////////////////////////////
//
// M_DrawScreenItems takes the data for each menu item and gives it to
// the drawing routines above.

typedef struct
{
	int line_height;
	int scroll_i;
	int max_i;
	int limit_i;
	int excess_i;
} setup_menu_layout_t;

static void M_GetSetupMenuLayout(const setup_menu_t* base_src, int base_y,
	setup_menu_layout_t* layout)
{
	int i = 0;
	int end_y;
	int current_i = 0;
	int max_i = 0;
	int excess_i = 0;
	int limit_i = 0;
	int buffer_i = 0;
	const setup_menu_t* src;

	for(src = base_src; (src->m_flags & SetupFlag::End) == SetupFlag{}; src++)
	{
		if(src == &current_setup_menu[set_menu_itemon])
			current_i = i;

		if((src->m_flags & (SetupFlag::Next | SetupFlag::Prev)) != SetupFlag{})
			continue;

		if((src->m_flags & SetupFlag::ResetY) != SetupFlag{})
		{
			i = 0;
		}
		else
		{
			if(i > max_i)
				max_i = i;

			++i;
		}
	}

	layout->line_height = menu_font->line_height < 9 ? menu_font->line_height : 9;
	layout->scroll_i = 0;
	layout->max_i = max_i;

	end_y = base_y + (max_i + 1) * layout->line_height;
	if(end_y > 190)
		excess_i = (end_y - 190 + layout->line_height - 1) / layout->line_height;

	limit_i = max_i - excess_i;
	buffer_i = (max_i - current_i > 3 ? 3 : max_i - current_i);

	if(excess_i && !inhelpscreens)
	{
		while(current_i - layout->scroll_i > limit_i - buffer_i)
			++layout->scroll_i;
	}

	if(base_src == current_setup_menu && menu_mouse_setup_scroll >= 0)
		layout->scroll_i = MIN(menu_mouse_setup_scroll, excess_i);

	layout->limit_i = limit_i;
	layout->excess_i = excess_i;
}

static dboolean M_GetSetupItemPosition(const setup_menu_t* item, int base_y, const setup_menu_layout_t* layout, int* index, int* carry_y, int* desc_y, int* set_y)
{
	if((item->m_flags & (SetupFlag::Next | SetupFlag::Prev)) != SetupFlag{})
	{
		*desc_y = 190 - layout->line_height - 2;
	}
	else if((item->m_flags & SetupFlag::ResetY) != SetupFlag{})
	{
		*index = 0;
		return false;
	}
	else
	{
		*desc_y = base_y + (*index - layout->scroll_i) * layout->line_height + *carry_y;

		if(*index - layout->scroll_i < 0 || *index - layout->scroll_i > layout->limit_i)
		{
			++*index;
			return false;
		}

		++*index;
	}

	*set_y = *desc_y;
	if((item->m_flags & SetupFlag::Thermo) != SetupFlag{})
	{
		*carry_y += 6;
		*desc_y += 3;
	}

	return true;
}

static void M_DrawSetupMenuScrollbar(int base_y,
	const setup_menu_layout_t* layout)
{
	if(layout->excess_i && !inhelpscreens)
	{
		int xx, yy, ww, hh;
		float scrollbar_scale;

		// Draw scrollbar if needed
		scrollbar_scale = (185 - DefaultListY) / (float)layout->max_i;

		xx = 310;
		yy = base_y + layout->scroll_i * scrollbar_scale;
		ww = 2;
		hh = layout->limit_i * scrollbar_scale;
		V_GetWideRect(&xx, &yy, &ww, &hh, PatchTranslation::Stretch);
		V_FillRect(0, xx, yy, ww, hh, colrngs[std::to_underlying(cr_scrollbar)][playpal_lightest]);
	}
}

// CPhipps - static, const parameter, formatting
static void M_DrawScreenItems(const setup_menu_t* base_src, int base_y)
{
	int i = 0;
	int carry_y = 0; // Bigger elements (like SetupFlag::Thermo) needs a bigger offset that carries over for all settings
	setup_menu_layout_t layout;
	const setup_menu_t* src;

	M_GetSetupMenuLayout(base_src, base_y, &layout);
	M_DrawSetupMenuScrollbar(base_y, &layout);

	i = 0;
	for(src = base_src; (src->m_flags & SetupFlag::End) == SetupFlag{}; src++)
	{
		int desc_y;
		int set_y;

		if(!M_GetSetupItemPosition(src, base_y, &layout, &i, &carry_y, &desc_y, &set_y))
			continue;

		// See if we're to draw the item description (left-hand part)
		if((src->m_flags & SetupFlag::ShowDesc) != SetupFlag{})
			M_DrawItem(src, desc_y);

		// See if we're to draw the setting (right-hand part)
		if((src->m_flags & SetupFlag::ShowSet) != SetupFlag{})
			M_DrawSetting(src, set_y);
	}
}

static constexpr int32_t MenuTabGap = 6;

typedef struct
{
	int x;
	int start_i;
	int end_i;
	int page_count;
} menu_tab_layout_t;

static int M_TabPageCount(const char** pages)
{
	int count = 0;

	while(pages && pages[count])
		count++;

	return count;
}

static void M_GetTabLayout(const char** pages, int visible_tabs,
	menu_tab_layout_t* layout)
{
	int i;
	int s;

	layout->x = 0;
	layout->start_i = 0;
	layout->end_i = -1;
	layout->page_count = M_TabPageCount(pages);

	if(!layout->page_count)
		return;

	if(visible_tabs <= 0 || visible_tabs > layout->page_count)
		visible_tabs = layout->page_count;

	layout->end_i = visible_tabs - 1;
	s = visible_tabs / 2; // halfway point

	// Figure out what tabs should be drawn if using carousel
	if(current_page > s)
	{
		i = 0;
		while(current_page + i < layout->page_count)
			i++;

		if(i <= s)
		{
			layout->start_i = current_page + i - visible_tabs;
			layout->end_i = current_page + i;
		}
		else
		{
			layout->start_i = current_page - s;
			layout->end_i = current_page + s;
		}
	}

	if(layout->start_i < 0)
		layout->start_i = 0;
	if(layout->end_i >= layout->page_count)
		layout->end_i = layout->page_count - 1;

	for(i = layout->start_i; i <= layout->end_i; i++)
		layout->x += M_GetPixelWidth(pages[i]) + MenuTabGap;

	layout->x = (BaseWidth - layout->x + MenuTabGap) / 2;
}

// Draws the name of each page. If there are more than m, uses a carousel
void M_DrawTabs(const char** pages, int m, int y)
{
	int x;
	int i;
	menu_tab_layout_t layout;

	M_GetTabLayout(pages, m, &layout);
	if(layout.end_i < layout.start_i)
		return;

	x = layout.x;

	// Draw the arrows on the sides
	if(layout.start_i > 0)
		M_DrawString(x - M_GetPixelWidth("<-") - 2, y, cr_tab, "<-");
	if(layout.end_i + 1 < layout.page_count)
		M_DrawString(BaseWidth - x + 2, y, cr_tab, "->");

	// Draw the page names
	for(i = layout.start_i; i <= layout.end_i; i++)
	{
		ColorRange color = (i == current_page || M_MouseTabHovered(i)) ? cr_tab_highlight : cr_tab;

		M_DrawString(x, y, color, pages[i]);

		x += M_GetPixelWidth(pages[i]) + MenuTabGap;
	}
}

static void M_DrawSetupTabs(int y)
{
	M_DrawTabs(setup_page_context.labels, setup_page_context.visible_tabs, y);
}

/////////////////////////////
//
// Data used to draw the "are you sure?" dialogue box when resetting
// to defaults.

static constexpr int32_t VerifyBoxXOrigin = 66;
static constexpr int32_t VerifyBoxYOrigin = 88;

// And the routine to draw it.

// [FG] delete a savegame

void M_DrawDelVerify()
{
	V_DrawNamePatch(VerifyBoxXOrigin, VerifyBoxYOrigin, 0, "M_VBOX", ColorRange::Default, PatchTranslation::Stretch);

	if(whichSkull)
	{
		strcpy(menu_buffer, "Delete savegame? (Y or N)");
		M_DrawMenuString(VerifyBoxXOrigin + 8, VerifyBoxYOrigin + 8, cr_warning);
	}
}

/////////////////////////////
//
// phares 4/18/98:
// M_DrawInstructions writes the instruction text just below the screen title
//
// cph 2006/08/06 - go back to the Boom version, and then clean up by using
// M_DrawStringCentered (much better than all those magic 'x' valies!)

static constexpr int32_t InstructionY = 190;

static void M_DrawInstructionString(ColorRange cr, const char* str)
{
	M_DrawStringCentered(160, InstructionY, cr, str);
}

static void M_DrawInstructions()
{
	const SetupFlag flags = current_setup_menu[set_menu_itemon].m_flags;

	// There are different instruction messages depending on whether you
	// are changing an item or just sitting on it.

	if(setup_select)
	{
		switch(flags & (SetupFlag::Input | SetupFlag::YesNo | SetupFlag::Weapon | SetupFlag::Number | SetupFlag::Color | SetupFlag::TextColor | SetupFlag::File | SetupFlag::Choice | SetupFlag::Thermo | SetupFlag::Name))
		{
			case SetupFlag::Input:
				M_DrawInstructionString(cr_info_edit, "Press key or button for this action");
				break;
			case SetupFlag::YesNo:
				M_DrawInstructionString(cr_info_edit, "Press ENTER key to toggle");
				break;
			case SetupFlag::Weapon:
				M_DrawInstructionString(cr_info_edit, "Enter weapon number");
				break;
			case SetupFlag::Number:
				M_DrawInstructionString(cr_info_edit, "Enter value. Press ENTER when finished.");
				break;
			case SetupFlag::Color:
				M_DrawInstructionString(cr_info_edit, "Select color and press enter");
				break;
			case SetupFlag::TextColor:
				M_DrawInstructionString(cr_info_edit, "Enter value");
				break;
			case SetupFlag::File:
				M_DrawInstructionString(cr_info_edit, "Type/edit filename and Press ENTER");
				break;
			case SetupFlag::Choice:
				M_DrawInstructionString(cr_info_edit, "Press left or right to choose");
				break;
			case SetupFlag::Thermo:
				M_DrawInstructionString(cr_info_edit, "Press left or right to choose");
				break;
			case SetupFlag::Name:
				M_DrawInstructionString(cr_info_edit, "Type / edit author and Press ENTER");
				break;
			default:
				break;
		}
	}
	else
	{
		if((flags & SetupFlag::Input) != SetupFlag{})
			M_DrawInstructionString(cr_info_highlight, "Press Enter to Change, Del to Clear");
		else if((flags & SetupFlag::Function) != SetupFlag{})
			M_DrawInstructionString(cr_info_highlight, "Press Enter to Select");
		else
			M_DrawInstructionString(cr_info_highlight, "Press Enter to Change");
	}
}

// Building blocks of the setup screens' tables.

// The title of a setup page.
[[nodiscard]]
static constexpr setup_menu_t SetupTitle(const char* const pageName, const int16_t offsetX)
{
	return {pageName, SetupFlag::Skip | SetupFlag::Title, SetupGroup::Null, offsetX};
}

// A link to the next page, at the right edge.
[[nodiscard]]
static constexpr setup_menu_t SetupNextPage(setup_menu_t* const page)
{
	setup_menu_t entry{"", SetupFlag::Skip | SetupFlag::Next, SetupGroup::Null, 318};
	entry.menu = page;
	return entry;
}

// A link to the previous page, at the left edge.
[[nodiscard]]
static constexpr setup_menu_t SetupPrevPage(setup_menu_t* const page)
{
	setup_menu_t entry{"", SetupFlag::Skip | SetupFlag::Prev | SetupFlag::LeftJustify, SetupGroup::Null, 2};
	entry.menu = page;
	return entry;
}

// An item that does something when it is selected, instead of changing a setting.
[[nodiscard]]
static constexpr setup_menu_t SetupFunction(const char* const name, const int16_t offsetX, void (*const action)())
{
	setup_menu_t entry{name, SetupFlag::Function | SetupFlag::LeftJustify, SetupGroup::Null, offsetX};
	entry.action = action;
	return entry;
}

// The end of a page's table.
static constexpr setup_menu_t SetupFinalEntry{nullptr, SetupFlag::Skip | SetupFlag::End, SetupGroup::Null};
static constexpr setup_menu_t SetupEmptyLine{nullptr, SetupFlag::Skip, SetupGroup::Null};
// The following entries start a new column.
static constexpr setup_menu_t SetupNewColumn{nullptr, SetupFlag::Skip | SetupFlag::ResetY, SetupGroup::Null};

static void M_ClearSetupMenuState()
{
	set_general_active = false;
	set_keybnd_active = false;
	set_display_active = false;
	set_demos_active = false;
	set_compatibility_active = false;
	set_skill_builder_active = false;
	set_weapon_active = false;
	set_auto_active = false;
	level_table_active = false;
	M_ClearSetupPageContext();
}

static void M_EnterSetup(menu_t* menu, dboolean* setup_flag,
	setup_menu_t* setup_menu,
	const char** page_labels, int visible_tabs,
	setup_menu_t** page_menus)
{
	M_SetupNextMenu(menu);

	M_ClearSetupMenuState();
	setup_active = true;
	*setup_flag = true;
	M_SetSetupPageContext(page_labels, visible_tabs, page_menus);
	setup_select = false;
	colorbox_active = false;
	setup_gather = false;

	M_UpdateSetupMenu(setup_menu);
}

/////////////////////////////
//
// The Key Binding Screen tables.

static constexpr int32_t KeyBindingsX = 170;

// Definitions of the (in this case) four key binding screens.

static const char* keys_pages[] =
{
	"Movement",
	"Weapons",
	"Automap",
	"Game",
	"Misc",
	"Toggles",
	"Menus",
	"Raven",
	"Cheats",
	"Scripts",
	"Build",
	nullptr
};

extern setup_menu_t keys_movement_settings[];
extern setup_menu_t keys_weapons_settings[];
extern setup_menu_t keys_automap_settings[];
extern setup_menu_t keys_game_settings[];
extern setup_menu_t keys_misc_settings[];
extern setup_menu_t keys_toggles_settings[];
extern setup_menu_t keys_menus_settings[];
extern setup_menu_t keys_raven_settings[];
extern setup_menu_t keys_cheats_settings[];
extern setup_menu_t keys_scripts_settings[];
extern setup_menu_t keys_build_settings[];

// The table which gets you from one screen table to the next.

static setup_menu_t* keys_settings[] =
{
	keys_movement_settings,
	keys_weapons_settings,
	keys_automap_settings,
	keys_game_settings,
	keys_misc_settings,
	keys_toggles_settings,
	keys_menus_settings,
	keys_raven_settings,
	keys_cheats_settings,
	keys_scripts_settings,
	keys_build_settings,
	nullptr
};

// The first Key Binding screen table.
// Note that the Y values are ascending. If you need to add something to
// this table, (well, this one's not a good example, because it's full)
// you need to make sure the Y values still make sense so everything gets
// displayed.
//
// Note also that the first screen of each set has a line for the reset
// button. If there is more than one screen in a set, the others don't get
// the reset button.
//
// Note also that this screen has a "->" line. This acts like an
// item, in that 'activating' it moves you along to the next screen. If
// there's a "<-" item on a screen, it behaves similarly, moving you
// to the previous screen. If you leave these off, you can't move from
// screen to screen.

setup_menu_t keys_movement_settings[] = // Key Binding screen strings
{
	{"INPUT PROFILE", SetupFlag::Number, SetupGroup::Conf, KeyBindingsX, ConfigId::InputProfile},
	SetupEmptyLine,
	{"FORWARD",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Forward},
	{"BACKWARD",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Backward},
	{"TURN LEFT",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Turnleft},
	{"TURN RIGHT",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Turnright},
	{"RUN",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Speed},
	{"STRAFE LEFT",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Strafeleft},
	{"STRAFE RIGHT",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Straferight},
	{"STRAFE",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Strafe},
	{"180 TURN",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Reverse},
	SetupEmptyLine,
	{"TOGGLES",SetupFlag::Skip | SetupFlag::Title, SetupGroup::Null,KeyBindingsX},
	{"AUTORUN",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Autorun},
	{"FREE LOOK",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Mlook},
	{"VERTMOUSE",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Novert},

	SetupNextPage(keys_weapons_settings),
	SetupFinalEntry
};

setup_menu_t keys_weapons_settings[] = // Key Binding screen strings
{
	{"FIRE",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Fire},
	{"USE",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Use},
	SetupEmptyLine,
	{"FIST",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Weapon1},
	{"PISTOL",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Weapon2},
	{"SHOTGUN",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Weapon3},
	{"CHAINGUN",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Weapon4},
	{"ROCKET",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Weapon5},
	{"PLASMA",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Weapon6},
	{"BFG", SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Weapon7},
	{"CHAINSAW",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Weapon8},
	{"SSG",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Weapon9},
	SetupEmptyLine,
	{"NEXT",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Nextweapon},
	{"PREVIOUS",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Prevweapon},
	{"BEST",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Toggleweapon},

	SetupPrevPage(keys_movement_settings),
	SetupNextPage(keys_automap_settings),
	SetupFinalEntry
};

setup_menu_t keys_automap_settings[] = // Key Binding screen strings
{
	{"TOGGLE AUTOMAP",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Map},
	SetupEmptyLine,
	{"FOLLOW",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapFollow},
	{"ZOOM IN",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapZoomin},
	{"ZOOM OUT",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapZoomout},
	{"SHIFT UP",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapUp},
	{"SHIFT DOWN",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapDown},
	{"SHIFT LEFT",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapLeft},
	{"SHIFT RIGHT",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapRight},
	{"MARK PLACE",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapMark},
	{"CLEAR MARKS",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapClear},
	{"FULL/ZOOM",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapGobig},
	{"GRID",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapGrid},
	{"ROTATE",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapRotate},
	{"OVERLAY",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapOverlay},
	{"TEXTURED",SetupFlag::Input, SetupGroup::Map,KeyBindingsX, {}, InputId::MapTextured},
	{"HIGHLIGHT BY TAG", SetupFlag::Input, SetupGroup::Map, KeyBindingsX, {}, InputId::MapHighlightByTag},

	SetupPrevPage(keys_weapons_settings),
	SetupNextPage(keys_game_settings),
	SetupFinalEntry
};

setup_menu_t keys_game_settings[] = // Key Binding screen strings
{
	{"SAVE",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Savegame},
	{"LOAD",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Loadgame},
	{"QUICKSAVE",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Quicksave},
	{"QUICKLOAD",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Quickload},
	{"LEVEL TABLE",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::LevelTable},
	{"CONSOLE",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Console},
	{"END GAME",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Endgame},
	{"QUIT",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Quit},
	SetupEmptyLine,
	{"SCREEN",SetupFlag::Skip | SetupFlag::Title, SetupGroup::Null,KeyBindingsX},

	// phares 4/13/98:
	// key_escape can no longer be rebound. This keeps the
	// player from getting themselves in a bind where they can't remember how
	// to get to the menus
	// {"MENU"        ,SetupFlag::Skip|SetupFlag::Keep|SetupFlag::Input ,m_scrn,0   ,{},dsda_input_escape},
	{"HELP",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Help},
	{"PAUSE",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Pause},
	{"VOLUME",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Soundvolume},
	{"HUD",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Hud},
	{"GAMMA FIX",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Gamma},
	{"SPY",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Spy},
	{"LARGER VIEW",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Zoomin},
	{"SMALLER VIEW",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Zoomout},
	{"SCREENSHOT",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Screenshot},
	{"REPEAT MESSAGE",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::RepeatMessage},

	SetupPrevPage(keys_automap_settings),
	SetupNextPage(keys_misc_settings),
	SetupFinalEntry
};

static constexpr int32_t KeysMiscX = 200;

setup_menu_t keys_misc_settings[] =
{
	{"Restart Map/Demo",SetupFlag::Input, SetupGroup::Screen,KeysMiscX, {}, InputId::Restart},
	{"Next Level",SetupFlag::Input, SetupGroup::Screen,KeysMiscX, {}, InputId::Nextlevel},
	{"Previous Level",SetupFlag::Input, SetupGroup::Screen,KeysMiscX, {}, InputId::Prevlevel},
	{"Rewind", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::Rewind},
	{"Store Quick Key Frame", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::StoreQuickKeyFrame},
	{"Restore Quick Key Frame", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::RestoreQuickKeyFrame},
	{"Fake Archvile Jump", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::Avj},
	SetupEmptyLine,
	{"GAME SPEED",SetupFlag::Skip | SetupFlag::Title, SetupGroup::Null,KeysMiscX},
	{"SPEED UP",SetupFlag::Input, SetupGroup::Screen,KeysMiscX, {}, InputId::SpeedUp},
	{"SPEED DOWN",SetupFlag::Input, SetupGroup::Screen,KeysMiscX, {}, InputId::SpeedDown},
	{"RESET TO DEFAULT",SetupFlag::Input, SetupGroup::Screen,KeysMiscX, {}, InputId::SpeedDefault},
	SetupEmptyLine,
	{"Demos",SetupFlag::Skip | SetupFlag::Title, SetupGroup::Null,KeysMiscX},
	{"START/STOP SKIPPING",SetupFlag::Input, SetupGroup::Screen,KeysMiscX, {}, InputId::DemoSkip},
	{"END LEVEL",SetupFlag::Input, SetupGroup::Screen,KeysMiscX, {}, InputId::DemoEndlevel},
	{"JOIN",SetupFlag::Input, SetupGroup::Screen,KeysMiscX, {}, InputId::JoinDemo},
	{"CAMERA MODE",SetupFlag::Input, SetupGroup::Screen,KeysMiscX, {}, InputId::Walkcamera},

	SetupPrevPage(keys_game_settings),
	SetupNextPage(keys_toggles_settings),
	SetupFinalEntry
};

setup_menu_t keys_toggles_settings[] = {
	{"Command Display", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::CommandDisplay},
	{"Coordinate Display", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::CoordinateDisplay},
	{"Strict Mode", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::StrictMode},
	{"Extended HUD", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Exhud},
	{"SFX", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::MuteSfx},
	{"Music", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::MuteMusic},
	{"Messages",SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Messages},
	{"Cheat Code Entry", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::CheatCodes},
	{"Render Stats", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idrate},
	{"FPS", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Fps},
	{"Show Alive Monsters",SetupFlag::Input, SetupGroup::Screen,KeyBindingsX, {}, InputId::Showalive},
	SetupEmptyLine,
	{"Cycle", SetupFlag::Skip | SetupFlag::Title, SetupGroup::Null, KeyBindingsX},
	{"Cycle Input Profile", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::CycleProfile},
	{"Cycle Palette", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::CyclePalette},

	SetupPrevPage(keys_misc_settings),
	SetupNextPage(keys_menus_settings),
	SetupFinalEntry
};

setup_menu_t keys_menus_settings[] =
{
	{"NEXT ITEM",SetupFlag::Input, SetupGroup::Menu,KeyBindingsX, {}, InputId::MenuDown},
	{"PREV ITEM",SetupFlag::Input, SetupGroup::Menu,KeyBindingsX, {}, InputId::MenuUp},
	{"LEFT",SetupFlag::Input, SetupGroup::Menu,KeyBindingsX, {}, InputId::MenuLeft},
	{"RIGHT",SetupFlag::Input, SetupGroup::Menu,KeyBindingsX, {}, InputId::MenuRight},
	{"BACKSPACE",SetupFlag::Input, SetupGroup::Menu,KeyBindingsX, {}, InputId::MenuBackspace},
	{"SELECT ITEM", SetupFlag::Input | SetupFlag::NoClear, SetupGroup::Menu, KeyBindingsX, {}, InputId::MenuEnter},
	{"EXIT",SetupFlag::Input, SetupGroup::Menu,KeyBindingsX, {}, InputId::MenuEscape},
	{"CLEAR",SetupFlag::Input, SetupGroup::Menu,KeyBindingsX, {}, InputId::MenuClear},

	SetupPrevPage(keys_toggles_settings),
	SetupNextPage(keys_raven_settings),
	SetupFinalEntry
};

setup_menu_t keys_raven_settings[] = {
	{"LOOK UP", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::Lookup},
	{"LOOK DOWN", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::Lookdown},
	{"LOOK CENTER", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::Lookcenter},
	{"FLY UP", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::Flyup},
	{"FLY DOWN", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::Flydown},
	{"FLY CENTER", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::Flycenter},
	{"JUMP", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::Jump},
	SetupEmptyLine,
	{"INVENTORY LEFT", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::Invleft},
	{"INVENTORY RIGHT", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::Invright},
	{"USE ARTIFACT", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::UseArtifact},
	SetupEmptyLine,
	{"HERETIC INVENTORY", SetupFlag::Skip | SetupFlag::Title, SetupGroup::Null, KeysMiscX},
	{"USE TOME OF POWER", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiTome},
	{"USE QUARTZ FLASK", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiQuartz},
	{"USE MYSTIC URN", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiUrn},
	{"USE TIMEBOMB", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiBomb},
	{"USE RING OF INVINCIBILITY", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiRing},
	{"USE CHAOS DEVICE", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiChaosdevice},
	{"USE SHADOWSPHERE", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiShadowsphere},
	{"USE WINGS OF WRATH", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiWings},
	{"USE TORCH", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiTorch},
	{"USE MORPH OVUM", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiMorph},
	SetupEmptyLine,
	{"HEXEN INVENTORY", SetupFlag::Skip | SetupFlag::Title, SetupGroup::Null, KeysMiscX},
	{"USE ICON OF THE DEFENDER", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiRing},
	{"USE QUARTZ FLASK", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiQuartz},
	{"USE MYSTIC URN", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiUrn},
	{"USE MYSTIC AMBIT INCANT", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::HexenArtiIncant},
	{"USE DARK SERVANT", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::HexenArtiSummon},
	{"USE TORCH", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiTorch},
	{"USE PORKALATOR", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiMorph},
	{"USE WINGS OF WRATH", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiWings},
	{"USE DISC OF REPULSION", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::HexenArtiDisk},
	{"USE FLECHETTE", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::HexenArtiFlechette},
	{"USE BANISHMENT DEVICE", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::HexenArtiBanishment},
	{"USE BOOTS OF SPEED", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::HexenArtiBoots},
	{"USE KRATER OF MIGHT", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::HexenArtiKrater},
	{"USE DRAGONSKIN BRACERS", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::HexenArtiBracers},
	{"USE CHAOS DEVICE", SetupFlag::Input, SetupGroup::Screen, KeysMiscX, {}, InputId::ArtiChaosdevice},

	SetupPrevPage(keys_menus_settings),
	SetupNextPage(keys_cheats_settings),
	SetupFinalEntry
};

setup_menu_t keys_cheats_settings[] =
{
	{"God Mode", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Iddqd},
	{"Ammo & Keys", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idkfa},
	{"Ammo", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idfa},
	{"No Clipping", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idclip},
	{"Health", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idbeholdh},
	{"Armor", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idbeholdm},
	{"Invulnerability", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idbeholdv},
	{"Berserk", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idbeholds},
	{"Partial Invisibility", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idbeholdi},
	{"Radiation Suit", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idbeholdr},
	{"Computer Area Map", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idbeholda},
	{"Light Amplification", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idbeholdl},
	{"Show Position", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Idmypos},
	{"Reveal Map", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Iddt},
	{"Reset Health", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Ponce},
	{"Tome of Power", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Shazam},
	{"Chicken", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Chicken},
	{"No Target", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Notarget},
	{"Freeze", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Freeze},

	SetupPrevPage(keys_raven_settings),
	SetupNextPage(keys_scripts_settings),
	SetupFinalEntry
};

setup_menu_t keys_scripts_settings[] = {
	{"Script 0", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Script0},
	{"Script 1", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Script1},
	{"Script 2", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Script2},
	{"Script 3", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Script3},
	{"Script 4", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Script4},
	{"Script 5", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Script5},
	{"Script 6", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Script6},
	{"Script 7", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Script7},
	{"Script 8", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Script8},
	{"Script 9", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Script9},

	SetupPrevPage(keys_cheats_settings),
	SetupNextPage(keys_build_settings),
	SetupFinalEntry
};

setup_menu_t keys_build_settings[] = {
	{"Toggle Build Mode", SetupFlag::Input, SetupGroup::Screen, KeyBindingsX, {}, InputId::Build},
	SetupEmptyLine,
	{"Advance Frame", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildAdvanceFrame},
	{"Reverse Frame", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildReverseFrame},
	{"Reset Command", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildResetCommand},
	{"Toggle Source", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildSource},
	SetupEmptyLine,
	{"Controls", SetupFlag::Skip | SetupFlag::Title, SetupGroup::Null, KeyBindingsX},
	{"Forward", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildForward},
	{"Backward", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildBackward},
	{"Fine Forward", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildFineForward},
	{"Fine Backward", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildFineBackward},
	{"Turn Left", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildTurnLeft},
	{"Turn Right", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildTurnRight},
	{"Strafe Left", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildStrafeLeft},
	{"Strafe Right", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildStrafeRight},
	{"Fine Strafe Left", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildFineStrafeLeft},
	{"Fine Strafe Right", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildFineStrafeRight},
	SetupEmptyLine,
	{"Use", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildUse},
	{"Fire", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildFire},
	{"Fist", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildWeapon1},
	{"Pistol", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildWeapon2},
	{"Shotgun", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildWeapon3},
	{"Chaingun", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildWeapon4},
	{"Rocket", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildWeapon5},
	{"Plasma", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildWeapon6},
	{"BFG", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildWeapon7},
	{"Chainsaw", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildWeapon8},
	{"SSG", SetupFlag::Input, SetupGroup::Build, KeyBindingsX, {}, InputId::BuildWeapon9},

	SetupPrevPage(keys_scripts_settings),
	SetupFinalEntry
};

// Setting up for the Key Binding screen. Turn on flags, set pointers,
// locate the first item on the screen where the cursor is allowed to
// land.

static void M_KeyBindings(int choice)
{
	M_EnterSetup(&KeybndDef, &set_keybnd_active, keys_settings[0],
		keys_pages, 5, keys_settings);
}

// The drawing part of the Key Bindings Setup initialization. Draw the
// background, title, instruction line, and items.

static void M_DrawKeybnd()
{
	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Full));

	// Set up the Key Binding screen

	M_DrawBackground(g_menu_flat, 0); // Draw background

	// proff/nicolas 09/20/98 -- changed for hi-res
	M_DrawTitle(2, "KEY BINDINGS", cr_title); // M_KEYBND
	M_DrawInstructions();
	M_DrawSetupTabs(TabsY);
	M_DrawScreenItems(current_setup_menu, DefaultListY);
}

/////////////////////////////
//
// The Weapon Screen tables.

static constexpr int32_t WeaponPriorityX = 203;

static const char* weapon_attack_alignment_strings[] = {
	"OFF", "HORIZONTAL", "CENTERED", "BOBBING", nullptr
};

// There's only one weapon settings screen (for now). But since we're
// trying to fit a common description for screens, it gets a setup_menu_t,
// which only has one screen definition in it.
//
// Note that this screen has no PREV or NEXT items, since there are no
// neighboring screens.

static const char* weap_pages[] =
{
	"Priority",
	nullptr
};

extern setup_menu_t weap_priority_settings[];

static setup_menu_t* weap_settings[] =
{
	weap_priority_settings,
	nullptr
};

setup_menu_t weap_priority_settings[] = // Weapons Settings screen
{
	{"1ST CHOICE WEAPON", SetupFlag::Weapon, SetupGroup::Conf, WeaponPriorityX, ConfigId::WeaponChoice1},
	{"2nd CHOICE WEAPON", SetupFlag::Weapon, SetupGroup::Conf, WeaponPriorityX, ConfigId::WeaponChoice2},
	{"3rd CHOICE WEAPON", SetupFlag::Weapon, SetupGroup::Conf, WeaponPriorityX, ConfigId::WeaponChoice3},
	{"4th CHOICE WEAPON", SetupFlag::Weapon, SetupGroup::Conf, WeaponPriorityX, ConfigId::WeaponChoice4},
	{"5th CHOICE WEAPON", SetupFlag::Weapon, SetupGroup::Conf, WeaponPriorityX, ConfigId::WeaponChoice5},
	{"6th CHOICE WEAPON", SetupFlag::Weapon, SetupGroup::Conf, WeaponPriorityX, ConfigId::WeaponChoice6},
	{"7th CHOICE WEAPON", SetupFlag::Weapon, SetupGroup::Conf, WeaponPriorityX, ConfigId::WeaponChoice7},
	{"8th CHOICE WEAPON", SetupFlag::Weapon, SetupGroup::Conf, WeaponPriorityX, ConfigId::WeaponChoice8},
	{"9th CHOICE WEAPON", SetupFlag::Weapon, SetupGroup::Conf, WeaponPriorityX, ConfigId::WeaponChoice9},

	SetupFinalEntry
};

// Setting up for the Weapons screen. Turn on flags, set pointers,
// locate the first item on the screen where the cursor is allowed to
// land.

static void M_Weapons(int choice)
{
	M_EnterSetup(&WeaponDef, &set_weapon_active, weap_settings[0],
		weap_pages, arrlen(weap_pages), weap_settings);
}


// The drawing part of the Weapons Setup initialization. Draw the
// background, title, instruction line, and items.

static void M_DrawWeapons()
{
	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Full));

	M_DrawBackground(g_menu_flat, 0); // Draw background

	// proff/nicolas 09/20/98 -- changed for hi-res
	M_DrawTitle(2, "WEAPONS", cr_title); // M_WEAP
	M_DrawInstructions();
	M_DrawSetupTabs(TabsY);
	M_DrawScreenItems(current_setup_menu, DefaultListY);
}

/////////////////////////////
//
// The Demos tables.

static constexpr int32_t DemosX = 203;

// Screen table definitions

static const char* demos_pages[] =
{
	"Options",
	"TAS",
	nullptr
};

extern setup_menu_t demos_options_settings[];
extern setup_menu_t demos_tas_settings[];

static setup_menu_t* demos_settings[] =
{
	demos_options_settings,
	demos_tas_settings,
	nullptr
};

setup_menu_t demos_options_settings[] = // Demos Settings screen
{
	{"Show Demo Attempts", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::ShowDemoAttempts},
	{"Show Split Data", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::ShowSplitData},
	{"Precise Intermission Time", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::ShowLevelSplits},
	{"Quickstart Cache Tics", SetupFlag::Number, SetupGroup::Conf, DemosX, ConfigId::QuickstartCacheTics},
	{"Text File Author", SetupFlag::Name, SetupGroup::Conf, DemosX, ConfigId::PlayerName},
	SetupEmptyLine,
	{"Playback Progress Bar", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::HudaddDemoprogressbar},
	{"Playback Mouse Controls", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::PlaybackMouseControls},
	{"Smooth Playback", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::DemoSmoothturns},
	{"Smooth Playback Factor", SetupFlag::Number, SetupGroup::Conf, DemosX, ConfigId::DemoSmoothturnsfactor},
	{"Cycle Ghost Colors", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::CycleGhostColors},
	{"Organize Failed Demos", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::OrganizeFailedDemos},

	SetupNextPage(demos_tas_settings),
	SetupFinalEntry
};

setup_menu_t demos_tas_settings[] =
{
	{"Strict Mode", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::StrictMode},
	SetupEmptyLine,
	{"Wipe At Full Speed", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::WipeAtFullSpeed},
	{"Show Command Display", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::CommandDisplay},
	{"Command History", SetupFlag::Number, SetupGroup::Conf, DemosX, ConfigId::CommandHistorySize},
	{"Hide Empty Commands", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::HideEmptyCommands},
	{"Show Coordinate Display", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::CoordinateDisplay},
	SetupEmptyLine,
	{"Permanent Strafe50", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::MovementStrafe50},
	{"Strafe50 On Turns", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::MovementStrafe50onturns},

	SetupPrevPage(demos_options_settings),
	SetupFinalEntry
};

// Setting up for the Demos screen. Turn on flags, set pointers,
// locate the first item on the screen where the cursor is allowed to
// land.

static void M_Demos(int choice)
{
	M_EnterSetup(&DemosDef, &set_demos_active, demos_settings[0],
		demos_pages, arrlen(demos_pages), demos_settings);
}

// The drawing part of the Demos Setup initialization. Draw the
// background, title, instruction line, and items.

static void M_DrawDemos()
{
	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Full));

	M_DrawBackground(g_menu_flat, 0); // Draw background

	// proff/nicolas 09/20/98 -- changed for hi-res
	M_DrawTitle(2, "DEMOS", cr_title); // M_DEMOS
	M_DrawInstructions();
	M_DrawSetupTabs(TabsY);
	M_DrawScreenItems(current_setup_menu, DefaultListY);
}


/////////////////////////////
//
// The Automap tables.

static constexpr int32_t AutomapX = 260;
static constexpr int32_t AutomapAppearanceX = 240;

static const char* auto_pages[] =
{
	"Options",
	"Appearance",
	"Colors",
	nullptr
};

extern setup_menu_t auto_options_settings[];
extern setup_menu_t auto_appearance_settings[];
extern setup_menu_t auto_colors_settings[];

static setup_menu_t* auto_settings[] =
{
	auto_options_settings,
	auto_appearance_settings,
	auto_colors_settings,
	nullptr
};

static const char* map_things_appearance_list[] =
{
	"classic",
	"scaled",
#if defined(HAVE_LIBSDL2_IMAGE)
	"icons",
#endif
	"hitboxes",
	nullptr
};

setup_menu_t auto_options_settings[] =
{
	{"Locked doors blink", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::MapBlinkingLocks},
	{"Show Secrets only after entering", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::MapSecretAfter},
	{"Grid cell size 8..256, -1 for auto", SetupFlag::Number, SetupGroup::Conf, AutomapX, ConfigId::MapGridSize},
	{"Pan speed (1..32)", SetupFlag::Number, SetupGroup::Conf, AutomapX, ConfigId::MapPanSpeed},
	{"Zoom speed (1..32)", SetupFlag::Number, SetupGroup::Conf, AutomapX, ConfigId::MapScrollSpeed},
	{"Use mouse wheel for zooming", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::MapWheelZoom},
	{"Show Minimap", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::ShowMinimap},
	SetupEmptyLine,
	{"Components", SetupFlag::Skip | SetupFlag::Title, SetupGroup::Null, AutomapX},
	{"Stat Totals", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::MapTotals},
	{"Player Coordinates", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::MapCoordinates},
	{"Level / Total Time", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::MapTime},
	{"Level Title", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::MapTitle},

	SetupNextPage(auto_appearance_settings),
	SetupFinalEntry
};

[[maybe_unused]] static constexpr int32_t TX = 180;

setup_menu_t auto_appearance_settings[] =
{
	{"Enable textured display", SetupFlag::YesNo, SetupGroup::Conf, AutomapAppearanceX, ConfigId::MapTextured},
	{"Things appearance", SetupFlag::Choice, SetupGroup::Conf, AutomapAppearanceX, ConfigId::MapThingsAppearance, InputId::Null, map_things_appearance_list},
	{"Show Line Traces", SetupFlag::YesNo, SetupGroup::Conf, AutomapAppearanceX, ConfigId::MapTraces},
	SetupEmptyLine,
	{"Translucency percentage", SetupFlag::Skip | SetupFlag::Title, SetupGroup::Null, AutomapAppearanceX},
	{"Textured automap", SetupFlag::Number, SetupGroup::Conf, AutomapAppearanceX, ConfigId::MapTexturedTrans},
	{"Textured automap on overlay", SetupFlag::Number, SetupGroup::Conf, AutomapAppearanceX, ConfigId::MapTexturedOverlayTrans},
	{"Lines on overlay", SetupFlag::Number, SetupGroup::Conf, AutomapAppearanceX, ConfigId::MapLinesOverlayTrans},
	SetupEmptyLine,
	{"Trail", SetupFlag::Skip | SetupFlag::Title, SetupGroup::Null, AutomapAppearanceX},
	{"Player Trail", SetupFlag::YesNo, SetupGroup::Conf, AutomapAppearanceX, ConfigId::MapTrail},
	{"Include Collisions", SetupFlag::YesNo, SetupGroup::Conf, AutomapAppearanceX, ConfigId::MapTrailCollisions},
	{"Player Trail Size", SetupFlag::Number, SetupGroup::Conf, AutomapAppearanceX, ConfigId::MapTrailSize},

	SetupPrevPage(auto_options_settings),
	SetupNextPage(auto_colors_settings),
	SetupFinalEntry
};

setup_menu_t auto_colors_settings[] = // 2st AutoMap Settings screen
{
	{"background", SetupFlag::Color, SetupGroup::Conf, AutomapX, ConfigId::MapcolorBack},
	{"grid lines", SetupFlag::Color, SetupGroup::Conf, AutomapX, ConfigId::MapcolorGrid},
	{"normal 1s wall", SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorWall},
	{"line at floor height change", SetupFlag::Color, SetupGroup::Conf, AutomapX, ConfigId::MapcolorFchg},
	{"line at ceiling height change",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorCchg},
	{"line at sector with floor = ceiling",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorClsd},
	{"red key",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorRkey},
	{"blue key",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorBkey},
	{"yellow key",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorYkey},
	{"red door",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorRdor},
	{"blue door",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorBdor},
	{"yellow door",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorYdor},
	SetupEmptyLine,
	{"teleporter line",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorTele},
	{"secret sector boundary",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorSecr},
	{"revealed secret sector boundary",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorRevsecr},
	{"tag finder line",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorTagfinder},
	//jff 4/23/98 add exit line to automap
	{"exit line",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorExit},
	{"alt secret exit line",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorExitsecr},
	{"computer map unseen line",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorUnsn},
	{"line w/no floor/ceiling changes",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorFlat},
	{"general sprite",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorSprt},
	{"pickup sprite",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorPickup},
	{"countable enemy sprite",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorEnemy}, // cph 2006/06/30
	{"countable item sprite",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorItem},   // mead 3/4/2003
	{"crosshair",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorHair},
	{"single player arrow",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorSngl},
	{"your colour in multiplayer",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorMe},
	SetupEmptyLine,
	{"friends",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorFrnd}, // killough 8/8/98
	SetupEmptyLine,
	{"player trail 1",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorTrail1},
	{"player trail 2",SetupFlag::Color, SetupGroup::Conf,AutomapX, ConfigId::MapcolorTrail2},

	SetupPrevPage(auto_appearance_settings),
	SetupFinalEntry
};

// Setting up for the Automap screen. Turn on flags, set pointers,
// locate the first item on the screen where the cursor is allowed to
// land.

static void M_Automap(int choice)
{
	M_EnterSetup(&AutoMapDef, &set_auto_active, auto_settings[0],
		auto_pages, arrlen(auto_pages), auto_settings);
}

// Data used by the color palette that is displayed for the player to
// select colors.

static int color_palette_x; // X position of the cursor on the color palette
static int color_palette_y; // Y position of the cursor on the color palette

// M_DrawColPal() draws the color palette when the user needs to select a
// color.

// phares 4/1/98: now uses a single lump for the palette instead of
// building the image out of individual paint chips.

static void M_DrawColPal()
{
	int cpx, cpy;

	// Draw a background, border, and paint chips

	// proff/nicolas 09/20/98 -- changed for hi-res
	// CPhipps - patch drawing updated
	V_DrawNamePatch(ColorPaletteXOrigin-5, ColorPaletteYOrigin-5, 0, "M_COLORS", ColorRange::Default, PatchTranslation::Stretch);

	// Draw the cursor around the paint chip
	// (cpx,cpy) is the upper left-hand corner of the paint chip

	cpx = ColorPaletteXOrigin + color_palette_x * (ChipSize) - 1;
	cpy = ColorPaletteYOrigin + color_palette_y * (ChipSize) - 1;
	// proff 12/6/98: Drawing of colorchips completly changed for hi-res, it now uses a patch
	V_DrawNamePatch(cpx, cpy, 0, "M_PALSEL", ColorRange::Default, PatchTranslation::Stretch); // PROFF_GL_FIX
}

// The drawing part of the Automap Setup initialization. Draw the
// background, title, instruction line, and items.

static void M_DrawAutoMap()
{
	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Full));

	M_DrawBackground(g_menu_flat, 0); // Draw background

	// CPhipps - patch drawing updated
	M_DrawTitle(2, "AUTOMAP", cr_title); // M_AUTO
	M_DrawInstructions();
	M_DrawSetupTabs(TabsY);
	M_DrawScreenItems(current_setup_menu, DefaultListY);

	// If a color is being selected, need to show color paint chips

	if(colorbox_active)
		M_DrawColPal();
}

/////////////////////////////
//
// The General table.
// killough 10/10/98

static const char* gen_pages[] =
{
	"Video",
	"Audio",
	"Mouse",
	"Controller",
	"Misc",
	nullptr
};

extern setup_menu_t gen_video_settings[], gen_audio_settings[], gen_mouse_settings[];
extern setup_menu_t gen_controller_settings[], gen_misc_settings[];

static setup_menu_t* gen_settings[] =
{
	gen_video_settings,
	gen_audio_settings,
	gen_mouse_settings,
	gen_controller_settings,
	gen_misc_settings,
	nullptr
};

static constexpr int32_t GeneralX = 210;
static constexpr int32_t General2X = 220;

static const char* videomodes[] = {
	"Software",
	"OpenGL",
	nullptr
};

static const char* gen_skillstrings[] = {
	// Dummy first option because defaultskill is 1-based
	"", "ITYTD", "HNTR", "HMP", "UV", "NM", nullptr
};

static const char* gen_compstrings[] =
{
	"Default",
	"Doom v1.2",
	"Doom v1.666",
	"Doom/2 v1.9",
	"Ultimate Doom",
	"Final Doom",
	"DosDoom",
	"TASDoom",
	"Boom's vanilla",
	"Boom v2.01",
	"Boom",
	"LxDoom",
	"MBF",
	"PrBoom 2.03b",
	"PrBoom 2.1.x",
	"PrBoom 2.2.x",
	"PrBoom 2.3.x",
	"PrBoom 2.4.0",
	"Latest PrBoom+",
	"~",
	"~",
	"~",
	"MBF21",
	nullptr
};

static const char* death_use_strings[] = {"default", "nothing", "reload", nullptr};

static const char* render_aspects_list[] = {"auto", "16:9", "16:10", "4:3", "5:4", nullptr};

static const char* render_stretch_list[] = {
	"Not Adjusted", "Doom Format", "Fit to Width", nullptr
};

// The name of each FakeContrastMode at its value's index, then the end of the list.
static const char* fake_contrast_list[] = {"Off", "Normal", "Smooth", nullptr};
static_assert(
	std::to_underlying(FakeContrastMode::Off) == 0
	&& std::to_underlying(FakeContrastMode::On) == 1
	&& std::to_underlying(FakeContrastMode::Smooth) == 2,
	"fake_contrast_list follows FakeContrastMode"
);

static const char* gl_fade_mode_list[] = {"Normal", "Smooth", "TrueColor", nullptr};

setup_menu_t gen_video_settings[] = {
	{"Video mode", SetupFlag::Choice | SetupFlag::StringChoice, SetupGroup::Conf, GeneralX, ConfigId::Videomode, InputId::Null, videomodes},
	{"Screen Resolution", SetupFlag::Choice | SetupFlag::StringChoice, SetupGroup::Conf, GeneralX, ConfigId::ScreenResolution, InputId::Null, screen_resolutions_list},
	{"Aspect Ratio", SetupFlag::Choice, SetupGroup::Conf, GeneralX, ConfigId::RenderAspect, InputId::Null, render_aspects_list},
	{"Fullscreen Video mode", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::UseFullscreen},
	{"Exclusive Fullscreen", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::ExclusiveFullscreen},
	SetupEmptyLine,
	SetupTitle("FPS", GeneralX),
	{"Vertical Sync", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::RenderVsync},
	{"Uncapped FPS", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::UncappedFramerate},
	{"FPS Limit", SetupFlag::Number, SetupGroup::Conf, GeneralX, ConfigId::FpsLimit},
	{"Background FPS Limit", SetupFlag::Number, SetupGroup::Conf, GeneralX, ConfigId::BackgroundFpsLimit},
	{"Show FPS", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::ShowFps},
	SetupEmptyLine,
	{"Fake Contrast", SetupFlag::Choice, SetupGroup::Conf, GeneralX, ConfigId::FakeContrastMode, InputId::Null, fake_contrast_list},
	{"OpenGL Light Fade", SetupFlag::Choice, SetupGroup::Conf, GeneralX, ConfigId::GlFadeMode, InputId::Null, gl_fade_mode_list},

	SetupNextPage(gen_audio_settings),
	SetupFinalEntry
};

setup_menu_t gen_audio_settings[] = {
	{"SFX Volume", SetupFlag::Thermo, SetupGroup::Conf, GeneralX, ConfigId::SfxVolume},
	{"Music Volume", SetupFlag::Thermo, SetupGroup::Conf, GeneralX, ConfigId::MusicVolume},
	SetupEmptyLine,
	{"Enable v1.1 Pitch Effects", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::PitchedSounds},
	{"Disable Sound Cutoffs", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::FullSounds},
	{"SFX For Movement Toggles", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::MovementToggleSfx},
	{"Mute When Out of Focus", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::MuteUnfocusedWindow},
	SetupEmptyLine,
	SetupTitle("Limits", GeneralX),
	{"Number of Sound Channels", SetupFlag::Number, SetupGroup::Conf, GeneralX, ConfigId::SndChannels},
	{"Parallel Same-Sound Limit", SetupFlag::Number, SetupGroup::Conf, GeneralX, ConfigId::ParallelSfxLimit},
	{"Parallel Same-Sound Window", SetupFlag::Number, SetupGroup::Conf, GeneralX, ConfigId::ParallelSfxWindow},
	SetupEmptyLine,
	{"Preferred MIDI player", SetupFlag::Choice | SetupFlag::StringChoice, SetupGroup::Conf, GeneralX, ConfigId::SndMidiplayer, InputId::Null, midiplayers},
	{"Audio Output Device", SetupFlag::Choice | SetupFlag::StringChoice, SetupGroup::Conf, GeneralX, ConfigId::SndDevice, InputId::Null, audio_devices_list.data()},

	SetupPrevPage(gen_video_settings),
	SetupNextPage(gen_mouse_settings),
	SetupFinalEntry
};

setup_menu_t gen_mouse_settings[] = {
	{"Enable Mouse", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::UseMouse},
	SetupEmptyLine,
	{"Horizontal Sensitivity", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::MouseSensitivityHoriz},
	{"Vertical Sensitivity", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::MouseSensitivityVert},
	{"Free Look Sensitivity", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::MouseSensitivityMlook},
	{"Acceleration", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::MouseAcceleration},
	SetupEmptyLine,
	{"Enable Free Look", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::Freelook},
	{"Invert Free Look", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::MovementMouseinvert},
	SetupEmptyLine,
	{"Mouse Strafe Divisor", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::MovementMousestrafedivisor},
	{"Dbl-Click As Use", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::MouseDoubleclickAsUse},
	{"Vertical Mouse Movement", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::Vertmouse},
	{"Carry Fractional Tics", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::MouseCarrytics},
	{"Mouse Stutter Correction", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::MouseStutterCorrection},

	SetupPrevPage(gen_audio_settings),
	SetupNextPage(gen_controller_settings),
	SetupFinalEntry
};

setup_menu_t gen_controller_settings[] = {
	{"Enable Controller", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::UseGameController},
	SetupEmptyLine,
	{"Left Horizontal Sensitivity", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::LeftAnalogSensitivityX},
	{"Left Vertical Sensitivity", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::LeftAnalogSensitivityY},
	{"Right Horizontal Sensitivity", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::RightAnalogSensitivityX},
	{"Right Vertical Sensitivity", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::RightAnalogSensitivityY},
	{"Acceleration", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::AnalogLookAcceleration},
	SetupEmptyLine,
	{"Enable Free Look", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::Freelook},
	{"Invert Free Look", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::InvertAnalogLook},
	{"Swap Analogs", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::SwapAnalogs},
	SetupEmptyLine,
	{"Left Analog Deadzone", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::LeftAnalogDeadzone},
	{"Right Analog Deadzone", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::RightAnalogDeadzone},
	{"Left Trigger Deadzone", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::LeftTriggerDeadzone},
	{"Right Trigger Deadzone", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::RightTriggerDeadzone},

	SetupPrevPage(gen_mouse_settings),
	SetupNextPage(gen_misc_settings),
	SetupFinalEntry
};

static const char* endoom_list[] = {"Off", "On", "Smart", nullptr};

setup_menu_t gen_misc_settings[] = {
	{"Death Use Action", SetupFlag::Choice, SetupGroup::Conf, General2X, ConfigId::DeathUseAction, InputId::Null, death_use_strings},
	{"Boom Weapon Auto Switch", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::SwitchWhenAmmoRunsOut},
	{"Auto Switch Weapon on Pickup", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::SwitchWeaponOnPickup},
	{"Enable Cheat Code Entry", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::CheatCodes},
	{"Skip Quit Prompt", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::SkipQuitPrompt},
	SetupEmptyLine,
	{"Endoom Screen", SetupFlag::Choice, SetupGroup::Conf, General2X, ConfigId::ShowEndoom, InputId::Null, endoom_list},
	SetupEmptyLine,
	SetupTitle("Rewind", General2X),
	{"Rewind Interval (s)", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::AutoKeyFrameInterval},
	{"Rewind Depth", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::AutoKeyFrameDepth},
	{"Rewind Timeout (ms)", SetupFlag::Number, SetupGroup::Conf, General2X, ConfigId::AutoKeyFrameTimeout},
	SetupEmptyLine,
	{"Autosave On Level Start", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::AutoSave},
	{"Organize My Save Files", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::OrganizedSaves},

	SetupPrevPage(gen_controller_settings),
	SetupFinalEntry
};

// To (un)set fullscreen video after menu changes
void M_ChangeFullScreen()
{
	I_UpdateVideoMode();

	if(V_IsOpenGLMode())
	{
		gld_PreprocessLevel();
	}
}

void M_ChangeVideoMode()
{
	V_ChangeScreenResolution();
}

void M_ChangeDemoSmoothTurns()
{
	R_SmoothPlaying_Reset(nullptr);
}

// Setting up for the General screen. Turn on flags, set pointers,
// locate the first item on the screen where the cursor is allowed to
// land.

static void M_General(int choice)
{
	M_EnterSetup(&GeneralDef, &set_general_active, gen_settings[0],
		gen_pages, arrlen(gen_pages), gen_settings);
}

// The drawing part of the General Setup initialization. Draw the
// background, title, instruction line, and items.

static void M_DrawGeneral()
{
	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Full));

	M_DrawBackground(g_menu_flat, 0); // Draw background

	// proff/nicolas 09/20/98 -- changed for hi-res
	M_DrawTitle(2, "GENERAL", cr_title); // M_GENERL
	M_DrawInstructions();
	M_DrawSetupTabs(TabsY);
	M_DrawScreenItems(current_setup_menu, DefaultListY);
}

static const char* display_pages[] =
{
	"Options",
	"Status Bar",
	"HUD",
	"Crosshair",
	nullptr
};

extern setup_menu_t display_options_settings[], display_statbar_settings[];
extern setup_menu_t display_hud_settings[], display_crosshair_settings[];

static setup_menu_t* display_settings[] =
{
	display_options_settings,
	display_statbar_settings,
	display_hud_settings,
	display_crosshair_settings,
	nullptr
};

static constexpr int32_t DisplayX = 226;

static const char* menu_background_list[] = {"Off", "Dark", "Texture", nullptr};
static const char* translucent_list[] = {"Off", "Default", "w/ Vanilla", nullptr};
static const char* viewbob_list[] = {"Off", "25%", "50%", "75%", "100%", nullptr};
static const char* weaponbob_list[] = {"Off", "25%", "50%", "75%", "100%", nullptr};

setup_menu_t display_options_settings[] = {
	{"Hide Weapon", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::HideWeapon},
	{"Wipe Screen Effect", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::RenderWipescreen},
	{"View Bobbing", SetupFlag::Choice, SetupGroup::Conf, GeneralX, ConfigId::Viewbob, InputId::Null, viewbob_list},
	{"Weapon Bobbing", SetupFlag::Choice, SetupGroup::Conf, GeneralX, ConfigId::Weaponbob, InputId::Null, weaponbob_list},
	{"Weapon Attack Alignment", SetupFlag::Choice, SetupGroup::Conf, GeneralX, ConfigId::WeaponAttackAlignment, InputId::Null, weapon_attack_alignment_strings},
	{"Fix Shallow Floor View Bob Jolt", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::FixViewbobFloorJolt},
	{"Linear Sky Scrolling", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::RenderLinearsky},
	{"Quake Intensity", SetupFlag::Number, SetupGroup::Conf, GeneralX, ConfigId::QuakeIntensity},
	{"OpenGL Show Health Bars", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::GlHealthBar},
	{"Translucent Sprites", SetupFlag::Choice, SetupGroup::Conf, GeneralX, ConfigId::TranslucentSprites, InputId::Null, translucent_list},
	{"Translucent Ghosts", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::TranslucentGhosts},
	SetupEmptyLine,
	{"Change Palette On Pain", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::PaletteOndamage},
	{"Change Palette On Bonus", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::PaletteOnbonus},
	{"Change Palette On Powers", SetupFlag::YesNo, SetupGroup::Conf, GeneralX, ConfigId::PaletteOnpowers},
	SetupEmptyLine,
	{"Menu Background", SetupFlag::Choice, SetupGroup::Conf, GeneralX, ConfigId::MenuBackground, InputId::Null, menu_background_list},

	SetupNextPage(display_statbar_settings),
	SetupFinalEntry
};

setup_menu_t display_statbar_settings[] = // Demos Settings screen
{
	{"Hide Status Bar Horns", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::HideHorns},
	{"Single Key Display", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::StsTraditionalKeys},
	{"Solid Color Background", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::StsSolidBgColor},
	SetupEmptyLine,
	SetupTitle("Coloring", DemosX),
	{"Gray %",SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::StsPctAlwaysGray},
	{"Colored Numbers", SetupFlag::YesNo, SetupGroup::Conf, DemosX, ConfigId::StsColoredNumbers},
	{"Health Low/Ok", SetupFlag::Number, SetupGroup::Conf, DemosX, ConfigId::HudHealthRed},
	{"Health Ok/Good", SetupFlag::Number, SetupGroup::Conf, DemosX, ConfigId::HudHealthYellow},
	{"Health Good/Extra", SetupFlag::Number, SetupGroup::Conf, DemosX, ConfigId::HudHealthGreen},
	{"Ammo Low/Ok", SetupFlag::Number, SetupGroup::Conf, DemosX, ConfigId::HudAmmoRed},
	{"Ammo Ok/Good", SetupFlag::Number, SetupGroup::Conf, DemosX, ConfigId::HudAmmoYellow},
	SetupEmptyLine,
	{"Appearance", SetupFlag::Choice, SetupGroup::Conf, DemosX, ConfigId::RenderStretchHud, InputId::Null, render_stretch_list},

	SetupPrevPage(display_options_settings),
	SetupNextPage(display_hud_settings),
	SetupFinalEntry
};

setup_menu_t display_hud_settings[] = // Demos Settings screen
{
	{"Use Extended Hud", SetupFlag::YesNo, SetupGroup::Conf, DisplayX, ConfigId::Exhud},
	{"Ex Hud Scale %", SetupFlag::Number, SetupGroup::Conf, DisplayX, ConfigId::ExTextScaleX},
	{"Ex Hud Ratio %", SetupFlag::Number, SetupGroup::Conf, DisplayX, ConfigId::ExTextRatioY},
	SetupEmptyLine,
	SetupTitle("Messages", DisplayX),
	{"Show Messages", SetupFlag::YesNo, SetupGroup::Conf, DisplayX, ConfigId::ShowMessages},
	{"Report Revealed Secrets", SetupFlag::YesNo, SetupGroup::Conf, DisplayX, ConfigId::HudaddSecretarea},
	{"Announce Map On Entry", SetupFlag::YesNo, SetupGroup::Conf, DisplayX, ConfigId::AnnounceMap},

	SetupPrevPage(display_statbar_settings),
	SetupNextPage(display_crosshair_settings),
	SetupFinalEntry
};

static const char* crosshair_str[] =
	{"none", "cross", "angle", "dot", "small", "slim", "tiny", "big", nullptr};

static constexpr int32_t HudX = 245;

setup_menu_t display_crosshair_settings[] =
{
	{"Enable Crosshair", SetupFlag::Choice, SetupGroup::Conf, HudX, ConfigId::HudaddCrosshair, InputId::Null, crosshair_str},
	SetupEmptyLine,
	{"Scale Crosshair", SetupFlag::YesNo, SetupGroup::Conf, HudX, ConfigId::HudaddCrosshairScale},
	{"Change Color By Player Health", SetupFlag::YesNo, SetupGroup::Conf, HudX, ConfigId::HudaddCrosshairHealth},
	{"Change Color On Target", SetupFlag::YesNo, SetupGroup::Conf, HudX, ConfigId::HudaddCrosshairTarget},
	{"Default Color", SetupFlag::TextColor, SetupGroup::Conf, HudX, ConfigId::HudaddCrosshairColor},
	{"Target Color", SetupFlag::TextColor, SetupGroup::Conf, HudX, ConfigId::HudaddCrosshairTargetColor},
	{"Lock Crosshair On Target", SetupFlag::YesNo, SetupGroup::Conf, HudX, ConfigId::HudaddCrosshairLockTarget},

	SetupPrevPage(display_hud_settings),
	SetupFinalEntry
};

static void M_Display(int choice)
{
	M_EnterSetup(&DisplayDef, &set_display_active, display_settings[0],
		display_pages, arrlen(display_pages), display_settings);
}

static void M_DrawDisplay()
{
	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Full));

	M_DrawBackground(g_menu_flat, 0);

	M_DrawTitle(2, "DISPLAY", cr_title); // M_DSPLAY
	M_DrawInstructions();
	M_DrawSetupTabs(TabsY);
	M_DrawScreenItems(current_setup_menu, DefaultListY);
}

static const char* comp_pages[] =
{
	"Options",
	"Emulation",
	nullptr
};

extern setup_menu_t comp_options_settings[], comp_emulation_settings[];

static setup_menu_t* comp_settings[] =
{
	comp_options_settings,
	comp_emulation_settings,
	nullptr
};

setup_menu_t comp_options_settings[] = {
	{"Default skill level", SetupFlag::Choice, SetupGroup::Conf, General2X, ConfigId::DefaultSkill, InputId::Null, gen_skillstrings},
	{"Default compatibility level", SetupFlag::Choice, SetupGroup::Conf, General2X, ConfigId::DefaultComplevel, InputId::Null, &gen_compstrings[1]},
	SetupEmptyLine,
	{"Casual Play", SetupFlag::Skip | SetupFlag::Title, SetupGroup::Conf, General2X},
	{"Pistol Start", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::PistolStart},
	{"Respawn Monsters", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::RespawnMonsters},
	{"Fast Monsters", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::FastMonsters},
	{"No Monsters", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::NoMonsters},
	{"Coop Spawns", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::CoopSpawns},
	SetupEmptyLine,
	{"Always Pistol Start", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::AlwaysPistolStart},
	{"Allow Jumping", SetupFlag::YesNo, SetupGroup::Conf, General2X, ConfigId::AllowJumping},

	SetupNextPage(comp_emulation_settings),
	SetupFinalEntry
};

setup_menu_t comp_emulation_settings[] = {
	{"WARN ON SPECHITS OVERFLOW", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::OverrunSpechitWarn},
	{"TRY TO EMULATE IT", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::OverrunSpechitEmulate},
	{"WARN ON REJECT OVERFLOW", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::OverrunRejectWarn},
	{"TRY TO EMULATE IT", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::OverrunRejectEmulate},
	{"WARN ON INTERCEPTS OVERFLOW", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::OverrunInterceptWarn},
	{"TRY TO EMULATE IT", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::OverrunInterceptEmulate},
	{"WARN ON PLAYERINGAME OVERFLOW", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::OverrunPlayeringameWarn},
	{"TRY TO EMULATE IT", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::OverrunPlayeringameEmulate},
	SetupEmptyLine,
	{"MAPPING ERROR FIXES", SetupFlag::Skip | SetupFlag::Title, SetupGroup::Conf, AutomapX},
	{"USE PASSES THRU ALL SPECIAL LINES", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::ComperrPassuse},
	{"WALK UNDER SOLID HANGING BODIES", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::ComperrHangsolid},
	{"FIX CLIPPING IN LARGE LEVELS", SetupFlag::YesNo, SetupGroup::Conf, AutomapX, ConfigId::ComperrBlockmap},

	SetupPrevPage(comp_options_settings),
	SetupFinalEntry
};

static void M_Compatibility(int choice)
{
	M_EnterSetup(&CompatibilityDef, &set_compatibility_active, comp_settings[0],
		comp_pages, arrlen(comp_pages), comp_settings);
}

static void M_DrawCompatibility()
{
	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Full));

	M_DrawBackground(g_menu_flat, 0);

	M_DrawTitle(2, "COMPATIBILITY", cr_title); // M_COMP
	M_DrawInstructions();
	M_DrawSetupTabs(TabsY);
	M_DrawScreenItems(current_setup_menu, DefaultListY);
}

/////////////////////////////
//
// Custom Skill Functions [based off Nugget]

// How the game goes on with the custom skill.
enum struct CustomSkillStart : int32_t
{
	NewGame,
	PistolStart,   // the current map again, with a pistol start
	CurrentLoadout // the current map again, with what the player carries
};

static void M_StartCustomSkill(const CustomSkillStart mode)
{
	// Use custom skill (-1 to match gameskill)
	chosen_skill = num_skills - 1;

	dsda_UpdateCustomSkill(chosen_skill);

	if(mode == CustomSkillStart::NewGame || gamestate == GameState::Demoscreen)
		M_FinishGameSelection();
	else if(mode == CustomSkillStart::PistolStart || !in_game)
		G_DeferedInitNew(chosen_skill, gameepisode, gamemap);
	else
		G_RestartWithLoadout(chosen_skill);

	M_LeaveSetupMenu();
	M_ClearMenus();
}

static void CSNewGame()
{
	M_StartCustomSkill(CustomSkillStart::NewGame);
}

static void CSPistolStart()
{
	M_StartCustomSkill(CustomSkillStart::PistolStart);
}

static void CSCurrentLoadout()
{
	M_StartCustomSkill(CustomSkillStart::CurrentLoadout);
}

/////////////////////////////
//
// Custom Skill Builder.

static const char* skill_pages[] = {"Basic", "Advanced", nullptr};

extern setup_menu_t skill_options_builder[], skill_options_start[];

static setup_menu_t* skill_options[] = {
	skill_options_builder,
	skill_options_start,
	nullptr
};

static const char* skill_spawn_filter[] = {"Easy", "Medium", "Hard", nullptr};
static const char* skill_ammo_multiplier[] = {"Half", "Default", "1.5x - Raven", "Double - ITYTD/NM", "Quad", nullptr};
static const char* skill_damage_multiplier[] = {"Half - ITYTD", "Default", "1.5x", "Double", "Quad", nullptr};
static const char* skill_multiplier[] = {"Half", "Default", "1.5x", "Double", "Quad", nullptr};

// The horizontal positions of the settings and of the functions below them.
static constexpr int16_t SkillX = 200;
static constexpr int16_t SkillX2 = 50;

setup_menu_t skill_options_builder[] = {
	{"Thing Spawns", SetupFlag::Choice, SetupGroup::Conf, SkillX, ConfigId::SkillSpawnFilter, InputId::Null, skill_spawn_filter},
	{"Multiplayer Spawns", SetupFlag::YesNo, SetupGroup::Conf, SkillX, ConfigId::SkillCoopSpawns},
	SetupEmptyLine,
	{"Damage to Player", SetupFlag::Choice, SetupGroup::Conf, SkillX, ConfigId::SkillDamageFactor, InputId::Null, skill_damage_multiplier},
	{"Ammo Pickups %", SetupFlag::Choice, SetupGroup::Conf, SkillX, ConfigId::SkillAmmoFactor, InputId::Null, skill_ammo_multiplier},
	{"Auto Use Health", SetupFlag::YesNo, SetupGroup::Conf, SkillX, ConfigId::SkillAutoUseHealth},
	SetupEmptyLine,
	{"Respawn Monsters", SetupFlag::YesNo, SetupGroup::Conf, SkillX, ConfigId::SkillRespawnMonsters},
	{"Fast Monsters", SetupFlag::YesNo, SetupGroup::Conf, SkillX, ConfigId::SkillFastMonsters},
	{"Aggressive Monsters", SetupFlag::YesNo, SetupGroup::Conf, SkillX, ConfigId::SkillAggressiveMonsters},
	{"No Monsters", SetupFlag::YesNo, SetupGroup::Conf, SkillX, ConfigId::SkillNoMonsters},
	SetupEmptyLine,
	{"Pistol Start", SetupFlag::YesNo, SetupGroup::Conf, SkillX, ConfigId::PistolStart},
	SetupEmptyLine,
	SetupFunction("Start New Game", SkillX2, CSNewGame),
	SetupFunction("Restart Map -- Pistol Start", SkillX2, CSPistolStart),
	SetupFunction("Restart Map -- Current Loadout", SkillX2, CSCurrentLoadout),

	SetupNextPage(skill_options_start),
	SetupFinalEntry
};

setup_menu_t skill_options_start[] = {
	{"Respawn Time", SetupFlag::Number, SetupGroup::Conf, SkillX, ConfigId::SkillRespawnTime},
	{"Slow Spawn-Cube Spitter", SetupFlag::YesNo, SetupGroup::Conf, SkillX, ConfigId::SkillEasyBrain},
	{"Disable Pain States", SetupFlag::YesNo, SetupGroup::Conf, SkillX, ConfigId::SkillNoPain},
	SetupEmptyLine,
	{"Armor Pickups %", SetupFlag::Choice, SetupGroup::Conf, SkillX, ConfigId::SkillArmorFactor, InputId::Null, skill_multiplier},
	{"Health Pickups %", SetupFlag::Choice, SetupGroup::Conf, SkillX, ConfigId::SkillHealthFactor, InputId::Null, skill_multiplier},
	{"Monster Health", SetupFlag::Choice, SetupGroup::Conf, SkillX, ConfigId::SkillMonsterHealthFactor, InputId::Null, skill_multiplier},
	{"Friend Health", SetupFlag::Choice, SetupGroup::Conf, SkillX, ConfigId::SkillFriendHealthFactor, InputId::Null, skill_multiplier},

	SetupPrevPage(skill_options_builder),
	SetupFinalEntry
};

static void M_SkillBuilder(int choice)
{
	M_EnterSetup(&SkillBuilderDef, &set_skill_builder_active, skill_options[0],
		skill_pages, arrlen(skill_pages), skill_options);
}

static void M_DrawSkillBuilder()
{
	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Full));

	M_DrawBackground(g_menu_flat, 0);

	M_DrawTitle(2, "CUSTOM SKILL BUILDER", cr_title); // M_CSTSKL
	M_DrawInstructions();
	M_DrawSetupTabs(TabsY);
	M_DrawScreenItems(current_setup_menu, DefaultListY);
}

/////////////////////////////
//
// The level table.
//

static const char* level_table_pages[] =
{
	"Stats",
	"Time",
	"Summary",
	nullptr
};

static constexpr int32_t LevelTablePages = 3;

static setup_menu_t* level_table_page[LevelTablePages];
static setup_menu_t next_page_template = SetupNextPage(nullptr);
static setup_menu_t prev_page_template = SetupPrevPage(nullptr);
static setup_menu_t final_entry_template = SetupFinalEntry;
static setup_menu_t new_column_template = SetupNewColumn;
static setup_menu_t empty_line_template = SetupEmptyLine;

static void M_FreeMText(const char* m_text)
{
	union
	{
		const char* c;
		char* s;
	} str;

	str.c = m_text;
	Z_Free(str.s);
}

typedef struct
{
	int completed_count;
	int timed_count;
	int max_timed_count;
	int nm_timed_count;
	int best_skill;
	int best_kills;
	int best_items;
	int best_secrets;
	int max_kills;
	int max_items;
	int max_secrets;
	int best_time;
	int best_max_time;
	int best_nm_time;
} wad_stats_summary_t;

static wad_stats_summary_t wad_stats_summary;

static void M_CalculateWadStatsSummary()
{
	int i;
	map_stats_t* map;

	memset(&wad_stats_summary, 0, sizeof(wad_stats_summary));

	wad_stats_summary.best_skill = 6;

	for(i = 0; i < wad_stats.map_count; ++i)
	{
		map = &wad_stats.maps[i];
		if(map->episode == -1 || !map->best_skill)
			continue;

		if(map->best_skill < wad_stats_summary.best_skill)
			wad_stats_summary.best_skill = map->best_skill;

		++wad_stats_summary.completed_count;
		wad_stats_summary.best_kills += map->best_kills;
		wad_stats_summary.best_items += map->best_items;
		wad_stats_summary.best_secrets += map->best_secrets;
		wad_stats_summary.max_kills += map->max_kills;
		wad_stats_summary.max_items += map->max_items;
		wad_stats_summary.max_secrets += map->max_secrets;

		if(map->best_time >= 0)
		{
			++wad_stats_summary.timed_count;
			wad_stats_summary.best_time += map->best_time;
		}

		if(map->best_max_time >= 0)
		{
			++wad_stats_summary.max_timed_count;
			wad_stats_summary.best_max_time += map->best_max_time;
		}

		if(map->best_nm_time >= 0)
		{
			++wad_stats_summary.nm_timed_count;
			wad_stats_summary.best_nm_time += map->best_nm_time;
		}
	}
}

static int level_table_cursor_position[LevelTablePages];

static void M_ResetLevelTable()
{
	int i, page;
	const int page_count[LevelTablePages] = {
		wad_stats.map_count * 5 + 16,
		wad_stats.map_count * 4 + 16,
		38,
	};

	for(page = 0; page < LevelTablePages; ++page)
	{
		if(!level_table_page[page])
			level_table_page[page] = static_cast<setup_menu_t*>(Z_Calloc(page_count[page], sizeof(*level_table_page[page])));
		else
		{
			for(i = 0; (level_table_page[page][i].m_flags & SetupFlag::End) == SetupFlag{}; ++i)
			{
				if(level_table_page[page][i].m_text &&
					(level_table_page[page][i].m_flags & (SetupFlag::Next | SetupFlag::Prev)) == SetupFlag{})
					M_FreeMText(level_table_page[page][i].m_text);
			}

			level_table_cursor_position[page] = level_table_page[page][i].m_x;

			memset(level_table_page[page], 0, page_count[page] * sizeof(*level_table_page[page]));
		}
	}
}

static void M_PrintTime(dsda_string_t* m_text, int tics)
{
	dsda_StringPrintF(m_text, "%d:%05.2f",
		tics / TicRate / 60,
		(float)(tics % (60 * TicRate)) / TicRate);
}

static int wad_stats_summary_page;

static void M_BuildLevelTable()
{
	int32_t page = 0;
	int32_t base_i = 0;
	int32_t column_x = 0;
	dsda_string_t m_text;

	M_ResetLevelTable();

	// Fills one column with a row per map: fillRow(map, entry) for every map of a known episode.
	// The rows of maps without an episode are left as they are, but still take their place.
	auto forEachMapRow = [&](auto&& fillRow)
	{
		int32_t i;
		for(i = 0; i < wad_stats.map_count; ++i)
		{
			map_stats_t* const map = &wad_stats.maps[i];
			if(map->episode == -1)
				continue;
			fillRow(map, &level_table_page[page][base_i + i]);
		}
		base_i += i;
	};

	auto insertEmptyLine = [&]()
	{
		level_table_page[page][base_i] = empty_line_template;
		++base_i;
	};

	// Starts a new column with a heading at x.
	auto insertColumn = [&](const char* const heading, const int32_t x)
	{
		level_table_page[page][base_i] = new_column_template;
		++base_i;
		level_table_page[page][base_i] = empty_line_template;
		level_table_page[page][base_i].m_flags |= SetupFlag::Title;
		level_table_page[page][base_i].m_text = Z_Strdup(heading);
		level_table_page[page][base_i].m_x = x;
		++base_i;
	};

	auto insertFinalEntry = [&]()
	{
		level_table_page[page][base_i] = final_entry_template;
		level_table_page[page][base_i].m_x = level_table_cursor_position[page];
	};

	auto insertNextPage = [&]()
	{
		level_table_page[page][base_i] = next_page_template;
		level_table_page[page][base_i].menu = level_table_page[page + 1];
		++base_i;
	};

	auto insertPrevPage = [&]()
	{
		level_table_page[page][base_i] = prev_page_template;
		level_table_page[page][base_i].menu = level_table_page[page - 1];
		++base_i;
	};

	auto startPage = [&](const int32_t pageNumber)
	{
		page = pageNumber;
		base_i = 0;
		column_x = 16;
		insertEmptyLine();
	};

	startPage(0);

	forEachMapRow([&](map_stats_t* const map, setup_menu_t* const entry)
	{
		dsda_StringPrintF(&m_text, "%s", map->lump);
		entry->m_text = m_text.string;
		entry->m_flags = SetupFlag::Title | SetupFlag::LeftJustify;
		entry->m_x = column_x;
	});

	column_x += 112;
	insertColumn("SKILL", column_x);

	forEachMapRow([&](map_stats_t* const map, setup_menu_t* const entry)
	{
		entry->m_flags = SetupFlag::Label | SetupFlag::Skip;
		entry->m_x = column_x;

		if(map->best_skill)
		{
			dsda_StringPrintF(&m_text, "%d", map->best_skill);
			entry->m_text = m_text.string;
			if(map->best_skill == num_og_skills)
				entry->m_flags |= SetupFlag::SelectedColor;
		}
		else
		{
			entry->m_text = Z_Strdup("-");
		}
	});

	column_x += 64;
	insertColumn("K", column_x);

	forEachMapRow([&](map_stats_t* const map, setup_menu_t* const entry)
	{
		entry->m_flags = SetupFlag::Label | SetupFlag::Skip;
		entry->m_x = column_x;

		if(map->best_skill)
		{
			dsda_StringPrintF(&m_text, "%d/%d", map->best_kills, map->max_kills);
			entry->m_text = m_text.string;
			if(map->best_kills >= map->max_kills)
				entry->m_flags |= SetupFlag::SelectedColor;
		}
		else
		{
			entry->m_text = Z_Strdup("-");
		}
	});

	column_x += 48;
	insertColumn("I", column_x);

	forEachMapRow([&](map_stats_t* const map, setup_menu_t* const entry)
	{
		entry->m_flags = SetupFlag::Label | SetupFlag::Skip;
		entry->m_x = column_x;

		if(map->best_skill)
		{
			dsda_StringPrintF(&m_text, "%d/%d", map->best_items, map->max_items);
			entry->m_text = m_text.string;
			if(map->best_items >= map->max_items)
				entry->m_flags |= SetupFlag::SelectedColor;
		}
		else
		{
			entry->m_text = Z_Strdup("-");
		}
	});

	column_x += 48;
	insertColumn("S", column_x);

	forEachMapRow([&](map_stats_t* const map, setup_menu_t* const entry)
	{
		entry->m_flags = SetupFlag::Label | SetupFlag::Skip;
		entry->m_x = column_x;

		if(map->best_skill)
		{
			dsda_StringPrintF(&m_text, "%d/%d", map->best_secrets, map->max_secrets);
			entry->m_text = m_text.string;
			if(map->best_secrets >= map->max_secrets)
				entry->m_flags |= SetupFlag::SelectedColor;
		}
		else
		{
			entry->m_text = Z_Strdup("-");
		}
	});

	insertNextPage();
	insertFinalEntry();

	// -------- //

	startPage(1);

	forEachMapRow([&](map_stats_t* const map, setup_menu_t* const entry)
	{
		dsda_StringPrintF(&m_text, "%s", map->lump);
		entry->m_text = m_text.string;
		entry->m_flags = SetupFlag::Title | SetupFlag::LeftJustify;
		entry->m_x = column_x;
	});

	column_x += 120;
	insertColumn("TIME", column_x);

	forEachMapRow([&](map_stats_t* const map, setup_menu_t* const entry)
	{
		entry->m_flags = SetupFlag::Label | SetupFlag::Skip;
		entry->m_x = column_x;

		if(map->best_time >= 0)
		{
			M_PrintTime(&m_text, map->best_time);
			entry->m_text = m_text.string;
			entry->m_flags |= SetupFlag::SelectedColor;
		}
		else
		{
			entry->m_text = Z_Strdup("- : --");
		}
	});

	column_x += 80;
	insertColumn("MAX TIME", column_x);

	forEachMapRow([&](map_stats_t* const map, setup_menu_t* const entry)
	{
		entry->m_flags = SetupFlag::Label | SetupFlag::Skip;
		entry->m_x = column_x;

		if(map->best_max_time >= 0)
		{
			M_PrintTime(&m_text, map->best_max_time);
			entry->m_text = m_text.string;
			entry->m_flags |= SetupFlag::SelectedColor;
		}
		else
		{
			entry->m_text = Z_Strdup("- : --");
		}
	});

	column_x += 80;
	insertColumn("NM TIME", column_x);

	forEachMapRow([&](map_stats_t* const map, setup_menu_t* const entry)
	{
		entry->m_flags = SetupFlag::Label | SetupFlag::Skip;
		entry->m_x = column_x;

		if(map->best_nm_time >= 0)
		{
			M_PrintTime(&m_text, map->best_nm_time);
			entry->m_text = m_text.string;
			entry->m_flags |= SetupFlag::SelectedColor;
		}
		else
		{
			entry->m_text = Z_Strdup("- : --");
		}
	});

	insertPrevPage();
	insertNextPage();
	insertFinalEntry();

	// -------- //

	M_CalculateWadStatsSummary();

	++page;
	base_i = 2;
	wad_stats_summary_page = page;

	dsda_StringPrintF(&m_text, "Maps");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Title | SetupFlag::Skip;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	dsda_StringPrintF(&m_text, "Skill");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Title | SetupFlag::Skip;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	insertEmptyLine();

	dsda_StringPrintF(&m_text, "Kill Completion");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Title | SetupFlag::Skip;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	insertEmptyLine();

	dsda_StringPrintF(&m_text, "Item Completion");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Title | SetupFlag::Skip;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	insertEmptyLine();

	dsda_StringPrintF(&m_text, "Secret Completion");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Title | SetupFlag::Skip;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	insertEmptyLine();

	dsda_StringPrintF(&m_text, "Time");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Title | SetupFlag::Skip;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	insertEmptyLine();

	dsda_StringPrintF(&m_text, "Max Time");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Title | SetupFlag::Skip;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	insertEmptyLine();

	dsda_StringPrintF(&m_text, "Nightmare Time");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Title | SetupFlag::Skip;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	level_table_page[page][base_i] = new_column_template;
	++base_i;

	insertEmptyLine();
	insertEmptyLine();

	dsda_StringPrintF(&m_text, "%d / %d",
		wad_stats_summary.completed_count, wad_stats.map_count);
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Label | SetupFlag::Skip | SetupFlag::LeftJustify;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	if(wad_stats_summary.completed_count)
		dsda_StringPrintF(&m_text, "%d", wad_stats_summary.best_skill);
	else
		dsda_StringPrintF(&m_text, "-");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Label | SetupFlag::Skip | SetupFlag::LeftJustify;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	insertEmptyLine();

	dsda_StringPrintF(&m_text, "%d / ", wad_stats_summary.best_kills);
	if(wad_stats_summary.completed_count)
		dsda_StringCatF(&m_text, "%d", wad_stats_summary.max_kills);
	else
		dsda_StringCat(&m_text, "-");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Label | SetupFlag::Skip | SetupFlag::LeftJustify;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	insertEmptyLine();

	dsda_StringPrintF(&m_text, "%d / ", wad_stats_summary.best_items);
	if(wad_stats_summary.completed_count)
		dsda_StringCatF(&m_text, "%d", wad_stats_summary.max_items);
	else
		dsda_StringCat(&m_text, "-");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Label | SetupFlag::Skip | SetupFlag::LeftJustify;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	insertEmptyLine();

	dsda_StringPrintF(&m_text, "%d / ", wad_stats_summary.best_secrets);
	if(wad_stats_summary.completed_count)
		dsda_StringCatF(&m_text, "%d", wad_stats_summary.max_secrets);
	else
		dsda_StringCat(&m_text, "-");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Label | SetupFlag::Skip | SetupFlag::LeftJustify;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	insertEmptyLine();

	if(wad_stats_summary.timed_count)
		M_PrintTime(&m_text, wad_stats_summary.best_time);
	else
		dsda_StringPrintF(&m_text, "- : --");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Label | SetupFlag::Skip | SetupFlag::LeftJustify;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	insertEmptyLine();

	if(wad_stats_summary.max_timed_count)
		M_PrintTime(&m_text, wad_stats_summary.best_max_time);
	else
		dsda_StringPrintF(&m_text, "- : --");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Label | SetupFlag::Skip | SetupFlag::LeftJustify;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	insertEmptyLine();

	if(wad_stats_summary.nm_timed_count)
		M_PrintTime(&m_text, wad_stats_summary.best_nm_time);
	else
		dsda_StringPrintF(&m_text, "- : --");
	level_table_page[page][base_i].m_text = m_text.string;
	level_table_page[page][base_i].m_flags = SetupFlag::Label | SetupFlag::Skip | SetupFlag::LeftJustify;
	level_table_page[page][base_i].m_x = 162;
	++base_i;

	level_table_page[page][base_i] = new_column_template;
	++base_i;

	insertPrevPage();
	insertFinalEntry();
}

static void M_LevelTable(int choice)
{
	M_BuildLevelTable();
	M_EnterSetup(&LevelTableDef, &level_table_active, level_table_page[0],
		level_table_pages, arrlen(level_table_pages), level_table_page);
}

static void M_DrawLevelTable()
{
	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Full));

	M_DrawBackground(g_menu_flat, 0);

	M_DrawTitle(2, "LEVEL TABLE", cr_title); // M_LVLTBL
	if(current_setup_menu != level_table_page[wad_stats_summary_page])
		M_DrawInstructionString(cr_info_edit, "Press ENTER key to warp");

	M_DrawSetupTabs(TabsY);
	M_DrawScreenItems(current_setup_menu, DefaultListY);
}

/////////////////////////////
//
// General routines used by the Setup screens.
//

static dboolean shiftdown = false; // phares 4/10/98: SHIFT key down or not

// phares 4/17/98:
// M_SelectDone() gets called when you have finished entering your
// Setup Menu item change.

static void M_SelectDone(setup_menu_t* ptr)
{
	ptr->m_flags -= SetupFlag::Select;
	ptr->m_flags |= SetupFlag::Highlight;
	S_StartOptionalSound(g_sfx_mnusel, g_sfx_itemup, false);
	setup_select = false;
	colorbox_active = false;
}

//
// End of Setup Screens.
//
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
//
// Start of Extended HELP screens               // phares 3/30/98
//
// The wad designer can define a set of extended HELP screens for their own
// information display. These screens should be 320x200 graphic lumps
// defined in a separate wad. They should be named "HELP01" through "HELP99".
// "HELP01" is shown after the regular BOOM Dynamic HELP screen, and ENTER
// and BACKSPACE keys move the player through the HELP set.
//
// Rather than define a set of menu definitions for each of the possible
// HELP screens, one definition is used, and is altered on the fly
// depending on what HELPnn lumps the game finds.

// phares 3/30/98:
// Extended Help Screen variables

static int extended_help_count; // number of user-defined help screens found
static int extended_help_index; // index of current extended help screen

static menuitem_t ExtHelpMenu[] =
{
	{MenuItemType::Action, "", M_ExtHelpNextScreen, KeyCode::None}
};

menu_t ExtHelpDef =
{
	1,             // # of menu items
	&ReadDef1,     // previous menu
	ExtHelpMenu,   // menuitem_t ->
	M_DrawExtHelp, // drawing routine ->
	330, 181,      // x,y
	0              // lastOn
};

// M_ExtHelpNextScreen establishes the number of the next HELP screen in
// the series.

static void M_ExtHelpNextScreen(int choice)
{
	choice = 0;
	if(++extended_help_index > extended_help_count)
	{
		// when finished with extended help screens, return to Main Menu

		extended_help_index = 1;
		M_SetupNextMenu(&MainDef);
	}
}

// phares 3/30/98:
// Routine to look for HELPnn screens and create a menu
// definition structure that defines extended help screens.

static void M_InitExtendedHelp()

{
	int index;
	char namebfr[] = {"HELPnn"};

	extended_help_count = 0;
	for(index = 1; index < 100; index++)
	{
		namebfr[4] = index / 10 + '0';
		namebfr[5] = index % 10 + '0';
		if(!W_LumpNameExists(namebfr))
		{
			if(extended_help_count)
			{
				/* The Extended Help menu is accessed using the
				* Help hotkey (F1) or the "Read This!" menu item.
				*
				* If Extended Help screens are present, use the
				* Extended Help routine when either the F1 Help Menu
				* or the "Read This!" menu items are accessed.
				*
				* See also: https://www.doomworld.com/forum/topic/111465-boom-extended-help-screens-an-undocumented-feature/
				*/
				HelpMenu[0].routine = M_ExtHelp;
				if(raven)
				{
					ExtHelpDef.prevMenu = &InfoDef4; /* previous menu */
					InfoMenu4[0].routine = M_ExtHelp;
				}
				else if(gamemode == GameMode::Shareware || pwad_help2_check)
				{
					ExtHelpDef.prevMenu = &ReadDef2; /* previous menu */
					ReadMenu2[0].routine = M_ExtHelp;
				}
				else
				{
					ExtHelpDef.prevMenu = &ReadDef1; /* previous menu */
					ReadMenu1[0].routine = M_ExtHelp;
				}
			}
			return;
		}
		extended_help_count++;
	}
}

// Initialization for the extended HELP screens.

static void M_ExtHelp(int choice)
{
	choice = 0;
	extended_help_index = 1; // Start with first extended help screen
	M_SetupNextMenu(&ExtHelpDef);
}

// Initialize the drawing part of the extended HELP screens.

static void M_DrawExtHelp()
{
	char namebfr[10] = {"HELPnn"}; // CPhipps - make it local & writable

	inhelpscreens = true; // killough 5/1/98
	namebfr[4] = extended_help_index / 10 + '0';
	namebfr[5] = extended_help_index % 10 + '0';
	// CPhipps - patch drawing updated
	V_ClearBorder(); // Redraw background for every ext HELP screen. Fixes widescreen overdraw.
	V_DrawNamePatchFS(0, 0, 0, namebfr, ColorRange::Default, PatchTranslation::Stretch);
}

//
// End of Extended HELP screens               // phares 3/30/98
//
////////////////////////////////////////////////////////////////////////////

static int M_GetKeyString(const KeyCode key, int offset)
{
	const char* s;

	if(IsPrintable(key) && key != KeyCode::Space)
	{
		char c = ToChar(key);

		// The '=', ',', and '.' keys originally meant the shifted
		// versions of those keys, but w/o having to shift them in
		// the game. Any actions that are mapped to these keys will
		// still mean their shifted versions. Could be changed later
		// if someone can come up with a better way to deal with them.

		if(c == '=') // probably means the '+' key?
			c = '+';
		else if(c == ',') // probably means the '<' key?
			c = '<';
		else if(c == '.') // probably means the '>' key?
			c = '>';
		menu_buffer[offset++] = c; // Just insert the ascii key
		menu_buffer[offset] = 0;
	}
	else
	{
		// Retrieve 4-letter (max) string representing the key
		const int32_t code = std::to_underlying(key);

		// cph - Keypad keys, general code reorganisation to
		//  make this smaller and neater.
		if((0x100 <= code) && (code < 0x200))
		{
			if(key == KeyCode::KeypadEnter)
			{
				s = "PADE";
				strcpy(&menu_buffer[offset], s);
				offset += 4;
			}
			else
			{
				strcpy(&menu_buffer[offset], "PAD");
				offset += 4;
				menu_buffer[offset - 1] = code & 0xff;
				menu_buffer[offset] = 0;
			}
		}
		else if((KeyCode::F1 <= key) && (key < KeyCode::F10))
		{
			menu_buffer[offset++] = 'F';
			menu_buffer[offset++] = '1' + (code - std::to_underlying(KeyCode::F1));
			menu_buffer[offset] = 0;
		}
		else
		{
			switch(key)
			{
				case KeyCode::Tab: s = "TAB";
					break;
				case KeyCode::Enter: s = "ENTR";
					break;
				case KeyCode::Escape: s = "ESC";
					break;
				case KeyCode::Space: s = "SPAC";
					break;
				case KeyCode::Backspace: s = "BACK";
					break;
				case KeyCode::Ctrl: s = "CTRL";
					break;
				case KeyCode::LeftArrow: s = "LARR";
					break;
				case KeyCode::UpArrow: s = "UARR";
					break;
				case KeyCode::RightArrow: s = "RARR";
					break;
				case KeyCode::DownArrow: s = "DARR";
					break;
				case KeyCode::Shift: s = "SHFT";
					break;
				case KeyCode::Alt: s = "ALT";
					break;
				case KeyCode::CapsLock: s = "CAPS";
					break;
				case KeyCode::ScrollLock: s = "SCRL";
					break;
				case KeyCode::Home: s = "HOME";
					break;
				case KeyCode::PageUp: s = "PGUP";
					break;
				case KeyCode::End: s = "END";
					break;
				case KeyCode::PageDown: s = "PGDN";
					break;
				case KeyCode::Insert: s = "INST";
					break;
				case KeyCode::Delete: s = "DEL";
					break;
				case KeyCode::F10: s = "F10";
					break;
				case KeyCode::F11: s = "F11";
					break;
				case KeyCode::F12: s = "F12";
					break;
				case KeyCode::Pause: s = "PAUS";
					break;
				case KeyCode::MouseWheelDown: s = "MWDN";
					break;
				case KeyCode::MouseWheelUp: s = "MWUP";
					break;
				case KeyCode::MouseWheelLeft: s = "MWLT";
					break;
				case KeyCode::MouseWheelRight: s = "MWRT";
					break;
				case KeyCode::PrintScreen: s = "PRSC";
					break;
				case KeyCode::None: s = "NONE";
					break;
				default: s = "JUNK";
					break;
			}

			if(s)
			{
				// cph - Slight code change
				strcpy(&menu_buffer[offset], s); // string to display
				offset += strlen(s);
			}
		}
	}
	return offset;
}

/* cph 2006/08/06
 * M_DrawString() is the old M_DrawMenuString, except that it is not tied to
 * menu_buffer - no reason to force all the callers to write into one array! */

static void M_DrawString(int cx, int cy, ColorRange color, const char* ch)
{
	int w;
	int c;

	while(*ch)
	{
		c = *ch++; // get next char
		c = toupper(c) - HU_FONTSTART;
		if(c < 0 || c > HU_FONTSIZE)
		{
			cx += menu_font->space_width;
			continue;
		}
		w = menu_font->font[c].width;
		if(cx + w > 320)
			break;

		// V_DrawpatchTranslated() will draw the string in the
		// desired color, colrngs[color]

		// CPhipps - patch drawing updated
		V_DrawNumPatch(cx, cy, 0, menu_font->font[c].lumpnum, color, PatchTranslation::Stretch | PatchTranslation::Trans);
		// The screen is cramped, so trim one unit from each
		// character so they butt up against each other.
		cx += w + g_menu_font_spacing;
	}
}

// M_DrawMenuString() draws the string in menu_buffer[]

static void M_DrawMenuString(int cx, int cy, ColorRange color)
{
	M_DrawString(cx, cy, color, menu_buffer);
}

// M_GetPixelWidth() returns the number of pixels in the width of
// the string, NOT the number of chars in the string.

static int M_GetPixelWidth(const char* ch)
{
	int len = 0;
	int c;

	while(*ch)
	{
		c = *ch++; // pick up next char
		c = toupper(c) - HU_FONTSTART;
		if(c < 0 || c > HU_FONTSIZE)
		{
			len += menu_font->space_width;
			continue;
		}
		len += menu_font->font[c].width;
		len += g_menu_font_spacing;
	}
	len -= g_menu_font_spacing; // replace what you took away on the last char only
	return len;
}

static void M_DrawStringCentered(int cx, int cy, ColorRange color, const char* ch)
{
	M_DrawString(cx - M_GetPixelWidth(ch) / 2, cy, color, ch);
}

//
// M_DrawHelp
//
// This displays the help screen

static void M_DrawHelp()
{
	const char* helplump = (gamemode == GameMode::Commercial) ? "HELP" : "HELP1";

	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Full));

	V_ClearBorder();
	V_DrawNamePatchFS(0, 0, 0, helplump, ColorRange::Default, PatchTranslation::Stretch);
}

//
// M_DrawAd
//
// This displays the help2 screen

static void M_DrawAd()
{
	const char* help2 = "HELP2";

	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Full));

	V_ClearBorder();
	if(pwad_help2_check || gamemode == GameMode::Shareware)
		V_DrawNamePatchFS(0, 0, 0, help2, ColorRange::Default, PatchTranslation::Stretch);
	else
		M_DrawCredits();
}

static constexpr int32_t CreditsX = 20;
static constexpr int32_t Credits2X = 50;

static setup_menu_t cred_settings[] = {
	{"Programmers",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, CreditsX},
	{"Florian 'Proff' Schulze",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, Credits2X},
	{"Colin Phipps",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, Credits2X},
	{"Neil Stevens",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, Credits2X},
	{"Andrey Budko",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, Credits2X},
	SetupEmptyLine,
	{"Additional Credit To",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, CreditsX},
	{"id Software for DOOM",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, Credits2X},
	{"TeamTNT for BOOM",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, Credits2X},
	{"Lee Killough for MBF",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, Credits2X},
	{"The DOSDoom-Team for DOSDOOM",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, Credits2X},
	{"Marisa Heit for ZDOOM",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, Credits2X},
	{"Michael 'Kodak' Ryssen for DOOMGL",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, Credits2X},
	{"Jess Haas for lSDLDoom",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, Credits2X},
	{"all others who helped (see AUTHORS file)",SetupFlag::Skip | SetupFlag::Credit | SetupFlag::LeftJustify, SetupGroup::Null, Credits2X},

	SetupFinalEntry
};

void M_DrawCredits() // killough 10/98: credit screen
{
	inhelpscreens = true;

	V_ClearBorder();
	V_DrawNamePatchFS(0, 0, 0, "CREDIT", ColorRange::Default, PatchTranslation::Stretch);
}

void M_DrawCreditsDynamic() // Dynamic Credits
{
	inhelpscreens = true;

	// Use V_DrawBackground here deliberately to force drawing a background
	V_DrawBackground(gamemode == GameMode::Shareware ? "CEIL5_1" : "MFLR8_4", 0);
	M_DrawTitle(9, PROJECT_NAME " v" PROJECT_VERSION, cr_title); // PRBOOM
	M_DrawScreenItems(cred_settings, 32);
}

static int M_IndexInChoices(const char* str, const char** choices)
{
	int i = 0;

	while(*choices != nullptr)
	{
		if(!strcmp(str, *choices))
			return i;
		i++;
		choices++;
	}
	return 0;
}

// [FG] support more joystick and mouse buttons

static inline int GetButtons(const unsigned int max, int data)
{
	int i;

	for(i = 0; i < max; ++i)
	{
		if(data & (1 << i))
		{
			return i;
		}
	}

	return -1;
}

// How an input toggles its setting (toggle_input_t::flags).
enum struct ToggleFlag : uint8_t
{
	None = 0,
	AllowedInStrictMode = Bit<uint8_t>(0u), // the input works in strict mode too
	Persist = Bit<uint8_t>(1u),             // the new value is saved to the config
	InvertMessage = Bit<uint8_t>(2u),       // the setting means "off" when set (mute SFX, mute music)
	PlaySound = Bit<uint8_t>(3u),           // play the movement toggle sound, if enabled
};
ENUM_FLAGS_FUNC(ToggleFlag)

struct toggle_input_t
{
	InputId input;
	ConfigId config_id;
	const char* message;
	ToggleFlag flags;
};

static constexpr auto toggle_inputs = std::to_array<toggle_input_t>({
	{InputId::StrictMode, ConfigId::StrictMode, "Strict Mode", ToggleFlag::AllowedInStrictMode},
	{InputId::Novert, ConfigId::Vertmouse, "Vertical Mouse Movement", ToggleFlag::AllowedInStrictMode | ToggleFlag::PlaySound},
	{InputId::Mlook, ConfigId::Freelook, "Free Look", ToggleFlag::AllowedInStrictMode | ToggleFlag::Persist | ToggleFlag::PlaySound},
	{InputId::Autorun, ConfigId::Autorun, "Auto Run", ToggleFlag::AllowedInStrictMode | ToggleFlag::Persist | ToggleFlag::PlaySound},
	{InputId::Messages, ConfigId::ShowMessages, "Messages", ToggleFlag::AllowedInStrictMode | ToggleFlag::Persist},
	{InputId::CommandDisplay, ConfigId::CommandDisplay, "Command Display", ToggleFlag::Persist},
	{InputId::CoordinateDisplay, ConfigId::CoordinateDisplay, "Coordinate Display", ToggleFlag::Persist},
	{InputId::Fps, ConfigId::ShowFps, "FPS", ToggleFlag::AllowedInStrictMode | ToggleFlag::Persist},
	{InputId::Exhud, ConfigId::Exhud, "Extended HUD", ToggleFlag::AllowedInStrictMode | ToggleFlag::Persist},
	{InputId::MuteSfx, ConfigId::MuteSfx, "SFX", ToggleFlag::AllowedInStrictMode | ToggleFlag::Persist | ToggleFlag::InvertMessage},
	{InputId::MuteMusic, ConfigId::MuteMusic, "Music", ToggleFlag::AllowedInStrictMode | ToggleFlag::Persist | ToggleFlag::InvertMessage},
	{InputId::CheatCodes, ConfigId::CheatCodes, "Cheat Codes", ToggleFlag::Persist},
});

static void M_HandleToggles()
{
	for(const toggle_input_t& toggle : toggle_inputs)
	{
		if(
			dsda_InputActivated(toggle.input) &&
			((toggle.flags & ToggleFlag::AllowedInStrictMode) != ToggleFlag{} || !dsda_StrictMode())
		)
		{
			const int value = dsda_ToggleConfig(toggle.config_id, (toggle.flags & ToggleFlag::Persist) != ToggleFlag{});
			const bool inverted = (toggle.flags & ToggleFlag::InvertMessage) != ToggleFlag{};
			// Whether what the message names is on now ("Messages on", "SFX off" when muted).
			const bool on = (value != 0) != inverted;
			Message::Add("{} {}", toggle.message, on ? "on" : "off");

			if((toggle.flags & ToggleFlag::PlaySound) != ToggleFlag{} && dsda_IntConfig(ConfigId::MovementToggleSfx))
			{
				if(on)
				{
					S_StartOptionalSound(g_sfx_console, SfxId::NoFallback, true);
				}
				else
				{
					S_StartOptionalSound(g_sfx_mnuerr, g_sfx_oof, true);
				}
			}
		}
	}
}

dboolean M_ConsoleOpen()
{
	return menuactive != MenuActive::Inactive && currentMenu == &dsda_ConsoleDef;
}

void M_LeaveSetupMenu()
{
	M_SetSetupMenuItemOn(set_menu_itemon);
	menu_mouse_setup_scroll = KeyboardNavigation;
	setup_active = false;
	M_ClearSetupMenuState();
	colorbox_active = false;
}

/////////////////////////////////////////////////////////////////////////////
//
// M_Responder
//
// Examines incoming keystrokes and button pushes and determines some
// action based on the state of the system.
//

static dboolean M_KeyBndResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	// changing an entry
	if(setup_select)
	{
		int i;
		setup_menu_t* ptr1 = current_setup_menu + set_menu_itemon;
		setup_menu_t* ptr2 = nullptr;

		const InputId s_input = (ptr1->m_flags & SetupFlag::Input) != SetupFlag{} ? ptr1->input : InputId::Null;

		if(ev->type == EventType::Joystick)
		{
			SetupGroup group;
			dboolean search = true;

			if(s_input == InputId::Null)
				return true; // not a legal action here (yet)

			// see if the button is already bound elsewhere. if so, you
			// have to swap bindings so the action where it's currently
			// bound doesn't go dead. Since there is more than one
			// keybinding screen, you have to search all of them for
			// any duplicates. You're only interested in the items
			// that belong to the same group as the one you're changing.

			group = ptr1->m_group;
			const int button = GetButtons(MaxJoyButtons, ev->data1.i);
			if(button == -1)
				return true;

			for(i = 0; keys_settings[i] && search; i++)
				for(ptr2 = keys_settings[i]; (ptr2->m_flags & SetupFlag::End) == SetupFlag{}; ptr2++)
					if(ptr2->m_group == group && ptr1 != ptr2)
					{
						if((ptr2->m_flags & SetupFlag::Input) != SetupFlag{})
							if(dsda_InputMatchJoyB(ptr2->input, button))
							{
								dsda_InputRemoveJoyB(ptr2->input, button);
								search = false;
								break;
							}
					}

			dsda_InputAddJoyB(s_input, button);
		}
		else if(ev->type == EventType::Mouse)
		{
			int i;
			SetupGroup group;
			dboolean search = true;

			if(s_input == InputId::Null)
				return true; // not a legal action here (yet)

			// see if the button is already bound elsewhere. if so, you
			// have to swap bindings so the action where it's currently
			// bound doesn't go dead. Since there is more than one
			// keybinding screen, you have to search all of them for
			// any duplicates. You're only interested in the items
			// that belong to the same group as the one you're changing.

			group = ptr1->m_group;
			const int button = GetButtons(MaxMouseButtons, ev->data1.i);
			if(button == -1)
				return true;

			for(i = 0; keys_settings[i] && search; i++)
				for(ptr2 = keys_settings[i]; (ptr2->m_flags & SetupFlag::End) == SetupFlag{}; ptr2++)
					if(ptr2->m_group == group && ptr1 != ptr2)
					{
						if((ptr2->m_flags & SetupFlag::Input) != SetupFlag{})
							if(dsda_InputMatchMouseB(ptr2->input, button))
							{
								dsda_InputRemoveMouseB(ptr2->input, button);
								search = false;
								break;
							}
					}

			dsda_InputAddMouseB(s_input, button);
		}
		else // keyboard key
		{
			int i;
			SetupGroup group;
			dboolean search = true;

			// see if 'ch' is already bound elsewhere. if so, you have
			// to swap bindings so the action where it's currently
			// bound doesn't go dead. Since there is more than one
			// keybinding screen, you have to search all of them for
			// any duplicates. You're only interested in the items
			// that belong to the same group as the one you're changing.

			// if you find that you're trying to swap with an action
			// that has SetupFlag::Keep set, you can't bind ch; it's already
			// bound to that SetupFlag::Keep action, and that action has to
			// keep that key.

			group = ptr1->m_group;
			for(i = 0; keys_settings[i] && search; i++)
				for(ptr2 = keys_settings[i]; (ptr2->m_flags & SetupFlag::End) == SetupFlag{}; ptr2++)
					if(ptr2->m_group == group && ptr1 != ptr2)
					{
						if((ptr2->m_flags & (SetupFlag::Input | SetupFlag::Keep)) != SetupFlag{})
							if(ch && dsda_InputMatchKey(ptr2->input, *ch))
							{
								if((ptr2->m_flags & SetupFlag::Keep) != SetupFlag{})
									return true; // can't have it!

								dsda_InputRemoveKey(ptr2->input, *ch);
								search = false;
								break;
							}
					}

			if(ch)
				dsda_InputAddKey(s_input, *ch);
		}

		M_SelectDone(ptr1); // phares 4/17/98
		return true;
	}

	return false;
}

static dboolean M_WeaponResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	// changing an entry
	if(setup_select)
	{
		setup_menu_t* ptr1 = current_setup_menu + set_menu_itemon;
		setup_menu_t* ptr2 = nullptr;

		if(action != MenuAction::Enter)
		{
			int old_value;

			if(!ch)
				return true; // ignore

			const int32_t number = std::to_underlying(*ch) - '0'; // out of ascii
			if(number < 1 || number > 9)
				return true; // ignore

			// see if 'number' is already assigned elsewhere. if so,
			// you have to swap assignments.
			ptr2 = weap_priority_settings;
			old_value = dsda_IntConfig(ptr1->config_id);
			for(; (ptr2->m_flags & SetupFlag::End) == SetupFlag{}; ptr2++)
				if((ptr2->m_flags & SetupFlag::Weapon) != SetupFlag{} && ptr1 != ptr2 &&
					dsda_IntConfig(ptr2->config_id) == number)
				{
					dsda_UpdateIntConfig(ptr2->config_id, old_value, true);
					break;
				}

			dsda_UpdateIntConfig(ptr1->config_id, number, true);
		}

		M_SelectDone(ptr1); // phares 4/17/98
		return true;
	}

	return false;
}

static dboolean M_AutoResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	// changing an entry
	if(setup_select)
	{
		if(action == MenuAction::Down)
		{
			if(++color_palette_y == 16)
				color_palette_y = 0;
			S_StartOptionalSound(g_sfx_mnusel, g_sfx_itemup, false);
			return true;
		}

		if(action == MenuAction::Up)
		{
			if(--color_palette_y < 0)
				color_palette_y = 15;
			S_StartOptionalSound(g_sfx_mnusel, g_sfx_itemup, false);
			return true;
		}

		if(action == MenuAction::Left)
		{
			if(--color_palette_x < 0)
				color_palette_x = 15;
			S_StartOptionalSound(g_sfx_mnusel, g_sfx_itemup, false);
			return true;
		}

		if(action == MenuAction::Right)
		{
			if(++color_palette_x == 16)
				color_palette_x = 0;
			S_StartOptionalSound(g_sfx_mnusel, g_sfx_itemup, false);
			return true;
		}

		if(action == MenuAction::Enter)
		{
			setup_menu_t* ptr1 = current_setup_menu + set_menu_itemon;

			dsda_UpdateIntConfig(ptr1->config_id, color_palette_x + 16 * color_palette_y, true);
			M_SelectDone(ptr1); // phares 4/17/98
			colorbox_active = false;
			return true;
		}
	}

	return false;
}

static dboolean M_StringResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	// changing an entry
	if(setup_select)
	{
		setup_menu_t* ptr1 = current_setup_menu + set_menu_itemon;

		if((ptr1->m_flags & SetupFlag::String) != SetupFlag{}) // creating/editing a string?
		{
			if(action == MenuAction::Backspace) // backspace and DEL
			{
				if(entry_string_index[entry_index] == 0)
				{
					if(entry_index > 0)
						entry_string_index[--entry_index] = 0;
				}
				// shift the remainder of the text one char left
				else
				{
					int i;

					for(i = entry_index; entry_string_index[i + 1]; ++i)
						entry_string_index[i] = entry_string_index[i + 1];
					entry_string_index[i] = '\0';
				}
			}
			else if(action == MenuAction::Left) // move cursor left
			{
				if(entry_index > 0)
					entry_index--;
			}
			else if(action == MenuAction::Right) // move cursor right
			{
				if(entry_string_index[entry_index] != 0)
					entry_index++;
			}
			else if((action == MenuAction::Enter) || (action == MenuAction::Escape))
			{
				dsda_UpdateStringConfig(ptr1->config_id, entry_string_index, true);
				M_SelectDone(ptr1); // phares 4/17/98
			}

			// Adding a char to the text. Has to be a printable
			// char, and you can't overrun the buffer. If the
			// string gets larger than what the screen can hold,
			// it is dealt with when the string is drawn (above).

			else if(ch && IsPrintable(*ch))
				if((entry_index + 1) < EntryStringBufferSize)
				{
					const char c = shiftdown ? shiftxform[*ch] : ToChar(*ch);
					if(entry_string_index[entry_index] == 0)
					{
						entry_string_index[entry_index++] = c;
						entry_string_index[entry_index] = 0;
					}
					else
						entry_string_index[entry_index++] = c;
				}

			return true;
		}

		M_SelectDone(ptr1); // phares 4/17/98
		return true;
	}

	return false;
}

static dboolean M_LevelTableResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	if(action == MenuAction::Enter)
	{
		int skill;
		int map_index;
		map_stats_t* map;

		if(current_setup_menu == level_table_page[wad_stats_summary_page])
			return true;

		map_index = set_menu_itemon - 1;
		map = &wad_stats.maps[map_index];

		skill = in_game ? gameskill : startskill;

		G_DeferedInitNew(skill, map->episode, map->map);

		M_LeaveSetupMenu();
		M_ClearMenus();
		S_StartOptionalSound(g_sfx_mnucls, g_sfx_swtchx, false);

		return true;
	}

	return false;
}

static dboolean M_SetupCommonSelectResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	setup_menu_t* ptr1 = current_setup_menu + set_menu_itemon;

	// Execute functions
	if((ptr1->m_flags & SetupFlag::Function) != SetupFlag{} && action == MenuAction::Enter)
	{
		if(M_ItemDisabled(ptr1))
		{
			S_StartOptionalSound(g_sfx_mnuerr, g_sfx_oof, true);
			return true;
		}

		if(ptr1->action)
			ptr1->action();

		S_StartOptionalSound(g_sfx_mnuact, g_sfx_pistol, true);
		return true;
	}

	// changing an entry
	if(setup_select)
	{
		if(action == MenuAction::Escape) // Exit key = no change
		{
			M_SelectDone(ptr1);   // phares 4/17/98
			setup_gather = false; // finished gathering keys, if any
			return true;
		}

		if((ptr1->m_flags & SetupFlag::YesNo) != SetupFlag{}) // yes or no setting?
		{
			if(action == MenuAction::Enter)
			{
				dsda_ToggleConfig(ptr1->config_id, true);
			}
			M_SelectDone(ptr1); // phares 4/17/98
			return true;
		}

		if((ptr1->m_flags & (SetupFlag::Number | SetupFlag::TextColor)) != SetupFlag{}) // number?
		{
			if(setup_gather)
			{
				// gathering keys for a value?
				/* killough 10/98: Allow negatives, and use a more
				* friendly input method (e.g. don't clear value early,
				* allow backspace, and return to original value if bad
				* value is entered).
				*/
				if(action == MenuAction::Enter)
				{
					if(gather_count)
					{
						// Any input?
						int value;

						gather_buffer[gather_count] = 0;
						value = atoi(gather_buffer); // Integer value

						dsda_UpdateIntConfig(ptr1->config_id, value, true);
					}
					M_SelectDone(ptr1);   // phares 4/17/98
					setup_gather = false; // finished gathering keys
					return true;
				}

				if(action == MenuAction::Backspace && gather_count)
				{
					gather_count--;
					return true;
				}

				if(gather_count >= MaxGather)
					return true;

				if(!ch)
					return true; // ignore

				// Only the low byte is tested and stored, like upstream, so a keypad digit (0x100 + '1') types a '1'.
				const char c = static_cast<char>(std::to_underlying(*ch));
				if(!isdigit(static_cast<unsigned char>(c)) && ch != KeyCode::Minus)
					return true; // ignore

				/* killough 10/98: character-based numerical input */
				gather_buffer[gather_count++] = c;
			}
			return true;
		}

		if((ptr1->m_flags & SetupFlag::Choice) != SetupFlag{}) // selection of choices?
		{
			if(action == MenuAction::Left)
			{
				if((ptr1->m_flags & SetupFlag::StringChoice) != SetupFlag{})
				{
					int old_value, value;

					old_value = M_IndexInChoices(entry_string_index, ptr1->selectstrings);
					value = old_value - 1;
					if(value < 0)
						value = 0;
					if(old_value != value)
					{
						S_StartOptionalSound(g_sfx_mnumov, g_sfx_menu, true);
						strncpy(entry_string_index, ptr1->selectstrings[value], EntryStringBufferSize - 1);
					}
				}
				else
				{
					int value = choice_value;

					do
					{
						--value;
					}
					while(value > 0 && ptr1->selectstrings && ptr1->selectstrings[value][0] == '~');

					if(value >= 0 && choice_value != value)
					{
						S_StartOptionalSound(g_sfx_mnumov, g_sfx_menu, true);
						choice_value = value;
					}
				}
			}
			else if(action == MenuAction::Right)
			{
				if((ptr1->m_flags & SetupFlag::StringChoice) != SetupFlag{})
				{
					int old_value, value;

					old_value = M_IndexInChoices(entry_string_index, ptr1->selectstrings);
					value = old_value + 1;
					if(ptr1->selectstrings[value] == nullptr)
						value = old_value;
					if(old_value != value)
					{
						S_StartOptionalSound(g_sfx_mnumov, g_sfx_menu, true);
						strncpy(entry_string_index, ptr1->selectstrings[value], EntryStringBufferSize - 1);
					}
				}
				else
				{
					int value = choice_value;

					do
					{
						++value;
					}
					while(ptr1->selectstrings && ptr1->selectstrings[value] && ptr1->selectstrings[value][0] == '~');

					if(ptr1->selectstrings[value] && choice_value != value)
					{
						S_StartOptionalSound(g_sfx_mnumov, g_sfx_menu, true);
						choice_value = value;
					}
				}
			}
			else if(action == MenuAction::Enter)
			{
				if((ptr1->m_flags & SetupFlag::StringChoice) != SetupFlag{})
				{
					dsda_UpdateStringConfig(ptr1->config_id, entry_string_index, true);
				}
				else
				{
					dsda_UpdateIntConfig(ptr1->config_id, choice_value, true);
				}
				M_SelectDone(ptr1); // phares 4/17/98
			}
			return true;
		}

		if((ptr1->m_flags & SetupFlag::Thermo) != SetupFlag{})
		{
			if(action == MenuAction::Left)
			{
				if(dsda_IntConfig(ptr1->config_id) > 0)
				{
					dsda_DecrementIntConfig(ptr1->config_id, true);
					S_StartOptionalSound(g_sfx_mnusli, g_sfx_stnmov, true);
				}
			}
			else if(action == MenuAction::Right)
			{
				if(dsda_IntConfig(ptr1->config_id) < 15)
				{
					dsda_IncrementIntConfig(ptr1->config_id, true);
					S_StartOptionalSound(g_sfx_mnusli, g_sfx_stnmov, true);
				}
			}
			else if(action == MenuAction::Enter)
			{
				M_SelectDone(ptr1);
			}
			return true;
		}
	}

	return false;
}

static dboolean M_SetupNavigationResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	setup_menu_t* ptr1 = current_setup_menu + set_menu_itemon;
	setup_menu_t* ptr2 = nullptr;

	if(action == MenuAction::Down)
	{
		if((ptr1->m_flags & SetupFlag::NoSelect) != SetupFlag{})
			return true;

		ptr1->m_flags -= SetupFlag::Highlight; // phares 4/17/98
		do
			if((ptr1->m_flags & SetupFlag::End) != SetupFlag{})
			{
				set_menu_itemon = 0;
				ptr1 = current_setup_menu;
			}
			else
			{
				set_menu_itemon++;
				ptr1++;
			}
		while((ptr1->m_flags & SetupFlag::Skip) != SetupFlag{});
		M_SelectDone(ptr1); // phares 4/17/98
		return true;
	}

	if(action == MenuAction::Up)
	{
		if((ptr1->m_flags & SetupFlag::NoSelect) != SetupFlag{})
			return true;

		ptr1->m_flags -= SetupFlag::Highlight; // phares 4/17/98
		do
		{
			if(set_menu_itemon == 0)
				do
					set_menu_itemon++;
				while(((current_setup_menu + set_menu_itemon)->m_flags & SetupFlag::End) == SetupFlag{});
			set_menu_itemon--;
		}
		while(((current_setup_menu + set_menu_itemon)->m_flags & SetupFlag::Skip) != SetupFlag{});
		M_SelectDone(current_setup_menu + set_menu_itemon); // phares 4/17/98
		return true;
	}

	if(action == MenuAction::Clear)
	{
		if((ptr1->m_flags & SetupFlag::Input) != SetupFlag{})
		{
			if((ptr1->m_flags & SetupFlag::NoClear) != SetupFlag{})
			{
				S_StartOptionalSound(g_sfx_mnuerr, g_sfx_oof, true);
			}
			else
			{
				dsda_InputReset(ptr1->input);
				S_StartOptionalSound(g_sfx_mnusel, g_sfx_itemup, false);
			}
		}

		return true;
	}

	if(action == MenuAction::Enter)
	{
		const SetupFlag flags = ptr1->m_flags;

		if(M_ItemDisabled(ptr1))
			return true;

		// You've selected an item to change. Highlight it, post a new
		// message about what to do, and get ready to process the
		// change.
		//
		// killough 10/98: use friendlier char-based input buffer

		if((flags & (SetupFlag::Number | SetupFlag::TextColor)) != SetupFlag{})
		{
			setup_gather = true;
			gather_count = 0;
		}
		else if((flags & SetupFlag::Color) != SetupFlag{})
		{
			int color = dsda_IntConfig(ptr1->config_id);

			if(color < 0 || color > 255) // range check the value
				color = 0;               // 'no show' if invalid

			color_palette_x = color & 15;
			color_palette_y = color >> 4;
			colorbox_active = true;
		}
		else if((flags & SetupFlag::String) != SetupFlag{})
		{
			strncpy(entry_string_index, dsda_StringConfig(ptr1->config_id),
				EntryStringBufferSize - 1);

			entry_index = 0; // current cursor position in entry_string_index
		}
		else if((flags & SetupFlag::Choice) != SetupFlag{})
		{
			if((flags & SetupFlag::StringChoice) != SetupFlag{})
			{
				strncpy(entry_string_index, dsda_StringConfig(ptr1->config_id),
					EntryStringBufferSize - 1);
			}
			else
			{
				choice_value = dsda_IntConfig(ptr1->config_id);
			}
		}

		ptr1->m_flags |= SetupFlag::Select;
		setup_select = true;
		S_StartOptionalSound(g_sfx_mnusel, g_sfx_itemup, false);
		return true;
	}

	if((action == MenuAction::Escape) || (action == MenuAction::Backspace))
	{
		M_LeaveSetupMenu();
		if(action == MenuAction::Escape) // Clear all menus
			M_ClearMenus();
		else // MenuAction::Backspace = return to Setup Menu
			if(currentMenu->prevMenu)
			{
				M_ChangeMenu(currentMenu->prevMenu, static_cast<MenuActive>(MenuActive::NoChange));
				itemOn = currentMenu->lastOn;
				S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
			}
		ptr1->m_flags -= (SetupFlag::Highlight | SetupFlag::Select); // phares 4/19/98
		S_StartOptionalSound(g_sfx_mnucls, g_sfx_swtchx, true);
		return true;
	}

	// Some setup screens may have multiple screens.
	// When there are multiple screens, m_prev and m_next items need to
	// be placed on the appropriate screen tables so the user can
	// move among the screens using the left and right arrow keys.
	// The m_var1 field contains a pointer to the appropriate screen
	// to move to.

	if(action == MenuAction::Left)
	{
		ptr2 = ptr1;
		do
		{
			ptr2++;
			if((ptr2->m_flags & SetupFlag::Prev) != SetupFlag{})
			{
				ptr1->m_flags -= SetupFlag::Highlight;
				M_SetSetupMenuItemOn(set_menu_itemon);
				M_UpdateSetupMenu(ptr2->menu);
				S_StartOptionalSound(g_sfx_mnumov, g_sfx_menu, true);
				current_page--;
				return true;
			}
		}
		while((ptr2->m_flags & SetupFlag::End) == SetupFlag{});
	}

	if(action == MenuAction::Right)
	{
		ptr2 = ptr1;
		do
		{
			ptr2++;
			if((ptr2->m_flags & SetupFlag::Next) != SetupFlag{})
			{
				ptr1->m_flags -= SetupFlag::Highlight;
				M_SetSetupMenuItemOn(set_menu_itemon);
				M_UpdateSetupMenu(ptr2->menu);
				S_StartOptionalSound(g_sfx_mnumov, g_sfx_menu, true);
				current_page++;
				return true;
			}
		}
		while((ptr2->m_flags & SetupFlag::End) == SetupFlag{});
	}

	return false;
}

static dboolean M_SetupResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	if(set_keybnd_active && setup_select && ev->type == EventType::Mouse)
		if(M_KeyBndResponder(ch, action, ev))
			return true;

	if(M_SetupCommonSelectResponder(ch, action, ev))
		return true;

	if(set_keybnd_active) // on a key binding setup screen
		if(M_KeyBndResponder(ch, action, ev))
			return true;

	if(set_weapon_active) // on the weapons setup screen
		if(M_WeaponResponder(ch, action, ev))
			return true;

	if(set_auto_active) // on the automap setup screen
		if(M_AutoResponder(ch, action, ev))
			return true;

	// killough 10/98: consolidate handling into one place:
	if(set_general_active || set_demos_active || set_display_active)
		if(M_StringResponder(ch, action, ev))
			return true;

	if(level_table_active)
		if(M_LevelTableResponder(ch, action, ev))
			return true;

	// Not changing any items on the Setup screens. See if we're
	// navigating the Setup menus or selecting an item to change.
	if(M_SetupNavigationResponder(ch, action, ev))
		return true;

	return false;
}

static dboolean M_InactiveMenuResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	if(dsda_InputActivated(InputId::Help)) // phares
	{
		menu_t* F1_menu = raven ? &InfoDef1 : &ReadDef1;
		M_StartControlPanel();
		M_ChangeMenu(F1_menu, static_cast<MenuActive>(MenuActive::NoChange));

		itemOn = 0;
		S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		return true;
	}

	if(dsda_InputActivated(InputId::Savegame))
	{
		M_StartControlPanel();
		S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		M_SaveGame(0);
		return true;
	}

	if(dsda_InputActivated(InputId::Loadgame))
	{
		M_StartControlPanel();
		S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		M_LoadGame(0);
		return true;
	}

	if(dsda_InputActivated(InputId::LevelTable))
	{
		M_StartControlPanel();
		S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		M_LevelTable(0);
		return true;
	}

	if(dsda_InputActivated(InputId::Soundvolume))
	{
		M_StartControlPanel();
		M_ChangeMenu(&SoundDef, static_cast<MenuActive>(MenuActive::NoChange));
		itemOn = std::to_underlying(SoundItem::SfxVol);
		S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		return true;
	}

	if(dsda_InputActivated(InputId::Quicksave))
	{
		S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		M_QuickSave();
		return true;
	}

	if(dsda_InputActivated(InputId::Endgame))
	{
		S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		M_EndGame(0);
		return true;
	}

	if(dsda_InputActivated(InputId::Quickload))
	{
		S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		M_QuickLoad();
		return true;
	}

	if(dsda_InputActivated(InputId::Quit))
	{
		if(!dsda_SkipQuitPrompt())
			S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		M_QuitDOOM(0);
		return true;
	}

	// Toggle gamma
	if(dsda_InputActivated(InputId::Gamma))
	{
		//e6y
		dsda_CycleConfig(ConfigId::Usegamma, true);
		dsda_AddMessage(usegamma == 0 ? current_game_text[GameTextId::GammaLevel0] : usegamma == 1 ? current_game_text[GameTextId::GammaLevel1] : usegamma == 2 ? current_game_text[GameTextId::GammaLevel2] : usegamma == 3 ? current_game_text[GameTextId::GammaLevel3] : current_game_text[GameTextId::GammaLevel4]);
		return true;
	}

	if(dsda_InputActivated(InputId::CycleProfile))
	{
		int value = dsda_CycleConfig(ConfigId::InputProfile, true);
		Message::Add("Input Profile {}", value);
		S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		return true;
	}

	if(dsda_InputActivated(InputId::CyclePalette))
	{
		dsda_CyclePlayPal();
		Message::Add("Palette {}", dsda_PlayPalData(playpal_index)->lump_name);
		S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		return true;
	}

	//e6y
	if(dsda_InputActivated(InputId::SpeedDefault) && !dsda_StrictMode())
	{
		int value = StepwiseSum(dsda_GameSpeed(), 0, 3, 10000, 100);
		dsda_UpdateGameSpeed(value);
		Message::Add("Game Speed {}", value);
		// Don't eat the keypress in this case.
		// return true;
	}

	if(dsda_InputActivated(InputId::SpeedUp) && !dsda_StrictMode())
	{
		int value = StepwiseSum(dsda_GameSpeed(), 1, 3, 10000, 100);
		dsda_UpdateGameSpeed(value);
		Message::Add("Game Speed {}", value);
		// Don't eat the keypress in this case.
		// return true;
	}

	if(dsda_InputActivated(InputId::SpeedDown) && !dsda_StrictMode())
	{
		int value = StepwiseSum(dsda_GameSpeed(), -1, 3, 10000, 100);
		dsda_UpdateGameSpeed(value);
		Message::Add("Game Speed {}", value);
		// Don't eat the keypress in this case.
		// return true;
	}

	// Pop-up Main menu?
	if(ch == KeyCode::Escape || action == MenuAction::Escape ||
		(!in_game && (ch == KeyCode::Enter || ch == KeyCode::Space || ch == KeyCode::KeypadEnter ||
			dsda_InputActivated(InputId::Fire) || dsda_InputActivated(InputId::Use) || dsda_InputActivated(InputId::MenuEnter)))) // phares
	{
		M_StartControlPanel();
		S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		return true;
	}

	if(dsda_InputActivated(InputId::Console))
	{
		if(dsda_OpenConsole())
			S_StartOptionalSound(g_sfx_mnuopn, g_sfx_swtchn, true);
		return true;
	}

	{
		int i;

		for(i = 0; i < ConsoleScriptCount; ++i)
			if(dsda_InputActivated(static_cast<InputId>(std::to_underlying(InputId::Script0) + i)))
			{
				dsda_ExecuteConsoleScript(i);

				return true;
			}
	}

	if(dsda_InputActivated(InputId::Zoomout))
	{
		if(automap_full)
			return false;
		M_SizeDisplay(0);
		S_StartOptionalSound(g_sfx_mnusli, g_sfx_stnmov, true);
		return true;
	}

	if(dsda_InputActivated(InputId::Zoomin))
	{
		if(automap_full)
			return false;
		M_SizeDisplay(1);
		S_StartOptionalSound(g_sfx_mnusli, g_sfx_stnmov, true);
		return true;
	}

	if(dsda_InputActivated(InputId::Nextlevel))
	{
		if(userplayback && !dsda_SkipMode())
		{
			dsda_SkipToNextMap();
			return true;
		}
		else
		{
			if(G_GotoNextLevel())
				return true;
		}
	}

	if(dsda_InputActivated(InputId::Prevlevel))
	{
		if(G_GotoPrevLevel())
			return true;
	}

	if(dsda_InputActivated(InputId::Restart))
	{
		if(G_ReloadLevel())
			return true;
	}

	if(dsda_InputActivated(InputId::DemoEndlevel))
	{
		if(userplayback && !dsda_SkipMode())
		{
			dsda_SkipToEndOfMap();
			return true;
		}
	}

	if(dsda_InputActivated(InputId::DemoSkip))
	{
		if(userplayback)
		{
			dsda_ToggleSkipMode();
			return true;
		}
	}

	if(dsda_InputActivated(InputId::StoreQuickKeyFrame))
	{
		if(
			gamestate == GameState::Level &&
			gameaction == GameAction::Nothing &&
			!dsda_StrictMode()
		)
			dsda_StoreQuickKeyFrame();
		return true;
	}

	if(dsda_InputActivated(InputId::RestoreQuickKeyFrame))
	{
		if(!dsda_StrictMode()) dsda_RestoreQuickKeyFrame();
		return true;
	}

	if(dsda_InputActivated(InputId::Rewind))
	{
		if(!dsda_StrictMode()) dsda_RewindAutoKeyFrame();
		return true;
	}

	if(dsda_InputActivated(InputId::Walkcamera))
	{
		if(demoplayback && gamestate == GameState::Level)
		{
			walkcamera.type = (walkcamera.type + 1) % 3;
			P_SyncWalkcam(true, (walkcamera.type != 2));
			R_ResetViewInterpolation();
			if(walkcamera.type == 0)
				R_SmoothPlaying_Reset(nullptr);
			// Don't eat the keypress in this case.
			// return true;
		}
	}

	if(dsda_InputActivated(InputId::Showalive) && !dsda_StrictMode())
	{
		if(V_IsOpenGLMode())
		{
			const char* const show_alive_message[3] = {"off", "(mode 1) on", "(mode 2) on"};
			int show_alive = dsda_CycleConfig(ConfigId::ShowAliveMonsters, false);

			if(show_alive >= 0 && show_alive < 3)
				Message::Add("Show Alive Monsters {}", show_alive_message[show_alive]);
		}
		else
		{
			dsda_UpdateIntConfig(ConfigId::ShowAliveMonsters, 0,false);
			Message::Add("Action Only Supported in OpenGL");
		}
	}

	M_HandleToggles();

	if(dsda_InputActivated(InputId::Hud)) // heads-up mode
	{
		if(automap_full)  // jff 2/22/98
			return false; // HUD mode control
		M_SizeDisplay(2);
		return true;
	}

	return false;
}

static Confirmation M_EventToConfirmation(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	if(ch == KeyCode::Y || action == MenuAction::Enter)
		return Confirmation::Yes;
	else if(ch == KeyCode::Space || ch == KeyCode::Escape || ch == KeyCode::N || action == MenuAction::Backspace)
		return Confirmation::No;
	else
		return Confirmation::Null;
}

static dboolean M_MainNavigationResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	if(action == MenuAction::Down) // phares 3/7/98
	{
		do
		{
			if(itemOn + 1 > currentMenu->numitems - 1)
				itemOn = 0;
			else
				itemOn++;
			S_StartOptionalSound(g_sfx_mnumov, g_sfx_menu, true);
		}
		while(currentMenu->menuitems[itemOn].status == MenuItemType::Skip);
		return true;
	}

	if(action == MenuAction::Up) // phares 3/7/98
	{
		do
		{
			if(!itemOn)
				itemOn = currentMenu->numitems - 1;
			else
				itemOn--;
			S_StartOptionalSound(g_sfx_mnumov, g_sfx_menu, true);
		}
		while(currentMenu->menuitems[itemOn].status == MenuItemType::Skip);
		return true;
	}

	if(action == MenuAction::Left) // phares 3/7/98
	{
		if(currentMenu->menuitems[itemOn].routine &&
			currentMenu->menuitems[itemOn].status == MenuItemType::Thermo)
		{
			S_StartOptionalSound(g_sfx_mnusli, g_sfx_stnmov, false);
			currentMenu->menuitems[itemOn].routine(0);
		}
		return true;
	}

	if(action == MenuAction::Right) // phares 3/7/98
	{
		if(currentMenu->menuitems[itemOn].routine &&
			currentMenu->menuitems[itemOn].status == MenuItemType::Thermo)
		{
			S_StartOptionalSound(g_sfx_mnusli, g_sfx_stnmov, false);
			currentMenu->menuitems[itemOn].routine(1);
		}
		return true;
	}

	if(action == MenuAction::Enter) // phares 3/7/98
	{
		if(currentMenu->menuitems[itemOn].routine &&
			currentMenu->menuitems[itemOn].status != MenuItemType::Inactive)
		{
			currentMenu->lastOn = itemOn;
			if(currentMenu->menuitems[itemOn].status == MenuItemType::Thermo)
			{
				currentMenu->menuitems[itemOn].routine(1); // right arrow
				S_StartOptionalSound(g_sfx_mnusli, g_sfx_stnmov, false);
			}
			else
			{
				currentMenu->menuitems[itemOn].routine(itemOn);
				S_StartOptionalSound(g_sfx_mnuact, g_sfx_pistol, true);
			}
		}
		//jff 3/24/98 remember last skill selected
		// killough 10/98 moved to skill-specific functions
		return true;
	}

	if(action == MenuAction::Escape) // phares 3/7/98
	{
		currentMenu->lastOn = itemOn;
		M_ClearMenus();
		S_StartOptionalSound(g_sfx_mnubak, g_sfx_swtchx, true);
		return true;
	}

	if(action == MenuAction::Backspace) // phares 3/7/98
	{
		currentMenu->lastOn = itemOn;

		// phares 3/30/98:
		// add checks to see if you're in the extended help screens
		// if so, stay with the same menu definition, but bump the
		// index back one. if the index bumps back far enough ( == 0)
		// then you can return to the Read_Thisn menu definitions

		if(currentMenu->prevMenu)
		{
			if(currentMenu == &ExtHelpDef)
			{
				if(--extended_help_index == 0)
				{
					M_ChangeMenu(currentMenu->prevMenu, static_cast<MenuActive>(MenuActive::NoChange));
					extended_help_index = 1; // reset
				}
			}
			else
				M_ChangeMenu(currentMenu->prevMenu, static_cast<MenuActive>(MenuActive::NoChange));
			itemOn = currentMenu->lastOn;
			S_StartOptionalSound(g_sfx_mnubak, g_sfx_swtchn, true);
		}
		else
		{
			M_ClearMenus();
			S_StartOptionalSound(g_sfx_mnubak, g_sfx_swtchx, true);
		}
		return true;
	}
	else
	{
		int i;

		for(i = itemOn + 1; i < currentMenu->numitems; i++)
			if(ch != KeyCode::None && currentMenu->menuitems[i].alphaKey == ch)
			{
				itemOn = i;
				S_StartOptionalSound(g_sfx_mnumov, g_sfx_menu, true);
				return true;
			}

		for(i = 0; i <= itemOn; i++)
			if(ch != KeyCode::None && currentMenu->menuitems[i].alphaKey == ch)
			{
				itemOn = i;
				S_StartOptionalSound(g_sfx_mnumov, g_sfx_menu, true);
				return true;
			}
	}

	return false;
}

static dboolean M_ConsoleResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	if(ev->type == EventType::Text)
	{
		dsda_UpdateConsoleText(ev->text);
		return true;
	}
	else if(action)
	{
		dsda_UpdateConsole(*action);
		return true;
	}
	else if(ch)
		return true;

	return false;
}

static dboolean M_SaveResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	if(delete_verify) // [FG] delete a savegame
	{
		switch(M_EventToConfirmation(ch, action, ev))
		{
			case Confirmation::Yes:
				M_DeleteSaveGame(itemOn + current_page * g_menu_save_page_size);
				S_StartOptionalSound(g_sfx_mnusel, g_sfx_itemup, false);
				delete_verify = false;
				break;
			case Confirmation::No:
				S_StartOptionalSound(g_sfx_mnusel, g_sfx_itemup, false);
				delete_verify = false;
				break;
			case Confirmation::Null:
				break;
		}

		return true;
	}

	if(saveStringEnter && (ch || action))
	{
		if(ch == KeyCode::Backspace || action == MenuAction::Backspace)
		{
			if(saveCharIndex > 0)
			{
				if(dsda_MapLumpName(gameepisode, gamemap) == savegamestrings[saveSlot])
				{
					saveCharIndex = 0;
				}
				else
				{
					saveCharIndex--;
				}
				savegamestrings[saveSlot][saveCharIndex] = 0;
			}
		}
		else if(action == MenuAction::Escape) // phares 3/7/98
		{
			saveStringEnter = 0;
			strcpy(&savegamestrings[saveSlot][0], saveOldString);
		}
		else if(action == MenuAction::Enter) // phares 3/7/98
		{
			if(ev && ev->type == EventType::Mouse &&
				currentMenu == &SaveDef &&
				itemOn != saveSlot)
				return true;

			saveStringEnter = 0;
			if(savegamestrings[saveSlot][0])
				M_DoSave(saveSlot);
		}
		else if(ch && *ch > KeyCode::None)
		{
			if((IsPrintable(*ch) || *ch == KeyCode::Backspace) &&
				saveCharIndex < SaveStringSize - 1 &&
				M_StringWidth(savegamestrings[saveSlot]) < (SaveStringSize - 2) * 8)
			{
				const char c = (!raven && shiftdown) ? shiftxform[*ch] : static_cast<char>(toupper(std::to_underlying(*ch)));

				savegamestrings[saveSlot][saveCharIndex++] = c;
				savegamestrings[saveSlot][saveCharIndex] = 0;
			}
		}

		return true;
	}
	else if(!saveStringEnter)
	{
		int diff = 0;

		if(action == MenuAction::Enter)
		{
			if(currentMenu->menuitems[itemOn].routine &&
				currentMenu->menuitems[itemOn].status != MenuItemType::Inactive)
			{
				currentMenu->lastOn = itemOn;
				currentMenu->menuitems[itemOn].routine(itemOn);

				if(currentMenu == &SaveDef && current_page == 0)
					S_StartOptionalSound(g_sfx_mnuerr, g_sfx_oof, true);
				else
					S_StartOptionalSound(g_sfx_mnuact, g_sfx_pistol, true);
			}
			else
			{
				S_StartOptionalSound(g_sfx_mnuerr, g_sfx_oof, true);
			}

			return true;
		}

		if(action == MenuAction::Left)
			diff = -1;
		else if(action == MenuAction::Right)
			diff = 1;

		if(diff)
		{
			S_StartOptionalSound(g_sfx_mnumov, g_sfx_menu, true);

			current_page += diff;
			if(current_page < 0)
				current_page = save_page_limit - 1;
			else if(current_page >= save_page_limit)
				current_page = 0;

			M_ReadSaveStrings();
		}
	}

	if(action == MenuAction::Clear) // [FG] delete a savegame
	{
		if(LoadMenue[itemOn].status != MenuItemType::Inactive)
		{
			S_StartOptionalSound(g_sfx_mnusel, g_sfx_itemup, false);
			currentMenu->lastOn = itemOn;
			delete_verify = true;
			return true;
		}
		else
		{
			S_StartOptionalSound(g_sfx_mnuerr, g_sfx_oof, true);
		}
	}

	return false;
}

static dboolean M_MessageResponder(const std::optional<KeyCode> ch, const std::optional<MenuAction> action, event_t* ev)
{
	Confirmation confirmation = Confirmation::No;

	if(messageNeedsInput)
	{
		// phares
		confirmation = M_EventToConfirmation(ch, action, ev);
		if(confirmation == Confirmation::Null)
			return true;
	}

	M_ChangeMenu(nullptr, messageLastMenuActive);
	messageToPrint = 0;
	if(messageRoutine)
		messageRoutine(confirmation);

	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Inactive));
	S_StartOptionalSound(g_sfx_mnucls, g_sfx_swtchx, true);
	return true;
}

static std::optional<KeyCode> M_EventToCharacter(event_t* ev)
{
	if(ev->type == EventType::Joystick)
	{
		if(ev->data1.i)
		{
			static int wait;

			if(wait < dsda_GetTick())
			{
				wait = dsda_GetTick() + 5;

				return KeyCode::None; // lets the input reach the binding responder
			}
		}
	}
	else if(ev->type == EventType::Mouse)
	{
		if(ev->data1.i)
		{
			static int wait;

			if(wait < dsda_GetTick())
			{
				wait = dsda_GetTick() + 5;

				return KeyCode::None; // lets the input reach the binding responder
			}
		}
	}
	else if(ev->type == EventType::KeyDown)
	{
		const KeyCode key = static_cast<KeyCode>(ev->data1.i);

		if(key == KeyCode::Shift) // phares 4/11/98
			shiftdown = true;

		return key;
	}
	else if(ev->type == EventType::KeyUp)
	{
		if(static_cast<KeyCode>(ev->data1.i) == KeyCode::Shift) // phares 4/11/98
			shiftdown = false;
	}

	return std::nullopt;
}

static std::optional<MenuAction> M_CurrentAction()
{
	if(dsda_InputActivated(InputId::MenuLeft))
	{
		return MenuAction::Left;
	}
	else if(dsda_InputActivated(InputId::MenuRight))
	{
		return MenuAction::Right;
	}
	else if(dsda_InputActivated(InputId::MenuUp))
	{
		return MenuAction::Up;
	}
	else if(dsda_InputActivated(InputId::MenuDown))
	{
		return MenuAction::Down;
	}
	else if(dsda_InputActivated(InputId::MenuBackspace))
	{
		return MenuAction::Backspace;
	}
	else if(dsda_InputActivated(InputId::MenuEnter))
	{
		return MenuAction::Enter;
	}
	else if(dsda_InputActivated(InputId::MenuEscape))
	{
		return MenuAction::Escape;
	}
	else if(dsda_InputActivated(InputId::MenuClear))
	{
		return MenuAction::Clear;
	}

	return std::nullopt;
}

#include "m_mouse.inl"

dboolean M_Responder(event_t* ev)
{
	const std::optional<KeyCode> ch = M_EventToCharacter(ev);
	const std::optional<MenuAction> action = M_CurrentAction();

	if(M_ConsoleOpen() && action != MenuAction::Escape)
		if(M_ConsoleResponder(ch, action, ev))
			return true;

	if(M_MouseResponder(ev))
		return true;

	if(ch || action)
	{
		if(setup_active)
			menu_mouse_setup_scroll = KeyboardNavigation;

		M_MouseClearMainHover();
		M_MouseClearTabHover();
	}

	if(currentMenu == &LoadDef || currentMenu == &SaveDef)
		if(M_SaveResponder(ch, action, ev))
			return true;

	if(messageToPrint && ch)
		if(M_MessageResponder(ch, action, ev))
			return true;

	// killough 2/22/98: add support for screenshot key:
	// Don't eat the keypress in this case. See sf bug #1843280.
	if(dsda_InputActivated(InputId::Screenshot))
		I_QueueScreenshot();

	if(menuactive == MenuActive::Inactive)
	{
		if(M_InactiveMenuResponder(ch, action, ev))
			return true;

		return false;
	}

	if(!ch && !action)
		return false; // we can't use the event here

	if(setup_active)
		if(M_SetupResponder(ch, action, ev))
			return true;

	// From here on, these navigation keys are used on the BIG FONT menus
	// like the Main Menu.
	if(M_MainNavigationResponder(ch, action, ev))
		return true;

	return false;
}

//
// End of M_Responder
//
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
//
// General Routines
//
// This displays the Main menu and gets the menu screens rolling.
// Plus a variety of routines that control the Big Font menu display.
// Plus some initialization for game-dependant situations.

static void M_InitializeSkillMenu()
{
	int i;

	SkillDef.lastOn = dsda_IntConfig(ConfigId::DefaultSkill) - 1;

	// A space before the custom skill, if the list has room for it (looks bad in raven)
	const int32_t cskill_space = num_og_skills < 7 && !raven ? 1 : 0;
	// Where the custom skill is in the menu
	const int32_t num_cskill = num_og_skills + cskill_space;

	SkillDef.numitems = customskill ? num_cskill + 1 : num_og_skills;
	SkillDef.menuitems = static_cast<decltype(SkillDef.menuitems)>(Z_Calloc(SkillDef.numitems, sizeof(*SkillDef.menuitems)));

	for(i = 0; i < num_og_skills; ++i)
	{
		SkillDef.menuitems[i].status = MenuItemType::Action;

		if(skill_infos[i].pic_name)
			strncpy(SkillDef.menuitems[i].name, skill_infos[i].pic_name, 8);

		SkillDef.menuitems[i].alttext = skill_infos[i].name;
		SkillDef.menuitems[i].color = static_cast<ColorRange>(skill_infos[i].text_color);

		SkillDef.menuitems[i].routine = M_ChooseSkill;
		SkillDef.menuitems[i].alphaKey = static_cast<KeyCode>(skill_infos[i].key);

		if((skill_infos[i].flags & SkillFlag::DefaultSkill) != SkillFlag{})
			SkillDef.lastOn = i;
	}

	// Add Custom Skill
	if(customskill)
	{
		if(cskill_space)
			SkillDef.menuitems[num_og_skills].status = MenuItemType::Skip; // Disable selection for space

		SkillDef.menuitems[num_cskill] = {
			MenuItemType::Action, "M_CSTSKL", M_SkillBuilder, KeyCode::C, "Custom Skill...", ColorRange{}, MenuFlag::OptLump
		};
	}

	if(SkillDef.lastOn >= num_skills)
		SkillDef.lastOn = num_skills - 1;
}

static void M_InitializeEpisodeMenu()
{
	int i;

	EpiDef.numitems = num_episodes;
	EpiDef.menuitems = static_cast<decltype(EpiDef.menuitems)>(Z_Calloc(num_episodes, sizeof(*EpiDef.menuitems)));

	for(i = 0; i < num_episodes; ++i)
	{
		EpiDef.menuitems[i].status = MenuItemType::Action;

		if(episodes[i].pic_name)
			strncpy(EpiDef.menuitems[i].name, episodes[i].pic_name, 8);

		EpiDef.menuitems[i].alttext = episodes[i].name;

		EpiDef.menuitems[i].routine = M_Episode;
		EpiDef.menuitems[i].alphaKey = static_cast<KeyCode>(episodes[i].key);
	}

	if(!raven)
	{
		if(EpiDef.numitems <= 4)
		{
			EpiDef.y = 63;
		}
		else
		{
			EpiDef.y = 63 - (EpiDef.numitems - 4) * (LineHeight / 2);
		}
	}

	if(num_episodes > 1)
		SkillDef.prevMenu = &EpiDef;
	else
		SkillDef.prevMenu = &MainDef;
}

void M_StartControlPanel()
{
	// intro might call this repeatedly

	if(menuactive != MenuActive::Inactive)
		return;

	M_MouseResetButtons();

	DO_ONCE
		M_InitializeSkillMenu();
		M_InitializeEpisodeMenu();
	END_ONCE

	M_ChangeMenu(&MainDef, static_cast<MenuActive>(MenuActive::Float));
	itemOn = currentMenu->lastOn; // JDC
}


/////////////////////////////////////////////////////////////////////////////
//
// Menu Shaded Overlay Stuff
//
// This displays a dark overlay under certain screens of the menus

dboolean fadeBG()
{
	return dsda_IntConfig(ConfigId::MenuBackground) == 1;
}

dboolean M_MenuIsShaded()
{
	int Options = (setup_active || currentMenu == &OptionsDef);
	return fadeBG() && Options;
}

void M_ShadedScreen(int scrn)
{
	V_DrawShaded(scrn, 0, 0, SCREENWIDTH, SCREENHEIGHT, FullShade);
}

static dboolean M_OptionalLumpMissing(const menuitem_t* item)
{
	// if not optional, return
	if((item->flags & MenuFlag::OptLump) == MenuFlag{})
		return false;

	return item->name[0] && !W_LumpNameExists(item->name);
}

static dboolean M_MenuHasMissingRequiredLumps(const menu_t* menu)
{
	int i;

	if(!menu)
		return false;

	for(i = 0; i < menu->numitems; i++)
	{
		const menuitem_t* item = &menu->menuitems[i];

		if(item->status != MenuItemType::Skip &&
			(item->flags & MenuFlag::OptLump) == MenuFlag{} &&
			(!item->name[0] || !W_LumpNameExists(item->name)))
			return true;
	}

	return false;
}

//
// M_Drawer
// Called after the view has been rendered,
// but before it has been blitted.
//
// killough 9/29/98: Significantly reformatted source
//

void M_Drawer()
{
	V_BeginUIDraw();

	inhelpscreens = false;

	// Horiz. & Vertically center string and print it.
	// killough 9/29/98: simplified code, removed 40-character width limit
	if(messageToPrint)
	{
		char* ms;
		char* p;
		int y;

		if(raven)
		{
			MN_DrawMessage(messageString);
			V_EndUIDraw();
			return;
		}

		/* cph - Z_Strdup string to writable memory */
		ms = Z_Strdup(messageString);
		p = ms;

		y = 100 - M_StringHeight(messageString) / 2;
		while(*p)
		{
			char *string = p, c;
			while((c = *p) && *p != '\n')
				p++;
			*p = 0;
			M_WriteText(160 - M_StringWidth(string) / 2, y, string, ColorRange::Default);
			y += menu_font->line_height;
			if((*p = c))
				p++;
		}
		Z_Free(ms);
	}
	else if(menuactive != MenuActive::Inactive)
	{
		int x, y, max, i;
		dboolean lumps_missing;

		M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Float));

		if(currentMenu->routine)
			currentMenu->routine(); // call Draw routine

		if(raven)
		{
			MN_Drawer();
			V_EndUIDraw();
			return;
		}

		// DRAW MENU

		x = currentMenu->x;
		y = currentMenu->y;
		max = currentMenu->numitems;
		lumps_missing = M_MenuHasMissingRequiredLumps(currentMenu);

		for(i = 0; i < max; i++)
		{
			const menuitem_t* item = &currentMenu->menuitems[i];
			ColorRange color = M_HighlightColor(M_MouseHovered(i), item->color);
			PatchTranslation flags = PatchTranslation::Stretch | M_AddColorFlag(color);

			if(!lumps_missing && item->name[0] && !M_OptionalLumpMissing(item))
				V_DrawNamePatch(x, y, 0, item->name, color, static_cast<PatchTranslation>(flags));
			else if(item->alttext)
				M_WriteText(x, y + 8 - (M_StringHeight(item->alttext) / 2),
					item->alttext, color);

			y += LineHeight;
		}

		// DRAW SKULL
		if(max > 0)
			// CPhipps - patch drawing updated
			V_DrawNamePatch(x + SkullXOffset, currentMenu->y - 5 + itemOn*LineHeight, 0,
			skullName[whichSkull], ColorRange::Default, PatchTranslation::Stretch);
	}

	V_EndUIDraw();
}

void M_ChangeMenu(menu_t* menudef, MenuActive mnact)
{
	if(menudef && menudef != currentMenu)
	{
		M_MouseClearMainHover();
		M_MouseClearTabHover();
	}

	if(menudef)
		currentMenu = menudef;

	if(mnact != MenuActive::NoChange)
		menuactive = mnact;

	if(mnact == MenuActive::Inactive)
	{
		M_MouseClearMainHover();
		M_MouseClearTabHover();
		M_MouseResetButtons();
	}

	if(mnact > MenuActive::Inactive && gamestate == GameState::Level)
		dsda_TrackFeature(FeatureFlag::Menu);

	if(SDL_IsTextInputActive())
	{
		if(!(currentMenu && (currentMenu->flags & MenuFlag::TextInput) != MenuFlag{}))
			SDL_StopTextInput();
	}
	else if(currentMenu && (currentMenu->flags & MenuFlag::TextInput) != MenuFlag{})
		SDL_StartTextInput();
}

//
// M_ClearMenus
//
// Called when leaving the menu screens for the real world

void M_ClearMenus()
{
	M_ChangeMenu(&MainDef, static_cast<MenuActive>(MenuActive::Inactive));

	BorderNeedRefresh = true;
}

//
// M_SetupNextMenu
//
void M_SetupNextMenu(menu_t* menudef)
{
	M_ChangeMenu(menudef, static_cast<MenuActive>(MenuActive::NoChange));
	itemOn = currentMenu->lastOn;

	BorderNeedRefresh = true;

	current_page = 0;
	M_MouseClearTabHover();
}

/////////////////////////////
//
// M_Ticker
//
void M_Ticker()
{
	// The skull counter is also used for non-skull pointers
	if(--skullAnimCounter <= 0)
	{
		whichSkull ^= 1;
		skullAnimCounter = 8;
	}

	if(raven) return MN_Ticker();
}

/////////////////////////////
//
// Message Routines
//

static void M_StartMessage(const char* string, void (*const routine)(Confirmation response), const dboolean input)
{
	messageLastMenuActive = menuactive;
	messageToPrint = 1;
	messageString = string;
	messageRoutine = routine;
	messageNeedsInput = input;
	M_ChangeMenu(nullptr, static_cast<MenuActive>(MenuActive::Float));
}

static void M_StopMessage()
{
	M_ChangeMenu(NULL, messageLastMenuActive);
	messageToPrint = 0;
}

/////////////////////////////
//
// Thermometer Routines
//

//
// M_DrawThermo draws the thermometer graphic for Mouse Sensitivity,
// Sound Volume, etc.
//
// proff/nicolas 09/20/98 -- changed for hi-res
// CPhipps - patch drawing updated
//
static void M_DrawThermo(int x, int y, int thermWidth, int thermRange, int thermDot, ColorRange color)
{
	int xx;
	int i;
	int dot_offset;
	PatchTranslation flags;

	if(raven) return MN_DrawSlider(x, y, thermWidth, thermRange, thermDot, color);

	// [AR] We check both if the item is selected and highlight
	// to include the label on the sound screen
	flags = PatchTranslation::Stretch | M_AddColorFlag(color);

	xx = x;
	V_DrawNamePatch(xx, y, 0, "M_THERML", color, static_cast<PatchTranslation>(flags));
	xx += 8;
	for(i = 0; i < thermWidth; i++)
	{
		V_DrawNamePatch(xx, y, 0, "M_THERMM", color, static_cast<PatchTranslation>(flags));
		xx += 8;
	}
	V_DrawNamePatch(xx, y, 0, "M_THERMR", color, static_cast<PatchTranslation>(flags));

	if(thermDot >= thermRange)
	{
		thermDot = thermRange - 1;
	}

	dot_offset = 8 * thermDot * thermWidth / thermRange;
	dot_offset -= thermRange / thermWidth;
	V_DrawNamePatch(x + 8 + dot_offset, y, 0, "M_THERMO", color, static_cast<PatchTranslation>(flags));
}

static void M_DrawThermoSmall(int x, int y, int thermWidth, int thermRange, int thermDot, const setup_menu_t* setup_item)
{
	dboolean selected = (setup_item->m_flags & SetupFlag::Highlight) != SetupFlag{};
	ColorRange color = M_ItemDisabled(setup_item) ? ColorRange::Darken : M_HighlightColor(selected, ColorRange::Default);

	M_DrawThermo(x, y, thermWidth, thermRange, thermDot, color);
}

void M_DrawThermoBig(int x, int y, int thermWidth, int thermRange, int thermDot, int menu_item)
{
	dboolean highlight = (itemOn == menu_item) && M_MouseHovered(menu_item);
	ColorRange color = M_HighlightColor(highlight, ColorRange::Default);

	M_DrawThermo(x, y, thermWidth, thermRange, thermDot, color);
}

//
// Draw an empty cell in the thermometer
//

static void M_DrawEmptyCell(menu_t* menu, int item)
{
	// CPhipps - patch drawing updated
	V_DrawNamePatch(menu->x - 10, menu->y+item*LineHeight - 1, 0,
		"M_CELL1", ColorRange::Default, PatchTranslation::Stretch);
}

//
// Draw a full cell in the thermometer
//

static void M_DrawSelCell(menu_t* menu, int item)
{
	// CPhipps - patch drawing updated
	V_DrawNamePatch(menu->x - 10, menu->y+item*LineHeight - 1, 0,
		"M_CELL2", ColorRange::Default, PatchTranslation::Stretch);
}

/////////////////////////////
//
// String-drawing Routines
//

//
// Find string width from menu_font chars
//

static int M_StringWidth(const char* string)
{
	int i, c, w = 0;
	for(i = 0; (size_t)i < strlen(string); i++)
		w += (c = toupper(string[i]) - HU_FONTSTART) < 0 || c >= HU_FONTSIZE ? menu_font->space_width : menu_font->font[c].width;
	return w;
}

//
//    Find string height from menu_font chars
//

static int M_StringHeight(const char* string)
{
	int i, h = menu_font->height;
	for(i = 0; string[i]; i++) // killough 1/31/98
		if(string[i] == '\n')
			h += menu_font->line_height;
	return h;
}

//
//    Write a string using the menu_font
//
static void M_WriteText(int x, int y, const char* string, ColorRange cm)
{
	int w;
	const char* ch;
	int c;
	int cx;
	int cy;
	PatchTranslation flags;

	ch = string;
	cx = x;
	cy = y;

	flags = PatchTranslation::Stretch | M_AddColorFlag(cm);

	while(1)
	{
		c = *ch++;
		if(!c)
			break;
		if(c == '\n')
		{
			cx = x;
			cy += 12;
			continue;
		}

		c = toupper(c) - HU_FONTSTART;
		if(c < 0 || c >= HU_FONTSIZE)
		{
			cx += 4;
			continue;
		}

		w = menu_font->font[c].width;
		if(cx + w > BaseWidth)
			break;
		// proff/nicolas 09/20/98 -- changed for hi-res
		// CPhipps - patch drawing updated
		V_DrawNumPatch(cx, cy, 0, menu_font->font[c].lumpnum, cm, static_cast<PatchTranslation>(flags));
		cx += w;
	}
}

static void M_DrawTitle(int y, const char* text, ColorRange cm)
{
	if(raven) return MN_DrawTitle(y, text, cm);

	M_WriteText(160 - (M_StringWidth(text) / 2),
		y + 8 - (M_StringHeight(text) / 2), // assumes patch height 16
		text, cm);
}

/////////////////////////////
//
// Initialization Routines to take care of one-time setup
//

//
// M_Init
//
void M_Init()
{
	if(raven) MN_Init();

	M_LoadTextColors();
	M_LoadMenuFont();

	M_ChangeMenu(&MainDef, static_cast<MenuActive>(MenuActive::Inactive));
	itemOn = currentMenu->lastOn;
	whichSkull = 0;
	skullAnimCounter = 10;
	messageToPrint = 0;
	messageString = nullptr;
	messageLastMenuActive = menuactive;

	M_InitExtendedHelp(); // init extended help screens // phares 3/30/98

	// Here we could catch other version dependencies,
	//  like HELP1/2, and four episodes.

	//
	// Raven code moved to MN_Init() for
	// Heretic / Hexen 3-4 screen support.
	if(!raven)
	{
		if(gamemode == GameMode::Commercial)
		{
			// This is used because DOOM 2 had only one HELP
			//  page. I use CREDIT as second page now, but
			//  kept this hack for educational purposes.

			// "Help" and "ReadMe!" now use the same
			// routine to match Vanilla routines.
			MainDef.y += 8;
			ReadDef1.routine = M_DrawReadThis2;
			ReadDef1.x = 330;
			ReadDef1.y = 165;

			// Allowed "Read Me!" in commerical gamemodes
			// by default if Extended Help screens are found.
			//
			// Otherwise remove "Read Me!" menu option
			if(!extended_help_count)
			{
				MainMenu[std::to_underlying(MainItem::ReadThis)] = MainMenu[std::to_underlying(MainItem::QuitDoom)];
				MainDef.numitems = static_cast<int16_t>(std::to_underlying(MainItem::QuitDoom));
				ReadMenu1[0].routine = M_FinishReadThis;
			}
		}
		else
		{
			// Episode 2 and 3 are handled,
			//  branching to an ad screen.

			// killough 2/21/98: Fix registered Doom help screen
			// killough 10/98: moved to second screen, moved up to the top

			// If shareware or PWAD HELP2, use ad screen (w/ offset)
			// with HELP1 screen, else cut to only HELP1 screen
			if(pwad_help2_check || gamemode == GameMode::Shareware)
				ReadDef1.y = 15;
			else
			{
				ReadDef1.routine = M_DrawReadThis2;
				if(!extended_help_count)
					ReadMenu1[0].routine = M_FinishReadThis;
			}
		}
	}

	//e6y
	M_ChangeSpeed();
	M_ChangeSkyMode();
	M_ChangeFOV();

	M_ChangeDemoSmoothTurns();

	M_ChangeMapTextured();
	M_ChangeMapMultisamling();

	M_ChangeStretch();

	M_ChangeMIDIPlayer();
}

//
// End of General Routines
//
/////////////////////////////////////////////////////////////////////////////
