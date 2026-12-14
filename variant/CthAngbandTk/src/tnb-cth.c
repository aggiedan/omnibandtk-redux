/* File: tnb-cth.c */
/* Purpose: OmnibandTk adapter glue for Cthangband 4.1.0 */

#define TNB_SOUND_C
#include "angband.h"
#include "tnb.h"

/*
 * Map Cthangband's 1-argument SOUND_* events onto OmnibandTk's
 * SNDGRP_EVENT sound table.
 */
void cth_sound_bridge(int val)
{
	int snd = -1;

	if (!use_sound) return;

	switch (val)
	{
		case SOUND_HIT: snd = SND_ATTACK_HIT; break;
		case SOUND_MISS: snd = SND_ATTACK_MISS; break;
		case SOUND_FLEE: snd = SND_STATE_AFRAID; break;
		case SOUND_DROP: snd = SND_PACK_DROP; break;
		case SOUND_KILL: snd = SND_MONSTER_DEATH; break;
		case SOUND_LEVEL: snd = SND_EXPER_LEVEL_UP; break;
		case SOUND_DEATH: snd = SND_CHARACTER_DEATH; break;
		case SOUND_STUDY: snd = SND_SPELL_LEARN; break;
		case SOUND_TELEPORT: snd = SND_SPELL_TELEPORT; break;
		case SOUND_SHOOT: snd = SND_ATTACK_BOW; break;
		case SOUND_QUAFF: snd = SND_USE_POTION; break;
		case SOUND_ZAP: snd = SND_USE_ROD; break;
		case SOUND_WALK: snd = SND_WALK; break;
		case SOUND_TPOTHER: snd = SND_MONSTER_TELEPORT; break;
		case SOUND_HITWALL: snd = SND_TUNNEL_GRANITE; break;
		case SOUND_EAT: snd = SND_USE_FOOD; break;
		case SOUND_STORE1: snd = SND_STORE_SELL_BAD; break;
		case SOUND_STORE2: snd = SND_STORE_SELL; break;
		case SOUND_STORE3: snd = SND_STORE_SELL_GOOD; break;
		case SOUND_STORE4: snd = SND_STORE_SELL_GOOD; break;
		case SOUND_DIG: snd = SND_TUNNEL_MAGMA; break;
		case SOUND_OPENDOOR: snd = SND_OPEN; break;
		case SOUND_SHUTDOOR: snd = SND_CLOSE; break;
		case SOUND_TPLEVEL: snd = SND_DEPTH_JUMP; break;
		case SOUND_SCROLL: snd = SND_USE_SCROLL; break;
		case SOUND_BUY: snd = SND_STORE_BUY; break;
		case SOUND_SELL: snd = SND_STORE_SELL; break;
		case SOUND_WARN: snd = SND_WARN_HITPOINT; break;
	}

	if (snd >= 0)
	{
		sound(SNDGRP_EVENT, snd, 0);
	}
}
