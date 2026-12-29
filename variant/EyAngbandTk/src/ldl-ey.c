/* File: ldl-ey.c */
/* Purpose: OmnibandTk adapter glue for EyAngband 0.5.2 */

#define LDL_SOUND_C
#include "angband.h"
#include "tnb.h"

extern cptr r_info_flags1[];
extern cptr r_info_flags2[];
extern cptr r_info_flags3[];
extern cptr r_info_flags4[];
extern cptr r_info_s_flags1[];
extern cptr r_info_s_flags2[];
extern cptr r_info_s_flags3[];

char **r_info_flags[10] = {
	NULL,
	(char **) r_info_flags1,
	(char **) r_info_flags2,
	(char **) r_info_flags3,
	(char **) r_info_flags4,
	(char **) r_info_s_flags1,
	(char **) r_info_s_flags2,
	(char **) r_info_s_flags3
};
int r_info_flags_max = 7;


cptr keyword_slot[] = {
	"INVEN_WIELD", "INVEN_BOW", "INVEN_LEFT", "INVEN_RIGHT",
	"INVEN_NECK", "INVEN_LITE", "INVEN_BODY", "INVEN_OUTER",
	"INVEN_ARM", "INVEN_HEAD", "INVEN_HANDS", "INVEN_FEET",
	"INVEN_MUSIC",
	NULL
};

void cnv_stat(int val, char *out_val)
{
	if (val > 18)
	{
		int bonus = (val - 18);
		if (bonus >= 220)
			sprintf(out_val, "18/%3s", "***");
		else if (bonus >= 100)
			sprintf(out_val, "18/%03d", bonus);
		else
			sprintf(out_val, " 18/%02d", bonus);
	}
	else
	{
		sprintf(out_val, "    %2d", val);
	}
}

void look_mon_desc(char *buf, int m_idx)
{
	monster_type *m_ptr = &mon_list[m_idx];
	if (m_ptr->hp >= m_ptr->maxhp) strcpy(buf, "unhurt");
	else if (m_ptr->hp * 10 >= m_ptr->maxhp * 6) strcpy(buf, "somewhat wounded");
	else if (m_ptr->hp * 10 >= m_ptr->maxhp * 2) strcpy(buf, "badly wounded");
	else strcpy(buf, "almost dead");
}

void init_sound(void)
{
	/* Sound subsystem initialized by OmnibandTk */
}

byte spell_color(int type)
{
	switch (type)
	{
		case GF_FIRE:
		case GF_PLASMA: return TERM_RED;
		case GF_COLD:
		case GF_ICE: return TERM_L_WHITE;
		case GF_ELEC: return TERM_BLUE;
		case GF_ACID: return TERM_SLATE;
		case GF_POIS:
		case GF_DISEASE: return TERM_GREEN;
		case GF_LITE:
		case GF_LITE_WEAK: return TERM_YELLOW;
		case GF_DARK:
		case GF_DARK_WEAK: return TERM_L_DARK;
		case GF_CHAOS:
		case GF_MANA: return TERM_VIOLET;
		default: return TERM_WHITE;
	}
}

void target_set_location(int y, int x)
{
	p_ptr->target_set = TRUE;
	p_ptr->target_who = 0;
	p_ptr->target_row = y;
	p_ptr->target_col = x;
	p_ptr->redraw |= (PR_TARGET);
	target_state |= TARGET_STATE_CHANGE;
	target_vis = TRUE;
}
