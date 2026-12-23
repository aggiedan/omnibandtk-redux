/* File: tnb-sang.c */
/* Purpose: OmnibandTk adapter glue for Sangband 1.0.2 */

#define TNB_SOUND_C
#include "angband.h"
#include "tnb.h"

cptr keyword_term_color[16] = {
	"TERM_DARK", "TERM_WHITE", "TERM_SLATE", "TERM_ORANGE",
	"TERM_RED", "TERM_GREEN", "TERM_BLUE", "TERM_UMBER",
	"TERM_L_DARK", "TERM_L_WHITE", "TERM_VIOLET", "TERM_YELLOW",
	"TERM_L_RED", "TERM_L_GREEN", "TERM_L_BLUE", "TERM_L_UMBER"
};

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

bool item_tester_hook_cast(object_type *o_ptr)
{
	return (o_ptr->tval == mp_ptr->spell_book);
}

bool item_tester_hook_study(object_type *o_ptr)
{
	return (o_ptr->tval == mp_ptr->spell_book);
}

void sang_sound_bridge(int val)
{
	int snd = -1;

	if (!use_sound) return;

	switch (val)
	{
		case MSG_HIT:             snd = SND_ATTACK_HIT; break;
		case MSG_MISS:            snd = SND_ATTACK_MISS; break;
		case MSG_FLEE:            snd = SND_STATE_AFRAID; break;
		case MSG_DROP:            snd = SND_PACK_DROP; break;
		case MSG_KILL:            snd = SND_MONSTER_DEATH; break;
		case MSG_LEVEL:           snd = SND_EXPER_LEVEL_UP; break;
		case MSG_DEATH:           snd = SND_CHARACTER_DEATH; break;
		case MSG_STUDY:           snd = SND_SPELL_LEARN; break;
		case MSG_TELEPORT:        snd = SND_SPELL_TELEPORT; break;
		case MSG_SHOOT:           snd = SND_ATTACK_BOW; break;
		case MSG_QUAFF:           snd = SND_USE_POTION; break;
		case MSG_TPOTHER:         snd = SND_MONSTER_TELEPORT; break;
		case MSG_HITWALL:         snd = SND_ACTION_FAILED; break;
		case MSG_EAT:             snd = SND_USE_FOOD; break;
		case MSG_STORE1:
		case MSG_STORE2:          snd = SND_STORE_SELL_BAD; break;
		case MSG_STORE3:
		case MSG_STORE4:          snd = SND_STORE_SELL_GOOD; break;
		case MSG_DIG:             snd = SND_TUNNEL_GRANITE; break;
		case MSG_OPENDOOR:        snd = SND_OPEN; break;
		case MSG_SHUTDOOR:        snd = SND_CLOSE; break;
		case MSG_TPLEVEL:         snd = SND_DEPTH_JUMP; break;
		case MSG_BELL:
		case MSG_NOTHING_TO_OPEN:
		case MSG_LOCKPICK_FAIL:   snd = SND_ACTION_FAILED; break;
		case MSG_STAIRS_UP:
		case MSG_STAIRS_DOWN:     snd = SND_DEPTH_DOWN; break;
		case MSG_HITPOINT_WARN:   snd = SND_WARN_HITPOINT; break;
		default: break;
	}

	if (snd >= 0)
	{
		sound(SNDGRP_EVENT, snd, 0);
	}
}

void macro_delete(int n)
{
	int i;
	if (n < 0 || n >= macro__num) return;
	string_free(macro__pat[n]);
	string_free(macro__act[n]);
	for (i = n; i < macro__num - 1; i++)
	{
		macro__pat[i] = macro__pat[i + 1];
		macro__act[i] = macro__act[i + 1];
	}
	macro__num--;
}

cptr keyword_slot[] = {
	"INVEN_WIELD", "INVEN_BOW", "INVEN_LEFT", "INVEN_RIGHT",
	"INVEN_NECK", "INVEN_LITE", "INVEN_BODY", "INVEN_OUTER",
	"INVEN_ARM", "INVEN_HEAD", "INVEN_HANDS", "INVEN_FEET",
	NULL
};

void init_sound(void)
{
	/* Sound subsystem initialized by OmnibandTk */
}

bool sense_chance(int *mage, int *warrior)
{
	int chance = p_ptr->power * 2;
	if (chance > 100) chance = 100;
	*mage = chance;
	*warrior = chance;
	return (p_ptr->power >= 10) ? TRUE : FALSE;
}

char *store_cost(object_type *o_ptr)
{
	static char buf[32];
	sprintf(buf, "%ld", (long) object_value(o_ptr));
	return buf;
}

u32b count_stop = 0;

bool is_a_vowel(int ch)
{
	switch (ch)
	{
		case 'a': case 'e': case 'i': case 'o': case 'u':
		case 'A': case 'E': case 'I': case 'O': case 'U':
			return TRUE;
	}
	return FALSE;
}

int modify_stat_value(int value, int amount)
{
	int i;
	if (amount > 0)
	{
		for (i = 0; i < amount; i++)
		{
			if (value < 18) value++;
			else value += 10;
		}
	}
	else if (amount < 0)
	{
		for (i = 0; i < (0 - amount); i++)
		{
			if (value >= 18 + 10) value -= 10;
			else if (value > 18) value = 18;
			else if (value > 3) value--;
		}
	}
	return value;
}
