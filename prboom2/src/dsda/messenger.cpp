// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Message

#include "d_player.hpp"
#include "doomstat.hpp"
#include "dsda/messenger.hpp"
#include "z_zone.hpp"

#include "dsda/settings.hpp"

#include "messenger.hpp"

// hexen_note: use FONTAY_S for yellow messages (new font, y_message, etc)

// Tics a message stays on screen (4 seconds).
static constexpr int32_t MessageLifetime = 140;

enum struct MessagePriority : int32_t
{
	Alert,
	Normal,
};

typedef struct message_s
{
	char* str;
	MessagePriority priority;
	int tics;
	struct message_s* next_message;
} message_t;

static message_t* current_message;
static message_t* last_message;

static void dsda_FreeMessage(message_t* message)
{
	Z_Free(message->str);
	Z_Free(message);
}

static void dsda_ClearMessages()
{
	message_t* message_p;

	while(current_message)
	{
		message_p = current_message->next_message;
		dsda_FreeMessage(current_message);
		current_message = message_p;
	}
}

static void dsda_AppendMessage(message_t* message)
{
	if(!current_message)
		current_message = message;
	else
	{
		message_t* message_p;

		message_p = current_message;
		while(message_p->next_message)
			message_p = message_p->next_message;

		message_p->next_message = message;
	}
}

static void dsda_QueueMessage(const char* str, MessagePriority priority)
{
	message_t* new_message;

	if(current_message)
	{
		if(current_message->priority < priority)
			return;
		else if(current_message->priority > priority)
			dsda_ClearMessages();
		else if(priority == MessagePriority::Normal)
		{
			Z_Free(current_message->str);

			current_message->str = Z_Strdup(str);
			current_message->tics = MessageLifetime;

			return;
		}
	}

	new_message = static_cast<message_t*>(Z_Calloc(1, sizeof(*new_message)));
	new_message->str = Z_Strdup(str);
	new_message->priority = priority;
	new_message->tics = MessageLifetime;

	dsda_AppendMessage(new_message);
}

void dsda_AddPlayerAlert(const char* str, player_t* player)
{
	if(player == &players[displayplayer])
		dsda_QueueMessage(str, MessagePriority::Alert);
}

void dsda_AddAlert(const char* str)
{
	dsda_QueueMessage(str, MessagePriority::Alert);
}

void dsda_AddPlayerMessage(const char* str, player_t* player)
{
	if(dsda_ShowMessages() && player == &players[displayplayer])
		dsda_QueueMessage(str, MessagePriority::Normal);
}

void dsda_AddMessage(const char* str)
{
	if(dsda_ShowMessages())
		dsda_QueueMessage(str, MessagePriority::Normal);
}

void dsda_AddUnblockableMessage(const char* str)
{
	dsda_QueueMessage(str, MessagePriority::Normal);
}

void dsda_UpdateMessenger()
{
	if(!current_message)
		return;

	--current_message->tics;
	if(!current_message->tics)
	{
		if(last_message)
			dsda_FreeMessage(last_message);
		last_message = current_message;
		current_message = current_message->next_message;
	}
}

void dsda_InitMessenger()
{
	dsda_ClearMessages();
	if(last_message)
		dsda_FreeMessage(last_message);
	last_message = nullptr;
}

void dsda_ReplayMessage()
{
	if(last_message)
	{
		dsda_ClearMessages();
		dsda_QueueMessage(last_message->str, last_message->priority);
	}
}

char* dsda_PlayerMessage()
{
	if(!current_message)
		return nullptr;

	return current_message->str;
}
