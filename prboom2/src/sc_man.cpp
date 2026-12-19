// SPDX-License-Identifier: GPL-2.0-or-later

//**************************************************************************
//**
//** sc_man.c : Heretic 2 : Raven Software, Corp.
//**
//** $RCSfile: sc_man.c,v $
//** $Revision: 1.3 $
//** $Date: 96/01/06 03:23:43 $
//** $Author: bgokey $
//**
//**************************************************************************

// HEADER FILES ------------------------------------------------------------

#include <stdlib.h>
#include <string.h>

#include "doomtype.hpp"
#include "w_wad.hpp"
#include "m_misc.hpp"
#include "z_zone.hpp"
#include "lprintf.hpp"

#include "sc_man.hpp"

// CONSTANTS ---------------------------------------------------------------

// The size of a token's buffer in characters, its terminating null included.
static constexpr int32_t ScriptMaxStringSize = 256;
// Starts a comment, which runs to the end of the line.
static constexpr char ScriptCommentChar = ';';
// Starts and ends a token that may contain spaces.
static constexpr char ScriptQuoteChar = '"';

// TYPES -------------------------------------------------------------------

// EXTERNAL FUNCTION PROTOTYPES --------------------------------------------

// PUBLIC FUNCTION PROTOTYPES ----------------------------------------------

// PRIVATE FUNCTION PROTOTYPES ---------------------------------------------

static void CheckOpen();
static void OpenScript();
static void OpenScriptByName(const char* name);
static void OpenScriptByNum(int lump);

// EXTERNAL DATA DECLARATIONS ----------------------------------------------

// PUBLIC DATA DEFINITIONS -------------------------------------------------

char* sc_String;
int sc_Number;
int sc_Line;
dboolean sc_End;
dboolean sc_Crossed;

// PRIVATE DATA DEFINITIONS ------------------------------------------------

static char ScriptName[16];
static int ScriptLump;
static const char* ScriptBuffer;
static const char* ScriptPtr;
static const char* ScriptEndPtr;
static char StringBuffer[ScriptMaxStringSize];
static dboolean ScriptOpen = false;
static int ScriptSize;
static dboolean AlreadyGot = false;

// CODE --------------------------------------------------------------------

//==========================================================================
//
// SC_OpenLump
//
// Loads a script (from the WAD files) and prepares it for parsing.
//
//==========================================================================

void SC_OpenLump(const char* name)
{
	OpenScriptByName(name);
}

void SC_OpenLumpByNum(int lump)
{
	OpenScriptByNum(lump);
}

//==========================================================================
//
// OpenScript
//
//==========================================================================

static void OpenScript()
{
	ScriptBuffer = static_cast<decltype(ScriptBuffer)>(W_LumpByNum(ScriptLump));
	ScriptSize = W_LumpLength(ScriptLump);

	ScriptPtr = ScriptBuffer;
	ScriptEndPtr = ScriptPtr + ScriptSize;
	sc_Line = 1;
	sc_End = false;
	ScriptOpen = true;
	sc_String = StringBuffer;
	AlreadyGot = false;
}

static void OpenScriptByName(const char* name)
{
	SC_Close();

	// Lump script
	ScriptLump = W_GetNumForName(name);
	strcpy(ScriptName, name);

	OpenScript();
}

static void OpenScriptByNum(int lump)
{
	SC_Close();

	// Lump script
	ScriptLump = lump;
	strcpy(ScriptName, W_GetLumpInfoByNum(ScriptLump)->name);

	OpenScript();
}

//==========================================================================
//
// SC_Close
//
//==========================================================================

void SC_Close()
{
	if(ScriptOpen)
	{
		ScriptOpen = false;
	}
}

//==========================================================================
//
// SC_GetString
//
//==========================================================================

dboolean SC_GetString()
{
	char* text;
	dboolean foundToken;

	CheckOpen();
	if(AlreadyGot)
	{
		AlreadyGot = false;
		return true;
	}
	foundToken = false;
	sc_Crossed = false;
	if(ScriptPtr >= ScriptEndPtr)
	{
		sc_End = true;
		return false;
	}
	while(foundToken == false)
	{
		while(*ScriptPtr <= 32)
		{
			if(ScriptPtr >= ScriptEndPtr)
			{
				sc_End = true;
				return false;
			}
			if(*ScriptPtr++ == '\n')
			{
				sc_Line++;
				sc_Crossed = true;
			}
		}
		if(ScriptPtr >= ScriptEndPtr)
		{
			sc_End = true;
			return false;
		}
		if(*ScriptPtr != ScriptCommentChar)
		{
			// Found a token
			foundToken = true;
		}
		else
		{
			// Skip comment
			while(*ScriptPtr++ != '\n')
			{
				if(ScriptPtr >= ScriptEndPtr)
				{
					sc_End = true;
					return false;
				}
			}
			sc_Line++;
			sc_Crossed = true;
		}
	}
	text = sc_String;
	if(*ScriptPtr == ScriptQuoteChar)
	{
		// Quoted string
		ScriptPtr++;
		while(*ScriptPtr != ScriptQuoteChar)
		{
			*text++ = *ScriptPtr++;
			if(ScriptPtr == ScriptEndPtr || text == &sc_String[ScriptMaxStringSize - 1])
			{
				break;
			}
		}
		ScriptPtr++;
	}
	else
	{
		// Normal string
		while((*ScriptPtr > 32) && (*ScriptPtr != ScriptCommentChar))
		{
			*text++ = *ScriptPtr++;
			if(ScriptPtr == ScriptEndPtr || text == &sc_String[ScriptMaxStringSize - 1])
			{
				break;
			}
		}
	}
	*text = 0;
	return true;
}

//==========================================================================
//
// SC_MustGetString
//
//==========================================================================

void SC_MustGetString()
{
	if(SC_GetString() == false)
	{
		SC_ScriptError("Missing string.");
	}
}

//==========================================================================
//
// SC_MustGetStringName
//
//==========================================================================

void SC_MustGetStringName(const char* name)
{
	SC_MustGetString();
	if(SC_Compare(name) == false)
	{
		SC_ScriptError(nullptr);
	}
}

//==========================================================================
//
// SC_GetNumber
//
//==========================================================================

dboolean SC_GetNumber()
{
	char* stopper;

	CheckOpen();
	if(SC_GetString())
	{
		sc_Number = strtol(sc_String, &stopper, 0);
		if(*stopper != 0)
		{
			Log::Fatal("SC_GetNumber: Bad numeric constant \"{}\".\n"
				"Script {}, Line {}", sc_String, std::string_view(ScriptName), sc_Line);
		}
		return true;
	}
	else
	{
		return false;
	}
}

//==========================================================================
//
// SC_MustGetNumber
//
//==========================================================================

void SC_MustGetNumber()
{
	if(SC_GetNumber() == false)
	{
		SC_ScriptError("Missing integer.");
	}
}

//==========================================================================
//
// SC_UnGet
//
// Assumes there is a valid string in sc_String.
//
//==========================================================================

void SC_UnGet()
{
	AlreadyGot = true;
}

//==========================================================================
//
// SC_Check
//
// Returns true if another token is on the current line.
//
//==========================================================================


dboolean SC_Check()
{
	const char* text;

	CheckOpen();
	text = ScriptPtr;
	if(text >= ScriptEndPtr)
	{
		return false;
	}
	while(*text <= 32)
	{
		if(*text == '\n')
		{
			return false;
		}
		text++;
		if(text == ScriptEndPtr)
		{
			return false;
		}
	}
	if(*text == ScriptCommentChar)
	{
		return false;
	}
	return true;
}


//==========================================================================
//
// SC_MatchString
//
// Returns the index of the first match to sc_String from the passed
// array of strings, or -1 if not found.
//
//==========================================================================

int SC_MatchString(const char* const* strings)
{
	int i;

	for(i = 0; *strings != nullptr; i++)
	{
		if(SC_Compare(*strings++))
		{
			return i;
		}
	}
	return -1;
}

//==========================================================================
//
// SC_MustMatchString
//
//==========================================================================

int SC_MustMatchString(const char* const* strings)
{
	int i;

	i = SC_MatchString(strings);
	if(i == -1)
	{
		SC_ScriptError(nullptr);
	}
	return i;
}

//==========================================================================
//
// SC_Compare
//
//==========================================================================

dboolean SC_Compare(const char* text)
{
	if(strcasecmp(text, sc_String) == 0)
	{
		return true;
	}
	return false;
}

//==========================================================================
//
// SC_ScriptError
//
//==========================================================================

void SC_ScriptError(const char* message)
{
	if(message == nullptr)
	{
		message = "Bad syntax.";
	}
	Log::Fatal("Script error, \"{}\" line {}: {}", std::string_view(ScriptName), sc_Line, message);
}

//==========================================================================
//
// CheckOpen
//
//==========================================================================

static void CheckOpen()
{
	if(ScriptOpen == false)
	{
		Log::Fatal("SC_ call before SC_Open*().");
	}
}
