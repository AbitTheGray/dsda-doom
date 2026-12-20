// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *   Menu widget stuff, episode selection and such.
 */

#pragma once

#include <stdint.h>

// declared in dsda/input.hpp; the fixed underlying type makes this enough
enum struct InputId : int32_t;

#include <stdint.h>

// declared in v_video.hpp; the fixed underlying type makes this enough
enum struct ColorRange : int32_t;

// declared in doomdef.hpp; the fixed underlying type makes this enough
enum struct KeyCode : int32_t;

// declared in doomstat.hpp; the fixed underlying type makes this enough
enum struct MenuActive : int32_t;

#include "d_event.hpp"
#include "dsda/configuration.hpp"

// setup_menu_t::m_flags - what an item on a Setup Screen is and how it is shown.
// They can be OR'ed together where appropriate.
enum struct SetupFlag : uint32_t
{
	Highlight = Bit<uint32_t>(0u), // Cursor is sitting on this item
	Select = Bit<uint32_t>(1u), // We're changing this item
	Title = Bit<uint32_t>(2u), // Title item
	YesNo = Bit<uint32_t>(3u), // Yes or No item
	TextColor = Bit<uint32_t>(4u), // Message color
	Color = Bit<uint32_t>(5u), // Automap color
	Label = Bit<uint32_t>(6u),
	SelectedColor = Bit<uint32_t>(7u), // Drawn in the edit color without being selected
	Prev = Bit<uint32_t>(8u), // Previous menu exists
	Next = Bit<uint32_t>(9u), // Next menu exists
	Input = Bit<uint32_t>(10u), // Composite input binding
	Weapon = Bit<uint32_t>(11u), // Weapon #
	Number = Bit<uint32_t>(12u), // Numerical item
	Skip = Bit<uint32_t>(13u), // Cursor can't land here
	Keep = Bit<uint32_t>(14u), // Don't swap key out
	End = Bit<uint32_t>(15u), // Last item in list (dummy)
	LevelWarning = Bit<uint32_t>(16u), // killough 8/30/98: Always warn about pending change
	NoSelect = Bit<uint32_t>(17u),
	Center = Bit<uint32_t>(18u),
	File = Bit<uint32_t>(19u), // killough 10/98: Filenames
	LeftJustify = Bit<uint32_t>(20u), // killough 10/98: items which are left-justified
	Credit = Bit<uint32_t>(21u), // killough 10/98: credit
	Thermo = Bit<uint32_t>(22u), // Slider for choosing a value
	Choice = Bit<uint32_t>(23u), // this item has several values
	Name = Bit<uint32_t>(24u),
	ResetY = Bit<uint32_t>(25u),
	StringChoice = Bit<uint32_t>(26u), // A Choice stored as a string config (need to refactor things...)
	NoClear = Bit<uint32_t>(27u),
	Disabled = Bit<uint32_t>(28u), // disabled / darken options
	Function = Bit<uint32_t>(29u), // Selecting the item runs its `action`

	// The set of items whose description should be displayed.
	ShowDesc = Label | Title | YesNo | TextColor | Color | Prev | Next | Input | Weapon | Number | File | Credit | Choice | Function | Thermo | Name,
	// The set of items whose setting should be displayed.
	ShowSet = YesNo | TextColor | Color | Input | Weapon | Number | File | Choice | Function | Thermo | Name,
	// The set of items whose settings are strings -- killough 10/98.
	String = File | Name,
	// The set of items whose var field points to default array.
	HasDefPtr = String | YesNo | Number | Weapon | Color | TextColor | Choice,
};
ENUM_FLAGS_FUNC(SetupFlag)

// What a menu input asks for, whichever key, mouse or controller button produced it.
// "No action" is an empty std::optional<MenuAction>.
enum struct MenuAction : uint8_t
{
	Left,
	Right,
	Up,
	Down,
	Backspace,
	Enter,
	Escape,
	Clear,
};

// Flags of a menu (menu_t) or of one of its items (menuitem_t).
enum struct MenuFlag : uint8_t
{
	TextInput = Bit<uint8_t>(0u),
	OptLump = Bit<uint8_t>(1u), // [Nugget] Optional graphic lump
};
ENUM_FLAGS_FUNC(MenuFlag)

// How dark the screen behind a menu or the automap overlay gets: the number of the colormap that draws it.
inline constexpr int32_t FullShade = 20;
// The size of a savegame's description in characters, its terminating null included; a savegame starts with it.
inline constexpr int32_t SaveStringSize = 24;

#ifdef __cplusplus
extern "C"
{
#endif

//
// MENUS
//
// Called by main loop,
// saves config file and calls I_Quit when user exits.
// Even when the menu is not displayed,
// this can resize the view and change game parameters.
// Does all the real work of the menu interaction.

dboolean M_Responder(event_t* ev);

dboolean fadeBG();
dboolean M_MenuIsShaded();
void M_ShadedScreen(int scrn);

// Called by main loop,
// only used for menu (skull cursor) animation.

void M_Ticker();

// Called by main loop,
// draws the menus directly into the screen buffer.

void M_Drawer();

// Called by D_DoomMain,
// loads the config file.

void M_Init();

// Called by intro code to force menu up upon a keypress,
// does nothing if menu is already up.

void M_StartControlPanel();

void M_ForcedLoadGame(const char* msg); // killough 5/15/98: forced loadgames

void M_ResetMenu(); // killough 11/98: reset main menu ordering

void M_DrawCredits();
void M_DrawCreditsDynamic(); // killough 11/98

void M_DrawTabs(const char** pages, int m, int y);

// Big Thermo (for Raven)
void M_DrawThermoBig(int x, int y, int thermWidth, int thermRange, int thermDot, int menu_item);

enum struct SaveOrLoadMenu : int32_t
{
	Load,
	Save,
};

// Save / Load Highlights
dboolean M_FileBoxSelected(SaveOrLoadMenu menu, int item);
ColorRange M_FileTextColor(SaveOrLoadMenu menu, int item);

// Menu Highlights
dboolean M_MouseHovered(int index);
ColorRange M_HighlightColor(dboolean highlight, ColorRange color);
PatchTranslation M_AddColorFlag(ColorRange color);

/****************************
 *
 * The setup_group enum is used to show which 'groups' keys fall into so
 * that you can bind a key differently in each 'group'.
 * It also applies behaviour to other types of settings.
 */

enum struct SetupGroup : int32_t
{
	Null, // Has no meaning; not applicable
	Screen, // A key can not be assigned to more than one action
	Map,  // in the same group. A key can be assigned to one
	Menu, // action in one group, and another action in another.
	Build,

	Conf, // migrate to new config process
};

/****************************
 *
 * phares 4/17/98:
 * State definition for each item.
 * This is the definition of the structure for each setup item. Not all
 * fields are used by all items.
 *
 * A setup screen is defined by an array of these items specific to
 * that screen.
 *
 * killough 11/98:
 *
 * Restructured to allow simpler table entries,
 * and to Xref with defaults[] array in m_misc.c.
 * Moved from m_menu.c to m_menu.h so that m_misc.c can use it.
 */

typedef struct setup_menu_s
{
	const char* m_text;  /* text to display */
	SetupFlag m_flags;   /* phares 4/17/98: flag bits (SetupFlag) */
	SetupGroup m_group; /* Group */
	short m_x;           /* screen x position (left is 0) */
	ConfigId config_id;
	InputId input;              // composite input identifier
	const char** selectstrings; /* list of strings for choice value */
	struct setup_menu_s* menu;  /* next or prev menu */
	void (*action)();           // what a `SetupFlag::Function` item does
} setup_menu_t;

//
// MENU TYPEDEFS
//

enum struct MenuItemType : int32_t
{
	Skip = -1,
	Inactive,
	Action,
	Thermo,
};

typedef struct
{
	MenuItemType status;
	char name[10];

	// choice = menu item #.
	// if status = M_ITEM_THERMO,
	//   choice=0:leftarrow,1:rightarrow
	void (*routine)(int choice);
	KeyCode alphaKey; // hotkey in menu
	const char* alttext;
	ColorRange color;
	MenuFlag flags;
} menuitem_t;

typedef struct menu_s
{
	short numitems;          // # of menu items
	struct menu_s* prevMenu; // previous menu
	menuitem_t* menuitems;   // menu items
	void (*routine)();       // draw routine
	short x;
	short y;      // x,y of menu
	short lastOn; // last item user was on in menu
	MenuFlag flags;
} menu_t;


void M_SetupNextMenu(menu_t* menudef);
void M_DrawDelVerify();
void M_ChangeMessages();
void M_LeaveSetupMenu();
void M_ClearMenus();

extern dboolean delete_verify;

dboolean M_ConsoleOpen();

void M_AutoSave();
void M_QuitDOOM(int choice);
void M_ChangeDemoSmoothTurns();
void M_ChangeVideoMode();
void M_ChangeFullScreen();
void M_ChangeMenu(menu_t* menudef, MenuActive mnact);
void M_NewGame(int choice);
void M_Options(int choice);
void M_LoadGame(int choice);
void M_SaveGame(int choice);

#ifdef __cplusplus
}
#endif

extern int saveStringEnter;
extern int saveSlot;
extern dboolean inhelpscreens;
extern dboolean BorderNeedRefresh;
extern char savegamestrings[10][SaveStringSize];
extern short itemOn;
extern menu_t* currentMenu;
extern menu_t MainDef;
extern menu_t EpiDef;
extern const char* saves_pages[];
extern menu_t LoadDef;
extern menu_t SaveDef;
extern menu_t OptionsDef;
extern menuitem_t SoundMenu[];
extern menu_t SoundDef;
extern menu_t ExtHelpDef;
extern menu_t SkillDef;
