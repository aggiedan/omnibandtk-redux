/* File: tnb-z262.c */
/* Purpose: OmnibandTk compatibility helpers for Zangband 2.6.2 */

#include "angband.h"
#include "sound.h"

static cave_type tnb_dummy_cave = {0};

cave_type *tnb_area(int ry, int rx)
{
	int wy = ry + min_hgt;
	int wx = rx + min_wid;
	if (!in_bounds2(wy, wx)) return &tnb_dummy_cave;
	return area(wy, wx);
}

/*
 * Map visible Zangband 2.6.2 fields (stores, buildings, locked/jammed doors,
 * glyphs, visible traps) to legacy f_info[] feature indices so OmnibandTk
 * renders them with proper icons.
 */
int tnb_field_feat(int ry, int rx)
{
	cave_type *c_ptr = tnb_area(ry, rx);
	s16b fld_idx = c_ptr->fld_idx;

	while (fld_idx)
	{
		field_type *f_ptr = &fld_list[fld_idx];
		s16b t_idx = f_ptr->t_idx;
		fld_idx = f_ptr->next_f_idx;

		if (t_idx <= 0 || t_idx >= max_t_idx) continue;
		if (f_ptr->info & FIELD_INFO_NO_LOOK) continue;

		if (t_info[t_idx].type == FTYPE_BUILD)
		{
			if (t_idx >= FT_STORE_GENERAL && t_idx <= FT_STORE_BOOK)
				return 74 + (t_idx - FT_STORE_GENERAL);
			if (t_idx == FT_BUILD_WEAPON || t_idx == FT_BUILD_PLUS_WEAPON ||
				(t_idx >= FT_STORE_WEAPON1 && t_idx <= FT_STORE_WEAPON5) ||
				(t_idx >= FT_STORE_SWORD0 && t_idx <= FT_STORE_SWORD5))
				return 76; /* Weapon Smiths */
			if (t_idx == FT_BUILD_PLUS_ARMOUR ||
				(t_idx >= FT_STORE_ARMOUR1 && t_idx <= FT_STORE_ARMOUR5) ||
				(t_idx >= FT_STORE_SHIELD0 && t_idx <= FT_STORE_SHIELD3))
				return 75; /* Armoury */
			if (t_idx == FT_BUILD_RECHARGE || t_idx == FT_BUILD_MUTATE)
				return 79; /* Magic Shop */
			if (t_idx == FT_BUILD_MAP)
				return 82; /* Bookstore */
			return 74; /* General Store / other building */
		}
		if (t_idx == FT_LOCK_DOOR || t_idx == FT_JAM_DOOR)
			return FEAT_CLOSED;
		if (t_idx == FT_GLYPH_WARDING)
			return 3; /* glyph of warding */
		if (t_idx == FT_GLYPH_EXPLODE)
			return 64; /* explosive rune */
		if (t_idx >= FT_TRAP_DOOR && t_idx <= FT_TRAP_LOSE_MEMORY)
			return 16 + ((t_idx - FT_TRAP_DOOR) % 16);
	}
	return 0;
}

cptr tnb_field_name(int ry, int rx)
{
	cave_type *c_ptr = tnb_area(ry, rx);
	s16b fld_idx = c_ptr->fld_idx;

	while (fld_idx)
	{
		field_type *f_ptr = &fld_list[fld_idx];
		s16b t_idx = f_ptr->t_idx;
		fld_idx = f_ptr->next_f_idx;

		if (t_idx <= 0 || t_idx >= max_t_idx) continue;
		if (f_ptr->info & FIELD_INFO_NO_LOOK) continue;

		if (t_info[t_idx].type == FTYPE_BUILD ||
			t_idx == FT_GLYPH_WARDING || t_idx == FT_GLYPH_EXPLODE ||
			(t_idx >= FT_TRAP_DOOR && t_idx <= FT_TRAP_LOSE_MEMORY))
		{
			if (t_info[t_idx].name && t_info[t_idx].name[0])
				return t_info[t_idx].name;
		}
	}
	return NULL;
}

cptr keyword_term_color[16] = {
	"TERM_DARK", "TERM_WHITE", "TERM_SLATE", "TERM_ORANGE",
	"TERM_RED", "TERM_GREEN", "TERM_BLUE", "TERM_UMBER",
	"TERM_L_DARK", "TERM_L_WHITE", "TERM_VIOLET", "TERM_YELLOW",
	"TERM_L_RED", "TERM_L_GREEN", "TERM_L_BLUE", "TERM_L_UMBER"
};

bool artifact_p(const object_type *o_ptr)
{
	return ((o_ptr->flags3 & TR3_INSTA_ART) != 0);
}

bool cave_empty_bold(int y, int x)
{
	return cave_empty_grid(area(y, x));
}

bool cave_floor_bold(int y, int x)
{
	return cave_floor_grid(area(y, x));
}

void forget_lite(void)
{
	forget_view();
}

void update_lite(void)
{
	update_view();
}

bool player_place(int y, int x)
{
	p_ptr->py = y;
	p_ptr->px = x;
	return TRUE;
}

void z262_sound(int num)
{
	int snd = -1;

	switch (num)
	{
		case SOUND_HIT:       snd = SND_ATTACK_HIT; break;
		case SOUND_MISS:      snd = SND_ATTACK_MISS; break;
		case SOUND_DROP:      snd = SND_PACK_DROP; break;
		case SOUND_KILL:
		case SOUND_N_KILL:    snd = SND_MONSTER_DEATH; break;
		case SOUND_U_KILL:    snd = SND_MONSTER_DEATH_UNIQUE; break;
		case SOUND_LEVEL:     snd = SND_EXPER_LEVEL_UP; break;
		case SOUND_DEATH:     snd = SND_CHARACTER_DEATH; break;
		case SOUND_STUDY:     snd = SND_SPELL_LEARN; break;
		case SOUND_TELEPORT:  snd = SND_SPELL_TELEPORT; break;
		case SOUND_TPOTHER:   snd = SND_MONSTER_TELEPORT; break;
		case SOUND_SHOOT:     snd = SND_ATTACK_BOW; break;
		case SOUND_QUAFF:     snd = SND_USE_POTION; break;
		case SOUND_ZAP:       snd = SND_USE_ROD; break;
		case SOUND_WALK:      snd = SND_WALK; break;
		case SOUND_HITWALL:   snd = SND_ACTION_FAILED; break;
		case SOUND_EAT:       snd = SND_USE_FOOD; break;
		case SOUND_STORE1:
		case SOUND_STORE2:    snd = SND_STORE_SELL_BAD; break;
		case SOUND_STORE3:
		case SOUND_STORE4:    snd = SND_STORE_SELL_GOOD; break;
		case SOUND_DIG:       snd = SND_TUNNEL_GRANITE; break;
		case SOUND_OPENDOOR:  snd = SND_OPEN; break;
		case SOUND_SHUTDOOR:  snd = SND_CLOSE; break;
		case SOUND_TPLEVEL:   snd = SND_DEPTH_JUMP; break;
		case SOUND_SCROLL:    snd = SND_USE_SCROLL; break;
		case SOUND_BUY:       snd = SND_STORE_BUY; break;
		case SOUND_SELL:      snd = SND_STORE_SELL; break;
		case SOUND_WARN:      snd = SND_WARN_HITPOINT; break;
		case SOUND_QUEST:     snd = SND_QUEST_DONE; break;
		case SOUND_WINNER:    snd = SND_CHARACTER_WIN; break;
		case SOUND_ILLEGAL:
		case SOUND_FAIL:      snd = SND_ACTION_FAILED; break;
		case SOUND_FALL:      snd = SND_TRAP_DOOR; break;
		case SOUND_FIRE:
		case SOUND_ACID:
		case SOUND_ELEC:
		case SOUND_COLD:
		case SOUND_DESTITEM:  snd = SND_OBJECT_DESTROYED; break;
		case SOUND_EXPLODE:   snd = SND_SPELL_BALL; break;
		default: break;
	}

	if (snd >= 0)
	{
		sound(SNDGRP_EVENT, snd, 0);
	}
}

void town_illuminate(bool daytime)
{
	(void)daytime;
}

cptr likert(int x, int y)
{
	if (y <= 0) y = 1;
	if (x < 0) return "Very Bad";
	switch (x / y)
	{
		case 0:
		case 1:  return "Bad";
		case 2:  return "Poor";
		case 3:
		case 4:  return "Fair";
		case 5:  return "Good";
		case 6:  return "Very Good";
		case 7:
		case 8:  return "Excellent";
		case 9:
		case 10:
		case 11:
		case 12:
		case 13: return "Superb";
		case 14:
		case 15:
		case 16:
		case 17: return "Chaos Rank";
		default: return "Amber [III]";
	}
}

bool object_squelch_p(object_type *o_ptr)
{
#ifdef TNB_SQUELCH
	object_kind *k_ptr;
	if (!o_ptr || !o_ptr->k_idx) return FALSE;
	k_ptr = &k_info[o_ptr->k_idx];
	if (k_ptr->squelch == SQUELCH_ALL) return TRUE;
	if (k_ptr->squelch == SQUELCH_CURSED && (o_ptr->ident & IDENT_CURSED)) return TRUE;
#else
	(void)o_ptr;
#endif
	return FALSE;
}

bool item_tester_hook_cast(const object_type *o_ptr)
{
	if (p_ptr->realm1 && (o_ptr->tval == p_ptr->realm1 + TV_LIFE_BOOK - 1)) return TRUE;
	if (p_ptr->realm2 && (o_ptr->tval == p_ptr->realm2 + TV_LIFE_BOOK - 1)) return TRUE;
	return FALSE;
}

bool item_tester_hook_study(const object_type *o_ptr)
{
	return item_tester_hook_cast(o_ptr);
}

char *store_cost(object_type *o_ptr)
{
	static char buf[32];
	sprintf(buf, "%ld", (long)object_value(o_ptr));
	return buf;
}

void target_set_location(int y, int x)
{
	p_ptr->target_who = -1;
	p_ptr->target_row = y;
	p_ptr->target_col = x;
	p_ptr->target_set = TRUE;
}

void target_set_monster(int m_idx)
{
	p_ptr->target_who = m_idx;
	if (m_idx > 0 && m_idx < m_max)
	{
		p_ptr->target_row = m_list[m_idx].fy;
		p_ptr->target_col = m_list[m_idx].fx;
		p_ptr->target_set = TRUE;
	}
	else
	{
		p_ptr->target_set = FALSE;
	}
}

void macro_delete(int index)
{
	int i;
	if (index < 0 || index >= macro__num) return;
	for (i = index; i < macro__num - 1; i++)
	{
		macro__pat[i] = macro__pat[i + 1];
		macro__act[i] = macro__act[i + 1];
		macro__cmd[i] = macro__cmd[i + 1];
	}
	macro__num--;
}

bool sense_chance(int *mage, int *warrior)
{
	int chance = p_ptr->lev;
	int bonus;

	if (p_ptr->stat_use[A_INT] > 18)
	{
		bonus = p_ptr->stat_use[A_INT] - 18;
		chance += 15 + bonus / 20;
	}
	else
	{
		chance += p_ptr->stat_use[A_INT] - 8;
	}

	if (p_ptr->stat_use[A_WIS] > 18)
	{
		bonus = p_ptr->stat_use[A_WIS] - 18;
		chance += 15 + bonus / 20;
	}
	else
	{
		chance += p_ptr->stat_use[A_WIS] - 8;
	}

	if (chance < 0) chance = 0;
	if (chance > 100) chance = 100;

	*mage = chance;
	*warrior = chance;
	return (p_ptr->lev >= 20) ? TRUE : FALSE;
}
