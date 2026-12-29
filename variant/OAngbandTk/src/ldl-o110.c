/* File: ldl-o110.c */
/* Purpose: OmnibandTk adapter glue for Oangband 1.1.0 */

#include "angband.h"
#include "tnb.h"

extern cptr r_info_flags1[];
extern cptr r_info_flags2[];
extern cptr r_info_flags3[];
extern cptr r_info_flags4[];
extern cptr r_info_flags5[];
extern cptr r_info_flags6[];
extern cptr r_info_flags7[];

char **r_info_flags[10] = {
	NULL,
	(char **) r_info_flags1,
	(char **) r_info_flags2,
	(char **) r_info_flags3,
	(char **) r_info_flags4,
	(char **) r_info_flags5,
	(char **) r_info_flags6,
	(char **) r_info_flags7
};
int r_info_flags_max = 7;

cptr p_info_flags_sp[32] = {
	"SWORD_SKILL", "POLEARM_SKILL", "HAFTED_SKILL", "SLING_SKILL",
	"BOW_SKILL", "XBOW_SKILL", "XXX1", "XXX2",
	"XXX3", "SWORD_UNSKILL", "POLEARM_UNSKILL", "HAFTED_UNSKILL",
	"SLING_UNSKILL", "BOW_UNSKILL", "XBOW_UNSKILL", "XXX4",
	"XXX5", "XXX6", "HARDY", "HUNGRY",
	"DIVINE", "SHADOW", "WOODEN", "BEARSKIN",
	"XXX13", "XXX14", "XXX15", "XXX16",
	"XXX17", "XXX18", "XXX19", "XXX20"
};

player_magic magic_info[MAX_CLASS];

void o110_sound_bridge(int val)
{
	int snd = -1;

	if (!use_sound) return;

	switch (val)
	{
		case SOUND_HIT:      snd = SND_ATTACK_HIT; break;
		case SOUND_MISS:     snd = SND_ATTACK_MISS; break;
		case SOUND_FLEE:     snd = SND_STATE_AFRAID; break;
		case SOUND_DROP:     snd = SND_PACK_DROP; break;
		case SOUND_KILL:     snd = SND_MONSTER_DEATH; break;
		case SOUND_LEVEL:    snd = SND_EXPER_LEVEL_UP; break;
		case SOUND_DEATH:    snd = SND_CHARACTER_DEATH; break;
		case SOUND_STUDY:    snd = SND_SPELL_LEARN; break;
		case SOUND_TELEPORT: snd = SND_SPELL_TELEPORT; break;
		case SOUND_SHOOT:    snd = SND_ATTACK_BOW; break;
		case SOUND_QUAFF:    snd = SND_USE_POTION; break;
		case SOUND_ZAP:      snd = SND_USE_ROD; break;
		case SOUND_WALK:     snd = SND_WALK; break;
		case SOUND_TPOTHER:  snd = SND_MONSTER_TELEPORT; break;
		case SOUND_HITWALL:  snd = SND_ACTION_FAILED; break;
		case SOUND_EAT:      snd = SND_USE_FOOD; break;
		case SOUND_STORE1:
		case SOUND_STORE2:   snd = SND_STORE_SELL_BAD; break;
		case SOUND_STORE3:
		case SOUND_STORE4:   snd = SND_STORE_SELL_GOOD; break;
		case SOUND_DIG:      snd = SND_TUNNEL_GRANITE; break;
		case SOUND_OPENDOOR: snd = SND_OPEN; break;
		case SOUND_SHUTDOOR: snd = SND_CLOSE; break;
		case SOUND_TPLEVEL:  snd = SND_DEPTH_JUMP; break;
		default: break;
	}

	if (snd >= 0)
	{
		sound(SNDGRP_EVENT, snd, 0x02);
	}
}
