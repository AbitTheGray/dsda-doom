// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA Extended Cmd

#include <stdlib.h>
#include <string.h>

#include "doomstat.hpp"
#include "dsda/excmd.hpp"

#include "dsda/configuration.hpp"
#include "dsda/mapinfo.hpp"

#include "excmd.hpp"

static dboolean excmd_enabled;
static dboolean casual_excmd_features;

void dsda_EnableExCmd()
{
	excmd_enabled = true;
}

void dsda_DisableExCmd()
{
	excmd_enabled = false;
}

dboolean dsda_AllowExCmd()
{
	return allow_incompatibility || excmd_enabled;
}

// If we are reading a demo header, it might not be in playback mode yet
dboolean dsda_ExCmdDemo()
{
	return excmd_enabled;
}

void dsda_EnableCasualExCmdFeatures()
{
	casual_excmd_features = true;

	dsda_ResetAirControl();
}

dboolean dsda_AllowCasualExCmdFeatures()
{
	return casual_excmd_features;
}

// Whether the player may use a movement: the map can decide it, otherwise the player's setting does.
// Never in demos, except those recorded with `-dsdademo`.
[[nodiscard]]
static bool dsda_AllowMovement(const PlayerMovement map, const ConfigId setting)
{
	if(!allow_incompatibility && !dsda_AllowCasualExCmdFeatures())
		return false;

	return map == PlayerMovement::Require || (map != PlayerMovement::Disallow && dsda_IntConfig(setting));
}

dboolean dsda_AllowJumping()
{
	return dsda_AllowMovement(dsda_MapAllowsJumping(), ConfigId::AllowJumping);
}

dboolean dsda_FreeAim()
{
	return dsda_AllowMovement(dsda_MapAllowsFreeaim(), ConfigId::Freelook);
}

void dsda_ReadExCmd(ticcmd_t* cmd, const byte** p)
{
	const byte* demo_p = *p;

	if(!dsda_AllowExCmd()) return;

	cmd->ex.actions = static_cast<ExCmdAction>(*demo_p++);
	if((cmd->ex.actions & ExCmdAction::Save) != ExCmdAction{})
		cmd->ex.save_slot = *demo_p++;
	if((cmd->ex.actions & ExCmdAction::Load) != ExCmdAction{})
		cmd->ex.load_slot = *demo_p++;

	if((cmd->ex.actions & ExCmdAction::Look) != ExCmdAction{})
	{
		signed short lowbyte = *demo_p++;
		cmd->ex.look = ((signed short)(*demo_p++) << 8) + lowbyte;
	}
	else
		cmd->ex.look = 0;

	*p = demo_p;
}

void dsda_WriteExCmd(char** p, ticcmd_t* cmd)
{
	char* demo_p = *p;

	if(!dsda_AllowExCmd()) return;

	*demo_p++ = std::to_underlying(cmd->ex.actions);
	if((cmd->ex.actions & ExCmdAction::Save) != ExCmdAction{})
		*demo_p++ = cmd->ex.save_slot;
	if((cmd->ex.actions & ExCmdAction::Load) != ExCmdAction{})
		*demo_p++ = cmd->ex.load_slot;

	if((cmd->ex.actions & ExCmdAction::Look) != ExCmdAction{})
	{
		*demo_p++ = cmd->ex.look & 0xff;
		*demo_p++ = (cmd->ex.look >> 8) & 0xff;
	}

	*p = demo_p;
}

static excmd_t excmd_queue;

void dsda_ResetExCmdQueue()
{
	memset(&excmd_queue, 0, sizeof(excmd_queue));
}

void dsda_PopExCmdQueue(ticcmd_t* cmd)
{
	cmd->ex = excmd_queue;
	memset(&excmd_queue, 0, sizeof(excmd_queue));
}

void dsda_QueueExCmdJump()
{
	excmd_queue.actions |= ExCmdAction::Jump;
}

void dsda_QueueExCmdLook(short look)
{
	excmd_queue.actions |= ExCmdAction::Look;
	excmd_queue.look = look;
}

void dsda_QueueExCmdFreeLook()
{
	excmd_queue.actions |= ExCmdAction::FreeLook;
}

void dsda_QueueExCmdSave(int slot)
{
	excmd_queue.actions |= ExCmdAction::Save;
	excmd_queue.save_slot = slot;
}

void dsda_QueueExCmdLoad(int slot)
{
	excmd_queue.actions |= ExCmdAction::Load;
	excmd_queue.load_slot = slot;
}

void dsda_QueueExCmdGod()
{
	excmd_queue.actions |= ExCmdAction::God;
}

void dsda_QueueExCmdNoClip()
{
	excmd_queue.actions |= ExCmdAction::NoClip;
}
