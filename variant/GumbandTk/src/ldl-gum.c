/* File: ldl-gum.c */
/* Purpose: OmnibandTk bridge helpers for GumbandTk */

#include <tcl.h>
#define LDL_SOUND_C
#include "angband.h"
#include "tnb.h"

bool easy_floor = FALSE;
bool point_based = FALSE;
bool autoroller = TRUE;

extern cptr r_info_flags1[];
extern cptr r_info_flags2[];
extern cptr r_info_flags3[];
extern cptr r_info_flags4[];
extern cptr r_info_flags5[];
extern cptr r_info_flags6[];

char **r_info_flags[10] = {
	NULL,
	(char **) r_info_flags1,
	(char **) r_info_flags2,
	(char **) r_info_flags3,
	(char **) r_info_flags4,
	(char **) r_info_flags5,
	(char **) r_info_flags6
};
int r_info_flags_max = 6;

bool sense_chance(int *mage, int *warrior)
{
	int plev = p_ptr->lev;
	*mage = 0;
	*warrior = 0;

	switch (p_ptr->pclass)
	{
		case CLASS_WARRIOR:
		case CLASS_WEAPONMASTER:
		case CLASS_ARCHER:
		case CLASS_BEASTMASTER:
			*warrior = 9000L / (plev * plev + 40);
			return TRUE;
		case CLASS_MAGE:
		case CLASS_HIGH_MAGE:
			*mage = 240000L / (plev + 5);
			return TRUE;
		case CLASS_PRIEST:
			*mage = 10000L / (plev * plev + 40);
			return TRUE;
		case CLASS_ROGUE:
			*warrior = 20000L / (plev * plev + 40);
			return TRUE;
		case CLASS_RANGER:
		case CLASS_PALADIN:
		case CLASS_WARRIOR_MAGE:
		case CLASS_CHAOS_WARRIOR:
		case CLASS_MONK:
		case CLASS_MINDCRAFTER:
			*mage = 75000L / (plev * plev + 40);
			return TRUE;
	}
	return FALSE;
}

void k_info_reset(void)
{
	int i;
	for (i = 1; i < MAX_K_IDX; i++)
	{
		object_kind *k_ptr = &k_info[i];
		k_ptr->tried = FALSE;
		k_ptr->aware = FALSE;
	}
}

bool create_named_art(int a_idx, int y, int x)
{
	object_type forge;
	object_type *q_ptr = &forge;
	artifact_type *a_ptr = &a_info[a_idx];
	int k_idx;

	if (!a_ptr->name) return FALSE;
	k_idx = lookup_kind(a_ptr->tval, a_ptr->sval);
	if (!k_idx) return FALSE;
	object_prep(q_ptr, k_idx);
	q_ptr->name1 = a_idx;
	q_ptr->pval = a_ptr->pval;
	q_ptr->ac = a_ptr->ac;
	q_ptr->dd = a_ptr->dd;
	q_ptr->ds = a_ptr->ds;
	q_ptr->to_a = a_ptr->to_a;
	q_ptr->to_h = a_ptr->to_h;
	q_ptr->to_d = a_ptr->to_d;
	q_ptr->weight = a_ptr->weight;
	drop_near(q_ptr, -1, y, x);
	return TRUE;
}

s16b get_object_level(const object_type *o_ptr)
{
	return k_info[o_ptr->k_idx].level;
}

bool is_pet(monster_type *m_ptr)
{
	return ((m_ptr->smart & SM_FRIEND) != 0);
}

int racial_chance(s16b min_level, int use_stat, int difficulty)
{
	int plev = p_ptr->lev;
	int stat = p_ptr->stat_cur[use_stat];
	int i, sum = 0;

	if (p_ptr->confused) return 100;
	if (plev < min_level) difficulty += ((min_level - plev) / 3);
	if (difficulty > 100) difficulty = 100;
	if (p_ptr->stun) difficulty += p_ptr->stun;
	else if (plev > min_level)
	{
		int lev_adj = ((plev - min_level) / 3);
		if (lev_adj > 10) lev_adj = 10;
		difficulty -= lev_adj;
	}
	if (difficulty < 5) difficulty = 5;
	if (stat <= 0) return 100;
	for (i = 1; i <= stat; i++)
	{
		int half = difficulty / 2;
		int fail_rolls;
		if (half <= 0) continue;
		fail_rolls = half - (i - half) + 1;
		if (fail_rolls < 0) fail_rolls = 0;
		if (fail_rolls > half) fail_rolls = half;
		sum += fail_rolls;
	}
	return (int)(((long)sum * 100L) / ((long)stat * (long)(difficulty / 2 > 0 ? difficulty / 2 : 1)));
}

void town_illuminate(bool daytime)
{
	int y, x;
	for (y = 0; y < cur_hgt; y++)
	{
		for (x = 0; x < cur_wid; x++)
		{
			if (daytime)
			{
				cave[y][x].info |= (CAVE_GLOW);
				if (view_perma_grids) cave[y][x].info |= (CAVE_MARK);
			}
			else if (cave[y][x].feat == FEAT_FLOOR)
			{
				cave[y][x].info &= ~(CAVE_GLOW);
			}
		}
	}
	p_ptr->update |= (PU_UN_VIEW | PU_VIEW | PU_UN_LITE | PU_LITE | PU_MAP_INFO);
}

void player_place(int y, int x)
{
	py = y;
	px = x;
	cave[y][x].m_idx = -1;
}

bool target_set_location(int y, int x)
{
	if (!in_bounds2(y, x)) return FALSE;
	target_who = -1;
	target_row = y;
	target_col = x;
	p_ptr->redraw |= (PR_TARGET);
	target_state |= TARGET_STATE_CHANGE;
	target_vis = TRUE;
	return TRUE;
}

bool target_set_monster(int m_idx)
{
	if (m_idx > 0 && m_idx < m_max)
	{
		target_who = m_idx;
		target_row = m_list[m_idx].fy;
		target_col = m_list[m_idx].fx;
	}
	else
	{
		target_who = 0;
		target_row = 0;
		target_col = 0;
	}
	p_ptr->redraw |= (PR_TARGET);
	target_state |= TARGET_STATE_CHANGE;
	target_vis = (target_who != 0);
	return (target_who != 0);
}

