/* File: tnb-easy.c */
/* Purpose: EasybandTk bridge helpers and sound adapter */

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

bool item_tester_hook_cast(object_type *o_ptr)
{
	return (o_ptr->tval == mp_ptr->spell_book);
}

bool item_tester_hook_study(object_type *o_ptr)
{
	return (o_ptr->tval == mp_ptr->spell_book);
}

bool sense_chance(int *mage, int *warrior)
{
	int chance = p_ptr->lev;
	*mage = chance;
	*warrior = chance;
	return (p_ptr->lev >= 20) ? TRUE : FALSE;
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

void message_flush(void)
{
	msg_print(NULL);
}

char *store_cost(object_type *o_ptr)
{
	if (storedata.store_num == STORE_HOME) return "0";
	return format("%ld", (long) object_value(o_ptr));
}

