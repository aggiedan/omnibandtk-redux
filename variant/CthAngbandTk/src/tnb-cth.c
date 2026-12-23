/* File: tnb-cth.c */
/* Purpose: OmnibandTk adapter glue for Cthangband 4.1.0 */

#include <tcl.h>
#define TNB_SOUND_C
#include "angband.h"
#include "tnb.h"

bool easy_floor = FALSE;
bool point_based = FALSE;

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
	int plev = skill_set[SKILL_DEVICE].value / 2;
	int chance = (plev * 2 > 100) ? 100 : (plev * 2);

	*mage = 0;
	*warrior = chance;
	return (plev > 20) ? TRUE : FALSE;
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

void get_virtues(void)
{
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
	return ((m_ptr->smart & SM_ALLY) != 0);
}

int racial_chance(s16b min_level, int use_stat, int difficulty)
{
	int plev = skill_set[SKILL_RACIAL].value / 2;
	int stat = p_ptr->stat_cur[use_stat];
	int i, sum = 0;

	if (p_ptr->confused) return 100;

	if (plev < min_level)
	{
		difficulty += ((min_level - plev) / 3);
	}
	if (difficulty > 100) difficulty = 100;

	if (p_ptr->stun)
	{
		difficulty += p_ptr->stun;
	}
	else if (plev > min_level)
	{
		int lev_adj = ((plev - min_level) / 3);
		if (lev_adj > 10) lev_adj = 10;
		difficulty -= lev_adj;
	}

	if (difficulty < 5) difficulty = 5;

	/* Exact failure probability of: randint(stat) < (difficulty/2) + randint(difficulty/2) */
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

int objcmd_building(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	(void) clientData; (void) objc; (void) objv;
	Tcl_SetObjResult(interp, Tcl_NewListObj(0, NULL));
	return TCL_OK;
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

bool item_tester_hook_cast(object_type *o_ptr)
{
	return (o_ptr->tval == TV_SORCERY_BOOK ||
		o_ptr->tval == TV_CONJURATION_BOOK ||
		o_ptr->tval == TV_NECROMANCY_BOOK ||
		o_ptr->tval == TV_THAUMATURGY_BOOK);
}

bool item_tester_hook_study(object_type *o_ptr)
{
	return item_tester_hook_cast(o_ptr);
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
	return TRUE;
}

bool target_set_monster(int m_idx)
{
	if (m_idx <= 0 || m_idx >= m_max) return FALSE;
	target_who = m_idx;
	target_row = m_list[m_idx].fy;
	target_col = m_list[m_idx].fx;
	return TRUE;
}

int cth_birth_realm1 = 0;
int cth_birth_realm2 = 0;

static const int cth_book_skills[4] = {
	SKILL_SORCERY,
	SKILL_THAUMATURGY,
	SKILL_CONJURATION,
	SKILL_NECROMANCY
};

static cptr cth_realm_names[5] = {
	"None",
	"Sorcery",
	"Thaumaturgy",
	"Conjuration",
	"Necromancy"
};

cptr cth_get_realm_name(int which)
{
	int found[2] = { 0, 0 };
	int n = 0;
	int i;

	if (which != 1 && which != 2)
		return "None";

	/* Prefer explicit birth selection when it matches the character's skills */
	if (cth_birth_realm1 >= 1 && cth_birth_realm1 <= 4 &&
	    skill_set[cth_book_skills[cth_birth_realm1 - 1]].value > 0)
	{
		found[n++] = cth_birth_realm1;
		if (cth_birth_realm2 >= 1 && cth_birth_realm2 <= 4 &&
		    cth_birth_realm2 != cth_birth_realm1 &&
		    skill_set[cth_book_skills[cth_birth_realm2 - 1]].value > 0)
		{
			found[n++] = cth_birth_realm2;
		}
	}

	/* Check starting book skills (e.g. after loading a savefile) */
	for (i = 0; i < 4 && n < 2; i++)
	{
		if (skill_set[cth_book_skills[i]].base > 0 &&
		    found[0] != i + 1)
			found[n++] = i + 1;
	}

	/* Fall back to any learned book skills */
	for (i = 0; i < 4 && n < 2; i++)
	{
		if (skill_set[cth_book_skills[i]].value > 0 &&
		    found[0] != i + 1)
			found[n++] = i + 1;
	}

	return cth_realm_names[found[which - 1]];
}

cptr cth_get_patron_name(void)
{
	if (p_ptr->chaos_patron >= 0 && p_ptr->chaos_patron < MAX_PATRON)
		return chaos_patron_shorts[p_ptr->chaos_patron];
	return "None";
}

void cth_init_starting_skills(int race)
{
	int i;
	player_race *r_ptr = &race_info[race];

	for (i = 0; i < MAX_SKILLS; i++)
	{
		skill_set[i].value = 0;
		skill_set[i].max_value = 0;
		skill_set[i].experience = 0;
		skill_set[i].base = 0;
		skill_set[i].ceiling = 100;
	}

	/* Template starting skills (from CthAngband 4.1.0 birth.c) */
	switch (p_ptr->ptemplate)
	{
		case TPL_ADVENTURER:
			skill_set[SKILL_TOUGH].value += 1;
			skill_set[SKILL_DEVICE].value += 5;
			skill_set[SKILL_DISARM].value += 5;
			skill_set[SKILL_CLOSE].value += 20;
			skill_set[SKILL_STAB].value += 20;
			skill_set[SKILL_SLASH].value += 20;
			skill_set[SKILL_CRUSH].value += 20;
			skill_set[SKILL_MISSILE].value += 20;
			skill_set[SKILL_PERCEPTION].value += 10;
			skill_set[SKILL_SAVE].value += 20;
			skill_set[SKILL_SEARCH].value += 5;
			skill_set[SKILL_STEALTH].value += 5;
			skill_set[SKILL_HEDGE].value += 5;
			break;
		case TPL_SWASHBUCKLER:
			skill_set[SKILL_TOUGH].value += 1;
			skill_set[SKILL_DEVICE].value += 5;
			skill_set[SKILL_DISARM].value += 5;
			skill_set[SKILL_CLOSE].value += 15;
			skill_set[SKILL_STAB].value += 35;
			skill_set[SKILL_SLASH].value += 15;
			skill_set[SKILL_CRUSH].value += 15;
			skill_set[SKILL_MISSILE].value += 15;
			skill_set[SKILL_PERCEPTION].value += 15;
			skill_set[SKILL_SAVE].value += 15;
			skill_set[SKILL_SEARCH].value += 5;
			skill_set[SKILL_STEALTH].value += 5;
			break;
		case TPL_GLADIATOR:
			skill_set[SKILL_TOUGH].value += 2;
			skill_set[SKILL_DEVICE].value += 5;
			skill_set[SKILL_DISARM].value += 5;
			skill_set[SKILL_CLOSE].value += 30;
			skill_set[SKILL_STAB].value += 30;
			skill_set[SKILL_SLASH].value += 30;
			skill_set[SKILL_CRUSH].value += 30;
			skill_set[SKILL_MISSILE].value += 10;
			skill_set[SKILL_PERCEPTION].value += 10;
			skill_set[SKILL_SAVE].value += 10;
			skill_set[SKILL_SEARCH].value += 5;
			skill_set[SKILL_STEALTH].value += 5;
			skill_set[SKILL_MA].value += 1;
			break;
		case TPL_WARRIOR_MONK:
			skill_set[SKILL_TOUGH].value += 1;
			skill_set[SKILL_DEVICE].value += 5;
			skill_set[SKILL_DISARM].value += 5;
			skill_set[SKILL_CLOSE].value += 35;
			skill_set[SKILL_STAB].value += 10;
			skill_set[SKILL_SLASH].value += 10;
			skill_set[SKILL_CRUSH].value += 10;
			skill_set[SKILL_MISSILE].value += 10;
			skill_set[SKILL_PERCEPTION].value += 15;
			skill_set[SKILL_SAVE].value += 10;
			skill_set[SKILL_SEARCH].value += 5;
			skill_set[SKILL_STEALTH].value += 15;
			skill_set[SKILL_MA].value += 4;
			break;
		case TPL_ZEN_MONK:
			skill_set[SKILL_DEVICE].value += 5;
			skill_set[SKILL_DISARM].value += 5;
			skill_set[SKILL_CLOSE].value += 25;
			skill_set[SKILL_STAB].value += 10;
			skill_set[SKILL_SLASH].value += 10;
			skill_set[SKILL_CRUSH].value += 10;
			skill_set[SKILL_MISSILE].value += 10;
			skill_set[SKILL_PERCEPTION].value += 15;
			skill_set[SKILL_SAVE].value += 10;
			skill_set[SKILL_SEARCH].value += 10;
			skill_set[SKILL_STEALTH].value += 10;
			skill_set[SKILL_MA].value += 2;
			skill_set[SKILL_MINDCRAFTING].value += 1;
			skill_set[SKILL_CHI].value += 1;
			break;
		case TPL_ASSASSIN:
			skill_set[SKILL_DEVICE].value += 5;
			skill_set[SKILL_DISARM].value += 20;
			skill_set[SKILL_CLOSE].value += 30;
			skill_set[SKILL_STAB].value += 20;
			skill_set[SKILL_SLASH].value += 20;
			skill_set[SKILL_CRUSH].value += 20;
			skill_set[SKILL_MISSILE].value += 10;
			skill_set[SKILL_PERCEPTION].value += 20;
			skill_set[SKILL_SAVE].value += 10;
			skill_set[SKILL_SEARCH].value += 20;
			skill_set[SKILL_STEALTH].value += 30;
			break;
		case TPL_RANGER:
			skill_set[SKILL_TOUGH].value += 1;
			skill_set[SKILL_DEVICE].value += 5;
			skill_set[SKILL_DISARM].value += 10;
			skill_set[SKILL_CLOSE].value += 15;
			skill_set[SKILL_STAB].value += 15;
			skill_set[SKILL_SLASH].value += 15;
			skill_set[SKILL_CRUSH].value += 15;
			skill_set[SKILL_MISSILE].value += 35;
			skill_set[SKILL_PERCEPTION].value += 30;
			skill_set[SKILL_SAVE].value += 10;
			skill_set[SKILL_SEARCH].value += 20;
			skill_set[SKILL_STEALTH].value += 20;
			skill_set[SKILL_SHAMAN].value += 2;
			break;
		case TPL_SHAMAN:
			skill_set[SKILL_DEVICE].value += 10;
			skill_set[SKILL_DISARM].value += 5;
			skill_set[SKILL_CLOSE].value += 15;
			skill_set[SKILL_STAB].value += 15;
			skill_set[SKILL_SLASH].value += 15;
			skill_set[SKILL_CRUSH].value += 15;
			skill_set[SKILL_MISSILE].value += 15;
			skill_set[SKILL_PERCEPTION].value += 15;
			skill_set[SKILL_SAVE].value += 20;
			skill_set[SKILL_SEARCH].value += 10;
			skill_set[SKILL_STEALTH].value += 5;
			skill_set[SKILL_SHAMAN].value += 5;
			break;
		case TPL_MINDCRAFTER:
			skill_set[SKILL_DEVICE].value += 10;
			skill_set[SKILL_DISARM].value += 5;
			skill_set[SKILL_CLOSE].value += 15;
			skill_set[SKILL_STAB].value += 15;
			skill_set[SKILL_SLASH].value += 15;
			skill_set[SKILL_CRUSH].value += 15;
			skill_set[SKILL_MISSILE].value += 15;
			skill_set[SKILL_PERCEPTION].value += 15;
			skill_set[SKILL_SAVE].value += 15;
			skill_set[SKILL_SEARCH].value += 10;
			skill_set[SKILL_STEALTH].value += 5;
			skill_set[SKILL_MINDCRAFTING].value += 4;
			skill_set[SKILL_CHI].value += 2;
			break;
		case TPL_MAGE:
		{
			int book_skills[4] = { SKILL_SORCERY, SKILL_THAUMATURGY, SKILL_CONJURATION, SKILL_NECROMANCY };
			int s1 = (cth_birth_realm1 >= 1 && cth_birth_realm1 <= 4) ? (cth_birth_realm1 - 1) : rand_int(4);
			int s2 = (cth_birth_realm2 >= 1 && cth_birth_realm2 <= 4 && (cth_birth_realm2 - 1) != s1)
				? (cth_birth_realm2 - 1) : ((s1 + 1 + rand_int(3)) % 4);
			skill_set[SKILL_DEVICE].value += 25;
			skill_set[SKILL_DISARM].value += 5;
			skill_set[SKILL_CLOSE].value += 10;
			skill_set[SKILL_STAB].value += 10;
			skill_set[SKILL_SLASH].value += 10;
			skill_set[SKILL_CRUSH].value += 10;
			skill_set[SKILL_MISSILE].value += 10;
			skill_set[SKILL_PERCEPTION].value += 15;
			skill_set[SKILL_SAVE].value += 20;
			skill_set[SKILL_SEARCH].value += 10;
			skill_set[SKILL_STEALTH].value += 5;
			skill_set[SKILL_MANA].value += 4;
			skill_set[book_skills[s1]].value += 5;
			skill_set[book_skills[s2]].value += 5;
			break;
		}
		case TPL_WARLOCK:
		{
			int book_skills[4] = { SKILL_SORCERY, SKILL_THAUMATURGY, SKILL_CONJURATION, SKILL_NECROMANCY };
			int s1 = (cth_birth_realm1 >= 1 && cth_birth_realm1 <= 4) ? (cth_birth_realm1 - 1) : rand_int(4);
			skill_set[SKILL_TOUGH].value += 1;
			skill_set[SKILL_DEVICE].value += 10;
			skill_set[SKILL_DISARM].value += 5;
			skill_set[SKILL_CLOSE].value += 15;
			skill_set[SKILL_STAB].value += 15;
			skill_set[SKILL_SLASH].value += 15;
			skill_set[SKILL_CRUSH].value += 20;
			skill_set[SKILL_MISSILE].value += 10;
			skill_set[SKILL_PERCEPTION].value += 10;
			skill_set[SKILL_SAVE].value += 15;
			skill_set[SKILL_SEARCH].value += 10;
			skill_set[SKILL_STEALTH].value += 5;
			skill_set[SKILL_MANA].value += 2;
			skill_set[book_skills[s1]].value += 5;
			break;
		}
		case TPL_POWERWEAVER:
		{
			int book_skills[4] = { SKILL_SORCERY, SKILL_THAUMATURGY, SKILL_CONJURATION, SKILL_NECROMANCY };
			int s1 = (cth_birth_realm1 >= 1 && cth_birth_realm1 <= 4) ? (cth_birth_realm1 - 1) : rand_int(4);
			int s2 = (cth_birth_realm2 >= 1 && cth_birth_realm2 <= 4 && (cth_birth_realm2 - 1) != s1)
				? (cth_birth_realm2 - 1) : ((s1 + 1 + rand_int(3)) % 4);
			skill_set[SKILL_DEVICE].value += 15;
			skill_set[SKILL_DISARM].value += 5;
			skill_set[SKILL_CLOSE].value += 5;
			skill_set[SKILL_STAB].value += 5;
			skill_set[SKILL_SLASH].value += 5;
			skill_set[SKILL_CRUSH].value += 5;
			skill_set[SKILL_MISSILE].value += 5;
			skill_set[SKILL_PERCEPTION].value += 10;
			skill_set[SKILL_SAVE].value += 15;
			skill_set[SKILL_SEARCH].value += 10;
			skill_set[SKILL_STEALTH].value += 5;
			skill_set[SKILL_MANA].value += 2;
			skill_set[SKILL_CHI].value += 2;
			skill_set[SKILL_MINDCRAFTING].value += 3;
			skill_set[SKILL_SHAMAN].value += 3;
			skill_set[book_skills[s1]].value += 5;
			skill_set[book_skills[s2]].value += 5;
			break;
		}
		case TPL_TOURIST:
		default:
			skill_set[SKILL_DEVICE].value += 5;
			skill_set[SKILL_DISARM].value += 5;
			skill_set[SKILL_CLOSE].value += 10;
			skill_set[SKILL_STAB].value += 10;
			skill_set[SKILL_SLASH].value += 10;
			skill_set[SKILL_CRUSH].value += 10;
			skill_set[SKILL_MISSILE].value += 10;
			skill_set[SKILL_PERCEPTION].value += 5;
			skill_set[SKILL_SAVE].value += 5;
			skill_set[SKILL_SEARCH].value += 5;
			skill_set[SKILL_STEALTH].value += 5;
			break;
	}

	/* Template skills become base skills */
	for (i = 0; i < MAX_SKILLS; i++)
	{
		skill_set[i].base = skill_set[i].value;
	}
	skill_set[SKILL_TOUGH].base += 1;

	/* Add basic everyman & racial bonuses */
	skill_set[SKILL_TOUGH].value += 2;
	skill_set[SKILL_DEVICE].value += r_ptr->device_bonus;
	skill_set[SKILL_DISARM].value += r_ptr->disarm_bonus;
	skill_set[SKILL_CLOSE].value += r_ptr->melee_bonus;
	skill_set[SKILL_STAB].value += r_ptr->melee_bonus;
	skill_set[SKILL_SLASH].value += r_ptr->melee_bonus;
	skill_set[SKILL_CRUSH].value += r_ptr->melee_bonus;
	skill_set[SKILL_MISSILE].value += r_ptr->missile_bonus;
	skill_set[SKILL_PERCEPTION].value += r_ptr->perception_bonus;
	skill_set[SKILL_SAVE].value += r_ptr->save_bonus;
	skill_set[SKILL_SEARCH].value += r_ptr->search_bonus;
	skill_set[SKILL_STEALTH].value += r_ptr->stealth_bonus;

	for (i = 0; i < MAX_SKILLS; i++)
	{
		if (skill_set[i].value < 0)
			skill_set[i].value = 0;
		if (skill_set[i].value > skill_set[i].ceiling)
			skill_set[i].value = skill_set[i].ceiling;
		skill_set[i].max_value = skill_set[i].value;
	}
}

void create_random_name(int race, char *name)
{
	static cptr syl1[] = { "Az", "Cth", "Nyar", "Shub", "Yog", "Dag", "Hast", "Rly", "Kad", "Ulth" };
	static cptr syl2[] = { "a", "o", "u", "ul", "og", "ath", "or", "en", "ig", "ur" };
	static cptr syl3[] = { "th", "gh", "n", "r", "s", "l", "k", "m", "x", "g" };
	(void) race;
	if (!name) return;
	strcpy(name, syl1[rand_int(10)]);
	strcat(name, syl2[rand_int(10)]);
	strcat(name, syl3[rand_int(10)]);
}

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
		case SOUND_HITWALL: snd = SND_ACTION_FAILED; break;
		case SOUND_EAT: snd = SND_USE_FOOD; break;
		case SOUND_STORE1:
		case SOUND_STORE2: snd = SND_STORE_SELL_BAD; break;
		case SOUND_STORE3:
		case SOUND_STORE4: snd = SND_STORE_SELL_GOOD; break;
		case SOUND_DIG: snd = SND_TUNNEL_GRANITE; break;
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

static Tcl_DString cth_info_ds;
static Tcl_DString cth_info_cols_ds;
static int cth_info_active = 0;

void cth_info_begin_cols(cptr cols_spec)
{
	if (cth_info_active)
	{
		Tcl_DStringFree(&cth_info_ds);
		Tcl_DStringFree(&cth_info_cols_ds);
	}
	Tcl_DStringInit(&cth_info_ds);
	Tcl_DStringInit(&cth_info_cols_ds);
	if (cols_spec && cols_spec[0])
		Tcl_DStringAppend(&cth_info_cols_ds, cols_spec, -1);
	cth_info_active = 1;
}

void cth_info_begin(void)
{
	cth_info_begin_cols(NULL);
}

void cth_info_add(cptr line)
{
	if (!cth_info_active || !line) return;
	Tcl_DStringAppendElement(&cth_info_ds, line);
}

void cth_info_add_row(char key, int ncols, ...)
{
	va_list ap;
	char keybuf[2];
	int i;

	if (!cth_info_active) return;

	keybuf[0] = key;
	keybuf[1] = '\0';

	Tcl_DStringStartSublist(&cth_info_ds);
	Tcl_DStringAppendElement(&cth_info_ds, keybuf);
	va_start(ap, ncols);
	for (i = 0; i < ncols; i++)
	{
		cptr val = va_arg(ap, cptr);
		Tcl_DStringAppendElement(&cth_info_ds, val ? val : "");
	}
	va_end(ap);
	Tcl_DStringEndSublist(&cth_info_ds);
}

void cth_info_show(cptr title)
{
	if (!cth_info_active) return;
	if (Tcl_DStringLength(&cth_info_cols_ds) > 0)
	{
		angtk_eval("angband_display", "info", "show", (char *)title,
			Tcl_DStringValue(&cth_info_ds),
			Tcl_DStringValue(&cth_info_cols_ds), NULL);
	}
	else
	{
		angtk_eval("angband_display", "info", "show", (char *)title,
			Tcl_DStringValue(&cth_info_ds), NULL);
	}
	Tcl_DStringFree(&cth_info_ds);
	Tcl_DStringFree(&cth_info_cols_ds);
	cth_info_active = 0;
}

void cth_hide_term_info(void)
{
	angtk_eval("angband_display", "info", "hide", NULL);
}

void cth_choice_show(cptr title)
{
	if (!cth_info_active) return;
	if (Tcl_DStringLength(&cth_info_cols_ds) > 0)
	{
		angtk_eval("angband_display", "cth_choice", "show", (char *)title,
			Tcl_DStringValue(&cth_info_ds),
			Tcl_DStringValue(&cth_info_cols_ds), NULL);
	}
	else
	{
		angtk_eval("angband_display", "cth_choice", "show", (char *)title,
			Tcl_DStringValue(&cth_info_ds), NULL);
	}
	Tcl_DStringFree(&cth_info_ds);
	Tcl_DStringFree(&cth_info_cols_ds);
	cth_info_active = 0;
}

void cth_choice_hide(void)
{
	angtk_eval("angband_display", "cth_choice", "hide", NULL);
}
