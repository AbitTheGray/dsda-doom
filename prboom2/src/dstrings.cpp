// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *   Globally defined strings.
 */

#include "dstrings.hpp"
#include "d_deh.hpp"

static const char* debug_quit_msg = "THIS IS NO MESSAGE!\nPage intentionally left blank.";

// killough 1/18/98: remove hardcoded limit, add const:
const char** endmsg[] =
{
	// DOOM1
	&current_game_text[GameTextId::QuitMessage],
	&current_game_text[GameTextId::QuitMessage1], // "please don't leave, there's more\ndemons to toast!",
	&current_game_text[GameTextId::QuitMessage2], // "let's beat it -- this is turning\ninto a bloodbath!",
	&current_game_text[GameTextId::QuitMessage3], // "i wouldn't leave if i were you.\ndos is much worse.",
	&current_game_text[GameTextId::QuitMessage4], // "you're trying to say you like dos\nbetter than me, right?",
	&current_game_text[GameTextId::QuitMessage5], // "don't leave yet -- there's a\ndemon around that corner!",
	&current_game_text[GameTextId::QuitMessage6], // "ya know, next time you come in here\ni'm gonna toast ya.",
	&current_game_text[GameTextId::QuitMessage7], // "go ahead and leave. see if i care.",  // 1/15/98 killough

	// QuitDOOM II messages
	&current_game_text[GameTextId::QuitMessage8],  // "you want to quit?\nthen, thou hast lost an eighth!",
	&current_game_text[GameTextId::QuitMessage9],  // "don't go now, there's a \ndimensional shambler waiting\nat the dos prompt!",
	&current_game_text[GameTextId::QuitMessage10], // "get outta here and go back\nto your boring programs.",
	&current_game_text[GameTextId::QuitMessage11], // "if i were your boss, i'd \n deathmatch ya in a minute!",
	&current_game_text[GameTextId::QuitMessage12], // "look, bud. you leave now\nand you forfeit your body count!",
	&current_game_text[GameTextId::QuitMessage13], // "just leave. when you come\nback, i'll be waiting with a bat.",
	&current_game_text[GameTextId::QuitMessage14], // "you're lucky i don't smack\nyou for thinking about leaving.",  // 1/15/98 killough

	// FinalDOOM?

	// Internal debug. Different style, too.
	&debug_quit_msg, // 1/15/98 killough
};

// killough 1/18/98: remove hardcoded limit and replace with var (silly hack):
const size_t NUM_QUITMESSAGES = sizeof(endmsg) / sizeof(*endmsg) - 1;
