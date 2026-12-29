/* File: ldl-steam.c */
/* Purpose: OmnibandTk adapter glue for Steamband 0.4.1 */

#define LDL_SOUND_C
#include <stdarg.h>
#include <tcl.h>
#include "angband.h"
#include "tnb.h"

extern cptr r_info_flags1[];
extern cptr r_info_flags2[];
extern cptr r_info_flags3[];
extern cptr r_info_flags4[];
extern cptr r_info_flags5[];
extern cptr r_info_flags6[];
extern cptr r_info_flags7[];
extern cptr r_info_flags8[];

char **r_info_flags[10] = {
	NULL,
	(char **) r_info_flags1,
	(char **) r_info_flags2,
	(char **) r_info_flags3,
	(char **) r_info_flags4,
	(char **) r_info_flags5,
	(char **) r_info_flags6,
	(char **) r_info_flags7,
	(char **) r_info_flags8
};
int r_info_flags_max = 8;


cptr keyword_slot[] = {
	"INVEN_WIELD", "INVEN_GUN", "INVEN_LEFT", "INVEN_RIGHT",
	"INVEN_NECK", "INVEN_LITE", "INVEN_BODY", "INVEN_OUTER",
	"INVEN_LEG", "INVEN_HEAD", "INVEN_HANDS", "INVEN_FEET",
	NULL
};

void init_sound(void)
{
	/* Sound subsystem initialized by OmnibandTk */
}

bool sense_chance(int *mage, int *warrior)
{
	int chance = p_ptr->lev * 2;
	if (chance > 100) chance = 100;
	*mage = chance;
	*warrior = chance;
	return (p_ptr->lev >= 10) ? TRUE : FALSE;
}

/*
 * Compute Steamband's 8 Character Info ability ratings matching files.c display_player_various():
 * [0]=Fighting, [1]=Shooting, [2]=Saving Throw, [3]=Stealth,
 * [4]=Perception, [5]=Searching, [6]=Disarming, [7]=Magic Device
 */
void ldl_steam_abilities(int out[8])
{
	object_type *o_ptr;
	int tmp, xthn, xthb, xdis, xdev, xsav, xstl, xsrh, xfos;

	/* Fighting Skill (with current weapon) */
	o_ptr = &inventory[INVEN_WIELD];
	if (p_ptr->skills[SK_ACC_STRIKE].skill_rank > 0)
		tmp = p_ptr->to_h + o_ptr->to_h + p_ptr->skills[SK_ACC_STRIKE].skill_rank;
	else
		tmp = p_ptr->to_h + o_ptr->to_h;
	if (tmp < 0) tmp = 0;

	xthn = (p_ptr->skills[SK_TOHIT].skill_rank * 5) + (tmp * BTH_PLUS_ADJ);
	if ((p_ptr->skills[SK_INTER_COMBAT].skill_max > 0) && (o_ptr->k_idx > 0))
		xthn += p_ptr->skills[SK_INTER_COMBAT].skill_rank * 4;
	if ((p_ptr->skills[SK_ADV_COMBAT].skill_max > 0) && (o_ptr->k_idx > 0))
		xthn += p_ptr->skills[SK_ADV_COMBAT].skill_rank * 3;
	if ((p_ptr->skills[SK_MASTER_COMBAT].skill_max > 0) && (o_ptr->k_idx > 0))
		xthn += p_ptr->skills[SK_MASTER_COMBAT].skill_rank * 2;
	if ((p_ptr->skills[SK_TOHIT_MARTIAL].skill_max > 0) && (o_ptr->k_idx == 0))
		xthn += p_ptr->skills[SK_TOHIT_MARTIAL].skill_rank * 6;
	if ((p_ptr->skills[SK_INTER_MARTIAL].skill_max > 0) && (o_ptr->k_idx == 0))
		xthn += p_ptr->skills[SK_INTER_MARTIAL].skill_rank * 5;
	if ((p_ptr->skills[SK_ADV_MARTIAL].skill_max > 0) && (o_ptr->k_idx == 0))
		xthn += p_ptr->skills[SK_ADV_MARTIAL].skill_rank * 4;
	if (p_ptr->skills[SK_HAFTED].skill_max > 0 && o_ptr->tval == TV_HAFTED)
		xthn += p_ptr->skills[SK_HAFTED].skill_rank * 4;
	if (p_ptr->skills[SK_HAFTED_MASTER].skill_max > 0 && o_ptr->tval == TV_HAFTED)
		xthn += p_ptr->skills[SK_HAFTED_MASTER].skill_rank * 6;
	if (p_ptr->skills[SK_POLEARM].skill_max > 0 && o_ptr->tval == TV_POLEARM)
		xthn += p_ptr->skills[SK_POLEARM].skill_rank * 4;
	if (p_ptr->skills[SK_POLEARM_MASTER].skill_max > 0 && o_ptr->tval == TV_POLEARM)
		xthn += p_ptr->skills[SK_POLEARM_MASTER].skill_rank * 6;
	if (p_ptr->skills[SK_SWORD].skill_max > 0 && o_ptr->tval == TV_SWORD)
		xthn += p_ptr->skills[SK_SWORD].skill_rank * 4;
	if (p_ptr->skills[SK_SWORD_MASTER].skill_max > 0 && o_ptr->tval == TV_SWORD)
		xthn += p_ptr->skills[SK_SWORD_MASTER].skill_rank * 6;
	if (p_ptr->skills[SK_DAGGER].skill_max > 0 && o_ptr->tval == TV_DAGGER)
		xthn += p_ptr->skills[SK_DAGGER].skill_rank * 4;
	if (p_ptr->skills[SK_DAGGER_MASTER].skill_max > 0 && o_ptr->tval == TV_DAGGER)
		xthn += p_ptr->skills[SK_DAGGER_MASTER].skill_rank * 6;
	if (p_ptr->skills[SK_AXES].skill_max > 0 && o_ptr->tval == TV_AXES)
		xthn += p_ptr->skills[SK_AXES].skill_rank * 4;
	if (p_ptr->skills[SK_AXES_MASTER].skill_max > 0 && o_ptr->tval == TV_AXES)
		xthn += p_ptr->skills[SK_AXES_MASTER].skill_rank * 6;
	if (p_ptr->skills[SK_BLUNT].skill_max > 0 && o_ptr->tval == TV_BLUNT)
		xthn += p_ptr->skills[SK_BLUNT].skill_rank * 4;
	if (p_ptr->skills[SK_BLUNT_MASTER].skill_max > 0 && o_ptr->tval == TV_BLUNT)
		xthn += p_ptr->skills[SK_BLUNT_MASTER].skill_rank * 6;

	/* Shooting Skill (with current gun) */
	o_ptr = &inventory[INVEN_GUN];
	tmp = p_ptr->to_h + o_ptr->to_h;
	if (p_ptr->skills[SK_ACC_SHOT].skill_rank > 0)
		tmp += p_ptr->skills[SK_ACC_SHOT].skill_rank;
	xthb = (p_ptr->skills[SK_TOHIT_SHOOTING].skill_rank * 5) + (tmp * BTH_PLUS_ADJ);
	if (p_ptr->skills[SK_INTER_SHOOTING].skill_rank > 0)
		xthb += p_ptr->skills[SK_INTER_SHOOTING].skill_rank * 4;
	if (p_ptr->skills[SK_ADV_SHOOTING].skill_rank > 0)
		xthb += p_ptr->skills[SK_ADV_SHOOTING].skill_rank * 3;
	if (p_ptr->skills[SK_MASTER_SHOOTING].skill_rank > 0)
		xthb += p_ptr->skills[SK_MASTER_SHOOTING].skill_rank * 2;

	/* Disarming */
	if (p_ptr->skills[SK_DISARM_GOOD].skill_max > 0)
		xdis = 4 * p_ptr->skills[SK_DISARM_GOOD].skill_rank;
	else if (p_ptr->skills[SK_DISARM_NORM].skill_max > 0)
		xdis = 3 * p_ptr->skills[SK_DISARM_NORM].skill_rank;
	else if (p_ptr->skills[SK_DISARM_POOR].skill_max > 0)
		xdis = 2 * p_ptr->skills[SK_DISARM_POOR].skill_rank;
	else
		xdis = 1;

	/* Devices */
	if (p_ptr->skills[SK_DEVICE_GOOD].skill_max > 0)
		xdev = 3 * p_ptr->skills[SK_DEVICE_GOOD].skill_rank;
	else if (p_ptr->skills[SK_DEVICE_NORM].skill_max > 0)
		xdev = 2 * p_ptr->skills[SK_DEVICE_NORM].skill_rank;
	else if (p_ptr->skills[SK_DEVICE_POOR].skill_max > 0)
		xdev = p_ptr->skills[SK_DEVICE_POOR].skill_rank;
	else
		xdev = 1;

	/* Saving throw */
	xsav = p_ptr->skill_sav;

	/* Stealth */
	if (p_ptr->skills[SK_STEALTH_GOOD].skill_max > 0)
		xstl = 3 * p_ptr->skills[SK_STEALTH_GOOD].skill_rank / 2;
	else if (p_ptr->skills[SK_STEALTH_NORM].skill_max > 0)
		xstl = p_ptr->skills[SK_STEALTH_NORM].skill_rank;
	else if (p_ptr->skills[SK_STEALTH_POOR].skill_max > 0)
		xstl = p_ptr->skills[SK_STEALTH_POOR].skill_rank / 2;
	else
		xstl = 1;

	/* Searching Ability */
	if (p_ptr->skills[SK_SEARCHING_GOOD].skill_max > 0)
		xsrh = 5 * p_ptr->skills[SK_SEARCHING_GOOD].skill_rank;
	else if (p_ptr->skills[SK_SEARCHING_NORM].skill_max > 0)
		xsrh = 3 * p_ptr->skills[SK_SEARCHING_NORM].skill_rank;
	else if (p_ptr->skills[SK_SEARCHING_POOR].skill_max > 0)
		xsrh = p_ptr->skills[SK_SEARCHING_POOR].skill_rank;
	else
		xsrh = 1;
	if (p_ptr->skills[SK_TRAILBLAZER].skill_max > 0)
		xsrh += p_ptr->skills[SK_TRAILBLAZER].skill_rank / 2;

	/* Searching Frequency (Perception) */
	if (p_ptr->skills[SK_SEARCHING_GOOD].skill_max > 0)
		xfos = 3 * p_ptr->skills[SK_SEARCHING_GOOD].skill_rank;
	else if (p_ptr->skills[SK_SEARCHING_NORM].skill_max > 0)
		xfos = 2 * p_ptr->skills[SK_SEARCHING_NORM].skill_rank;
	else if (p_ptr->skills[SK_SEARCHING_POOR].skill_max > 0)
		xfos = p_ptr->skills[SK_SEARCHING_POOR].skill_rank;
	else
		xfos = 1;
	if (p_ptr->skills[SK_TRAILBLAZER].skill_max > 0)
		xfos += p_ptr->skills[SK_TRAILBLAZER].skill_rank / 2;

	out[0] = xthn;
	out[1] = xthb;
	out[2] = xsav;
	out[3] = xstl;
	out[4] = xfos;
	out[5] = xsrh;
	out[6] = xdis;
	out[7] = xdev;
}

/*
 * Structured info / Choice-window helpers for Steamband power lists
 * (mirrors CthAngbandTk's ldl-cth.c custom_choice / info bridge).
 */
static Tcl_DString steam_info_ds;
static Tcl_DString steam_info_cols_ds;
static int steam_info_active = 0;

void steam_info_begin_cols(cptr cols_spec)
{
	if (steam_info_active)
	{
		Tcl_DStringFree(&steam_info_ds);
		Tcl_DStringFree(&steam_info_cols_ds);
	}
	Tcl_DStringInit(&steam_info_ds);
	Tcl_DStringInit(&steam_info_cols_ds);
	if (cols_spec && cols_spec[0])
		Tcl_DStringAppend(&steam_info_cols_ds, cols_spec, -1);
	steam_info_active = 1;
}

void steam_info_add_row(char key, int ncols, ...)
{
	va_list ap;
	char keybuf[2];
	int i;

	if (!steam_info_active) return;

	keybuf[0] = key;
	keybuf[1] = '\0';

	Tcl_DStringStartSublist(&steam_info_ds);
	Tcl_DStringAppendElement(&steam_info_ds, keybuf);
	va_start(ap, ncols);
	for (i = 0; i < ncols; i++)
	{
		cptr val = va_arg(ap, cptr);
		Tcl_DStringAppendElement(&steam_info_ds, val ? val : "");
	}
	va_end(ap);
	Tcl_DStringEndSublist(&steam_info_ds);
}

void steam_info_show(cptr title)
{
	if (!steam_info_active) return;
	if (Tcl_DStringLength(&steam_info_cols_ds) > 0)
	{
		angtk_eval("angband_display", "info", "show", (char *)title,
			Tcl_DStringValue(&steam_info_ds),
			Tcl_DStringValue(&steam_info_cols_ds), NULL);
	}
	else
	{
		angtk_eval("angband_display", "info", "show", (char *)title,
			Tcl_DStringValue(&steam_info_ds), NULL);
	}
	Tcl_DStringFree(&steam_info_ds);
	Tcl_DStringFree(&steam_info_cols_ds);
	steam_info_active = 0;
}

void steam_hide_term_info(void)
{
	angtk_eval("angband_display", "info", "hide", NULL);
}

void steam_choice_show(cptr title)
{
	if (!steam_info_active) return;
	if (Tcl_DStringLength(&steam_info_cols_ds) > 0)
	{
		angtk_eval("angband_display", "custom_choice", "show", (char *)title,
			Tcl_DStringValue(&steam_info_ds),
			Tcl_DStringValue(&steam_info_cols_ds), NULL);
	}
	else
	{
		angtk_eval("angband_display", "custom_choice", "show", (char *)title,
			Tcl_DStringValue(&steam_info_ds), NULL);
	}
	Tcl_DStringFree(&steam_info_ds);
	Tcl_DStringFree(&steam_info_cols_ds);
	steam_info_active = 0;
}

void steam_choice_hide(void)
{
	angtk_eval("angband_display", "custom_choice", "hide", NULL);
}
