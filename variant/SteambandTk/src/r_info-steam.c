/* File: r_info-steam.c */
/* Purpose: Monster race recall text for Steamband 0.4.1 */

#include <tcl.h>
#include "angband.h"
#include "tnb.h"
#include "interp.h"
#include "util-dll.h"

long angtk_roff(int r_idx, char *buffer)
{
	const monster_race *r_ptr = &r_info[r_idx];
	const monster_lore *l_ptr = &l_list[r_idx];
	char *p = buffer;

	if (r_idx <= 0 || r_idx >= z_info->r_max || !r_ptr->name)
	{
		buffer[0] = '\0';
		return 0;
	}

	if (r_ptr->text)
	{
		p += sprintf(p, "%s\n", r_text + r_ptr->text);
	}

	if (r_ptr->level == 0)
	{
		p += sprintf(p, "Found in Town.  ");
	}
	else if (r_ptr->level == 51)
	{
		p += sprintf(p, "Depth: Surface (level 0).  ");
	}
	else if (r_ptr->level > 51)
	{
		int lab = r_ptr->level - 51;
		p += sprintf(p, "Depth: Lab %d' (Lab level %d).  ", lab * 50, lab);
	}
	else
	{
		int dlev = 51 - r_ptr->level;
		p += sprintf(p, "Depth: %d' (level %d).  ", dlev * 50, dlev);
	}

	if (l_ptr->r_tkills || cheat_know)
	{
		p += sprintf(p, "AC: %d.  HP: %u.  ", r_ptr->ac, (unsigned) r_ptr->hitpoints);
	}

	if (r_ptr->speed > 110)
		p += sprintf(p, "Moves quickly (+%d).  ", r_ptr->speed - 110);
	else if (r_ptr->speed < 110)
		p += sprintf(p, "Moves slowly (%d).  ", r_ptr->speed - 110);
	else
		p += sprintf(p, "Moves at normal speed.  ");

	if (l_ptr->r_pkills > 0)
	{
		p += sprintf(p, "You have slain %d of these creatures.  ", l_ptr->r_pkills);
	}
	else if (l_ptr->r_tkills > 0)
	{
		p += sprintf(p, "Your ancestors have slain %d of these creatures.  ", l_ptr->r_tkills);
	}

	return (long)(p - buffer);
}
