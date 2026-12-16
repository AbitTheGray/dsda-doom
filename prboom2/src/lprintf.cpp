// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *  Provides a logical console output routine that allows what is
 *  output to console normally and when output is redirected to
 *  be controlled..
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <utility>

#ifdef _MSC_VER
#include <io.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <assert.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>

#include "doomtype.hpp"
#include "lprintf.hpp"
#include "i_main.hpp"
#include "i_system.hpp"
#include "e6y.hpp"//e6y
#include "i_capture.hpp"

#include "dsda/args.hpp"

// Read only on Windows (ShowErrorBox), so other platforms see it only set.
[[maybe_unused]] static dboolean disable_message_box;

static int cons_stdout_mask = std::to_underlying(OutputLevels::Info);
static int cons_stderr_mask = std::to_underlying(OutputLevels::Warn) | std::to_underlying(OutputLevels::Error);

/* cphipps - enlarged message buffer and made non-static
 * We still have to be careful here, this function can be called after exit
 */
#define MAX_MESSAGE_SIZE 2048

// Write `text` as it is to the console streams that show `level`.
static void WriteText(const OutputLevels level, const std::string_view text)
{
	const int32_t lvl = std::to_underlying(level);

#ifdef _WIN32
	// do not crash with unicode dirs
	if(fileno(stdout) != -1)
#endif
	if(lvl & cons_stdout_mask)
		std::fwrite(text.data(), 1, text.size(), stdout);

#ifdef _WIN32
	// do not crash with unicode dirs
	if(fileno(stderr) != -1)
#endif
	if(lvl & cons_stderr_mask)
		std::fwrite(text.data(), 1, text.size(), stderr);
}

void I_EnableVerboseLogging()
{
	cons_stdout_mask = std::to_underlying(OutputLevels::Info) | std::to_underlying(OutputLevels::Debug);
}

void I_DisableAllLogging()
{
	cons_stdout_mask = 0;
	cons_stderr_mask = 0;
}

void I_DisableMessageBoxes()
{
	disable_message_box = true;
}

// Show a fatal error in a message box on Windows, unless message boxes are off or nothing is drawn.
static void ShowErrorBox([[maybe_unused]] const char* text)
{
#ifdef _WIN32
	if(!disable_message_box && !dsda_Flag(ArgId::Nodraw) && !capturing_video)
	{
		I_MessageBox(text, PRB_MB_OK);
	}
#endif
}

// A `Log` message as it is printed: cut where upstream's `lprintf` cut if the build enables `LIMIT_LOG_MESSAGES`, otherwise whole.
static std::string_view LimitMessage(const std::string_view text)
{
#ifdef LIMIT_LOG_MESSAGES
	return text.substr(0, MAX_MESSAGE_SIZE - 1);
#else
	return text;
#endif
}

void Log::Detail::Print(const OutputLevels level, const std::string_view text)
{
	WriteText(level, LimitMessage(text));
}

void Log::Detail::Fatal(const std::string_view text)
{
	const std::string message(LimitMessage(text));

	WriteText(OutputLevels::Error, message + "\n");
	ShowErrorBox(message.c_str());
	I_SafeExit(-1);
}

void Log::Detail::Alert(const std::string_view text)
{
	const std::string message(LimitMessage(text));

	WriteText(OutputLevels::Warn, message + "\n");
#ifdef _WIN32
	// Unlike a fatal error, upstream's `I_Warn` showed its box even with message boxes disabled.
	if(!dsda_Flag(ArgId::Nodraw) && !capturing_video)
	{
		I_MessageBox(message.c_str(), PRB_MB_OK);
	}
#endif
}
