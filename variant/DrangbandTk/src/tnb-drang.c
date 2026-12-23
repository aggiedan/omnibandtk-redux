/* File: tnb-drang.c */
/* Purpose: DrangbandTk bridge helpers, sound adapter, and birth history table */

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

int identify_random_gen(const object_type *o_ptr, cptr *info, int len)
{
	(void) o_ptr;
	(void) info;
	(void) len;
	return 0;
}

char *store_cost(object_type *o_ptr)
{
	if (storedata.store_num == STORE_HOME) return "0";
	return format("%ld", (long) object_value(o_ptr));
}

bool drang_point_based = FALSE;
bool drang_auto_roller = FALSE;
bool drang_easy_floor = TRUE;

cptr drang_cheat_text[CHEAT_MAX] =
{
	"cheat_peek",
	"cheat_hear",
	"cheat_room",
	"cheat_xtra",
	"cheat_know",
	"cheat_live"
};

cptr drang_cheat_desc[CHEAT_MAX] =
{
	"Peek into object creation",
	"Peek into monster creation",
	"Peek into dungeon creation",
	"Peek into something else",
	"Know complete monster info",
	"Allow player to avoid death"
};

void drang_sound_bridge(int val)
{
	int snd = -1;

	if (!use_sound) return;

	switch (val)
	{
		case SOUND_HIT:       snd = SND_ATTACK_HIT; break;
		case SOUND_MISS:      snd = SND_ATTACK_MISS; break;
		case SOUND_FLEE:      snd = SND_STATE_AFRAID; break;
		case SOUND_DROP:      snd = SND_PACK_DROP; break;
		case SOUND_KILL:      snd = SND_MONSTER_DEATH; break;
		case SOUND_LEVEL:     snd = SND_EXPER_LEVEL_UP; break;
		case SOUND_DEATH:     snd = SND_CHARACTER_DEATH; break;
		case SOUND_STUDY:     snd = SND_SPELL_LEARN; break;
		case SOUND_TELEPORT:  snd = SND_SPELL_TELEPORT; break;
		case SOUND_SHOOT:     snd = SND_ATTACK_BOW; break;
		case SOUND_QUAFF:     snd = SND_USE_POTION; break;
		case SOUND_ZAP:       snd = SND_USE_ROD; break;
		case SOUND_WALK:      snd = SND_WALK; break;
		case SOUND_TPOTHER:   snd = SND_MONSTER_TELEPORT; break;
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
		default: break;
	}

	if (snd >= 0)
	{
		sound(SNDGRP_EVENT, snd, 0);
	}
}
const drang_hist_type drang_bg[] =
{
    {"You are the illegitimate and unacknowledged child ",           10, 1, 2, 25},
    {"You are the illegitimate but acknowledged child ",             20, 1, 2, 35},
    {"You are one of several children ",                             95, 1, 2, 45},
    {"You are the first child ",                                    100, 1, 2, 50},
    {"of a Serf.  ",                                                 40, 2, 3, 65},
    {"of a Yeoman.  ",                                               65, 2, 3, 80},
    {"of a Townsman.  ",                                             80, 2, 3, 90},
    {"of a Guildsman.  ",                                            90, 2, 3,105},
    {"of a Landed Knight.  ",                                        96, 2, 3,120},
    {"of a Titled Noble.  ",                                         99, 2, 3,130},
    {"of a Royal Blood Line.  ",                                    100, 2, 3,140},
    {"You are the black sheep of the family.  ",                     20, 3,50, 20},
    {"You are a credit to the family.  ",                            80, 3,50, 55},
    {"You are a well liked child.  ",                               100, 3,50, 60},
    {"Your mother was a Green-Elf.  ",                               40, 4, 1, 50},
    {"Your father was a Green-Elf.  ",                               75, 4, 1, 55},
    {"Your mother was a Grey-Elf.  ",                                90, 4, 1, 55},
    {"Your father was a Grey-Elf.  ",                                95, 4, 1, 60},
    {"Your mother was a High-Elf.  ",                                98, 4, 1, 65},
    {"Your father was a High-Elf.  ",                               100, 4, 1, 70},
    {"You are one of several children ",                             60, 7, 8, 50},
    {"You are the only child ",                                     100, 7, 8, 55},
    {"of a Green-Elf ",                                              75, 8, 9, 50},
    {"of a Grey-Elf ",                                               95, 8, 9, 55},
    {"of a High-Elf ",                                              100, 8, 9, 60},
    {"Ranger.  ",                                                    40, 9,54, 80},
    {"Archer.  ",                                                    70, 9,54, 90},
    {"Warrior.  ",                                                   87, 9,54,110},
    {"Mage.  ",                                                      95, 9,54,125},
    {"Prince.  ",                                                    99, 9,54,140},
    {"King.  ",                                                     100, 9,54,145},
    {"You are one of several children of a Hobbit ",                 85,10,11, 45},
    {"You are the only child of a Hobbit ",                         100,10,11, 55},
    {"Tramp.  ",                                                     20,11, 3, 55},
    {"Tavern Owner.  ",                                              30,11, 3, 80},
    {"Miller.  ",                                                    40,11, 3, 90},
    {"Home Owner.  ",                                                50,11, 3,100},
    {"Burglar.  ",                                                   80,11, 3,110},
    {"Warrior.  ",                                                   95,11, 3,115},
    {"Mage.  ",                                                      99,11, 3,125},
    {"Clan Elder.  ",                                               100,11, 3,140},
    {"You are one of several children of a Gnome ",                  85,13,14, 45},
    {"You are the only child of a Gnome ",                          100,13,14, 55},
    {"Beggar.  ",                                                    20,14, 3, 55},
    {"Braggart.  ",                                                  50,14, 3, 70},
    {"Prankster.  ",                                                 75,14, 3, 85},
    {"Warrior.  ",                                                   95,14, 3,100},
    {"Mage.  ",                                                     100,14, 3,125},
    {"You are one of two children of a Dwarven ",                    25,16,17, 40},
    {"You are the only child of a Dwarven ",                        100,16,17, 50},
    {"Thief.  ",                                                     10,17,18, 60},
    {"Prison Guard.  ",                                              25,17,18, 75},
    {"Miner.  ",                                                     75,17,18, 90},
    {"Warrior.  ",                                                   90,17,18,110},
    {"Priest.  ",                                                    99,17,18,130},
    {"King.  ",                                                     100,17,18,150},
    {"You are the black sheep of the family.  ",                     15,18,57, 10},
    {"You are a credit to the family.  ",                            85,18,57, 50},
    {"You are a well liked child.  ",                               100,18,57, 55},
    {"Your mother was an Orc, but it is unacknowledged.  ",          25,19,20, 25},
    {"Your father was an Orc, but it is unacknowledged.  ",         100,19,20, 25},
    {"You are the adopted child ",                                  100,20, 2, 50},
    {"Your mother was a Cave-Troll ",                                30,22,23, 20},
    {"Your father was a Cave-Troll ",                                60,22,23, 25},
    {"Your mother was a Hill-Troll ",                                75,22,23, 30},
    {"Your father was a Hill-Troll ",                                90,22,23, 35},
    {"Your mother was a Water-Troll ",                               95,22,23, 40},
    {"Your father was a Water-Troll ",                              100,22,23, 45},
    {"Cook.  ",                                                       5,23,62, 60},
    {"Warrior.  ",                                                   95,23,62, 55},
    {"Shaman.  ",                                                    99,23,62, 65},
    {"Clan Chief.  ",                                               100,23,62, 80},
    {"You are the only child of a Pixie ",                           15,31,32, 55},
    {"You are one of several children of a Pixie ",                 100,31,32, 45},
    {"Vagrant.  ",                                                   20,32,3,  60},
    {"Rogue.  ",                                                     40,32,3,  75},
    {"Ranger.  ",                                                    50,32,3,  90},
    {"Priest.  ",                                                    75,32,3, 100},
    {"Mage.  ",                                                     100,32,3, 120},
    {"You are one of five children of a blue Yeek.  ",               25,33,3,  50},
    {"You are one of five children of a brown Yeek.  ",              75,33,3,  75},
    {"You are one of five children on a master yeek.  ",            100,33,3, 100},
    {"You are a crystal dragon from the north.  ",                   25,34,44, 40},
    {"You are a crystal dragon from the nearby mountains.  ",        75,34,44, 50},
    {"You are a crystal dragon from the fortress of Angband.  ",    100,34,44, 40},
    {"You are a copper dragon from the east.  ",                     25,37,44, 35},
    {"You are a copper dragon from the nearby swamp.  ",             75,37,44, 40},
    {"You are a copper dragon from the far south.  ",               100,37,44, 35},
    {"You are a bronze dragon from Mirkwood.  ",                     25,40,44, 40},
    {"You are a bronze dragon from the nearby forest.  ",            50,40,44, 50},
    {"You are a bronze dragon from the fortress of Angband.  ",     100,40,44, 30},
    {"You are a gold dragon from the Wild.  ",                       25,43,44, 40},
    {"You are a gold dragon from the nearby grasslands.  ",          50,43,44, 50},
    {"You are a gold dragon from the fortress of Angband.  ",       100,43,44, 30},
    {"After being thrown out of home you ",                          75,44,45, 40},
    {"After the untimely death of your parents you ",               100,44,45, 50},
    {"lived like an animal in the wilderness.  ",                    33,45,48, 45},
    {"were captured and trained by a company of gnomes.  ",          67,45,48, 60},
    {"found solace with a group of Dunaedan rangers.  ",            100,45,48, 75},
    {"You are a pseudo dragon from the Misty Mountains.  ",          25,46,44, 45},
    {"You are a pseudo dragon from the fortress of Angband.  ",      75,46,44, 40},
    {"You are a pseudo dragon from the Whithered Heath.  ",         100,46,44, 50},
    {"You have glittering black eyes ",                              50,48,49, 50},
    {"You have glowing red eyes ",                                   70,48,49, 45},
    {"You have softly glowing, iridescent eyes ",                   100,48,49, 60},
    {"and shiny scales.  ",                                          50,49, 0, 50},
    {"and dull, weathered scales.  ",                                75,49, 0, 45},
    {"and glittering scales.  ",                                    100,49, 0, 55},
    {"You have dark brown eyes, ",                                   20,50,51, 50},
    {"You have brown eyes, ",                                        60,50,51, 50},
    {"You have hazel eyes, ",                                        70,50,51, 50},
    {"You have green eyes, ",                                        80,50,51, 50},
    {"You have blue eyes, ",                                         90,50,51, 50},
    {"You have blue-gray eyes, ",                                   100,50,51, 50},
    {"straight ",                                                    70,51,52, 50},
    {"wavy ",                                                        90,51,52, 50},
    {"curly ",                                                      100,51,52, 50},
    {"black hair, ",                                                 30,52,53, 50},
    {"brown hair, ",                                                 70,52,53, 50},
    {"auburn hair, ",                                                80,52,53, 50},
    {"red hair, ",                                                   90,52,53, 50},
    {"blond hair, ",                                                100,52,53, 50},
    {"and a very dark complexion.",                                  10,53, 0, 50},
    {"and a dark complexion.",                                       30,53, 0, 50},
    {"and an average complexion.",                                   80,53, 0, 50},
    {"and a fair complexion.",                                       90,53, 0, 50},
    {"and a very fair complexion.",                                 100,53, 0, 50},
    {"You have light grey eyes, ",                                   85,54,55, 50},
    {"You have light blue eyes, ",                                   95,54,55, 50},
    {"You have light green eyes, ",                                 100,54,55, 50},
    {"straight ",                                                    75,55,56, 50},
    {"wavy ",                                                       100,55,56, 50},
    {"black hair, and a fair complexion.",                           75,56, 0, 50},
    {"brown hair, and a fair complexion.",                           85,56, 0, 50},
    {"blond hair, and a fair complexion.",                           95,56, 0, 50},
    {"silver hair, and a fair complexion.",                         100,56, 0, 50},
    {"You have dark brown eyes, ",                                   99,57,58, 50},
    {"You have glowing red eyes, ",                                 100,57,58, 60},
    {"straight ",                                                    90,58,59, 50},
    {"wavy ",                                                       100,58,59, 50},
    {"black hair, ",                                                 75,59,60, 50},
    {"brown hair, ",                                                100,59,60, 50},
    {"a one foot beard, ",                                           25,60,61, 50},
    {"a two foot beard, ",                                           60,60,61, 51},
    {"a three foot beard, ",                                         90,60,61, 53},
    {"a four foot beard, ",                                         100,60,61, 55},
    {"and a dark complexion.",                                      100,61, 0, 50},
    {"You have slime green eyes, ",                                  60,62,63, 50},
    {"You have puke yellow eyes, ",                                  85,62,63, 50},
    {"You have blue-bloodshot eyes, ",                               99,62,63, 50},
    {"You have glowing red eyes, ",                                 100,62,63, 55},
    {"dirty ",                                                       33,63,64, 50},
    {"mangy ",                                                       66,63,64, 50},
    {"oily ",                                                       100,63,64, 50},
    {"sea-weed green hair, ",                                        33,64,65, 50},
    {"bright red hair, ",                                            66,64,65, 50},
    {"dark purple hair, ",                                          100,64,65, 50},
    {"and green ",                                                   25,65,66, 50},
    {"and blue ",                                                    50,65,66, 50},
    {"and white ",                                                   75,65,66, 50},
    {"and black ",                                                  100,65,66, 50},
    {"ulcerous skin.",                                               33,66, 0, 50},
    {"scabby skin.",                                                 66,66, 0, 50},
    {"leprous skin.",                                               100,66, 0, 50},
    {"You are a multi-hued dragon from the Wild.  ",                 25,67,44, 40},
    {"You are a multi-hued dragon from the Misty Mountains.  ",      50,67,44, 50},
    {"You are a multi-hued dragon from the fortress of Angband.  ", 100,67,44, 30},
    {"You are a red dragon from the equatorial Wild.  ",             25,68,44, 40},
    {"You are a red dragon from the equatorial Mountains.  ",        50,68,44, 50},
    {"You are a red dragon from the fortress of Angband.  ",        100,68,44, 30},
    {"You are a white dragon from the Northern Wild.  ",             25,69,44, 40},
    {"You are a white dragon from the Northern Misty Mountains.  ",  50,69,44, 50},
    {"You are a white dragon from the fortress of Angband.  ",      100,69,44, 30},
    {"You are a blue dragon from the Wild.  ",                       25,70,44, 40},
    {"You are a blue dragon from deep within the Misty Mountains.  ",50,70,44, 50},
    {"You are a blue dragon from the fortress of Angband.  ",       100,70,44, 30},
    {"You are a green dragon from the Mirkwood.  ",                  25,71,44, 40},
    {"You are a green dragon from the Mirkwood Mountains.  ",        50,71,44, 50},
    {"You are a green dragon from the fortress of Angband.  ",      100,71,44, 30}
};

int drang_bg_count = (int)(sizeof(drang_bg) / sizeof(drang_bg[0]));

