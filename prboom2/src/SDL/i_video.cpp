// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *  DOOM graphics stuff for SDL
 */

#include <array>
#include <iterator>
#include <utility>

#include <SDL_render.h>
#include <SDL_video.h>
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN 1
#endif
#include <windows.h>
#endif // _WIN32

#include <stdlib.h>

#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

#include "m_menu.hpp"
#include "SDL.h"
//e6y
#ifdef _WIN32
#include <SDL_syswm.h>
#endif

#include "doomstat.hpp"
#include "doomdef.hpp"
#include "doomtype.hpp"
#include "v_video.hpp"
#include "r_draw.hpp"
#include "r_things.hpp"
#include "r_plane.hpp"
#include "r_main.hpp"
#include "f_wipe.hpp"
#include "d_main.hpp"
#include "d_event.hpp"
#include "d_deh.hpp"
#include "i_video.hpp"
#include "i_capture.hpp"
#include "z_zone.hpp"
#include "s_sound.hpp"
#include "sounds.hpp"
#include "w_wad.hpp"
#include "st_stuff.hpp"
#include "am_map.hpp"
#include "g_game.hpp"
#include "lprintf.hpp"
#include "i_system.hpp"
#include "gl_struct.hpp"

#include "e6y.hpp"//e6y
#include "i_main.hpp"

#include "dsda/args.hpp"
#include "dsda/configuration.hpp"
#include "dsda/game_controller.hpp"
#include "dsda/palette.hpp"
#include "dsda/pause.hpp"
#include "dsda/settings.hpp"
#include "dsda/skip.hpp"
#include "dsda/time.hpp"
#include "dsda/gl/render_scale.hpp"

//e6y: new mouse code
static SDL_Cursor* cursors[2] = {nullptr, nullptr};

dboolean window_focused;

// Window resize state.
static void ApplyWindowResize(SDL_Event* resize_event);

static void ActivateMouse();
static void DeactivateMouse();
//static int AccelerateMouse(int val);
static void UpdatePlaybackMouseTimer();
static void I_ReadMouse();
static dboolean MouseIsInWindow();
static dboolean MouseShouldBeGrabbed();
static void UpdateFocus();

int desired_fullscreen;
int exclusive_fullscreen;
static SDL_Surface* screen;
static SDL_Surface* buffer;
SDL_Window* sdl_window;
SDL_Renderer* sdl_renderer;
static SDL_Texture* sdl_texture;
static SDL_GLContext sdl_glcontext;
static unsigned int windowid = 0;
static SDL_Rect src_rect = {0, 0, 0, 0};      // Drawn pixels, independent of window size
SDL_Rect window_rect = {0, 0, 0, 0};   // Physical window
SDL_Rect renderer_rect = {0, 0, 0, 0}; // The window, but with HiDPI accounted
SDL_Rect viewport_rect = {0, 0, 0, 0}; // The renderer, but without the black bars

SDL_Window* I_GetSDLWindow()
{
	return sdl_window;
}

SDL_Renderer* I_GetSDLRenderer()
{
	return sdl_renderer;
}

////////////////////////////////////////////////////////////////////////////
// Input code

// Mouse handling
static dboolean mouse_enabled; // usemouse, but can be overriden by -nomouse
int mouse_hide_timer = 0;

/////////////////////////////////////////////////////////////////////////////////
// Keyboard handling

// Vanilla keymap taken from chocolate-doom and adjusted for prboom-plus
static constexpr std::array k_vanillaScancodeKeys =
{
	KeyCode::None, KeyCode::None, KeyCode::None, KeyCode::None, KeyCode::A, // 0-9
	KeyCode::B, KeyCode::C, KeyCode::D, KeyCode::E, KeyCode::F,
	KeyCode::G, KeyCode::H, KeyCode::I, KeyCode::J, KeyCode::K, // 10-19
	KeyCode::L, KeyCode::M, KeyCode::N, KeyCode::O, KeyCode::P,
	KeyCode::Q, KeyCode::R, KeyCode::S, KeyCode::T, KeyCode::U, // 20-29
	KeyCode::V, KeyCode::W, KeyCode::X, KeyCode::Y, KeyCode::Z,
	KeyCode::Digit1, KeyCode::Digit2, KeyCode::Digit3, KeyCode::Digit4, KeyCode::Digit5, // 30-39
	KeyCode::Digit6, KeyCode::Digit7, KeyCode::Digit8, KeyCode::Digit9, KeyCode::Digit0,
	KeyCode::Enter, KeyCode::Escape, KeyCode::Backspace, KeyCode::Tab, KeyCode::Space, // 40-49
	KeyCode::Minus, KeyCode::Equals, KeyCode::LeftBracket, KeyCode::RightBracket, KeyCode::Backslash,
	KeyCode::Backslash, KeyCode::Semicolon, KeyCode::Apostrophe, KeyCode::Grave, KeyCode::Comma, // 50-59
	KeyCode::Period, KeyCode::Slash, KeyCode::CapsLock, KeyCode::F1, KeyCode::F2,
	KeyCode::F3, KeyCode::F4, KeyCode::F5, KeyCode::F6, KeyCode::F7, // 60-69
	KeyCode::F8, KeyCode::F9, KeyCode::F10, KeyCode::F11, KeyCode::F12, KeyCode::PrintScreen,
	KeyCode::ScrollLock, KeyCode::Pause, KeyCode::Insert, KeyCode::Home, // 70-79
	KeyCode::PageUp, KeyCode::Delete, KeyCode::End, KeyCode::PageDown, KeyCode::RightArrow,
	KeyCode::LeftArrow, KeyCode::DownArrow, KeyCode::UpArrow, // 80-89
	KeyCode::NumLock, KeyCode::KeypadDivide,
	KeyCode::KeypadMultiply, KeyCode::KeypadMinus, KeyCode::KeypadPlus,
	KeyCode::KeypadEnter, KeyCode::Keypad1, KeyCode::Keypad2, KeyCode::Keypad3,
	KeyCode::Keypad4, KeyCode::Keypad5, KeyCode::Keypad6, // 90-99
	KeyCode::Keypad7, KeyCode::Keypad8, KeyCode::Keypad9, KeyCode::Keypad0,
	KeyCode::KeypadPeriod, KeyCode::None, KeyCode::None, KeyCode::None, KeyCode::Equals, // 100-103
};

// Map keys like vanilla doom
static KeyCode VanillaTranslateKey(SDL_Keysym* key)
{
	KeyCode rc = KeyCode::None;
	const int sc = key->scancode;

	if(sc > 3 && sc < std::ssize(k_vanillaScancodeKeys))
		rc = k_vanillaScancodeKeys[sc];

	// Key is mapped..
	if(rc != KeyCode::None)
		return rc;

	switch(sc)
	{
		// Code (Ctrl/Shift/Alt) from scancode.
		case SDL_SCANCODE_LSHIFT:
		case SDL_SCANCODE_RSHIFT:
			return KeyCode::Shift;

		case SDL_SCANCODE_LCTRL:
		case SDL_SCANCODE_RCTRL:
			return KeyCode::Ctrl;

		case SDL_SCANCODE_LALT:
		case SDL_SCANCODE_RALT:
		case SDL_SCANCODE_LGUI:
		case SDL_SCANCODE_RGUI:
			return KeyCode::Alt;

		// Default to the symbolic key (outside of vanilla keys)
		default:
			return static_cast<KeyCode>(key->sym);
	}
}

//
//  Translates the key currently in key
//

static KeyCode I_TranslateKey(SDL_Keysym* key)
{
	KeyCode rc = KeyCode::None;

	if(dsda_IntConfig(ConfigId::VanillaKeymap))
		return VanillaTranslateKey(key);

	switch(key->sym)
	{
		case SDLK_LEFT: rc = KeyCode::LeftArrow; break;
		case SDLK_RIGHT: rc = KeyCode::RightArrow; break;
		case SDLK_DOWN: rc = KeyCode::DownArrow; break;
		case SDLK_UP: rc = KeyCode::UpArrow; break;
		case SDLK_ESCAPE: rc = KeyCode::Escape; break;
		case SDLK_RETURN: rc = KeyCode::Enter; break;
		case SDLK_TAB: rc = KeyCode::Tab; break;
		case SDLK_F1: rc = KeyCode::F1; break;
		case SDLK_F2: rc = KeyCode::F2; break;
		case SDLK_F3: rc = KeyCode::F3; break;
		case SDLK_F4: rc = KeyCode::F4; break;
		case SDLK_F5: rc = KeyCode::F5; break;
		case SDLK_F6: rc = KeyCode::F6; break;
		case SDLK_F7: rc = KeyCode::F7; break;
		case SDLK_F8: rc = KeyCode::F8; break;
		case SDLK_F9: rc = KeyCode::F9; break;
		case SDLK_F10: rc = KeyCode::F10; break;
		case SDLK_F11: rc = KeyCode::F11; break;
		case SDLK_F12: rc = KeyCode::F12; break;
		case SDLK_BACKSPACE: rc = KeyCode::Backspace; break;
		case SDLK_DELETE: rc = KeyCode::Delete; break;
		case SDLK_INSERT: rc = KeyCode::Insert; break;
		case SDLK_PAGEUP: rc = KeyCode::PageUp; break;
		case SDLK_PAGEDOWN: rc = KeyCode::PageDown; break;
		case SDLK_HOME: rc = KeyCode::Home; break;
		case SDLK_END: rc = KeyCode::End; break;
		case SDLK_PAUSE: rc = KeyCode::Pause; break;
		case SDLK_EQUALS: rc = KeyCode::Equals; break;
		case SDLK_MINUS: rc = KeyCode::Minus; break;
		case SDLK_KP_0: rc = KeyCode::Keypad0; break;
		case SDLK_KP_1: rc = KeyCode::Keypad1; break;
		case SDLK_KP_2: rc = KeyCode::Keypad2; break;
		case SDLK_KP_3: rc = KeyCode::Keypad3; break;
		case SDLK_KP_4: rc = KeyCode::Keypad4; break;
		case SDLK_KP_5: rc = KeyCode::Keypad5; break;
		case SDLK_KP_6: rc = KeyCode::Keypad6; break;
		case SDLK_KP_7: rc = KeyCode::Keypad7; break;
		case SDLK_KP_8: rc = KeyCode::Keypad8; break;
		case SDLK_KP_9: rc = KeyCode::Keypad9; break;
		case SDLK_KP_PLUS: rc = KeyCode::KeypadPlus; break;
		case SDLK_KP_MINUS: rc = KeyCode::KeypadMinus; break;
		case SDLK_KP_DIVIDE: rc = KeyCode::KeypadDivide; break;
		case SDLK_KP_MULTIPLY: rc = KeyCode::KeypadMultiply; break;
		case SDLK_KP_ENTER: rc = KeyCode::KeypadEnter; break;
		case SDLK_KP_PERIOD: rc = KeyCode::KeypadPeriod; break;
		case SDLK_LSHIFT:
		case SDLK_RSHIFT: rc = KeyCode::Shift; break;
		case SDLK_LCTRL:
		case SDLK_RCTRL: rc = KeyCode::Ctrl; break;
		case SDLK_LALT:
		case SDLK_RALT: rc = KeyCode::Alt; break;
		case SDLK_CAPSLOCK: rc = KeyCode::CapsLock; break;
		case SDLK_PRINTSCREEN: rc = KeyCode::PrintScreen; break;
		case SDLK_SCROLLLOCK: rc = KeyCode::ScrollLock; break;
		default: rc = static_cast<KeyCode>(key->sym); break;
	}

	return rc;
}

dboolean I_WindowFocused()
{
	return window_focused;
}

/////////////////////////////////////////////////////////////////////////////////
// Main input code

/* cph - pulled out common button code logic */
//e6y static
static int I_SDLtoDoomMouseState(Uint32 buttonstate)
{
	return 0
		| (buttonstate & SDL_BUTTON(1) ? 1 : 0)
		| (buttonstate & SDL_BUTTON(3) ? 2 : 0)
		| (buttonstate & SDL_BUTTON(2) ? 4 : 0)
		| (buttonstate & SDL_BUTTON(6) ? 8 : 0)
		| (buttonstate & SDL_BUTTON(7) ? 16 : 0)
		| (buttonstate & SDL_BUTTON(4) ? 32 : 0)
		| (buttonstate & SDL_BUTTON(5) ? 64 : 0)
		| (buttonstate & SDL_BUTTON(8) ? 128 : 0);
}

static void I_GetEvent()
{
	event_t event;

	SDL_Event SDLEvent;
	SDL_Event* Event = &SDLEvent;

	while(SDL_PollEvent(Event))
	{
		switch(Event->type)
		{
			case SDL_KEYDOWN:
#ifdef __APPLE__
				if(Event->key.keysym.mod & KMOD_GUI)
				{
					// Switch windowed<->fullscreen if pressed <Command-F>
					if(Event->key.keysym.sym == SDLK_f)
					{
						V_ToggleFullscreen();
						break;
					}
				}
#else
				if(Event->key.keysym.mod & KMOD_LALT)
				{
					// Prevent executing action on Alt-Tab
					if(Event->key.keysym.sym == SDLK_TAB)
					{
						break;
					}
					// Switch windowed<->fullscreen if pressed Alt-Enter
					else if(Event->key.keysym.sym == SDLK_RETURN ||
						Event->key.keysym.sym == SDLK_KP_ENTER)
					{
						V_ToggleFullscreen();
						break;
					}
					// Immediately exit on Alt+F4 ("Boss Key")
					else if(Event->key.keysym.sym == SDLK_F4)
					{
						I_SafeExit(0);
						break;
					}
				}
#endif
				event.type = EventType::KeyDown;
				event.data1.i = std::to_underlying(I_TranslateKey(&Event->key.keysym));
				D_PostEvent(&event);
				break;

			case SDL_KEYUP:
			{
				event.type = EventType::KeyUp;
				event.data1.i = std::to_underlying(I_TranslateKey(&Event->key.keysym));
				D_PostEvent(&event);
			}
			break;

			case SDL_MOUSEBUTTONDOWN:
			case SDL_MOUSEBUTTONUP:
				if(mouse_enabled && window_focused)
				{
					event.type = EventType::Mouse;
					event.data1.i = I_SDLtoDoomMouseState(SDL_GetMouseState(nullptr, nullptr));
					D_PostEvent(&event);
				}
				break;

			case SDL_MOUSEWHEEL:
				if(mouse_enabled && window_focused)
				{
					KeyCode mouseb;

					if(Event->wheel.y > 0)
						mouseb = KeyCode::MouseWheelUp;
					else if(Event->wheel.y < 0)
						mouseb = KeyCode::MouseWheelDown;
					else if(Event->wheel.x < 0)
						mouseb = KeyCode::MouseWheelLeft;
					else if(Event->wheel.x > 0)
						mouseb = KeyCode::MouseWheelRight;
					else
						mouseb = KeyCode::None;

					if(mouseb != KeyCode::None)
					{
						event.data1.i = std::to_underlying(mouseb);

						event.type = EventType::KeyDown;
						D_PostEvent(&event);

						event.type = EventType::KeyUp;
						D_PostEvent(&event);
					}
				}
				break;

			case SDL_CONTROLLERBUTTONDOWN:
			case SDL_CONTROLLERBUTTONUP:
				if(dsda_AllowGameController())
					dsda_PollGameControllerButtons();
				break;

			case SDL_TEXTINPUT:
				event.type = EventType::Text;
				event.text = Event->text.text;
				D_PostEvent(&event);
				break;

			case SDL_WINDOWEVENT:
				if(Event->window.windowID == windowid)
				{
					switch(Event->window.event)
					{
						case SDL_WINDOWEVENT_FOCUS_GAINED:
						case SDL_WINDOWEVENT_FOCUS_LOST:
						case SDL_WINDOWEVENT_MINIMIZED:
						case SDL_WINDOWEVENT_MAXIMIZED:
						case SDL_WINDOWEVENT_RESTORED:
							UpdateFocus();
							break;
						case SDL_WINDOWEVENT_MOVED:
							// update mouse cursor position
							I_SetWindowRect();
							break;
						case SDL_WINDOWEVENT_SIZE_CHANGED:
							ApplyWindowResize(Event);
							break;
					}
				}
				break;

			case SDL_QUIT:
				S_StartOptionalSound(g_sfx_mnucls, g_sfx_swtchn, true);
				M_QuitDOOM(0);

			default:
				break;
		}
	}
}

//
// I_StartTic
//

void I_StartTic()
{
	I_GetEvent();

	// Moved here so that playback bar can shrink when mouse is outside window
	UpdatePlaybackMouseTimer();

	if(dsda_AllowMouse())
		I_ReadMouse();

	if(dsda_AllowGameController())
		dsda_PollGameController();
}

//
// I_StartFrame
//
void I_StartFrame()
{
}

static void I_FlushMousePosition()
{
	int x, y;

	SDL_GetRelativeMouseState(&x, &y);
}

void I_InitMouse()
{
	static Uint8 empty_cursor_data = 0;

	// check if the user wants to use the mouse
	mouse_enabled = dsda_IntConfig(ConfigId::UseMouse) && !dsda_Flag(ArgId::Nomouse);

	SDL_PumpEvents();

	// Save the default cursor so it can be recalled later
	cursors[0] = SDL_GetCursor();
	// Create an empty cursor
	cursors[1] = SDL_CreateCursor(&empty_cursor_data, &empty_cursor_data, 8, 1, 0, 0);

	I_FlushMousePosition();
}

//
// I_InitInputs
//

static void I_InitInputs()
{
	AccelChanging();
	I_InitMouse();
	dsda_InitGameController();
}

///////////////////////////////////////////////////////////
// Palette stuff.
//
static void I_UploadNewPalette(int pal, int force)
{
	// This is used to replace the current 256 colour cmap with a new one
	// Used by 256 colour PseudoColor modes

	static int cachedgamma;
	static size_t num_pals;
	dsda_playpal_t* playpal_data;

	if(V_IsOpenGLMode())
		return;

	playpal_data = dsda_PlayPalData(playpal_index);

	if((playpal_data->colours == nullptr) || (cachedgamma != usegamma) || force)
	{
		int pplump;
		int gtlump;
		const byte* palette;
		const byte* gtable;
		int i;

		pplump = W_GetNumForName(playpal_data->lump_name);
		gtlump = W_CheckNumForName2("GAMMATBL", LumpNamespace::Prboom);
		palette = (const byte*)W_LumpByNum(pplump);
		gtable = (const byte*)W_LumpByNum(gtlump) + 256 * (cachedgamma = usegamma);

		num_pals = W_LumpLength(pplump) / (3 * 256);
		num_pals *= 256;

		if(!playpal_data->colours)
		{
			// First call - allocate and prepare colour array
			playpal_data->colours =
				(SDL_Color*)Z_Malloc(sizeof(*playpal_data->colours) * num_pals);
		}

		// set the colormap entries
		for(i = 0; (size_t)i < num_pals; i++)
		{
			playpal_data->colours[i].r = gtable[palette[0]];
			playpal_data->colours[i].g = gtable[palette[1]];
			playpal_data->colours[i].b = gtable[palette[2]];
			palette += 3;
		}

		num_pals /= 256;
	}

#ifdef RANGECHECK
	if((size_t)pal >= num_pals)
		Log::Fatal("I_UploadNewPalette: Palette number out of range ({}>={})",
			pal, num_pals);
#endif

	SDL_SetPaletteColors(screen->format->palette, playpal_data->colours + 256 * pal, 0, 256);
}

//////////////////////////////////////////////////////////////////////////////
// Graphics API

void I_ShutdownGraphics()
{
	SDL_FreeCursor(cursors[1]);
	DeactivateMouse();
}

static dboolean queue_frame_capture;
static dboolean queue_screenshot;

void I_QueueFrameCapture()
{
	queue_frame_capture = true;
}

void I_QueueScreenshot()
{
	queue_screenshot = true;
}

void I_HandleCapture()
{
	if(queue_frame_capture)
	{
		I_CaptureFrame();
		queue_frame_capture = false;
	}

	if(queue_screenshot)
	{
		M_ScreenShot();
		queue_screenshot = false;
	}
}

//
// I_FinishUpdate
//
static int newpal = 0;
#define NO_PALETTE_CHANGE 1000

void I_FinishUpdate()
{
	if(V_IsOpenGLMode())
	{
		// proff 04/05/2000: swap OpenGL buffers
		gld_Finish();
		return;
	}

	if(SDL_MUSTLOCK(screen))
	{
		int h;
		byte* src;
		byte* dest;

		if(SDL_LockSurface(screen) < 0)
		{
			Log::Info("I_FinishUpdate: {}\n", SDL_GetError());
			return;
		}

		dest = (byte*)screen->pixels;
		src = screens[0].data;
		h = screen->h;
		for(; h > 0; h--)
		{
			memcpy(dest, src, SCREENWIDTH); //e6y
			dest += screen->pitch;
			src += screens[0].pitch;
		}

		SDL_UnlockSurface(screen);
	}

	/* Update the display buffer (flipping video pages if supported)
	* If we need to change palette, that implicitely does a flip */
	if(newpal != NO_PALETTE_CHANGE)
	{
		I_UploadNewPalette(newpal, false);
		newpal = NO_PALETTE_CHANGE;
	}

	// Blit from the paletted 8-bit screen buffer to the intermediate
	// 32-bit RGBA buffer that we can load into the texture.
	SDL_LowerBlit(screen, &src_rect, buffer, &src_rect);

	// Update the intermediate texture with the contents of the RGBA buffer.
	SDL_UpdateTexture(sdl_texture, &src_rect, buffer->pixels, buffer->pitch);

	// Make sure the pillarboxes are kept clear each frame.
	SDL_RenderClear(sdl_renderer);

	SDL_RenderCopy(sdl_renderer, sdl_texture, &src_rect, nullptr);

	I_HandleCapture();

	// Draw!
	SDL_RenderPresent(sdl_renderer);
}

//
// I_ScreenShot - moved to i_sshot.c
//

//
// I_SetPalette
//
void I_SetPalette(int pal)
{
	newpal = pal;
}

// I_PreInitGraphics

static void I_ShutdownSDL()
{
	if(sdl_glcontext) SDL_GL_DeleteContext(sdl_glcontext);
	if(screen) SDL_FreeSurface(screen);
	if(buffer) SDL_FreeSurface(buffer);
	if(sdl_texture) SDL_DestroyTexture(sdl_texture);
	if(sdl_renderer) SDL_DestroyRenderer(sdl_renderer);
	if(sdl_window) SDL_DestroyWindow(sdl_window);

	SDL_Quit();
	return;
}

void I_PreInitGraphics()
{
	int p;

	// Initialize SDL
	unsigned int flags = 0;
	if(!(dsda_Flag(ArgId::Nodraw) && dsda_Flag(ArgId::Nosound)))
		flags = SDL_INIT_VIDEO;
#ifdef PRBOOM_DEBUG
	flags |= SDL_INIT_NOPARACHUTE;
#endif

	p = SDL_Init(flags);
	if(p < 0)
	{
		Log::Fatal("Could not initialize SDL [{}]", SDL_GetError());
	}

	// `I_Quit` shows ENDOOM in a window and needs SDL for it.
	// When it goes to the terminal instead, the game window closes first.
	const dboolean endoom_export = dsda_IntConfig(ConfigId::ExportEndoom);

	I_AtExit(I_ShutdownSDL, true, "I_ShutdownSDL", endoom_export ? ExitPriority::Normal : ExitPriority::Last);
}

// e6y: resolution limitation is removed
static void I_InitBuffersRes()
{
	R_InitMeltRes();
	R_InitSpritesRes();
	R_InitBuffersRes();
	R_InitPlanesRes();
	R_InitVisplanesRes();
}

#define MAX_RESOLUTIONS_COUNT 128
const char* screen_resolutions_list[MAX_RESOLUTIONS_COUNT] = {nullptr};

//
// I_GetScreenResolution
// Get current resolution from the config variable (WIDTHxHEIGHT format)
// 640x480 if screen_resolution variable has wrong data
//
static void I_GetScreenResolution()
{
	int width, height;
	const char* screen_resolution;

	desired_screenwidth = 640;
	desired_screenheight = 480;

	screen_resolution = dsda_StringConfig(ConfigId::ScreenResolution);

	if(screen_resolution)
	{
		if(sscanf(screen_resolution, "%dx%d", &width, &height) == 2)
		{
			desired_screenwidth = width;
			desired_screenheight = height;
		}
	}
}

// make sure the canonical resolutions are always available
static const struct
{
	const int w, h;
} canonicals[] = {
	{640, 480},  // Doom 95
	{320, 240},  // Doom 95
	{1120, 400}, // 21:9
	{854, 400},  // 16:9
	{768, 400},  // 16:10
	{640, 400},  // MBF
	{560, 200},  // 21:9
	{426, 200},  // 16:9
	{384, 200},  // 16:10
	{320, 200},  // Vanilla Doom
};

static const int num_canonicals = sizeof(canonicals) / sizeof(*canonicals);

// [FG] sort resolutions by width first and height second
static int cmp_resolutions(const void* a, const void* b)
{
	const char* const * sa = (const char*const *)a;
	const char* const * sb = (const char*const *)b;

	int wa, wb, ha, hb;

	if(sscanf(*sa, "%dx%d", &wa, &ha) != 2) wa = ha = 0;
	if(sscanf(*sb, "%dx%d", &wb, &hb) != 2) wb = hb = 0;

	return (wa == wb) ? ha - hb : wa - wb;
}

static void I_AppendResolution(SDL_DisplayMode* mode, int* current_resolution_index, int* list_size)
{
	int i;
	char mode_name[256];


	snprintf(mode_name, sizeof(mode_name), "%dx%d", mode->w, mode->h);

	for(i = 0; i < *list_size; i++)
		if(!strcmp(mode_name, screen_resolutions_list[i]))
			return;

	screen_resolutions_list[*list_size] = Z_Strdup(mode_name);

	if(mode->w == desired_screenwidth && mode->h == desired_screenheight)
		*current_resolution_index = *list_size;

	(*list_size)++;
}

static void I_AppendCustomResolution(int* current_resolution_index, int* list_size)
{
	const char* custom_resolution;

	custom_resolution = dsda_StringConfig(ConfigId::CustomResolution);

	if(strlen(custom_resolution))
	{
		SDL_DisplayMode mode;

		if(sscanf(custom_resolution, "%4dx%4d", &mode.w, &mode.h) == 2)
		{
			I_AppendResolution(&mode, current_resolution_index, list_size);
		}
	}
}

//
// I_FillScreenResolutionsList
// Get all the supported screen resolutions
// and fill the list with them
//
static void I_FillScreenResolutionsList()
{
	int display_index = 0;
	SDL_DisplayMode mode;
	int i, list_size, current_resolution_index, count;
	char desired_resolution[256];

	// do it only once
	if(screen_resolutions_list[0])
	{
		return;
	}

	if(desired_screenwidth == 0 || desired_screenheight == 0)
	{
		I_GetScreenResolution();
	}

	// Don't call SDL_ListModes if SDL has not been initialized
	count = 0;
	if(!nodrawers)
		count = SDL_GetNumDisplayModes(display_index);

	list_size = 0;
	current_resolution_index = -1;

	// on success, SDL_GetNumDisplayModes() always returns at least 1
	if(count > 0)
	{
		// -2 for the desired resolution and for NULL
		count = MIN(count, MAX_RESOLUTIONS_COUNT - 2 - num_canonicals);

		for(i = count - 1 + num_canonicals; i >= 0; i--)
		{
			// make sure the canonical resolutions are always available
			if(i > count - 1)
			{
				// no hard-coded resolutions for mode-changing fullscreen
				if(exclusive_fullscreen)
					continue;

				mode.w = canonicals[i - count].w;
				mode.h = canonicals[i - count].h;
			}
			else
			{
				SDL_GetDisplayMode(display_index, i, &mode);
			}

			I_AppendResolution(&mode, &current_resolution_index, &list_size);
		}

		I_AppendCustomResolution(&current_resolution_index, &list_size);

		screen_resolutions_list[list_size] = nullptr;
	}

	snprintf(desired_resolution, sizeof(desired_resolution), "%dx%d", desired_screenwidth, desired_screenheight);

	// [FG] if the desired resolution not in the list, append it
	if(current_resolution_index == -1)
	{
		screen_resolutions_list[list_size] = Z_Strdup(desired_resolution);
		list_size++;
	}

	// [FG] sort the list
	SDL_qsort(screen_resolutions_list, list_size, sizeof(*screen_resolutions_list), cmp_resolutions);

	// [FG] find the desired resolution again
	for(i = 0; i < list_size; i++)
	{
		if(!strcmp(desired_resolution, screen_resolutions_list[i]))
		{
			current_resolution_index = i;
			break;
		}
	}

	screen_resolutions_list[list_size] = nullptr;
	// This code is inside of the onUpdate for screen resolution, so it must avoid recursion
	{

		dsda_HackStringConfig(ConfigId::ScreenResolution,
			screen_resolutions_list[current_resolution_index], false);
	}
}

// e6y
// It is a simple test of CPU cache misses.
static unsigned int I_TestCPUCacheMisses(int width, int height, unsigned int mintime)
{
	int i, k;
	char *s, *d, *ps, *pd;
	unsigned int tickStart;

	s = (char*)Z_Malloc(width * height);
	d = (char*)Z_Malloc(width * height);

	tickStart = SDL_GetTicks();
	k = 0;
	do
	{
		ps = s;
		pd = d;
		for(i = 0; i < height; i++)
		{
			pd[0] = ps[0];
			pd += width;
			ps += width;
		}
		k++;
	}
	while(SDL_GetTicks() - tickStart < mintime);

	Z_Free(d);
	Z_Free(s);

	return k;
}

// CPhipps -
// I_CalculateRes
// Calculates the screen resolution, possibly using the supplied guide
static void I_CalculateRes(int width, int height)
{
	SCREENWIDTH = width;
	SCREENHEIGHT = height;

	if(V_IsOpenGLMode())
	{
		SCREENPITCH = SCREENWIDTH;
	}
	else
	{
		unsigned int count1, count2;
		int pitch1, pitch2;

		// e6y
		// Trying to optimise screen pitch for reducing of CPU cache misses.
		// It is extremally important for wiping in software.
		// I have ~20x improvement in speed with using 1056 instead of 1024 on Pentium4
		// and only ~10% for Core2Duo
		if(nodrawers)
		{
			SCREENPITCH = ((width + 15) & ~15) + 32;
		}
		else
		{
			unsigned int mintime = 100;
			int w = (width + 15) & ~15;
			pitch1 = w;
			pitch2 = w + 32;

			count1 = I_TestCPUCacheMisses(pitch1, SCREENHEIGHT, mintime);
			count2 = I_TestCPUCacheMisses(pitch2, SCREENHEIGHT, mintime);

			Log::Debug("I_CalculateRes: trying to optimize screen pitch\n");
			Log::Debug(" test case for pitch={} is processed {} times for {} msec\n", pitch1, count1, mintime);
			Log::Debug(" test case for pitch={} is processed {} times for {} msec\n", pitch2, count2, mintime);

			SCREENPITCH = (count2 > count1 ? pitch2 : pitch1);

			Log::Debug(" optimized screen pitch is {}\n", SCREENPITCH);
		}
	}
}

static VideoMode I_GetModeFromString(const char* modestr)
{
	VideoMode mode;

	if(!stricmp(modestr, "gl"))
	{
		mode = VideoMode::OpenGl;
	}
	else if(!stricmp(modestr, "OpenGL"))
	{
		mode = VideoMode::OpenGl;
	}
	else
	{
		mode = VideoMode::Software;
	}

	return mode;
}

static VideoMode I_DesiredVideoMode()
{
	dsda_arg_t* arg;
	VideoMode mode;

	arg = dsda_Arg(ArgId::Vidmode);
	if(arg->found)
		mode = I_GetModeFromString(arg->value.v_string);
	else
		mode = I_GetModeFromString(dsda_StringConfig(ConfigId::Videomode));

	return mode;
}

// CPhipps -
// I_InitScreenResolution
// Sets the screen resolution
void I_InitScreenResolution()
{
	int i, w, h;
	char c, x;
	dsda_arg_t* arg;
	VideoMode mode;
	int init = (sdl_window == nullptr);

	I_GetScreenResolution();

	desired_fullscreen = dsda_IntConfig(ConfigId::UseFullscreen);

	if(init)
	{
		//e6y: ability to change screen resolution from GUI
		I_FillScreenResolutionsList();

		if(dsda_Flag(ArgId::Fullscreen))
			desired_fullscreen = 1;

		if(dsda_Flag(ArgId::Window))
			desired_fullscreen = 0;

		// Video stuff
		arg = dsda_Arg(ArgId::Width);
		if(arg->found)
			desired_screenwidth = arg->value.v_int;

		arg = dsda_Arg(ArgId::Height);
		if(arg->found)
			desired_screenheight = arg->value.v_int;

		// e6y
		// change the screen size for the current session only
		// syntax: -geom WidthxHeight[w|f]
		// examples: -geom 320x200f, -geom 640x480w, -geom 1024x768
		w = desired_screenwidth;
		h = desired_screenheight;

		arg = dsda_Arg(ArgId::Geometry);
		if(arg->found)
		{
			int count = sscanf(arg->value.v_string, "%d%c%d%c", &w, &x, &h, &c);

			// at least width and height must be specified
			// restoring original values if not
			if(count < 3 || tolower(x) != 'x')
			{
				w = desired_screenwidth;
				h = desired_screenheight;
			}
			else
			{
				if(count >= 4)
				{
					if(tolower(c) == 'w')
						desired_fullscreen = 0;
					if(tolower(c) == 'f')
						desired_fullscreen = 1;
				}
			}
		}
	}
	else
	{
		w = desired_screenwidth;
		h = desired_screenheight;
	}

	mode = I_DesiredVideoMode();

	V_InitMode(mode);

	I_CalculateRes(w, h);
	V_FreeScreens();

	// set first three to standard values
	for(i = 0; i < 3; i++)
	{
		screens[i].width = SCREENWIDTH;
		screens[i].height = SCREENHEIGHT;
		screens[i].pitch = SCREENPITCH;
	}

	// statusbar
	screens[4].width = SCREENWIDTH;
	screens[4].height = SCREENHEIGHT;
	screens[4].pitch = SCREENPITCH;

	I_InitBuffersRes();

	Log::Debug("I_InitScreenResolution: Using resolution {}x{}\n", SCREENWIDTH, SCREENHEIGHT);
}

//
// Set the window caption
//

void I_SetWindowCaption()
{
	SDL_SetWindowTitle(nullptr, PROJECT_NAME " " PROJECT_VERSION);
}

//
// Set the application icon
//

#include "icon.cpp"

void I_SetWindowIcon()
{
	static SDL_Surface* surface = nullptr;

	// do it only once, because of crash in SDL_InitVideoMode in SDL 1.3
	if(!surface)
	{
		surface = SDL_CreateRGBSurfaceFrom(icon_data,
			icon_w, icon_h, 32, icon_w * 4,
			0xff << 0, 0xff << 8, 0xff << 16, 0xff << 24);
	}

	if(surface)
	{
		SDL_SetWindowIcon(nullptr, surface);
	}
}

void I_InitGraphics()
{
	static int firsttime = 1;

	if(firsttime)
	{
		firsttime = 0;

		I_AtExit(I_ShutdownGraphics, true, "I_ShutdownGraphics", ExitPriority::Normal);
		Log::Debug("I_InitGraphics: {}x{}\n", SCREENWIDTH, SCREENHEIGHT);

		/* Set the video mode */
		I_UpdateVideoMode();

		//e6y: setup the window title
		I_SetWindowCaption();

		//e6y: set the application icon
		I_SetWindowIcon();

		/* Initialize the input system */
		I_InitInputs();

		//e6y: new mouse code
		UpdateFocus();
		UpdateGrab();
	}
}

void I_UpdateVideoMode()
{
	int init_flags = SDL_WINDOW_ALLOW_HIGHDPI;
	int screen_multiply;
	int render_vsync;
	int integer_scaling;
	const char* sdl_video_window_pos;
	int sdl_video_display_index;
	int x, y;
	const dboolean novsync = dsda_Flag(ArgId::Timedemo) ||
		dsda_Flag(ArgId::Fastdemo);

	exclusive_fullscreen = dsda_IntConfig(ConfigId::ExclusiveFullscreen) &&
		I_DesiredVideoMode() == VideoMode::Software;
	render_vsync = dsda_IntConfig(ConfigId::RenderVsync) && !novsync;
	sdl_video_window_pos = dsda_StringConfig(ConfigId::SdlVideoWindowPos);
	sdl_video_display_index = dsda_IntConfig(ConfigId::SdlVideoDisplayIndex);
	screen_multiply = dsda_IntConfig(ConfigId::RenderScreenMultiply);
	integer_scaling = dsda_IntConfig(ConfigId::IntegerScaling);

	if(sdl_window)
	{
		// video capturing cannot be continued with new screen settings
		I_CaptureFinish();

		if(V_IsOpenGLMode())
		{
			gld_CleanMemory();
			gld_CleanStaticMemory();
		}

		I_InitScreenResolution();

		if(sdl_glcontext) SDL_GL_DeleteContext(sdl_glcontext);
		if(screen) SDL_FreeSurface(screen);
		if(buffer) SDL_FreeSurface(buffer);
		if(sdl_texture) SDL_DestroyTexture(sdl_texture);
		if(sdl_renderer) SDL_DestroyRenderer(sdl_renderer);
		SDL_DestroyWindow(sdl_window);

		sdl_renderer = nullptr;
		sdl_window = nullptr;
		sdl_glcontext = nullptr;
		screen = nullptr;
		buffer = nullptr;
		sdl_texture = nullptr;
	}

	// Initialize SDL with this graphics mode
	if(V_IsOpenGLMode())
	{
		init_flags |= SDL_WINDOW_OPENGL;
	}

	// [FG] aspect ratio correction for the canonical video modes
	if((SCREENHEIGHT == 200 || SCREENHEIGHT == 400) && dsda_IntConfig(ConfigId::AspectRatioCorrection))
	{
		ACTUALHEIGHT = 6 * SCREENHEIGHT / 5;
	}
	else
	{
		ACTUALHEIGHT = SCREENHEIGHT;
	}

	x = SDL_WINDOWPOS_CENTERED_DISPLAY(sdl_video_display_index);
	y = SDL_WINDOWPOS_CENTERED_DISPLAY(sdl_video_display_index);
	if(sdl_video_window_pos)
	{
		int nx, ny;
		if(sscanf(sdl_video_window_pos, "%d,%d", &nx, &ny) == 2)
		{
			x = nx;
			y = ny;
		}
	}

	if(desired_fullscreen)
	{
		if(exclusive_fullscreen)
			init_flags |= SDL_WINDOW_FULLSCREEN;
		else
			init_flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	}

	if(V_IsOpenGLMode())
	{
		SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 0);
		SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 0);
		SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 0);
		SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
		SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);
		SDL_GL_SetAttribute(SDL_GL_ACCUM_RED_SIZE, 0);
		SDL_GL_SetAttribute(SDL_GL_ACCUM_GREEN_SIZE, 0);
		SDL_GL_SetAttribute(SDL_GL_ACCUM_BLUE_SIZE, 0);
		SDL_GL_SetAttribute(SDL_GL_ACCUM_ALPHA_SIZE, 0);
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
		SDL_GL_SetAttribute(SDL_GL_BUFFER_SIZE, gl_colorbuffer_bits);
		SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, gl_depthbuffer_bits);
		SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

		//e6y: anti-aliasing
		gld_MultisamplingInit();

		sdl_window = SDL_CreateWindow(
			PROJECT_NAME " " PROJECT_VERSION,
			x, y,
			SCREENWIDTH * screen_multiply, ACTUALHEIGHT * screen_multiply,
			init_flags);
		sdl_glcontext = SDL_GL_CreateContext(sdl_window);
		SDL_SetWindowMinimumSize(sdl_window, SCREENWIDTH, ACTUALHEIGHT);
	}
	else
	{
		int flags = SDL_RENDERER_TARGETTEXTURE;

		if(render_vsync)
			flags |= SDL_RENDERER_PRESENTVSYNC;

		sdl_window = SDL_CreateWindow(
			PROJECT_NAME " " PROJECT_VERSION,
			x, y,
			SCREENWIDTH * screen_multiply, ACTUALHEIGHT * screen_multiply,
			init_flags);
		sdl_renderer = SDL_CreateRenderer(sdl_window, -1, flags);

		SDL_SetWindowMinimumSize(sdl_window, SCREENWIDTH, ACTUALHEIGHT);
		SDL_RenderSetLogicalSize(sdl_renderer, SCREENWIDTH, ACTUALHEIGHT);

		// [FG] force integer scales
		SDL_RenderSetIntegerScale(sdl_renderer, static_cast<SDL_bool>(integer_scaling));

		screen = SDL_CreateRGBSurface(0, SCREENWIDTH, SCREENHEIGHT, 8, 0, 0, 0, 0);
		buffer = SDL_CreateRGBSurface(0, SCREENWIDTH, SCREENHEIGHT, 32, 0, 0, 0, 0);
		SDL_FillRect(buffer, nullptr, 0);

		sdl_texture = SDL_CreateTextureFromSurface(sdl_renderer, buffer);

		if(screen == nullptr)
		{
			Log::Fatal("Couldn't set {}x{} video mode [{}]", SCREENWIDTH, SCREENHEIGHT, SDL_GetError());
		}
	}

	// When creating the window, its not allowed to set a position in a different display
	// This allows that
	SDL_SetWindowPosition(sdl_window, x, y);

	if(desired_fullscreen)
	{
		if(exclusive_fullscreen)
			SDL_SetWindowFullscreen(sdl_window, SDL_WINDOW_FULLSCREEN);
		else
			SDL_SetWindowFullscreen(sdl_window, SDL_WINDOW_FULLSCREEN_DESKTOP);
	}
	else
	{
		SDL_SetWindowResizable(sdl_window, SDL_TRUE);
	}

	// Workaround for SDL 2.0.14 alt-tab bug (taken from Doom Retro)
#if defined(_WIN32)
	{
		SDL_version ver;
		SDL_GetVersion(&ver);
		if(ver.major == 2 && ver.minor == 0 && (ver.patch == 14 || ver.patch == 16))
		{
			SDL_SetHintWithPriority(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "1", SDL_HINT_OVERRIDE);
		}
	}
#endif

	windowid = SDL_GetWindowID(sdl_window);

	if(V_IsOpenGLMode())
	{
		SDL_GL_SetSwapInterval((render_vsync ? 1 : 0));
	}

	if(V_IsSoftwareMode())
	{
		Log::Debug("I_UpdateVideoMode: 0x{:x}, {}, {}\n", static_cast<uint32_t>(init_flags), screen && screen->pixels ? "SDL buffer" : "own buffer", screen && SDL_MUSTLOCK(screen) ? "lock-and-copy" : "direct access");

		// Get the info needed to render to the display
		if(!SDL_MUSTLOCK(screen))
		{
			screens[0].not_on_heap = true;
			screens[0].data = (unsigned char*)(screen->pixels);
			screens[0].pitch = screen->pitch;
		}
		else
		{
			screens[0].not_on_heap = false;
		}

		V_AllocScreens();

		R_InitBuffer(SCREENWIDTH, SCREENHEIGHT);
	}

	// e6y: wide-res
	// Need some initialisations before level precache
	R_ExecuteSetViewSize();

	V_SetPalette(0);
	I_UploadNewPalette(0, true);
	M_ChangeApplyPalette();

	if(V_IsOpenGLMode())
	{
		int temp;
		Log::Debug("SDL OpenGL PixelFormat:\n");
		SDL_GL_GetAttribute(SDL_GL_RED_SIZE, &temp);
		Log::Debug("    SDL_GL_RED_SIZE: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_GREEN_SIZE, &temp);
		Log::Debug("    SDL_GL_GREEN_SIZE: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_BLUE_SIZE, &temp);
		Log::Debug("    SDL_GL_BLUE_SIZE: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_STENCIL_SIZE, &temp);
		Log::Debug("    SDL_GL_STENCIL_SIZE: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_ACCUM_RED_SIZE, &temp);
		Log::Debug("    SDL_GL_ACCUM_RED_SIZE: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_ACCUM_GREEN_SIZE, &temp);
		Log::Debug("    SDL_GL_ACCUM_GREEN_SIZE: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_ACCUM_BLUE_SIZE, &temp);
		Log::Debug("    SDL_GL_ACCUM_BLUE_SIZE: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_ACCUM_ALPHA_SIZE, &temp);
		Log::Debug("    SDL_GL_ACCUM_ALPHA_SIZE: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_DOUBLEBUFFER, &temp);
		Log::Debug("    SDL_GL_DOUBLEBUFFER: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_BUFFER_SIZE, &temp);
		Log::Debug("    SDL_GL_BUFFER_SIZE: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_DEPTH_SIZE, &temp);
		Log::Debug("    SDL_GL_DEPTH_SIZE: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_MULTISAMPLESAMPLES, &temp);
		Log::Debug("    SDL_GL_MULTISAMPLESAMPLES: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_MULTISAMPLEBUFFERS, &temp);
		Log::Debug("    SDL_GL_MULTISAMPLEBUFFERS: {}\n", temp);
		SDL_GL_GetAttribute(SDL_GL_STENCIL_SIZE, &temp);
		Log::Debug("    SDL_GL_STENCIL_SIZE: {}\n", temp);

		gld_Init(SCREENWIDTH, SCREENHEIGHT);
	}

	ST_SetResolution();
	AM_SetResolution();

	if(V_IsOpenGLMode())
	{
		M_ChangeFOV();
		deh_changeCompTranslucency();

		// elim - Sets up viewport sizing for render-to-texture scaling
		dsda_GLSetRenderViewportParams();
		dsda_GLSetRenderViewport();
	}

	src_rect.w = SCREENWIDTH;
	src_rect.h = SCREENHEIGHT;
}

static void ActivateMouse()
{
	SDL_SetRelativeMouseMode(SDL_TRUE);
	SDL_GetRelativeMouseState(nullptr, nullptr);
}

static void DeactivateMouse()
{
	SDL_ShowCursor(SDL_ENABLE);
	SDL_SetRelativeMouseMode(SDL_FALSE);
}

// Interpolates mouse input to mitigate stuttering
static void CorrectMouseStutter(int* x, int* y)
{
	static int x_remainder_old, y_remainder_old;
	int x_remainder, y_remainder;
	fixed_t fractic, correction_factor;

	if(!dsda_IntConfig(ConfigId::MouseStutterCorrection))
	{
		return;
	}

	fractic = dsda_TickElapsedTime();

	*x += x_remainder_old;
	*y += y_remainder_old;

	correction_factor = FixedDiv(fractic, fractic + 1000000 / TicRate);

	x_remainder = FixedMul(*x, correction_factor);
	*x -= x_remainder;
	x_remainder_old = x_remainder;

	y_remainder = FixedMul(*y, correction_factor);
	*y -= y_remainder;
	y_remainder_old = y_remainder;
}

static void UpdatePlaybackMouseTimer()
{
	if(demoplayback && menuactive == MenuActive::Inactive && mouse_hide_timer > 0 && !dsda_SkipMode())
		mouse_hide_timer--;
}

//
// Read the change in mouse state to generate mouse motion events
//
// This is to combine all mouse movement for a tic into one mouse
// motion event.
static void I_ReadMouse()
{
	if(!mouse_enabled)
		return;

	//e6y: new mouse code
	UpdateGrab();

	// Don't pull mouse away if outside window
	if(demoplayback && menuactive == MenuActive::Inactive && !desired_fullscreen && !MouseIsInWindow())
		return;

	if(window_focused)
	{
		int x, y;

		SDL_GetRelativeMouseState(&x, &y);
		CorrectMouseStutter(&x, &y);

		if(x != 0 || y != 0)
		{
			event_t event;
			event.type = EventType::MouseMotion;
			event.data1.i = x;
			event.data2.i = -y;

			D_PostEvent(&event);

			if(menuactive == MenuActive::Inactive)
				mouse_hide_timer = 2 * TicRate;
		}
	}
}

static dboolean MouseIsInWindow()
{
	int mouse_x, mouse_y;

	if(!sdl_window)
		return false;

	SDL_GetGlobalMouseState(&mouse_x, &mouse_y);

	return mouse_x >= window_rect.x && mouse_x < window_rect.x + window_rect.w &&
		mouse_y >= window_rect.y && mouse_y < window_rect.y + window_rect.h;
}

static dboolean MouseShouldBeGrabbed()
{
	// never grab the mouse when in screensaver mode

	//if (screensaver_mode)
	//    return false;

	// In windowed demo playback, only hide/grab the cursor while it's inside the window
	if(demoplayback && menuactive == MenuActive::Inactive && !desired_fullscreen && !MouseIsInWindow())
	{
		return false;
	}

	// if the window doesnt have focus, never grab it
	if(!window_focused)
		return false;

	// if we specify not to grab the mouse, never grab
	if(!mouse_enabled)
		return false;

	// always grab the mouse in camera mode when playing levels
	// and menu is not active
	if(walkcamera.type)
		return (demoplayback && gamestate == GameState::Level && menuactive == MenuActive::Inactive);

	// during playback the mouse should be hidden when not moving
	if(demoplayback && menuactive == MenuActive::Inactive && mouse_hide_timer > 0 &&
		(dsda_IntConfig(ConfigId::PlaybackMouseControls) || !desired_fullscreen))
	{
		// moved hide playback bar timer logic to not be tied to "inside window" logic
		return false;
	}

	// when menu is active and mouse navigation is desired, release the mouse even in fullscreen
	if(menuactive != MenuActive::Inactive && dsda_IntConfig(ConfigId::MouseMenuNavigation))
		return false;

	// always grab the mouse when full screen (dont want to
	// see the mouse pointer)
	if(desired_fullscreen)
		return true;

	// when game is paused, release the mouse in windowed mode
	if(menuactive != MenuActive::Inactive || dsda_Paused())
		return false;

	// grab mouse when playing levels
	return true;
}

// Update the value of window_focused when we get a focus event
//
// We try to make ourselves be well-behaved: the grab on the mouse
// is removed if we lose focus (such as a popup window appearing),
// and we dont move the mouse around if we aren't focused either.
static void UpdateFocus()
{
	Uint32 flags = 0;

	window_focused = false;
	if(sdl_window)
	{
		flags = SDL_GetWindowFlags(sdl_window);
		if((flags & SDL_WINDOW_SHOWN) && !(flags & SDL_WINDOW_MINIMIZED) && (flags & SDL_WINDOW_INPUT_FOCUS))
		{
			window_focused = true;
		}
	}

	// e6y
	// Reuse of a current palette to avoid black screen at software fullscreen modes
	// after switching to OS and back
	if(desired_fullscreen && window_focused)
	{
		V_TouchPalette();
	}

	S_ResetVolume();
}

void UpdateGrab()
{
	static dboolean currently_grabbed = false;
	dboolean grab;

	grab = MouseShouldBeGrabbed();

	if(grab)
	{
		if(!currently_grabbed)
			ActivateMouse();

		if(!demoplayback || walkcamera.type)
			SDL_WarpMouseInWindow(sdl_window, window_rect.w / 2, window_rect.h / 2);
	}
	else if(currently_grabbed)
		DeactivateMouse();

	currently_grabbed = grab;
}

static void ApplyWindowResize(SDL_Event* resize_event)
{
	I_SetWindowRect();
	I_SetViewportRect();

	if(!V_IsOpenGLMode() || !sdl_window)
		return;

	dsda_GLSetRenderViewportParams();
}

void I_SetWindowRect()
{
	SDL_GetWindowPosition(sdl_window, &window_rect.x, &window_rect.y);
	SDL_GetWindowSize(sdl_window, &window_rect.w, &window_rect.h);

	if(V_IsOpenGLMode())
		SDL_GL_GetDrawableSize(sdl_window, &renderer_rect.w, &renderer_rect.h);
	else
		SDL_GetRendererOutputSize(sdl_renderer, &renderer_rect.w, &renderer_rect.h);
}

void I_SetViewportRect()
{
	float viewport_aspect = (float)SCREENWIDTH / (float)ACTUALHEIGHT;

	// Black bars on left and right of viewport
	if(((float)renderer_rect.w / (float)renderer_rect.h) > viewport_aspect)
	{
		viewport_rect.w = (int)((float)renderer_rect.h * viewport_aspect);
		viewport_rect.h = renderer_rect.h;
		viewport_rect.x = (renderer_rect.w - viewport_rect.w) >> 1;
		viewport_rect.y = 0;
	}
	// Either matching window's aspect ratio, or black bars on top and bottom (ie 21:9 on a 16:9 display)
	else
	{
		viewport_rect.w = renderer_rect.w;
		viewport_rect.h = (int)((float)renderer_rect.w / viewport_aspect);
		viewport_rect.x = 0;
		viewport_rect.y = (renderer_rect.h - viewport_rect.h) >> 1;
	}
}
