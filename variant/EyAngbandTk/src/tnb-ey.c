/* File: tnb-ey.c */
/* Purpose: OmnibandTk adapter glue for EyAngband 0.5.2 */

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

bool item_tester_hook_cast(object_type *o_ptr)
{
	return (o_ptr->tval == TV_MAGIC_BOOK);
}

bool item_tester_hook_study(object_type *o_ptr)
{
	return (o_ptr->tval == TV_MAGIC_BOOK);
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

bool sense_chance(int *mage, int *warrior)
{
	int chance = p_ptr->lev * 2;
	if (chance > 100) chance = 100;
	*mage = chance;
	*warrior = chance;
	return (p_ptr->lev >= 10) ? TRUE : FALSE;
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

char *store_cost(object_type *o_ptr)
{
	static char buf[32];
	sprintf(buf, "%ld", (long) object_value(o_ptr));
	return buf;
}

void target_set_location(int y, int x)
{
	p_ptr->target_set = TRUE;
	p_ptr->target_who = 0;
	p_ptr->target_row = y;
	p_ptr->target_col = x;
}
