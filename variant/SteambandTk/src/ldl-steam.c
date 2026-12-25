/* File: ldl-steam.c */
/* Purpose: OmnibandTk adapter glue for Steamband 0.4.1 */

#define LDL_SOUND_C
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
