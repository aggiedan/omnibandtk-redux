/* File: tnb-o110.c */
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
	"XXX5", "XXX6", "XXX7", "XXX8",
	"XXX9", "XXX10", "XXX11", "XXX12",
	"XXX13", "XXX14", "XXX15", "XXX16",
	"XXX17", "XXX18", "XXX19", "XXX20"
};

cptr keyword_term_color[16] = {
	"TERM_DARK", "TERM_WHITE", "TERM_SLATE", "TERM_ORANGE",
	"TERM_RED", "TERM_GREEN", "TERM_BLUE", "TERM_UMBER",
	"TERM_L_DARK", "TERM_L_WHITE", "TERM_VIOLET", "TERM_YELLOW",
	"TERM_L_RED", "TERM_L_GREEN", "TERM_L_BLUE", "TERM_L_UMBER"
};

player_magic magic_info[MAX_CLASS];

void o110_sound_bridge(int val)
{
	if (!use_sound) return;
	if (val >= 0 && val < SOUND_MAX)
	{
		sound(SNDGRP_EVENT, val, 0);
	}
}

bool item_tester_hook_cast(object_type *o_ptr)
{
	return (o_ptr->tval == mp_ptr->spell_book);
}

bool item_tester_hook_study(object_type *o_ptr)
{
	return (o_ptr->tval == mp_ptr->spell_book);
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

bool sense_chance(int *mage, int *warrior)
{
	*mage = 0;
	*warrior = 0;
	return FALSE;
}
