/* File: ldl-z262.c */
/* Purpose: OmnibandTk compatibility helpers for Zangband 2.6.2 */

#include "angband.h"
#include "tnb.h"
#include "sound.h"
#include <tcl.h>
#include <stdarg.h>

extern Tcl_Interp *g_interp;

static cave_type ldl_dummy_cave = {0};

cave_type *ldl_area(int ry, int rx)
{
	int wy = ry + min_hgt;
	int wx = rx + min_wid;
	if (!in_bounds2(wy, wx)) return &ldl_dummy_cave;
	return area(wy, wx);
}

/*
 * Map visible Zangband 2.6.2 fields (stores, buildings, locked/jammed doors,
 * glyphs, visible traps) to legacy f_info[] feature indices so OmnibandTk
 * renders them with proper icons.
 */
int ldl_field_feat(int ry, int rx)
{
	cave_type *c_ptr = ldl_area(ry, rx);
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

cptr ldl_field_name(int ry, int rx)
{
	cave_type *c_ptr = ldl_area(ry, rx);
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
		sound(SNDGRP_EVENT, snd, 0x02);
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
	byte feel = FEEL_NONE;

	if (!o_ptr || !o_ptr->k_idx) return FALSE;
	if (!can_player_destroy_object(o_ptr)) return FALSE;

	k_ptr = &k_info[o_ptr->k_idx];
	if (k_ptr->squelch == SQUELCH_NONE) return FALSE;
	if (k_ptr->squelch == SQUELCH_ALL) return TRUE;

	if (o_ptr->tval >= TV_SHOT && o_ptr->tval <= TV_HARD_ARMOR)
	{
		if (object_known_p(o_ptr))
		{
			if (broken_p(o_ptr) || cursed_p(o_ptr)) feel = FEEL_CURSED;
			else if (ego_item_p(o_ptr)) feel = FEEL_EXCELLENT;
			else if (o_ptr->to_h > 0 || o_ptr->to_d > 0 || o_ptr->to_a > 0) feel = FEEL_GOOD;
			else feel = FEEL_AVERAGE;
		}
		else if (o_ptr->ident & IDENT_SENSE)
		{
			feel = o_ptr->feeling;
		}
	}
	else if (object_known_p(o_ptr))
	{
		feel = FEEL_AVERAGE;
	}

	switch (feel)
	{
		case FEEL_BROKEN:
		case FEEL_TERRIBLE:
		case FEEL_WORTHLESS:
		case FEEL_CURSED:
		case FEEL_BAD:
		case FEEL_TAINTED:
			return (k_ptr->squelch >= SQUELCH_CURSED);
		case FEEL_UNCURSED:
		case FEEL_AVERAGE:
			return (k_ptr->squelch >= SQUELCH_AVERAGE);
		case FEEL_GOOD:
			return (k_ptr->squelch >= SQUELCH_GOOD);
		case FEEL_EXCELLENT:
			return (k_ptr->squelch >= SQUELCH_EXCELLENT);
		default:
			break;
	}
#else
	(void)o_ptr;
#endif
	return FALSE;
}

void target_set_location(int y, int x)
{
	p_ptr->target_who = -1;
	p_ptr->target_row = y;
	p_ptr->target_col = x;
	p_ptr->target_set = TRUE;
	p_ptr->redraw |= (PR_TARGET);
	target_state |= TARGET_STATE_CHANGE;
	target_vis = TRUE;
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
	p_ptr->redraw |= (PR_TARGET);
	target_state |= TARGET_STATE_CHANGE;
	target_vis = (p_ptr->target_who != 0);
}

#ifdef FRAZBANDTK
/*
 * TNB: Structured Info Window / Choice Window bridge for Frazband New Magic
 * (mirrors SteambandTk's ldl-steam.c / CthAngbandTk's ldl-cth.c bridge).
 */
static Tcl_DString fraz_info_ds;
static Tcl_DString fraz_info_cols_ds;
static int fraz_info_active = 0;

void fraz_info_begin_cols(cptr cols_spec)
{
	if (fraz_info_active)
	{
		Tcl_DStringFree(&fraz_info_ds);
		Tcl_DStringFree(&fraz_info_cols_ds);
	}
	Tcl_DStringInit(&fraz_info_ds);
	Tcl_DStringInit(&fraz_info_cols_ds);
	if (cols_spec && cols_spec[0])
		Tcl_DStringAppend(&fraz_info_cols_ds, cols_spec, -1);
	fraz_info_active = 1;
}

void fraz_info_add_row(char key, int ncols, ...)
{
	va_list ap;
	char keybuf[2];
	int i;

	if (!fraz_info_active) return;

	keybuf[0] = key;
	keybuf[1] = '\0';

	Tcl_DStringStartSublist(&fraz_info_ds);
	Tcl_DStringAppendElement(&fraz_info_ds, keybuf);
	va_start(ap, ncols);
	for (i = 0; i < ncols; i++)
	{
		cptr val = va_arg(ap, cptr);
		Tcl_DStringAppendElement(&fraz_info_ds, val ? val : "");
	}
	va_end(ap);
	Tcl_DStringEndSublist(&fraz_info_ds);
}

void fraz_info_show(cptr title)
{
	if (!fraz_info_active) return;
	if (Tcl_DStringLength(&fraz_info_cols_ds) > 0)
	{
		angtk_eval("angband_display", "info", "show", (char *)title,
			Tcl_DStringValue(&fraz_info_ds),
			Tcl_DStringValue(&fraz_info_cols_ds), NULL);
	}
	else
	{
		angtk_eval("angband_display", "info", "show", (char *)title,
			Tcl_DStringValue(&fraz_info_ds), NULL);
	}
	Tcl_DStringFree(&fraz_info_ds);
	Tcl_DStringFree(&fraz_info_cols_ds);
	fraz_info_active = 0;
}

void fraz_info_hide(void)
{
	angtk_eval("angband_display", "info", "hide", NULL);
}

void fraz_choice_show(cptr title)
{
	if (!fraz_info_active) return;
	if (Tcl_DStringLength(&fraz_info_cols_ds) > 0)
	{
		angtk_eval("angband_display", "custom_choice", "show", (char *)title,
			Tcl_DStringValue(&fraz_info_ds),
			Tcl_DStringValue(&fraz_info_cols_ds), NULL);
	}
	else
	{
		angtk_eval("angband_display", "custom_choice", "show", (char *)title,
			Tcl_DStringValue(&fraz_info_ds), NULL);
	}
	Tcl_DStringFree(&fraz_info_ds);
	Tcl_DStringFree(&fraz_info_cols_ds);
	fraz_info_active = 0;
}

void fraz_choice_hide(void)
{
	angtk_eval("angband_display", "custom_choice", "hide", NULL);
}

#ifdef USE_NEW_MAGIC
/*
 * TNB: Native Tk modal picker for Frazband's get_spell_from_grand_list().
 * Displays unlimited spells / saved lists with live search, columns
 * (Name, Level, Mana, Fail%, Info), and full spell description preview.
 * Returns selected index 0..num-1, or -1 if cancelled.
 */
int fraz_pick_from_grand_list(cptr prompt, int num, int num_lists,
	cptr *spell_names, const int *spell_nums)
{
	Tcl_DString ds;
	Tcl_Obj *cmdObj[4];
	int i, res = -1;

	Tcl_DStringInit(&ds);

	for (i = 0; i < num; i++)
	{
		char idxbuf[16], levbuf[16], manabuf[16], failbuf[16];
		char infobuf[32];
		cptr desc = "";
		char descbuf[512];

		strnfmt(idxbuf, sizeof(idxbuf), "%d", i);
		levbuf[0] = manabuf[0] = failbuf[0] = infobuf[0] = '\0';

		if (i < num_lists)
		{
			cptr list_str = NULL;
			int sp_idx = spell_nums[i];
			strnfmt(infobuf, sizeof(infobuf), "[Spell List]");
			if (sp_idx < 0 && (-sp_idx) < spell_list_num)
				list_str = spell_list_str[-sp_idx];
			else if (sp_idx > 0)
				list_str = quarky_str(sp_idx);

			descbuf[0] = '\0';
			if (list_str)
			{
				int k, nsp = (int)strlen(list_str) / 2;
				for (k = 0; k < nsp; k++)
				{
					int sp = spell_number(list_str[k * 2], list_str[k * 2 + 1]);
					if (sp > 0 && sp < MAX_SPELLS_CURRENT)
					{
						if (k > 0) strncat(descbuf, ", ", sizeof(descbuf) - strlen(descbuf) - 1);
						strncat(descbuf, new_spell_name[sp], sizeof(descbuf) - strlen(descbuf) - 1);
					}
				}
			}
			desc = descbuf[0] ? descbuf : "Saved spell list.";
		}
		else
		{
			int sp = spell_nums[i];
			if (sp > 0 && sp < MAX_SPELLS_CURRENT)
			{
				strnfmt(levbuf, sizeof(levbuf), "%d", calculate_spell_level(sp));
				strnfmt(manabuf, sizeof(manabuf), "%d", calculate_mana(sp));
				strnfmt(failbuf, sizeof(failbuf), "%d%%", spell_chance_new(sp));
				spell_info_new(infobuf, sp);
				desc = new_spell_desc[sp] ? new_spell_desc[sp] : "";
			}
		}

		Tcl_DStringStartSublist(&ds);
		Tcl_DStringAppendElement(&ds, idxbuf);
		Tcl_DStringAppendElement(&ds, spell_names[i] ? spell_names[i] : "");
		Tcl_DStringAppendElement(&ds, levbuf);
		Tcl_DStringAppendElement(&ds, manabuf);
		Tcl_DStringAppendElement(&ds, failbuf);
		Tcl_DStringAppendElement(&ds, infobuf);
		Tcl_DStringAppendElement(&ds, desc);
		Tcl_DStringEndSublist(&ds);
	}

	cmdObj[0] = Tcl_NewStringObj("NSFrazSpell::Pick", -1);
	cmdObj[1] = Tcl_NewStringObj(prompt ? prompt : "Select", -1);
	cmdObj[2] = Tcl_NewStringObj(Tcl_DStringValue(&ds), Tcl_DStringLength(&ds));
	for (i = 0; i < 3; i++) Tcl_IncrRefCount(cmdObj[i]);

	if (Tcl_EvalObjv(g_interp, 3, cmdObj, TCL_EVAL_GLOBAL) == TCL_OK)
	{
		if (Tcl_GetIntFromObj(g_interp, Tcl_GetObjResult(g_interp), &res) != TCL_OK)
			res = -1;
	}
	else
	{
		Tcl_BackgroundError(g_interp);
		res = -1;
	}

	for (i = 0; i < 3; i++) Tcl_DecrRefCount(cmdObj[i]);
	Tcl_DStringFree(&ds);

	if (res < 0 || res >= num) return -1;
	return res;
}
#endif /* USE_NEW_MAGIC */
#endif /* FRAZBANDTK */
