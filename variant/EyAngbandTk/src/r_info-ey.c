/* File: r_info-ey.c */
/* Purpose: Monster race flags and recall text for EyAngband 0.5.2 */

#include <tcl.h>
#include "angband.h"
#include "tnb.h"
#include "interp.h"
#include "util-dll.h"

cptr r_info_flags1[] = {
	"NONE", "MALE", "FEMALE", "CHAR_CLEAR", "CHAR_MULTI", "ATTR_CLEAR",
	"ATTR_MULTI", "FORCE_DEPTH", "FORCE_MAXHP", "FORCE_SLEEP", "FORCE_EXTRA",
	"FRIEND", "FRIENDS", "ESCORT", "ESCORTS", "NEVER_BLOW", "NEVER_MOVE",
	"RAND_25", "RAND_50", "ONLY_GOLD", "ONLY_ITEM", "DROP_60", "DROP_90",
	"DROP_1D2", "DROP_2D2", "DROP_3D2", "DROP_4D2", "DROP_GOOD", "DROP_GREAT",
	"DROP_USEFUL", "DROP_CHOSEN", "MIMIC_INV", NULL
};

cptr r_info_flags2[] = {
	"STUPID", "SMART", "HAS_LITE", "XXX1", "INVISIBLE", "COLD_BLOOD",
	"EMPTY_MIND", "WEIRD_MIND", "MULTIPLY", "REGENERATE", "XXX2", "XXX3",
	"POWERFUL", "ELDRITCH_HORROR", "AURA_FIRE", "AURA_ELEC", "OPEN_DOOR",
	"BASH_DOOR", "PASS_WALL", "KILL_WALL", "MOVE_BODY", "KILL_BODY",
	"TAKE_ITEM", "KILL_ITEM", "BRAIN_1", "BRAIN_2", "BRAIN_3", "BRAIN_4",
	"BRAIN_5", "BRAIN_6", "BRAIN_7", "BRAIN_8", NULL
};

cptr r_info_flags3[] = {
	"HURT_LITE", "HURT_ROCK", "HURT_FIRE", "HURT_COLD", "RES_ACID",
	"RES_ELEC", "RES_FIRE", "RES_COLD", "RES_POIS", "RES_DISEASE",
	"RES_WATER", "RES_LITE", "RES_DARK", "RES_SOUN", "RES_SHAR",
	"RES_NEXU", "RES_NETH", "RES_CHAO", "RES_DISE", "RES_TIME",
	"RES_MANA", "RES_PLAS", "RES_FORCE", "RES_INER", "RES_GRAV",
	"NO_FEAR", "NO_STUN", "NO_CONF", "NO_SLEEP", "NO_BLIND",
	"NO_CUT", "NO_CALM", NULL
};

cptr r_info_flags4[33] = {
	"EVIL", "CHAOTIC", "UNDEAD", "DEMON", "DRAGON", "ANIMAL",
	"PLANT", "FAERY", "LYCANTHROPE", "HUMANOID", "PERSON",
	"WARRIOR", "MAGE", "PRIEST", "ROGUE", "MALE", "FEMALE",
	NULL
};

cptr r_info_s_flags1[] = {
	"SHRIEK", "ARROW_1", "ARROW_2", "ARROW_3", "ARROW_4",
	"BR_ACID", "BR_ELEC", "BR_FIRE", "BR_COLD", "BR_POIS",
	"BR_NETH", "BR_LITE", "BR_DARK", "BR_CONF", "BR_SOUN",
	"BR_CHAO", "BR_DISE", "BR_NEXU", "BR_TIME", "BR_INER",
	"BR_GRAV", "BR_SHAR", "BR_PLAS", "BR_WALL", "BR_MANA",
	"BR_WATE", "BR_DISEASE", NULL
};

cptr r_info_s_flags2[] = {
	"BA_ACID", "BA_ELEC", "BA_FIRE", "BA_COLD", "BA_POIS",
	"BA_NETH", "BA_WATE", "BA_MANA", "BA_DARK", "DRAIN_MANA",
	"MIND_BLAST", "BRAIN_SMASH", "CAUSE_1", "CAUSE_2", "CAUSE_3",
	"CAUSE_4", "BO_ACID", "BO_ELEC", "BO_FIRE", "BO_COLD",
	"BO_POIS", "BO_NETH", "BO_WATE", "BO_MANA", "BO_PLAS",
	"BO_ICEE", "MISSILE", "SCARE", "BLIND", "CONF", "SLOW", "HOLD", NULL
};

cptr r_info_s_flags3[] = {
	"HASTE", "HEAL", "BLINK", "TPORT", "TELE_TO", "TELE_AWAY",
	"TELE_LEVEL", "DARKNESS", "TRAPS", "FORGET", "S_KIN",
	"S_MONSTER", "S_MONSTERS", "S_ANIMAL", "S_SPIDER", "S_HOUND",
	"S_HYDRA", "S_ANGEL", "S_DEMON", "S_UNDEAD", "S_DRAGON",
	"S_HI_UNDEAD", "S_HI_DRAGON", "S_WRAITH", "S_UNIQUE", NULL
};

cptr r_info_flags5[33] = { NULL };
cptr r_info_flags6[33] = { NULL };

cptr r_info_blow_method[26] = {
	"NONE", "HIT", "TOUCH", "PUNCH", "KICK", "CLAW", "BITE", "STING",
	"BUTT", "CRUSH", "ENGULF", "CRAWL", "DROOL", "SPIT", "GAZE",
	"WAIL", "SPORE", "BEG", "INSULT", "MOAN", "GRAB", "KISS", NULL
};

long angtk_roff(int r_idx, char *buffer)
{
	const monster_race *r_ptr = &r_info[r_idx];
	const monster_lore *l_ptr = &lr_list[r_idx];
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

	p += sprintf(p, "Depth: %d' (level %d).  ", r_ptr->level * 50, r_ptr->level);

	if (l_ptr->r_tkills || cheat_know)
	{
		p += sprintf(p, "AC: %d.  HP: %d.  ", r_ptr->ac, r_ptr->life);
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
