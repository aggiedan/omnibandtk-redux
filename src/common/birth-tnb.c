/* File: birth-tnb.c */

/* Purpose: character generation and script commands */

/*
 * Copyright (c) 1997-2009 Tim Baker
 *
 * This software may be copied and distributed for educational, research, and
 * not for profit purposes provided that this copyright and statement are
 * included in all such copies.
 */

#include <tcl.h>
#include "angband.h"
#include "tnb.h"
#include "interp.h"
#include "cmdinfo-dll.h"
#include "util-dll.h"

#if defined(ANGBANDTK) || defined(OANGBANDTK)

#define BIRTH_GENDER    1
#define BIRTH_RACE      2
#define BIRTH_CLASS     3
#define BIRTH_GENERATE  4

static char *keyword_birth[] = {
	"gender", "race", "class", "generate", NULL
};

#define STAT_LIMIT 53

#endif /* ANGBANDTK OANGBANDTK */

#if defined(KANGBANDTK)

#define BIRTH_GENDER    1
#define BIRTH_RACE      2
#define BIRTH_CLASS     3
#define BIRTH_PLOT      4
#define BIRTH_GENERATE  5

static char *keyword_birth[] = {
	"gender", "race", "class", "plot", "generate", NULL
};

#define STAT_LIMIT 53

#endif /* KANGBANDTK */

#if defined(ZANGBANDTK)

#undef SHOW_LIFE_RATE

#define BIRTH_GENDER    1
#define BIRTH_RACE      2
#define BIRTH_CLASS     3
#define BIRTH_REALM_1   4
#define BIRTH_REALM_2   5
#define BIRTH_GENERATE  6

static char *keyword_birth[] = {
	"gender", "race", "class", "realm1", "realm2", "quest", "generate", NULL
};

/*
 * Maximum number of tries for selection of a proper quest monster
 */
#define MAX_TRIES 100

#define STAT_LIMIT 56

#endif /* ZANGBANDTK */

/*
 * This is a debugging macro to make sure my switch statements match
 * the list of strings passed to Tcl_GetIndexFromObj().
 */
#define ASSERT_OPTION(table,index,string) \
	if (strcmp(table[index], string)) return TCL_ERROR;

/*
 * A structure to hold "rolled" information
 */
struct birther
{
	s16b age;
	s16b wt;
	s16b ht;
	s16b sc;

	s32b au;

	s16b stat[A_MAX];

	char history[4][60];

	s16b player_hp[PY_MAX_LEVEL];

#if defined(ZANGBANDTK)
	s16b chaos_patron;
#endif /* */
};

/*
 * Initial stat costs (initial stats always range from 10 to 18 inclusive).
 */
static const int birth_stat_costs[(18 - 10) + 1] =
	{ 0, 1, 2, 4, 7, 11, 16, 22, 30 };

struct birth_info
{
	int stage;
	s16b stat_use[A_MAX];
	struct birther prev;
	bool has_prev;
	bool valid;
	int stats[A_MAX];
#if defined(ANGBANDTK)
#endif /* ANGBANDTK */
#if defined(ZANGBANDTK)
	int max_quest;
	char *realm_name[MAX_REALM + 1 + 1];
#endif /* ZANGBANDTK */
};

static struct birth_info *birth_ptr = NULL;

#if defined(ZANGBANDTK)

/*
 * Forward declare
 */
typedef struct hist_type hist_type;

/*
 * Player background information
 */
struct hist_type
{
	cptr info;			    /* Textual History */

	byte roll;			    /* Frequency of this entry */
	byte chart;			    /* Chart index */
	byte next;			    /* Next chart index */
	byte bonus;			    /* Social Class Bonus + 50 */
};


/*
 * Background information (see below)
 *
 * XXX XXX XXX This table *must* be correct or drastic errors may occur!
 */
static hist_type h_info[] =
{
	{"You are the illegitimate and unacknowledged child ", 10, 1, 2, 25},
	{"You are the illegitimate but acknowledged child ", 20, 1, 2, 35},
	{"You are one of several children ", 95, 1, 2, 45},
	{"You are the first child ", 100, 1, 2, 50},

	{"of a Serf.  ", 40, 2, 3, 65},
	{"of a Yeoman.  ", 65, 2, 3, 80},
	{"of a Townsman.  ", 80, 2, 3, 90},
	{"of a Guildsman.  ", 90, 2, 3, 105},
	{"of a Landed Knight.  ", 96, 2, 3, 120},
	{"of a Noble Family in the Courts of Chaos.  ", 99, 2, 3, 130},
	{"of the Royal Blood Line of Amber.  ", 100, 2, 3, 140},

	{"You are the black sheep of the family.  ", 20, 3, 50, 20},
	{"You are a credit to the family.  ", 80, 3, 50, 55},
	{"You are a well liked child.  ", 100, 3, 50, 60},

	{"Your mother was of the Teleri.  ", 40, 4, 1, 50},
	{"Your father was of the Teleri.  ", 75, 4, 1, 55},
	{"Your mother was of the Noldor.  ", 90, 4, 1, 55},
	{"Your father was of the Noldor.  ", 95, 4, 1, 60},
	{"Your mother was of the Vanyar.  ", 98, 4, 1, 65},
	{"Your father was of the Vanyar.  ", 100, 4, 1, 70},

	{"You are one of several children ", 60, 7, 8, 50},
	{"You are the only child ", 100, 7, 8, 55},

	{"of a Teleri ", 75, 8, 9, 50},
	{"of a Noldor ", 95, 8, 9, 55},
	{"of a Vanyar ", 100, 8, 9, 60},

	{"Ranger.  ", 40, 9, 54, 80},
	{"Archer.  ", 70, 9, 54, 90},
	{"Warrior.  ", 87, 9, 54, 110},
	{"Mage.  ", 95, 9, 54, 125},
	{"Prince.  ", 99, 9, 54, 140},
	{"King.  ", 100, 9, 54, 145},

	{"You are one of several children of a Hobbit ", 85, 10, 11, 45},
	{"You are the only child of a Hobbit ", 100, 10, 11, 55},

	{"Bum.  ", 20, 11, 3, 55},
	{"Tavern Owner.  ", 30, 11, 3, 80},
	{"Miller.  ", 40, 11, 3, 90},
	{"Home Owner.  ", 50, 11, 3, 100},
	{"Burglar.  ", 80, 11, 3, 110},
	{"Warrior.  ", 95, 11, 3, 115},
	{"Mage.  ", 99, 11, 3, 125},
	{"Clan Elder.  ", 100, 11, 3, 140},

	{"You are one of several children of a Gnome ", 85, 13, 14, 45},
	{"You are the only child of a Gnome ", 100, 13, 14, 55},

	{"Beggar.  ", 20, 14, 3, 55},
	{"Braggart.  ", 50, 14, 3, 70},
	{"Prankster.  ", 75, 14, 3, 85},
	{"Warrior.  ", 95, 14, 3, 100},
	{"Mage.  ", 100, 14, 3, 125},

	{"You are one of two children of a Dwarven ", 25, 16, 17, 40},
	{"You are the only child of a Dwarven ", 100, 16, 17, 50},

	{"Thief.  ", 10, 17, 18, 60},
	{"Prison Guard.  ", 25, 17, 18, 75},
	{"Miner.  ", 75, 17, 18, 90},
	{"Warrior.  ", 90, 17, 18, 110},
	{"Priest.  ", 99, 17, 18, 130},
	{"King.  ", 100, 17, 18, 150},

	{"You are the black sheep of the family.  ", 15, 18, 57, 10},
	{"You are a credit to the family.  ", 85, 18, 57, 50},
	{"You are a well liked child.  ", 100, 18, 57, 55},

	{"Your mother was an Orc, but it is unacknowledged.  ", 25, 19, 20, 25},
	{"Your father was an Orc, but it is unacknowledged.  ",	100, 19, 20, 25},

	{"You are the adopted child ", 100, 20, 2, 50},

	{"Your mother was a Cave-Troll ", 30, 22, 23, 20},
	{"Your father was a Cave-Troll ", 60, 22, 23, 25},
	{"Your mother was a Hill-Troll ", 75, 22, 23, 30},
	{"Your father was a Hill-Troll ", 90, 22, 23, 35},
	{"Your mother was a Water-Troll ", 95, 22, 23, 40},
	{"Your father was a Water-Troll ", 100, 22, 23, 45},

	{"Cook.  ", 5, 23, 62, 60},
	{"Warrior.  ", 95, 23, 62, 55},
	{"Shaman.  ", 99, 23, 62, 65},
	{"Clan Chief.  ", 100, 23, 62, 80},

#if defined(GUMBANDTK)
	{"You are the illegitimate and unacknowledged child ", 10, 24, 25, 25},
	{"You are the illegitimate but acknowledged child ",   20, 24, 25, 35},
	{"You are one of several children ",                   95, 24, 25, 45},
	{"You are the first child ",                          100, 24, 25, 50},

	{"of a Melnibonean commoner.  ",		       25, 25, 3, 30},
	{"of a Melnibonean soldier.  ",			       50, 25, 3, 50},
	{"of a Melnibonean priest.  ",			       65, 25, 3, 65},
	{"of a Melnibonean Dragonmaster.  ",		       85, 25, 3, 70},
	{"of a Melnibonean noble.  ",			      100, 25, 3, 100},

	{"You were the smallest kitten in the litter.  ",   25, 30, 31, 40},
	{"You were just one of a large number of kittens in the litter.  ", 95, 30, 31, 50},
	{"You were the largest kitten in the litter.  ",   100, 30, 31, 60},

	{"Your fur is entirely white.",                     40, 31,  0, 30},
	{"Your fur is creamy and orange striped",           50, 31, 32, 40},
	{"Your fur is creamy and black striped",            60, 31, 32, 50},
	{"Your fur is light gray and striped dark gray",    70, 31, 32, 60},
	{"Your fur is gray and black striped",              80, 31, 32, 70},
	{"Your fur is a solid steel-gray",                  90, 31, 32, 80},
	{"Your fur is entirely black",                     100, 31, 32, 90},

	{", with a white chest and paws.",                  30, 32, 0,  30},
	{", with white paws.",                              70, 32, 0,  50},
	{", with a white chest.",                           90, 32, 0,  75},
	{".",                                              100, 32, 0, 100},
#endif /* GUMBANDTK */

	{"You have dark brown eyes, ", 20, 50, 51, 50},
	{"You have brown eyes, ", 60, 50, 51, 50},
	{"You have hazel eyes, ", 70, 50, 51, 50},
	{"You have green eyes, ", 80, 50, 51, 50},
	{"You have blue eyes, ", 90, 50, 51, 50},
	{"You have blue-gray eyes, ", 100, 50, 51, 50},

	{"straight ", 70, 51, 52, 50},
	{"wavy ", 90, 51, 52, 50},
	{"curly ", 100, 51, 52, 50},

	{"black hair, ", 30, 52, 53, 50},
	{"brown hair, ", 70, 52, 53, 50},
	{"auburn hair, ", 80, 52, 53, 50},
	{"red hair, ", 90, 52, 53, 50},
	{"blond hair, ", 100, 52, 53, 50},

	{"and a very dark complexion.", 10, 53, 0, 50},
	{"and a dark complexion.", 30, 53, 0, 50},
	{"and an average complexion.", 80, 53, 0, 50},
	{"and a fair complexion.", 90, 53, 0, 50},
	{"and a very fair complexion.", 100, 53, 0, 50},

	{"You have light grey eyes, ", 85, 54, 55, 50},
	{"You have light blue eyes, ", 95, 54, 55, 50},
	{"You have light green eyes, ", 100, 54, 55, 50},

	{"straight ", 75, 55, 56, 50},
	{"wavy ", 100, 55, 56, 50},

	{"black hair, and a fair complexion.", 75, 56, 0, 50},
	{"brown hair, and a fair complexion.", 85, 56, 0, 50},
	{"blond hair, and a fair complexion.", 95, 56, 0, 50},
	{"silver hair, and a fair complexion.", 100, 56, 0, 50},

	{"You have dark brown eyes, ", 99, 57, 58, 50},
	{"You have glowing red eyes, ", 100, 57, 58, 60},

	{"straight ", 90, 58, 59, 50},
	{"wavy ", 100, 58, 59, 50},

	{"black hair, ", 75, 59, 60, 50},
	{"brown hair, ", 100, 59, 60, 50},

	{"a one foot beard, ", 25, 60, 61, 50},
	{"a two foot beard, ", 60, 60, 61, 51},
	{"a three foot beard, ", 90, 60, 61, 53},
	{"a four foot beard, ", 100, 60, 61, 55},

	{"and a dark complexion.", 100, 61, 0, 50},

	{"You have slime green eyes, ", 60, 62, 63, 50},
	{"You have puke yellow eyes, ", 85, 62, 63, 50},
	{"You have blue-bloodshot eyes, ", 99, 62, 63, 50},
	{"You have glowing red eyes, ", 100, 62, 63, 55},

	{"dirty ", 33, 63, 64, 50},
	{"mangy ", 66, 63, 64, 50},
	{"oily ", 100, 63, 64, 50},

	{"sea-weed green hair, ", 33, 64, 65, 50},
	{"bright red hair, ", 66, 64, 65, 50},
	{"dark purple hair, ", 100, 64, 65, 50},

	{"and green ", 25, 65, 66, 50},
	{"and blue ", 50, 65, 66, 50},
	{"and white ", 75, 65, 66, 50},
	{"and black ", 100, 65, 66, 50},

	{"ulcerous skin.", 33, 66, 0, 50},
	{"scabby skin.", 66, 66, 0, 50},
	{"leprous skin.", 100, 66, 0, 50},

	{"You are an unacknowledged child of ", 50, 67, 68, 45},
	{"You are a rebel child of ", 80, 67, 68, 65},
	{"You are a long lost child of ", 100, 67, 68, 55},

	{"an unknown Amberite.  ", 50, 68, 50, 80},
	{"an unknown third generation Amberite.  ", 65, 68, 50, 90},
	{"an unknown second generation Amberite.  ", 79, 68, 50, 100},
	{"Oberon.  ", 80, 68, 50, 130},
	{"Osric.  ", 83, 68, 50, 105},
	{"Finndo.  ", 84, 68, 50, 105},
	{"Brand.  ", 85, 68, 50, 90},
	{"Flora.  ", 87, 68, 50, 100},
	{"Gerard.  ", 88, 68, 50, 125},
	{"Deirdre.  ", 89, 68, 50, 120},
	{"Random.  ", 90, 68, 50, 140},
	{"Benedict.  ", 91, 68, 50, 115},
	{"Corwin.  ", 92, 68, 50, 110},
	{"Julian.  ", 93, 68, 50, 105},
	{"Caine.  ", 94, 68, 50, 95},
	{"Bleys.  ", 95, 68, 50, 115},
	{"Fiona.  ", 96, 68, 50, 110},
	{"Eric.  ", 97, 68, 50, 135},
	{"Rinaldo.  ", 98, 68, 50, 90},
	{"Merlin.  ", 99, 68, 50, 105},
	{"Martin.  ", 100, 68, 50, 80},


	{"You are one of several children of a Dark Elven ", 85, 69, 70, 45},
	{"You are the only child of a Dark Elven ", 100, 69, 70, 55},

	{"Warrior.  ", 50, 70, 71, 60},
	{"Warlock.  ", 80, 70, 71, 75},
	{"Noble.  ", 100, 70, 71, 95},

	{"You have black eyes, ", 100, 71, 72, 50},

	{"straight ", 70, 72, 73, 50},
	{"wavy ", 90, 72, 73, 50},
	{"curly ", 100, 72, 73, 50},

	{"black hair and a very dark complexion.", 100, 73, 0, 50},

	{"Your mother was an Ogre, but it is unacknowledged.  ", 25, 74, 20, 25},
	{"Your father was an Ogre, but it is unacknowledged.  ", 100, 74, 20, 25},

	{"Your mother was a Hill Giant.  ", 10, 75, 20, 50},
	{"Your mother was a Fire Giant.  ", 12, 75, 20, 55},
	{"Your mother was a Frost Giant.  ", 20, 75, 20, 60},
	{"Your mother was a Cloud Giant.  ", 23, 75, 20, 65},
	{"Your mother was a Storm Giant.  ", 25, 75, 20, 70},
	{"Your father was a Hill Giant.  ", 60, 75, 20, 50},
	{"Your father was a Fire Giant.  ", 70, 75, 20, 55},
	{"Your father was a Frost Giant.  ", 80, 75, 20, 60},
	{"Your father was a Cloud Giant.  ", 90, 75, 20, 65},
	{"Your father was a Storm Giant.  ", 100, 75, 20, 70},

	{"Your father was an unknown Titan.  ", 75, 76, 20, 50},
	{"Your mother was Themis.  ", 80, 76, 20, 100},
	{"Your mother was Mnemosyne.  ", 85, 76, 20, 100},
	{"Your father was Okeanoas.  ", 90, 76, 20, 100},
	{"Your father was Crius.  ", 95, 76, 20, 100},
	{"Your father was Hyperion.  ", 98, 76, 20, 125},
	{"Your father was Kronos.  ", 100, 76, 20, 150},

	{"You are the offspring of an unknown Cyclops.  ", 90, 77, 109, 50},
	{"You are Polyphemos's child.  ", 98, 77, 109, 80},
	{"You are Uranos's child.  ", 100, 77, 109, 135},

	{"You are one of several children of ", 100, 78, 79, 50},

	{"a Brown Yeek. ", 50, 79, 80, 50},
	{"a Blue Yeek.  ", 75, 79, 80, 50},
	{"a Master Yeek.  ", 95, 79, 80, 85},
	{"Boldor, the King of the Yeeks.  ", 100, 79, 80, 120},

	{"You have pale eyes, ", 25, 80, 81, 50},
	{"You have glowing eyes, ", 50, 80, 81, 50},
	{"You have tiny black eyes, ", 75, 80, 81, 50},
	{"You have shining black eyes, ", 100, 80, 81, 50},

	{"no hair at all, ", 20, 81, 65, 50},
	{"short black hair, ", 40, 81, 65, 50},
	{"long black hair, ", 60, 81, 65, 50},
	{"bright red hair, ", 80, 81, 65, 50},
	{"colourless albino hair, ", 100, 81, 65, 50},

	{"You are one of several children of ", 100, 82, 83, 50},

	{"a Small Kobold.  ", 40, 83, 80, 50},
	{"a Kobold.  ", 75, 83, 80, 55},
	{"a Large Kobold.  ", 95, 83, 80, 65},
	{"Mughash, the Kobold Lord.  ", 100, 83, 80, 100},

	{"You are one of several children of a Klackon hive queen.  "
		,100, 84, 85, 50},

	{"You have red skin, ", 40, 85, 86, 50},
	{"You have black skin, ", 90, 85, 86, 50},
	{"You have yellow skin, ", 100, 85, 86, 50},

	{"and black eyes.", 100, 86, 0, 50},

	{"You are one of several children of ", 100, 87, 88, 89},

	{"a Nibelung Slave.  ", 30, 88, 18, 20},
	{"a Nibelung Thief.  ", 50, 88, 18, 40},
	{"a Nibelung Smith.  ", 70, 88, 18, 60},
	{"a Nibelung Miner.  ", 90, 88, 18, 75},
	{"a Nibelung Shaman.  ", 95, 88, 18, 100},
	{"Mime, the Nibelung.  ", 100, 88, 18, 100},

	{"You are ", 100, 89, 135, 50},

	{"the oldest child of a Draconian ", 30, 135, 90, 55},
	{"the youngest child of a Draconian ", 50, 135, 90, 50},
	{"the adopted child of a Draconian ", 55, 135, 90, 50},
	{"an orphaned child of a Draconian ", 60, 135, 90, 45},
	{"one of several children of a Draconian ", 85, 135, 90, 50},
	{"the only child of a Draconian ", 100, 135, 90, 55},

	{"Beggar.  ", 10, 90, 91, 20},
	{"Thief.  ", 21, 90, 91, 30},
	{"Sailor.  ", 26, 90, 91, 45},
	{"Mercenary.  ", 42, 90, 91, 45},
	{"Warrior.  ", 73, 90, 91, 50},
	{"Merchant.  ", 78, 90, 91, 50},
	{"Artisan.  ", 85, 90, 91, 55},
	{"Healer.  ", 89, 90, 91, 60},
	{"Priest.  ", 94, 90, 91, 65},
	{"Mage.  ", 97, 90, 91, 70},
	{"Scholar.  ", 99, 90, 91, 80},
	{"Noble.  ", 100, 90, 91, 100},

	{"You have ", 100, 91, 136, 50},

	{"charcoal wings, charcoal skin and a smoke-gray belly.", 11, 136, 0,
			50},
	{"bronze wings, bronze skin, and a copper belly.", 16, 136, 0, 50},
	{"golden wings, and golden skin.", 24, 136, 0, 50},
	{"white wings, and white skin.", 26, 136, 0, 60},
	{"blue wings, blue skin, and a cyan belly.", 32, 136, 0, 50},
	{"multi-hued wings, and multi-hued skin.", 33, 136, 0, 70},
	{"brown wings, and brown skin.", 37, 136, 0, 45},
	{"black wings, black skin, and a white belly.", 41, 136, 0, 50},
	{"lavender wings, lavender skin, and a white belly.", 48, 136, 0, 50},
	{"green wings, green skin and yellow belly.", 65, 136, 0, 50},
	{"green wings, and green skin.", 75, 136, 0, 50},
	{"red wings, and red skin.", 88, 136, 0, 50},
	{"black wings, and black skin.", 94, 136, 0, 50},
	{"metallic skin, and shining wings.", 100, 136, 0, 55},

	{"You have slimy skin, empty glowing eyes, and ", 100, 92, 93, 80},
	{"three tentacles around your mouth.", 20, 93, 0, 45},
	{"four tentacles around your mouth.", 80, 93, 0, 50},
	{"five tentacles around your mouth.", 100, 93, 0, 55},

	{"You ancestor was ", 100, 94, 95, 50},

	{"a mindless demonic spawn.  ", 30, 95, 96, 20},
	{"a minor demon.  ", 60, 95, 96, 50},
	{"a major demon.  ", 90, 95, 96, 75},
	{"a demon lord.  ", 100, 95, 96, 99},

	{"You have red skin, ", 50, 96, 97, 50},
	{"You have brown skin, ", 100, 96, 97, 50},

	{"claws, fangs, spikes, and glowing red eyes.", 40, 97, 0, 50},
	{"claws, fangs, and glowing red eyes.", 70, 97, 0, 50},
	{"claws, and glowing red eyes.", 100, 97, 0, 50},

	{"You were shaped from ", 100, 98, 99, 50},

	{"clay ", 40, 99, 100, 50},
	{"stone ", 80, 99, 100, 50},
	{"wood ", 85, 99, 100, 40},
	{"iron ", 99, 99, 100, 50},
	{"pure gold ", 100, 99, 100, 100},

	{"by a Kabbalist", 40, 100, 101, 50},
	{"by a Wizard", 65, 100, 101, 50},
	{"by an Alchemist", 90, 100, 101, 50},
	{"by a Priest", 100, 100, 101, 60},

	{" to fight evil.", 10, 101, 0, 65},
	{".", 100, 101, 0, 50},

	{"You were created by ", 100, 102, 103, 50},

	{"a Necromancer.  ", 30, 103, 104, 50},
	{"a magical experiment.  ", 50, 103, 104, 50},
	{"an Evil Priest.  ", 70, 103, 104, 50},
	{"a pact with the demons.  ", 75, 103, 104, 50},
	{"a restless spirit.  ", 85, 103, 104, 50},
	{"a curse.  ", 95, 103, 104, 30},
	{"an oath.  ", 100, 103, 104, 50},

	{"You have ", 100, 104, 105, 50},
	{"dirty, dry bones, ", 40, 105, 106, 50},
	{"rotten black bones, ", 60, 105, 106, 50},
	{"filthy, brown bones, ", 80, 105, 106, 50},
	{"shining white bones, ", 100, 105, 106, 50},

	{"and glowing eyes.", 30, 106, 0, 50},
	{"and eyes which burn with hellfire.", 50, 106, 0, 50},
	{"and empty eyesockets.", 100, 106, 0, 50},

	{"You were created by ", 100, 107, 108, 50},

	{"a Necromancer.  ", 30, 108, 62, 50},
	{"a Wizard.  ", 50, 108, 62, 50},
	{"a restless spirit.  ", 60, 108, 62, 50},
	{"an Evil Priest.  ", 70, 108, 62, 50},
	{"a pact with the demons.  ", 80, 108, 62, 50},
	{"a curse.  ", 95, 108, 62, 30},
	{"an oath.  ", 100, 108, 62, 50},

	{"You have a dark brown eye, ", 20, 109, 110, 50},
	{"You have a brown eye, ", 60, 109, 110, 50},
	{"You have a hazel eye, ", 70, 109, 110, 50},
	{"You have a green eye, ", 80, 109, 110, 50},
	{"You have a blue eye, ", 90, 109, 110, 50},
	{"You have a blue-gray eye, ", 100, 109, 110, 50},

	{"straight ", 70, 110, 111, 50},
	{"wavy ", 90, 110, 111, 50},
	{"curly ", 100, 110, 111, 50},

	{"black hair, ", 30, 111, 112, 50},
	{"brown hair, ", 70, 111, 112, 50},
	{"auburn hair, ", 80, 111, 112, 50},
	{"red hair, ", 90, 111, 112, 50},
	{"blond hair, ", 100, 111, 112, 50},

	{"and a very dark complexion.", 10, 112, 0, 50},
	{"and a dark complexion.", 30, 112, 0, 50},
	{"and an average complexion.", 80, 112, 0, 50},
	{"and a fair complexion.", 90, 112, 0, 50},
	{"and a very fair complexion.", 100, 112, 0, 50},

	{"You arose from an unmarked grave.  ", 20, 113, 114, 50},
	{"In life you were a simple peasant, the victim of a powerful Vampire Lord.  ",
		40, 113, 114, 50},
	{"In life you were a Vampire Hunter, but they got you.  ", 60, 113,
		114, 50},
	{"In life you were a Necromancer.  ", 80, 113, 114, 50},
	{"In life you were a powerful noble.  ", 95, 113, 114, 50},
	{"In life you were a powerful and cruel tyrant.  ", 100, 113, 114, 50},

	{"You have ", 100, 114, 115, 50},

	{"jet-black hair, ", 25, 115, 116, 50},
	{"matted brown hair, ", 50, 115, 116, 50},
	{"white hair, ", 75, 115, 116, 50},
	{"a hairless head, ", 100, 115, 116, 50},

	{"eyes like red coals, ", 25, 116, 117, 50},
	{"blank white eyes, ", 50, 116, 117, 50},
	{"feral yellow eyes, ", 75, 116, 117, 50},
	{"bloodshot red eyes, ", 100, 116, 117, 50},

	{"and a deathly pale complexion.", 100, 117, 0, 50},

	{"You were created by ", 100, 118, 119, 50},

	{"a Necromancer.  ", 30, 119, 134, 50},
	{"a magical experiment.  ", 50, 119, 134, 50},
	{"an Evil Priest.  ", 70, 119, 134, 50},
	{"a pact with the demons.  ", 75, 119, 134, 50},
	{"a restless spirit.  ", 85, 119, 134, 50},
	{"a curse.  ", 95, 119, 134, 30},
	{"an oath.  ", 100, 119, 134, 50},

	{"jet-black hair, ", 25, 120, 121, 50},
	{"matted brown hair, ", 50, 120, 121, 50},
	{"white hair, ", 75, 120, 121, 50},
	{"a hairless head, ", 100, 120, 121, 50},

	{"eyes like red coals, ", 25, 121, 122, 50},
	{"blank white eyes, ", 50, 121, 122, 50},
	{"feral yellow eyes, ", 75, 121, 122, 50},
	{"bloodshot red eyes, ", 100, 121, 122, 50},

	{" and a deathly gray complexion. ", 100, 122, 123, 50},
	{"An eerie green aura surrounds you.", 100, 123, 0, 50},

	{"Your parents were ", 100, 124, 125, 50},

	{"pixies.  ", 20, 125, 126, 35},
	{"nixies.  ", 30, 125, 126, 25},
	{"wood sprites.  ", 75, 125, 126, 50},
	{"wood spirits.  ", 90, 125, 126, 75},
	{"noble faerie folk.  ", 100, 125, 126, 85},

	{"You have light blue wings attached to your back, ", 100, 126, 127, 50},

	{"straight blond hair, ", 80, 127, 128, 50},
	{"wavy blond hair, ", 100, 127, 128, 50},

	{"blue eyes, and a very fair complexion.", 100, 128, 0, 50},

	{"You were produced by a magical experiment.  ", 30, 129, 130, 40},
	{"In your childhood, you were stupid enough to stick your head in raw Logrus.  ",
		50, 129, 130, 50},
	{"A Demon Lord of Chaos decided to have some fun, and so he created you.  ",
		60, 129, 130, 60},
	{"You are the magical crossbreed of an animal and a man.  ", 75, 129,
		130, 50},
	{"You are the blasphemous crossbreed of unspeakable creatures of chaos.  ",
		100, 129, 130, 30},


	{"You have green reptilian eyes, ", 60, 130, 131, 50},
	{"You have the black eyes of a bird, ", 85, 130, 131, 50},
	{"You have the orange eyes of a cat, ", 99, 130, 131, 50},
	{"You have the fiery eyes of a demon, ", 100, 130, 131, 55},

	{"no hair at all, ", 10, 131, 133, 50},
	{"dirty ", 33, 131, 132, 50},
	{"mangy ", 66, 131, 132, 50},
	{"oily ", 100, 131, 132, 50},

	{"brown fur, ", 33, 132, 133, 50},
	{"gray fur, ", 66, 132, 133, 50},
	{"albino fur, ", 100, 132, 133, 50},

	{"and the hooves of a goat.", 50, 133, 0, 50},
	{"and human feet.", 75, 133, 0, 50},
	{"and bird's feet.", 85, 133, 0, 50},
	{"and reptilian feet.", 90, 133, 0, 50},
	{"and bovine feet.", 95, 133, 0, 50},
	{"and feline feet.", 97, 133, 0, 50},
	{"and canine feet.", 100, 133, 0, 50},

	{"You have ", 100, 134, 120, 50},
};

#if defined(CTHANGBANDTK)
extern int cth_birth_realm1;
extern int cth_birth_realm2;

static int get_realms(int realms[MAX_REALM + 1])
{
	int count = 0;
	int i;

	realms[count++] = 0; /* None */

	if (birth_ptr->stage == BIRTH_REALM_1)
	{
		if (p_ptr->ptemplate == TPL_WARLOCK ||
		    p_ptr->ptemplate == TPL_MAGE ||
		    p_ptr->ptemplate == TPL_POWERWEAVER)
		{
			for (i = 1; i <= 4; i++)
				realms[count++] = i;
		}
	}
	else if (birth_ptr->stage == BIRTH_REALM_2)
	{
		if (p_ptr->ptemplate == TPL_MAGE ||
		    p_ptr->ptemplate == TPL_POWERWEAVER)
		{
			for (i = 1; i <= 4; i++)
			{
				if (i != cth_birth_realm1)
					realms[count++] = i;
			}
		}
	}

	return count;
}
#else
static int get_realms(int realms[MAX_REALM + 1])
{
    int i, pclas = p_ptr->pclass;

	byte choices = 0;
	
	/* Return number of allowable realms */
	int count = 0;

    /* Always allow the "null" realm */
	realms[count++] = REALM_NONE;

#if defined(GUMBANDTK)
    /* Some classes get no realms */
    if (realm_choices[pclas] == (CH_NONE)) return count;

	/* Asking for realm1 */
	if (birth_ptr->stage == BIRTH_REALM_1)
	{
		if (pclas == CLASS_PRIEST)
			choices = CH_LIFE | CH_DEATH;
		else
			choices = realm_choices[pclas];
	}

	/* Asking for realm2 */
	if (birth_ptr->stage == BIRTH_REALM_2)
	{
		if (pclas == CLASS_ROGUE || pclas == CLASS_RANGER ||
			pclas == CLASS_PALADIN || pclas == CLASS_WARRIOR_MAGE ||
			pclas == CLASS_CHAOS_WARRIOR || pclas == CLASS_MONK ||
			pclas == CLASS_HIGH_MAGE)
			return count;

		choices = realm_choices[pclas];
		choices &= ~(1 << (p_ptr->realm1 - 1));
	}
#else
    /* Some classes get no realms */
    if (realm_choices1[pclas] == (CH_NONE)) return count;

	/* Asking for realm1 */
	if (birth_ptr->stage == BIRTH_REALM_1)
	{
		/* Get choices for realm1 */
		choices = realm_choices1[pclas];
	}

	/* Asking for realm2 */
	if (birth_ptr->stage == BIRTH_REALM_2)
	{
		/* Get choices for realm2 */
		choices = realm_choices2[pclas];

		/* Can't have same realm1 and realm2 */
		choices &= ~(1 << (p_ptr->realm1 - 1));
	}
#endif
	
	/* Check each realm */
	for (i = 0; i < MAX_REALM; i++)
	{
		/* This realm is allowed */
		if (choices & (1 << i))
		{
			/* Collect this realm */
			realms[count++] = i + 1;
		}
	}

	/* Return number of allowable realms */
	return count;
}
#endif /* !CTHANGBANDTK */

#endif /* ZANGBANDTK */

/*
 * Save the current data for later
 */
static void save_prev_data(void)
{
	int i;


	/*** Save the current data ***/

	/* Save the data */
	birth_ptr->prev.age = p_ptr->age;
	birth_ptr->prev.wt = p_ptr->wt;
	birth_ptr->prev.ht = p_ptr->ht;
	birth_ptr->prev.sc = p_ptr->sc;
	birth_ptr->prev.au = p_ptr->au;

	/* Save the stats */
	for (i = 0; i < 6; i++)
	{
		birth_ptr->prev.stat[i] = p_ptr->stat_max[i];
	}

	/* Save the history */
#if defined(EYANGBANDTK) || defined(SANGBANDTK)
	my_strcpy(birth_ptr->prev.history[0], p_ptr->history, sizeof(birth_ptr->prev.history[0]));
#else
	for (i = 0; i < 4; i++)
	{
		strcpy(birth_ptr->prev.history[i], p_ptr_history[i]);
	}
#endif

	/* Save player_hp */
	for (i = 0; i < PY_MAX_LEVEL; i++)
		birth_ptr->prev.player_hp[i] = p_ptr_player_hp[i];

#if defined(ZANGBANDTK)
	birth_ptr->prev.chaos_patron = p_ptr->chaos_patron;
#endif /* */
}


/*
 * Load the previous data
 */
static void load_prev_data(void)
{
	int i;

	struct birther temp;


	/*** Save the current data ***/

	/* Save the data */
	temp.age = p_ptr->age;
	temp.wt = p_ptr->wt;
	temp.ht = p_ptr->ht;
	temp.sc = p_ptr->sc;
	temp.au = p_ptr->au;

	/* Save the stats */
	for (i = 0; i < 6; i++)
	{
		temp.stat[i] = p_ptr->stat_max[i];
	}

	/* Save the history */
#if defined(EYANGBANDTK) || defined(SANGBANDTK)
	my_strcpy(temp.history[0], p_ptr->history, sizeof(temp.history[0]));
#else
	for (i = 0; i < 4; i++)
	{
		strcpy(temp.history[i], p_ptr_history[i]);
	}
#endif

	/* Save player_hp */
	for (i = 0; i < PY_MAX_LEVEL; i++)
		temp.player_hp[i] = p_ptr_player_hp[i];

#if defined(ZANGBANDTK)
	temp.chaos_patron = p_ptr->chaos_patron;
#endif /* */

	/*** Load the previous data ***/

	/* Load the data */
	p_ptr->age = birth_ptr->prev.age;
	p_ptr->wt = birth_ptr->prev.wt;
	p_ptr->ht = birth_ptr->prev.ht;
	p_ptr->sc = birth_ptr->prev.sc;
	p_ptr->au = birth_ptr->prev.au;

	/* Load the stats */
	for (i = 0; i < 6; i++)
	{
		p_ptr->stat_max[i] = birth_ptr->prev.stat[i];
		p_ptr->stat_cur[i] = birth_ptr->prev.stat[i];
	}

	/* Load the history */
#if defined(EYANGBANDTK) || defined(SANGBANDTK)
	my_strcpy(p_ptr->history, birth_ptr->prev.history[0], sizeof(p_ptr->history));
#else
	for (i = 0; i < 4; i++)
	{
		strcpy(p_ptr_history[i], birth_ptr->prev.history[i]);
	}
#endif

	/* Load player_hp */
	for (i = 0; i < PY_MAX_LEVEL; i++)
		p_ptr_player_hp[i] = birth_ptr->prev.player_hp[i];

#if defined(ZANGBANDTK)
	p_ptr->chaos_patron = birth_ptr->prev.chaos_patron;
#endif /* */

	/*** Save the current data ***/

	/* Save the data */
	birth_ptr->prev.age = temp.age;
	birth_ptr->prev.wt = temp.wt;
	birth_ptr->prev.ht = temp.ht;
	birth_ptr->prev.sc = temp.sc;
	birth_ptr->prev.au = temp.au;

	/* Save the stats */
	for (i = 0; i < 6; i++)
	{
		birth_ptr->prev.stat[i] = temp.stat[i];
	}

	/* Save the history */
	for (i = 0; i < 4; i++)
	{
		strcpy(birth_ptr->prev.history[i], temp.history[i]);
	}

	/* Save player_hp */
	for (i = 0; i < PY_MAX_LEVEL; i++)
		birth_ptr->prev.player_hp[i] = temp.player_hp[i];

#if defined(ZANGBANDTK)
	birth_ptr->prev.chaos_patron = temp.chaos_patron;
#endif /* */
}

/*
 * Adjust a stat by an amount
 *
 * This just uses "modify_stat_value()" unless "maximize" mode is false,
 * and a positive bonus is being applied, in which case, a special hack
 * is used, with the "auto_roll" flag affecting the result.
 *
 * The "auto_roll" flag selects "maximal" changes for use with the
 * auto-roller initialization code.  Otherwise, if "maximize" mode
 * is being used, the changes are fixed.  Otherwise, semi-random
 * changes will occur, with larger changes at lower values.
 */
static int adjust_stat(int value, int amount, int auto_roll)
{
	/* Negative amounts or maximize mode */
	if ((amount < 0) || p_ptr_maximize)
	{
		return (modify_stat_value(value, amount));
	}

	/* Special hack */
	else
	{
		int i;

		/* Apply reward */
		for (i = 0; i < amount; i++)
		{
			if (value < 18)
			{
				value++;
			}
			else if (value < 18 + 70)
			{
				value += ((auto_roll ? 15 : randint(15)) + 5);
			}
			else if (value < 18 + 90)
			{
				value += ((auto_roll ? 6 : randint(6)) + 2);
			}
			else if (value < 18 + 100)
			{
				value++;
			}
		}
	}

	/* Return the result */
	return (value);
}

/*
 * Roll for a characters stats
 *
 * For efficiency, we include a chunk of "calc_bonuses()".
 */
static void get_stats(void)
{
	int i, j;

	int bonus;

	int dice[18];

#if defined(STEAMBANDTK)
	/* Steamband 0.4.1 stat generation: r_adj and c_adj are stat-growth dice sides */
	for (i = 0; i < A_MAX; i++)
	{
		int totalside = rp_ptr->r_adj[i] + cp_ptr->c_adj[i];
		int roll1 = Rand_normal(totalside, 2);
		int roll2 = Rand_normal(totalside, 2);
		int roll3 = Rand_normal(totalside, 2);
		int statroll = (roll1 * 3) + (roll2 * 3) + (roll3 * 3);
		if (statroll < 1) statroll = 1;
		if (statroll > 700) statroll = 700;
		p_ptr->stat_max[i] = statroll;
		p_ptr->stat_cur[i] = statroll;
		p_ptr->stat_birth[i] = statroll;
		birth_ptr->stat_use[i] = statroll;
	}
	(void)j; (void)bonus; (void)dice;
	return;
#endif /* STEAMBANDTK */

	/* Using point-based generation */
	if (p_ptr_point_based)
	{
		/* Process stats */
		for (i = 0; i < A_MAX; i++)
		{
			/* Variable stat maxes */
			if (p_ptr_maximize)
			{
				/* Reset stats */
				p_ptr->stat_cur[i] = p_ptr->stat_max[i] = birth_ptr->stats[i];
			}

			/* Fixed stat maxes */
			else
			{
				/* Obtain a "bonus" for "race" and "class" */
#if defined(SANGBANDTK)
				int bonus = rp_ptr->r_adj[i];
#else
				int bonus = rp_ptr->r_adj[i] + cp_ptr->c_adj[i];
#endif

				/* Apply the racial/class bonuses */
				p_ptr->stat_cur[i] = p_ptr->stat_max[i] =
					modify_stat_value(birth_ptr->stats[i], bonus);
			}
		}

		/* Done */
		return;
	}

	/* Roll and verify some stats */
#if defined(EYANGBANDTK)
	j = 0;
	while ((j < 42) || (j > 54))
	{
		for (j = i = 0; i < 18; i++)
		{
			dice[i] = randint(3 + i % 3);
			j += dice[i];
		}
	}

	for (i = 0; i < A_MAX; i++)
	{
		j = 2 + dice[3 * i] + dice[3 * i + 1] + dice[3 * i + 2];
		birth_ptr->stat_use[i] = modify_stat_value((byte)j, cp_ptr->c_adj[i]);
		p_ptr->stat_birth[i] = p_ptr->stat_cur[i] = p_ptr->stat_max[i] = birth_ptr->stat_use[i];
	}
	return;
#endif
	while (TRUE)
	{
		/* Roll some dice */
		for (j = i = 0; i < 18; i++)
		{
			/* Roll the dice */
			dice[i] = randint(3 + i % 3);

			/* Collect the maximum */
			j += dice[i];
		}

		/* Verify totals */
		if ((j > 42) && (j <= STAT_LIMIT)) break;
	}

	/* Acquire the stats */
	for (i = 0; i < 6; i++)
	{
		/* Extract 5 + 1d3 + 1d4 + 1d5 */
		j = 5 + dice[3 * i] + dice[3 * i + 1] + dice[3 * i + 2];

		/* Save that value */
		p_ptr->stat_max[i] = j;

		/* Obtain a "bonus" for "race" and "class" */
#if defined(SANGBANDTK)
		bonus = rp_ptr->r_adj[i];
#else
		bonus = rp_ptr->r_adj[i] + cp_ptr->c_adj[i];
#endif

		/* Variable stat maxes */
		if (p_ptr_maximize)
		{
			/* Start fully healed */
			p_ptr->stat_cur[i] = p_ptr->stat_max[i];
#if defined(SANGBANDTK)
			p_ptr->stat_birth[i] = p_ptr->stat_cur[i];
#endif

			/* Efficiency -- Apply the racial/class bonuses */
			birth_ptr->stat_use[i] = modify_stat_value(p_ptr->stat_max[i],
				bonus);
		}

		/* Fixed stat maxes */
		else
		{
			/* Apply the bonus to the stat (somewhat randomly) */
			birth_ptr->stat_use[i] = adjust_stat(p_ptr->stat_max[i], bonus,
				FALSE);

			/* Save the resulting stat maximum */
			p_ptr->stat_cur[i] = p_ptr->stat_max[i] = birth_ptr->stat_use[i];
		}
	}
}

#if defined(ANGBANDTK) || defined(KANGBANDTK) || defined(ZANGBANDTK)

/*
 * Roll for some info that the auto-roller ignores
 */
#if defined(SANGBANDTK)
void get_extra(void)
#else
static void get_extra(void)
#endif
{
	int i, j, min_value, max_value;

#if defined(ZANGBANDTK)
#ifdef SHOW_LIFE_RATE
	int percent;
#endif
#endif /* ZANGBANDTK */

#if defined(CTHANGBANDTK)
	{
		extern void cth_init_starting_skills(int race);
		int lastroll;
		cth_init_starting_skills(p_ptr->prace);
		p_ptr->expfact = rp_ptr->r_exp;
		p_ptr->hitdie = rp_ptr->r_mhp;
		p_ptr->mhp = p_ptr->hitdie / 2;

		/* Fill all 100 entries of player_hp[0..99] (upstream cthangband-4.1.0 birth.c:1679-1709) */
		player_hp[0] = p_ptr->hitdie;
		lastroll = p_ptr->hitdie;
		for (i = 1; i < 100; i++)
		{
			player_hp[i] = lastroll;
			lastroll--;
			if (lastroll < 1) lastroll = p_ptr->hitdie;
		}
		for (i = 1; i < 100; i++)
		{
			j = randint(99);
			lastroll = player_hp[i];
			player_hp[i] = player_hp[j];
			player_hp[j] = lastroll;
		}
		for (i = 1; i < 100; i++)
		{
			player_hp[i] = player_hp[i - 1] + player_hp[i];
		}
		(void)min_value; (void)max_value;
		return;
	}
#elif defined(SANGBANDTK)
	p_ptr->power = 1;
	p_ptr->hitdie = rp_ptr->r_mhp;
	p_ptr->player_hp[0] = p_ptr->mhp = p_ptr->hitdie;
	for (i = 1; i < PY_MAX_POWER; i++)
	{
		p_ptr->player_hp[i] = p_ptr->hitdie + (i * p_ptr->hitdie / 4);
	}
	p_ptr->chp = p_ptr->mhp;
	(void)j; (void)min_value; (void)max_value;
	return;
#else
	/* Level one */
	p_ptr_max_lev = p_ptr->lev = 1;

#if !defined(OANGBANDTK)
	/* Experience factor */
	p_ptr->expfact = rp_ptr->r_exp + cp_ptr->c_exp;
#endif

#if defined(ZANGBANDTK) && !defined(GUMBANDTK)

#if !defined(ZANGBAND_262)
	/* Initialize arena and rewards information -KMW- */
	p_ptr->arena_number = 0;
	p_ptr->inside_arena = 0;
#endif
	p_ptr->inside_quest = 0;
#if !defined(ZANGBAND_262)
	p_ptr->leftbldg = FALSE;
	p_ptr->exit_bldg = TRUE; /* only used for arena now -KMW- */

	/* Reset rewards */
	for (i = 0; i < MAX_BACT; i++)
	{
		p_ptr->rewards[i] = 0;
	}
#endif

#endif /* ZANGBANDTK && !GUMBANDTK */

	/* Hitdice */
	p_ptr->hitdie = rp_ptr->r_mhp + cp_ptr->c_mhp;
#endif /* CTHANGBANDTK */

#if defined(ANIMEBANDTK)
	/* Animeband-specific player fields (upstream AnimebandTk birth.c:301-323) */
	p_ptr->c_meter = 0;
	p_ptr->m_meter = cp_ptr->c_mmt;
	p_ptr->mstudent = cp_ptr->mstudent;
	p_ptr->c_alcohol = 0;
	p_ptr->max_powers = 0;
	strcpy(p_ptr->temp_mecha_name, "Mecha");
	strcpy(p_ptr->temp_mecha_gun_name, "machine gun");
	p_ptr->l_break = rp_ptr->r_rlb;
#endif

	/* Initial hitpoints */
	p_ptr->mhp = p_ptr->hitdie;

	/* Minimum hitpoints at highest level */
	min_value = (PY_MAX_LEVEL * (p_ptr->hitdie - 1) * 3) / 8;
	min_value += PY_MAX_LEVEL;

	/* Maximum hitpoints at highest level */
	max_value = (PY_MAX_LEVEL * (p_ptr->hitdie - 1) * 5) / 8;
	max_value += PY_MAX_LEVEL;

	/* Pre-calculate level 1 hitdice */
	p_ptr_player_hp[0] = p_ptr->hitdie;

#if defined(OANGBANDTK)

	/* Hack - Get the hitpoints for non-random hp characters.  
	 * Each level provides exactly average hitpoints.
	 * If the average is a fraction, alternate.
	 */
	if (!adult_random_hitpoints)
	{
		for (i = 1; i < PY_MAX_LEVEL; i++)
		{
			p_ptr->player_hp[i] =
				p_ptr->player_hp[i - 1] + p_ptr->hitdie / 2;
			if (((p_ptr->hitdie % 2) == 1) & ((i % 2) == 1))
				p_ptr->player_hp[i]++;
		}

	}
	/* Hack, if the player wants, use old-style rolled hitpoints */
	else

#endif

	/* Roll out the hitpoints */
	while (TRUE)
	{
		/* Roll the hitpoint values */
		for (i = 1; i < PY_MAX_LEVEL; i++)
		{
#if defined(ANGBANDTK) || defined(KANGBANDTK) || defined(OANGBANDTK)
			j = randint(p_ptr->hitdie);
			p_ptr_player_hp[i] = p_ptr_player_hp[i - 1] + j;
#endif
#if defined(ZANGBANDTK)
			/* Add in racial hit dice */
			j = randint(rp_ptr->r_mhp);
			p_ptr_player_hp[i] = p_ptr_player_hp[i - 1] + j;

#if !defined(CTHANGBANDTK)
			/* If class hit dice is non zero - add it on */
			if (cp_ptr->c_mhp)
			{
				p_ptr_player_hp[i] += randint(cp_ptr->c_mhp);
			}
#endif
#endif
		}

		/* XXX Could also require acceptable "mid-level" hitpoints */

		/* Require "valid" hitpoints at highest level */
		if (p_ptr_player_hp[PY_MAX_LEVEL-1] < min_value) continue;
		if (p_ptr_player_hp[PY_MAX_LEVEL-1] > max_value) continue;

		/* Acceptable */
		break;
	}

#if defined(EASYBANDTK)
	/* Initialize average level rating (upstream easyband-2.3.0 birth.c:290) */
	avg_rating = 100;
#endif

#ifdef SHOW_LIFE_RATE

	percent = (int) (((long) player_hp[PY_MAX_LEVEL - 1] * 200L) /
		(2 * p_ptr->hitdie +
			((PY_MAX_LEVEL - 1) * (p_ptr->hitdie + 1))));

	msg_format("Current Life Rating is %d/100.", percent);
	message_flush();

#endif /* SHOW_LIFE_RATE */
}

#endif /* A K Z */

#if defined(OANGBANDTK)

/*
 * Roll for some info that the auto-roller ignores
 *
 * No characters will have HPs at level 50 that differ from the average.
 * HPs will never differ from the average by more than 2 * character hitdice
 * on any level.
 */
static void get_extra(void)
{
	int i, j;
	int final_hps;


	/* Level one */
	p_ptr->max_lev = p_ptr->lev = 1;

#if !defined(OANGBANDTK)
	/* Experience factor */
	p_ptr->expfact = rp_ptr->r_exp + cp_ptr->c_exp;
#endif


	/* Hitdice */
	p_ptr->hitdie = rp_ptr->r_mhp + cp_ptr->c_mhp;

	/* Initial hitpoints */
	p_ptr->mhp = p_ptr->hitdie;

	/* Final hitpoints = hitdice + (49 * (average roll)) */
	final_hps =
		p_ptr->hitdie + (((PY_MAX_LEVEL + 1) * (p_ptr->hitdie + 1)) / 2);

	/* Pre-calculate level 1 hitdice */
	p_ptr->player_hp[0] = p_ptr->hitdie;


	/* Roll out the hitpoints */
	for (i = 1; i < PY_MAX_LEVEL - 1; i++)
	{
		/* Expected previous level's HPs. */
		int average =
			p_ptr->hitdie + (((i - 1) * (p_ptr->hitdie + 1)) / 2);

		/* Difference between previous level's HPs and the average */
		int diff = average - p_ptr->player_hp[i - 1];

		/* Make adjustments near the end or where necessary */
		if (i >= (PY_MAX_LEVEL - 6) ||
			rand_int(p_ptr->hitdie * 2) < ABS(diff))
		{
			/* If previous level's HPs < average, bias for a large gain. */
			if (average > p_ptr->player_hp[i - 1])
			{
				/* Strong bias if needed. */
				if (ABS(diff) >= p_ptr->hitdie)
					j = p_ptr->hitdie;

				/* Relatively small one otherwise. */
				else
					j =
						p_ptr->hitdie - rand_int(p_ptr->hitdie -
						ABS(diff));
			}

			/* If previous level's HPs > average, bias for a small gain. */
			else if (average < p_ptr->player_hp[i - 1])
			{
				/* Strong bias if needed. */
				if (ABS(diff) >= p_ptr->hitdie)
					j = 1;

				/* Relatively small one otherwise. */
				else
					j = 1 + rand_int(p_ptr->hitdie - 1 - ABS(diff));
			}

			/* No bias necessary. */
			else
				j = randint(p_ptr->hitdie - 1);
		}

		/* Usually no bias -- average gain of half the hitdice. */
		else
			j = randint(p_ptr->hitdie - 1);

		/* Add this level's HP gain to the previous level's HPs. */
		p_ptr->player_hp[i] = p_ptr->player_hp[i - 1] + j;
	}

	/* 
	 * Final HPs are always constant. 
	 */
	p_ptr->player_hp[PY_MAX_LEVEL - 1] = final_hps;
}

#endif /* OANGBANDTK */

/*
 * Helper function for validate_bg().
 */
static void validate_bg_aux(int chart, bool chart_checked[], char *buf)
{
	char *s;

	int i;

	/* Assume the chart does not exist */
	bool chart_exists = FALSE;

	/* Assume the chart is not complete */
	bool chart_complete = FALSE;

#if defined(DRANGBANDTK) || defined(ANGBANDTK283) || defined(SANGBANDTK)
	(void) chart; (void) chart_checked; (void) buf;
	return;
#else
#if defined(ANGBANDTK) || defined(KANGBANDTK)
	int bg_max = z_info->h_max;
#endif
#if defined(OANGBANDTK)
	int bg_max = MAX_H_IDX;
#endif
#if defined(ZANGBANDTK)
	int bg_max = sizeof(h_info) / sizeof(hist_type);
#endif

	/* No chart */
	if (!chart) return;

	/* Already saw this chart */
	if (chart_checked[chart]) return;

	/* Build a debug message */
	s = buf + strlen(buf);
	(void) sprintf(s, "%d --> ", chart);

	/* Check each chart */
	for (i = 0; i < bg_max; i++)
	{
		/* Require same chart */
		if (h_info[i].chart != chart) continue;

		/* The chart exists */
		chart_exists = TRUE;
		
		/* Validate the "next" chart recursively */
		validate_bg_aux(h_info[i].next, chart_checked, buf);
		
		/* Require a terminator */
		if (h_info[i].roll != 100) continue;
		
		/* The chart is complete */
		chart_complete = TRUE;
	}

	/* Failed: The chart does not exist */
	if (!chart_exists)
	{
		quit_fmt("birth.c: h_info[] chart %d does not exist\n%s", chart, buf);
	}

	/* Failed: The chart is not complete */
	if (!chart_complete)
	{
		quit_fmt("birth.c: h_info[] chart %d missing 100% terminator", chart);
	}

	/* Remember we saw this chart */
	chart_checked[chart] = TRUE;

	/* Build a debug message */
	*s = 0;
#endif /* DRANGBANDTK */
}

/*
 * Verify that the bg[] table is valid.
 */
static void validate_bg(void)
{
#if defined(CTHANGBANDTK) || defined(DRANGBANDTK) || defined(ANGBANDTK283) || defined(SANGBANDTK) || defined(ZANGBAND_262) || defined(GUMBANDTK)
	return;
#else
	int i, race;

	int race_chart[100 /* MAX_P_IDX */];

	bool chart_checked[512];

	char buf[1024];
	
	for (i = 0; i < 512; i++) chart_checked[i] = FALSE;

#if defined(ANGBANDTK) || defined(KANGBANDTK) || defined(OANGBANDTK)
	for (i = 0; i < MAX_P_IDX; i++)
	{
		race_chart[i] = p_info[i].hist;
	}
#endif

#if defined(GUMBANDTK)
	race_chart[RACE_HUMAN] = 1;
	race_chart[RACE_BARBARIAN] = 1;
	race_chart[RACE_ELDREN] = 7;
	race_chart[RACE_HIGH_ELF] = 7;
	race_chart[RACE_OAGER_UV] = 10;
	race_chart[RACE_GNOME] = 13;
	race_chart[RACE_DWARF] = 16;
	race_chart[RACE_NHADRAGH] = 19;
	race_chart[RACE_HALF_TROLL] = 22;
	race_chart[RACE_CATFOLK] = 30;
	race_chart[RACE_HALF_GIANT] = 75;
	race_chart[RACE_SIDHI] = 76;
	race_chart[RACE_KOBOLD] = 82;
	race_chart[RACE_KLACKON] = 84;
	race_chart[RACE_DRACONIAN] = 89;
	race_chart[RACE_MIND_FLAYER] = 92;
	race_chart[RACE_GOLEM] = 98;
	race_chart[RACE_VAMPIRE] = 113;
	race_chart[RACE_HALFLING] = 118;
	race_chart[RACE_BEASTMAN] = 129;
	race_chart[RACE_YEEK] = 77;
	race_chart[RACE_MELNIBONEAN] = 24;
	race_chart[RACE_VADHAGH] = 4;
#elif defined(ZANGBANDTK)
#if !defined(CTHANGBANDTK)
	race_chart[RACE_AMBERITE] = 67;
#endif
	race_chart[RACE_HUMAN] = 1;
	race_chart[RACE_BARBARIAN] = 1;
	race_chart[RACE_HALF_ELF] = 4;
	race_chart[RACE_ELF] = 7;
	race_chart[RACE_HIGH_ELF] = 7;
	race_chart[RACE_HOBBIT] = 10;
	race_chart[RACE_GNOME] = 13;
	race_chart[RACE_DWARF] = 16;
	race_chart[RACE_HALF_ORC] = 19;
	race_chart[RACE_HALF_TROLL] = 22;
	race_chart[RACE_DARK_ELF] = 69;
	race_chart[RACE_HALF_OGRE] = 74;
	race_chart[RACE_HALF_GIANT] = 75;
	race_chart[RACE_HALF_TITAN] = 76;
	race_chart[RACE_CYCLOPS] = 77;
	race_chart[RACE_YEEK] = 78;
	race_chart[RACE_KOBOLD] = 82;
	race_chart[RACE_KLACKON] = 84;
	race_chart[RACE_NIBELUNG] = 87;
	race_chart[RACE_DRACONIAN] = 89;
	race_chart[RACE_MIND_FLAYER] = 92;
	race_chart[RACE_IMP] = 94;
	race_chart[RACE_GOLEM] = 98;
	race_chart[RACE_SKELETON] = 102;
	race_chart[RACE_ZOMBIE] = 107;
	race_chart[RACE_VAMPIRE] = 113;
	race_chart[RACE_SPECTRE] = 118;
	race_chart[RACE_SPRITE] = 124;
#if !defined(CTHANGBANDTK)
	race_chart[RACE_BEASTMAN] = 129;
#endif
#endif /* ZANGBANDTK */

	/* Check each race */
	for (race = 0; race < MAX_P_IDX; race++)
	{
		/* Get the first chart for this race */
		int chart = race_chart[race];

		(void) strcpy(buf, "");
		
		/* Validate the chart recursively */
		validate_bg_aux(chart, chart_checked, buf);
	}
#endif /* !CTHANGBANDTK */
}


/*
 * Get the racial history, and social class, using the "history charts".
 */
static void get_history(void)
{
	int i, n, chart, roll, social_class;

	char *s, *t;

	char buf[240];


	/* Clear the previous history strings */
#if defined(EYANGBANDTK) || defined(SANGBANDTK)
	p_ptr_history[0] = '\0';
#else
	for (i = 0; i < 4; i++) p_ptr_history[i][0] = '\0';
#endif

	/* Clear the history text */
	buf[0] = '\0';

	/* Initial social class */
#if defined(STEAMBANDTK)
	social_class = randint(24);
#else
	social_class = randint(4);
#endif

#if defined(DRANGBANDTK)
	switch (p_ptr->prace)
	{
		case RACE_HUMAN:
		case RACE_DUNADAN: chart = 1; break;
		case RACE_HALF_ELF: chart = 4; break;
		case RACE_ELF:
		case RACE_HIGH_ELF: chart = 7; break;
		case RACE_HOBBIT: chart = 10; break;
		case RACE_GNOME: chart = 13; break;
		case RACE_DWARF: chart = 16; break;
		case RACE_HALF_ORC: chart = 19; break;
		case RACE_HALF_TROLL: chart = 22; break;
		case RACE_PIXIE: chart = 31; break;
		case RACE_YEEK: chart = 33; break;
		case RACE_CRYSTALDRAG: chart = 34; break;
		case RACE_COPPERDRAG: chart = 37; break;
		case RACE_BRONZEDRAG: chart = 40; break;
		case RACE_GOLDDRAG: chart = 43; break;
		case RACE_PSEUDODRAG: chart = 46; break;
		case RACE_MULTIHUEDDRAG: chart = 67; break;
		case RACE_REDDRAG: chart = 68; break;
		case RACE_WHITEDRAG: chart = 69; break;
		case RACE_BLUEDRAG: chart = 70; break;
		case RACE_GREENDRAG: chart = 71; break;
		default: chart = 0; break;
	}
	while (chart)
	{
		i = 0;
		roll = randint(100);
		while ((i < drang_bg_count) && ((chart != drang_bg[i].chart) || (roll > drang_bg[i].roll)))
			i++;
		if (i >= drang_bg_count) break;
		strcat(buf, drang_bg[i].info);
		social_class += (int) (drang_bg[i].bonus) - 50;
		chart = drang_bg[i].next;
	}
#elif defined(ANGBANDTK283)
	switch (p_ptr->prace)
	{
		case RACE_HUMAN:
		case RACE_DUNADAN: chart = 1; break;
		case RACE_HALF_ELF: chart = 4; break;
		case RACE_ELF:
		case RACE_HIGH_ELF: chart = 7; break;
		case RACE_HOBBIT: chart = 10; break;
		case RACE_GNOME: chart = 13; break;
		case RACE_DWARF: chart = 16; break;
		case RACE_HALF_ORC: chart = 19; break;
		case RACE_HALF_TROLL: chart = 22; break;
		default: chart = 0; break;
	}
	while (chart)
	{
		i = 0;
		roll = randint(100);
		while ((i < ang283_bg_count) && ((chart != ang283_bg[i].chart) || (roll > ang283_bg[i].roll)))
			i++;
		if (i >= ang283_bg_count) break;
		strcat(buf, ang283_bg[i].info);
		social_class += (int) (ang283_bg[i].bonus) - 50;
		chart = ang283_bg[i].next;
	}
#elif defined(SANGBANDTK)
	my_strcpy(buf, "Started the adventure of a lifetime.", sizeof(buf));
	social_class = randint(100);
	(void)chart; (void)roll;
#elif defined(ANGBANDTK) || defined(KANGBANDTK) || defined(OANGBANDTK)

	/* Starting place */
	chart = rp_ptr->hist;

	/* Process the history */
	while (chart)
	{
		/* Start over */
		i = 0;

		/* Roll for nobility */
		roll = randint(100);

		/* Access the proper entry in the table */
		while ((chart != h_info[i].chart) || (roll > h_info[i].roll))
			i++;

		/* Acquire the textual history */
		strcat(buf, (h_text + h_info[i].text));

		/* Add in the social class */
		social_class += (int) (h_info[i].bonus) - 50;

		/* Enter the next chart */
		chart = h_info[i].next;
	}

#endif /* A, K, O */

#if defined(GUMBANDTK)

	/* Starting place */
	switch (p_ptr->prace)
	{
		case RACE_HUMAN:
		case RACE_BARBARIAN:
			chart = 1; break;
		case RACE_ELDREN:
		case RACE_HIGH_ELF:
			chart = 7; break;
		case RACE_OAGER_UV:
			chart = 10; break;
		case RACE_GNOME:
			chart = 13; break;
		case RACE_DWARF:
			chart = 16; break;
		case RACE_NHADRAGH:
			chart = 19; break;
		case RACE_HALF_TROLL:
			chart = 22; break;
		case RACE_CATFOLK:
			chart = 30; break;
		case RACE_HALF_GIANT:
			chart = 75; break;
		case RACE_SIDHI:
			chart = 76; break;
		case RACE_KOBOLD:
			chart = 82; break;
		case RACE_KLACKON:
			chart = 84; break;
		case RACE_DRACONIAN:
			chart = 89; break;
		case RACE_MIND_FLAYER:
			chart = 92; break;
		case RACE_GOLEM:
			chart = 98; break;
		case RACE_VAMPIRE:
			chart = 113; break;
		case RACE_HALFLING:
			chart = 118; break;
		case RACE_BEASTMAN:
			chart = 129; break;
		case RACE_YEEK:
			chart = 77; break;
		case RACE_MELNIBONEAN:
			chart = 24; break;
		case RACE_VADHAGH:
			chart = 4; break;
		default:
			chart = 0; break;
	}

#elif defined(ZANGBANDTK)

	/* Starting place */
	switch (p_ptr->prace)
	{
#if defined(CTHANGBANDTK)
		case RACE_GREAT:
			{
				chart = 67;
				break;
			}
#else
		case RACE_AMBERITE:
			{
				chart = 67;
				break;
			}
#endif
		case RACE_HUMAN:
		case RACE_BARBARIAN:
			{
				chart = 1;
				break;
			}
		case RACE_HALF_ELF:
			{
				chart = 4;
				break;
			}
		case RACE_ELF:
		case RACE_HIGH_ELF:
			{
				chart = 7;
				break;
			}
		case RACE_HOBBIT:
			{
				chart = 10;
				break;
			}
		case RACE_GNOME:
			{
				chart = 13;
				break;
			}
		case RACE_DWARF:
			{
				chart = 16;
				break;
			}
		case RACE_HALF_ORC:
			{
				chart = 19;
				break;
			}
		case RACE_HALF_TROLL:
			{
				chart = 22;
				break;
			}
		case RACE_DARK_ELF:
			{
				chart = 69;
				break;
			}
		case RACE_HALF_OGRE:
			{
				chart = 74;
				break;
			}
		case RACE_HALF_GIANT:
			{
				chart = 75;
				break;
			}
		case RACE_HALF_TITAN:
			{
				chart = 76;
				break;
			}
		case RACE_CYCLOPS:
			{
				chart = 77;
				break;
			}
		case RACE_YEEK:
			{
				chart = 78;
				break;
			}
		case RACE_KOBOLD:
			{
				chart = 82;
				break;
			}
		case RACE_KLACKON:
			{
				chart = 84;
				break;
			}
		case RACE_NIBELUNG:
			{
				chart = 87;
				break;
			}
		case RACE_DRACONIAN:
			{
				chart = 89;
				break;
			}
		case RACE_MIND_FLAYER:
			{
				chart = 92;
				break;
			}
		case RACE_IMP:
			{
				chart = 94;
				break;
			}
		case RACE_GOLEM:
			{
				chart = 98;
				break;
			}
		case RACE_SKELETON:
			{
				chart = 102;
				break;
			}
		case RACE_ZOMBIE:
#if defined(ZANGBAND_262)
		case RACE_GHOUL:
#endif
			{
				chart = 107;
				break;
			}
		case RACE_VAMPIRE:
			{
				chart = 113;
				break;
			}
		case RACE_SPECTRE:
			{
				chart = 118;
				break;
			}
		case RACE_SPRITE:
			{
				chart = 124;
				break;
			}
#if defined(CTHANGBANDTK)
		case RACE_BROO:
			{
				chart = 129;
				break;
			}
#else
		case RACE_BEASTMAN:
			{
				chart = 129;
				break;
			}
#endif

		default:
			{
				chart = 0;
				break;
			}
	}

#endif /* GUMBANDTK / ZANGBANDTK */

#if defined(ZANGBANDTK)
	/* Process the history */
	while (chart)
	{
		/* Start over */
		i = 0;

		/* Roll for nobility */
		roll = randint(100);

		/* Access the proper entry in the table */
		while ((chart != h_info[i].chart) || (roll > h_info[i].roll))
			i++;

		/* Acquire the textual history */
		(void) strcat(buf, h_info[i].info);

		/* Add in the social class */
		social_class += (int) (h_info[i].bonus) - 50;

		/* Enter the next chart */
		chart = h_info[i].next;
	}
#endif /* Z */


	/* Verify social class */
	if (social_class > 100)
		social_class = 100;
	else if (social_class < 1)
		social_class = 1;

	/* Save the social class */
	p_ptr->sc = social_class;


	/* Skip leading spaces */
	for (s = buf; *s == ' '; s++) /* loop */ ;

	/* Get apparent length */
	n = strlen(s);

	/* Kill trailing spaces */
	while ((n > 0) && (s[n - 1] == ' '))
		s[--n] = '\0';


#if defined(EYANGBANDTK)
	my_strcpy(p_ptr->history, buf, sizeof(p_ptr->history));
#else
#if defined(SANGBANDTK)
	my_strcpy(p_ptr->history, buf, sizeof(p_ptr->history));
	(void)n; (void)s; (void)t;
	return;
#endif
	/* Start at first line */
	i = 0;

	/* Collect the history */
	while (TRUE)
	{
		/* Extract remaining length */
		n = strlen(s);

		/* All done */
		if (n < 60)
		{
			/* Save one line of history */
			strcpy(p_ptr_history[i++], s);

			/* All done */
			break;
		}

		/* Find a reasonable break-point */
		for (n = 60; ((n > 0) && (s[n - 1] != ' ')); n--) /* loop */ ;

		/* Save next location */
		t = s + n;

		/* Wipe trailing spaces */
		while ((n > 0) && (s[n - 1] == ' '))
			s[--n] = '\0';

		/* Save one line of history */
		strcpy(p_ptr_history[i++], s);

		/* Start next line */
		for (s = t; *s == ' '; s++) /* loop */ ;
	}
#endif
}


#if defined(ANGBANDTK) || defined(KANGBANDTK) || defined(OANGBANDTK)

/*
 * Computes character's age, height, and weight
 */
static void get_ahw(void)
{
	/* Calculate the age */
#if defined(SANGBANDTK)
	p_ptr->age = rand_range(rp_ptr->b_age, rp_ptr->b_age + rp_ptr->m_age);
#else
	p_ptr->age = rp_ptr->b_age + randint(rp_ptr->m_age);
#endif

	/* Calculate the height/weight for males */
	if (p_ptr->psex == SEX_MALE)
	{
		p_ptr->ht = Rand_normal(rp_ptr->m_b_ht, rp_ptr->m_m_ht);
#if defined(SANGBANDTK)
		p_ptr->wt = Rand_normal((int)((long)p_ptr->ht * p_ptr->ht * rp_ptr->m_b_wt /
			((long)rp_ptr->m_b_ht * rp_ptr->m_b_ht)), rp_ptr->m_m_wt);
#else
		p_ptr->wt = Rand_normal(rp_ptr->m_b_wt, rp_ptr->m_m_wt);
#endif
	}

	/* Calculate the height/weight for females */
	else if (p_ptr->psex == SEX_FEMALE)
	{
		p_ptr->ht = Rand_normal(rp_ptr->f_b_ht, rp_ptr->f_m_ht);
#if defined(SANGBANDTK)
		p_ptr->wt = Rand_normal((int)((long)p_ptr->ht * p_ptr->ht * rp_ptr->f_b_wt /
			((long)rp_ptr->f_b_ht * rp_ptr->f_b_ht)), rp_ptr->f_m_wt);
#else
		p_ptr->wt = Rand_normal(rp_ptr->f_b_wt, rp_ptr->f_m_wt);
#endif
	}
#if defined(EYANGBANDTK)
	p_ptr->ht_birth = p_ptr->ht;
	p_ptr->wt_birth = p_ptr->wt;
#endif
}

#endif /* A, K, O */

#if defined(ZANGBANDTK)

/*
 * Computes character's age, height, and weight
 */
static void get_ahw(void)
{
#if defined(CTHANGBANDTK)
	/* Calculate the age and calendar dates (upstream cthangband-4.1.0 birth.c:1985-2001) */
	p_ptr->age = rp_ptr->b_age + randint(rp_ptr->m_age);
	p_ptr->birthday = randint(365);
	p_ptr->startdate = randint(365);

	if (p_ptr->psex == SEX_MALE)
	{
		p_ptr->ht = randnor(rp_ptr->m_b_ht, rp_ptr->m_m_ht);
		p_ptr->wt = randnor(rp_ptr->m_b_wt, rp_ptr->m_m_wt);
	}
	else if (p_ptr->psex == SEX_FEMALE)
	{
		p_ptr->ht = randnor(rp_ptr->f_b_ht, rp_ptr->f_m_ht);
		p_ptr->wt = randnor(rp_ptr->f_b_wt, rp_ptr->f_m_wt);
	}
#else
	int h_percent;

	/* Calculate the age */
	p_ptr->age = rp_ptr->b_age + randint(rp_ptr->m_age);

	/* Calculate the height/weight for males */
	if (p_ptr->psex == SEX_MALE)
	{
		p_ptr->ht = randnor(rp_ptr->m_b_ht, rp_ptr->m_m_ht);
		h_percent = (int) (p_ptr->ht) * 100 / (int) (rp_ptr->m_b_ht);
		p_ptr->wt =
			randnor((int) (rp_ptr->m_b_wt) * h_percent / 100,
			(int) (rp_ptr->m_m_wt) * h_percent / 300);
	}
	/* Calculate the height/weight for females */
	else if (p_ptr->psex == SEX_FEMALE)
	{
		p_ptr->ht = randnor(rp_ptr->f_b_ht, rp_ptr->f_m_ht);

		h_percent = (int) (p_ptr->ht) * 100 / (int) (rp_ptr->f_b_ht);
		p_ptr->wt =
			randnor((int) (rp_ptr->f_b_wt) * h_percent / 100,
			(int) (rp_ptr->f_m_wt) * h_percent / 300);
	}
#endif
}

#endif /* ZANGBANDTK */

/*
 * Get the player's starting money
 */
static void get_money(void)
{
	int i, gold;

#if defined(SANGBANDTK)
	/* Upstream sangband-1.0.2 birth.c:740-768 */
	gold = (p_ptr->sc * 5) + rand_range(100, 150);
	for (i = 0; i < A_MAX; i++)
	{
		if (i == A_CHR)
		{
			if (birth_ptr->stat_use[A_CHR] > 18)
				gold += 20 * (birth_ptr->stat_use[A_CHR] - 18);
		}
		else
		{
			if (birth_ptr->stat_use[i] > 18)
				gold -= 20 * (birth_ptr->stat_use[i] - 18);
		}
	}
	if (gold < 75) gold = 75;
	p_ptr->au_birth = p_ptr->au = gold;
	return;
#endif

#if defined(EYANGBANDTK)
	/* Upstream eyangband-0.5.2 birth.c:344-375 */
	gold = (p_ptr->sc * 3) + randint(50) + (adult_start_kit ? 50 : 100);
	for (i = 0; i < A_MAX; i++)
	{
		if (birth_ptr->stat_use[i] >= 19) gold -= 150;
		else if (birth_ptr->stat_use[i] >= 17) gold -= 100;
		else if (birth_ptr->stat_use[i] > 15) gold -= 75;
		else gold -= (birth_ptr->stat_use[i] - 5) * 5;
	}
	if (!adult_start_kit)
	{
		if (gold < 50) gold = 50;
	}
	else if (gold < 0) gold = 0;
	if (adult_easy_mode) gold += 200;
	p_ptr->au_birth = p_ptr->au = gold;
	return;
#endif

	if (p_ptr_point_based)
	{
		int cost = 0;

		/* Process stats */
		for (i = 0; i < A_MAX; i++)
		{
			/* Total cost */
			cost += birth_stat_costs[birth_ptr->stats[i] - 10];
		}

		/* Gold is inversely proportional to cost */
#if defined(ANGBANDTK) || defined(KANGBANDTK) || defined(ZANGBANDTK)
		p_ptr->au = (100 * (48 - cost)) + 100;
#if defined(ZANGBAND_262)
		if (p_ptr->au > 600) p_ptr->au = 600;
#endif
#endif
#if defined(OANGBANDTK)
		p_ptr->au = (50 * (48 - cost)) + 100;
#endif

#if defined(OANGBANDTK)
		/* She charmed the banker into it! */
		/* Mum and Dad figure she won't blow it on beer! -LM- */
		if (p_ptr->psex == SEX_FEMALE)
			p_ptr->au += 50; /* restored in OAngband */
#endif /* */

		return;
	}

	/* Social Class determines starting gold */
	gold = (p_ptr->sc * 6) + randint(100) + 300;

#if !defined(STEAMBANDTK)
	/* Process the stats */
	for (i = 0; i < 6; i++)
	{
		/* Mega-Hack -- reduce gold for high stats */
		if (birth_ptr->stat_use[i] >= 18 + 50)
			gold -= 300;
		else if (birth_ptr->stat_use[i] >= 18 + 20)
			gold -= 200;
		else if (birth_ptr->stat_use[i] > 18)
			gold -= 150;
		else
			gold -= (birth_ptr->stat_use[i] - 8) * 10;
	}
#endif /* !STEAMBANDTK */

	/* Minimum 100 gold */
	if (gold < 100)
		gold = 100;

#if defined(OANGBANDTK)
	/* She charmed the banker into it! -CJS- */
	/* Mum and Dad figure she won't blow it on beer! -LM- */
	if (p_ptr->psex == SEX_FEMALE)
		gold += 50; /* restored in OAngband */
#endif /* */

#if defined(EASYBANDTK)
	/* Upstream easyband-2.3.0 birth.c:493-494 */
	if (p_ptr->psex == SEX_FEMALE)
		gold = gold * 2;
	if (gold > 500)
		gold = 500;
#endif

	/* Save the gold */
	p_ptr->au = gold;
}

/*
 * Clear all the global "character" data
 */
#if defined(SANGBANDTK)
void player_wipe(bool full)
#else
static void player_wipe(void)
#endif
{
	int i;
#if defined(SANGBANDTK)
	(void)full;
#endif


	/* Wipe the player */
	(void) WIPE(p_ptr, player_type);

#if defined(ANGBANDTK283) || defined(DRANGBANDTK)
	/* Default maximize and preserve to TRUE on fresh birth */
	p_ptr_maximize = TRUE;
	p_ptr_preserve = TRUE;
#endif

#if defined(FRAZBANDTK)
	mutate_seed = (u32b)time(NULL);
	unmutate_seed = (u32b)time(NULL) + 1;
	difficulty_level = 50;
	old_magic_user = FALSE;
	stair_usage = 1;
	action_usage = 5 * STAIR_MOVE_RATIO;
#endif /* FRAZBANDTK */

#if defined(ZANGBANDTK)
#if defined(ZANGBAND_262)
	/* Restore options into p_ptr->birth[] and p_ptr->options[] */
	init_options(OPT_FLAG_BIRTH | OPT_FLAG_SERVER | OPT_FLAG_PLAYER);
#endif

	/* Wipe the history */
	for (i = 0; i < 4; i++)
	{
#if defined(ZANGBAND_262)
		strcpy(p_ptr->history[i], "");
#else
		strcpy(history[i], "");
#endif
	}

#if defined(CTHANGBANDTK)
	/* Initialise dungeon guardian quests (upstream cthangband-4.1.0 birth.c:2070-2104) */
	total_weight = 0;
	for (i = 0; i < MAX_QUESTS; i++)
	{
		q_list[i].level = 0;
		q_list[i].r_idx = 0;
		q_list[i].cur_num = 0;
		q_list[i].max_num = 0;
	}
	for (i = 0; i < MAX_CAVES; i++)
	{
		int j = i * 2;
		if (dun_defs[i].first_guardian > 0)
		{
			q_list[j].level = dun_defs[i].first_level;
			q_list[j].r_idx = dun_defs[i].first_guardian;
			q_list[j].dungeon = i;
			q_list[j].max_num = 1;
		}
		j++;
		if (dun_defs[i].second_guardian > 0)
		{
			q_list[j].level = dun_defs[i].second_level;
			q_list[j].r_idx = dun_defs[i].second_guardian;
			q_list[j].dungeon = i;
			q_list[j].max_num = 1;
		}
	}
#elif defined(GUMBANDTK)
	initialise_quests();
#else
	/* Wipe the quests */
	for (i = 0; i < max_quests; i++)
	{
		quest[i].status = QUEST_STATUS_UNTAKEN;

		quest[i].cur_num = 0;
		quest[i].max_num = 0;
		quest[i].type = 0;
		quest[i].level = 0;
		quest[i].r_idx = 0;
	}
#endif

	/* No items */
#if defined(ZANGBAND_262)
	p_ptr->inven_cnt = 0;
	p_ptr->equip_cnt = 0;
#else
	inven_cnt = 0;
	equip_cnt = 0;
#endif

#endif /* ZANGBANDTK */

	/* Clear the inventory */
#if defined(EYANGBANDTK)
	for (i = 0; i < INVEN_MAX; i++)
#else
	for (i = 0; i < INVEN_TOTAL; i++)
#endif
	{
		object_wipe(&inventory[i]);
	}


	/* Start with no artifacts made yet */
	for (i = 0; i < MAX_A_IDX; i++)
	{
		artifact_type *a_ptr = &a_info[i];
#if defined(EYANGBANDTK)
		a_ptr->status &= ~(A_STATUS_CREATED | A_STATUS_AWARE | A_STATUS_KNOWN | A_STATUS_LOST);
#else
		ART_CURNUM(a_ptr) = 0;
#endif
	}

#if defined(EYANGBANDTK)
	/* Reset EyAngband quests and alchemy knowledge (upstream eyangband-0.5.2 birth.c:399-439) */
	for (i = 0; i < z_info->q_max; i++)
	{
		quest_type *q_ptr = &q_info[i];
		if ((q_ptr->type == QUEST_FIXED) || (q_ptr->type == QUEST_FIXED_U))
		{
			q_ptr->active_level = q_ptr->base_level;
			q_ptr->cur_num = 0;
		}
		else
		{
			q_ptr->type = 0;
			q_ptr->mon_idx = 0;
			q_ptr->base_level = 0;
			q_ptr->active_level = 0;
			q_ptr->cur_num = 0;
			q_ptr->max_num = 0;
			q_ptr->reward = 0;
		}
	}
	p_ptr->cur_quest = 0;
	for (i = 0; i < SV_POTION_MAX; i++)
	{
		potion_alch[i].known1 = potion_alch[i].known2 = FALSE;
	}
#endif /* EYANGBANDTK */

#if (defined(ANGBANDTK) || defined(OANGBANDTK)) && !defined(EYANGBANDTK) && !defined(STEAMBANDTK) && !defined(SANGBANDTK)

	/* Start with no quests */
	for (i = 0; i < MAX_Q_IDX; i++)
	{
		q_list[i].level = 0;
	}

	/* Add a special quest */
	q_list[0].level = 99;

	/* Add a second quest */
	q_list[1].level = 100;

#endif /* ANGBANDTK, OANGBANDTK */

#if defined(STEAMBANDTK)
	/* Reset guild/vault quests and restore fixed quests on rebirth */
	for (i = 0; i < z_info->q_max; i++)
	{
		if ((q_info[i].type == QUEST_FIXED) || (q_info[i].type == QUEST_FIXED_U))
		{
			q_info[i].active_level = q_info[i].base_level;
			q_info[i].cur_num = 0;
			q_info[i].started = FALSE;
		}
		else
		{
			q_info[i].type = 0;
			q_info[i].active_level = 0;
			q_info[i].base_level = 0;
			q_info[i].reward = 0;
			q_info[i].mon_idx = 0;
			q_info[i].cur_num = 0;
			q_info[i].max_num = 0;
			q_info[i].started = FALSE;
		}
	}
	p_ptr->cur_quest = 0;
#endif /* STEAMBANDTK */

#if defined(KANGBANDTK)

	/* Start with no quests */
	for (i = 0; i < MAX_Q_IDX; i++)
	{
		quest[i].status = QUEST_STATUS_UNTAKEN;
		quest[i].cur_num = 0;
		quest[i].max_num = 0;
		quest[i].type = 0;
		quest[i].level = 0;
		quest[i].r_idx = 0;
	}

	/* Add a special quest */
	init_flags = INIT_ASSIGN;
	p_ptr->inside_quest = QUEST_SAURON;
	process_dungeon_file("q_info.txt", 0, 0, 0, 0);
	quest[QUEST_SAURON].status = QUEST_STATUS_TAKEN;
	p_ptr->inside_quest = 0;

	/* Add a second quest */
	init_flags = INIT_ASSIGN;
	p_ptr->inside_quest = QUEST_MORGOTH;
	process_dungeon_file("q_info.txt", 0, 0, 0, 0);
	quest[QUEST_MORGOTH].status = QUEST_STATUS_TAKEN;
	p_ptr->inside_quest = 0;


	/* Wipe the arena and special buildings -KMW- */
	p_ptr->arena_number = 0;
	p_ptr->inside_arena = 0;
	p_ptr->leftbldg = FALSE;
	p_ptr->exit_bldg = TRUE;

	/* Reset building rewards */
	for (i = 0; i < MAX_REWARDS; i++)
	{
		p_ptr->rewards[i] = 0;
	}

#endif /* KANGBANDTK */

#if defined(SANGBANDTK)
	for (i = 1; i < MAX_K_IDX; i++)
	{
		k_info[i].special = 0;
	}
	p_ptr->luck = 100;
	p_ptr->specialty = SPECIALTY_NONE;
#elif defined(ANGBANDTK) || defined(OANGBANDTK)

	/* Reset the "objects" */
	for (i = 1; i < MAX_K_IDX; i++)
	{
		object_kind *k_ptr = &k_info[i];

		/* Reset "tried" */
		k_ptr->tried = FALSE;

		/* Reset "aware" */
		k_ptr->aware = FALSE;
	}

#endif /* */

#if defined(KANGBANDTK)

	/* Reset the "objects" */
	for (i = 1; i < MAX_K_IDX; i++)
	{
		object_kind *k_ptr = &k_info[i];

		/* Reset "tried" */
		k_ptr->tried = FALSE;

		/* Reset "aware" */
		k_ptr->aware = FALSE;

		/* Reset "auto_destroy" */
		k_ptr->auto_dest = FALSE;

		/* Reset "auto_pickup" */
		k_ptr->auto_pick = FALSE;
	}

#endif /* */

#if defined(ZANGBANDTK)

	/* Reset the objects */
	k_info_reset();

#endif /* */

	/* Reset the "monsters" */
	for (i = 1; i < MAX_R_IDX; i++)
	{
		monster_race *r_ptr = &r_info[i];

		/* Hack -- Reset the counter */
		r_ptr->cur_num = 0;

#if defined(EYANGBANDTK)
		r_ptr->cur_unique = r_ptr->max_unique;
		lr_list[i].r_pkills = 0;
#else
		/* Hack -- Reset the max counter */
		r_ptr->max_num = 100;

		/* Hack -- Reset the max counter */
		if (r_ptr->flags1 & RF1_UNIQUE)
			r_ptr->max_num = 1;
#if defined(ZANGBANDTK) && !defined(CTHANGBANDTK) && !defined(FRAZBANDTK) && !defined(GUMBANDTK)
		if (r_ptr->flags3 & RF3_UNIQUE_7)
			r_ptr->max_num = 7;
#endif /* ZANGBANDTK */

		LORE_NTH(i).LF(pkills) = 0;
#endif /* EYANGBANDTK */
	}

#if defined(EYANGBANDTK)
	for (i = 1; i < z_info->u_max; i++)
	{
		u_info[i].dead = FALSE;
		u_info[i].depth = -1;
		lu_list[i].r_pkills = 0;
	}
	for (i = 0; i < (SV_BOOK_MAX * MAX_BOOK_SPELLS); i++)
	{
		p_ptr->spell_order[i][0] = p_ptr->spell_order[i][1] = 99;
	}
#endif

#if (defined(ANGBANDTK) || defined(KANGBANDTK)) && !defined(EYANGBANDTK)
	/* Hack -- no ghosts */
	r_info[MAX_R_IDX-1].max_num = 0;
#endif /* ANGBANDTK, KANGBANDTK */

	/* Hack -- Well fed player */
	p_ptr->food = PY_FOOD_FULL - 1;

#if defined(OANGBANDTK)
	/* Clear Specialty Abilities (upstream OAngband birth.c:563-564) */
	for (i = 0; i < MAX_SPECIALTIES; i++)
		p_ptr->specialty_order[i] = SP_NO_SPECIALTY;
#endif

#if defined(SANGBANDTK)
	/* Reset Sangband quests and player/theft state (upstream sangband-1.0.2 birth.c:802-863) */
	for (i = 0; i < z_info->q_max; i++)
	{
		quest_type *q_ptr = &q_info[i];
		if (q_ptr->type == QUEST_FIXED)
		{
			q_ptr->active_level = q_ptr->base_level;
			q_ptr->cur_num = 0;
		}
		else
		{
			q_ptr->type = 0;
			q_ptr->r_idx = 0;
			q_ptr->base_level = 0;
			q_ptr->active_level = 0;
			q_ptr->cur_num = 0;
			q_ptr->max_num = 0;
			q_ptr->reward = 0;
		}
	}
	p_ptr->luck = 100;
	num_recent_thefts = 0;
	p_ptr->character_type = ironman_play ? PCHAR_IRONMAN : PCHAR_NORMAL;
	op_ptr->opt[OPT_beginner_play] = FALSE;
	p_ptr->noscore = 0;
	p_ptr->deaths = 0;
#endif /* SANGBANDTK */

#if defined(STEAMBANDTK)
	p_ptr->pet_follow_distance = PET_FOLLOW_DIST;
	p_ptr->pet_open_doors = FALSE;
	p_ptr->pet_pickup_items = FALSE;
	p_ptr->free_skpts = rand_range(18, 22);
#endif /* STEAMBANDTK */

#if (defined(ANGBANDTK) || defined(KANGBANDTK)) && !defined(EYANGBANDTK) && !defined(STEAMBANDTK) && !defined(SANGBANDTK)
	/* None of the spells have been learned yet */
	for (i = 0; i < PY_MAX_SPELLS; i++)
		p_ptr->spell_order[i] = 99;
#endif /* ANGBANDTK, KANGBANDTK */

#if defined(KANGBANDTK)
	/* Default pet command settings */
	p_ptr->pet_follow_dist = PET_FOLLOW_DIST;
	p_ptr->pet_open_doors = FALSE;
	p_ptr->pet_pickup_items = FALSE;
#endif /* */

#if defined(ZANGBANDTK)
	/* Wipe the spells */
#if defined(CTHANGBANDTK)
	memset(spell_learned, 0, sizeof(spell_learned));
	memset(spell_worked, 0, sizeof(spell_worked));
	memset(spell_forgotten, 0, sizeof(spell_forgotten));
	for (i = 0; i < 128; i++)
		spell_order[i] = 255;
	cheat_skll = FALSE;
	cheat_wzrd = FALSE;
#elif defined(ZANGBAND_262)
	p_ptr->spell_learned1 = p_ptr->spell_learned2 = 0L;
	p_ptr->spell_worked1 = p_ptr->spell_worked2 = 0L;
	p_ptr->spell_forgotten1 = p_ptr->spell_forgotten2 = 0L;
	for (i = 0; i < 64; i++)
		p_ptr->spell_order[i] = 99;
#else
	spell_learned1 = spell_learned2 = 0L;
	spell_worked1 = spell_worked2 = 0L;
	spell_forgotten1 = spell_forgotten2 = 0L;
	for (i = 0; i < 64; i++)
		spell_order[i] = 99;
#endif

#if !defined(CTHANGBANDTK) && !defined(GUMBANDTK)
	/* Clean the mutation count */
	mutant_regenerate_mod = 100;
#endif

	/* Clear "cheat" options */
	cheat_peek = FALSE;
	cheat_hear = FALSE;
	cheat_room = FALSE;
	cheat_xtra = FALSE;
	cheat_know = FALSE;
	cheat_live = FALSE;
#if defined(FRAZBANDTK)
	cheat_muta = FALSE;
#endif

	/* Assume no winning game */
#if defined(ZANGBAND_262)
	p_ptr->total_winner = FALSE;

	/* Assume no panic save */
	p_ptr->panic_save = 0;

	/* Assume no cheating */
	p_ptr->noscore = 0;
#else
	total_winner = FALSE;

	/* Assume no panic save */
	panic_save = 0;

	/* Assume no cheating */
	noscore = 0;
#endif

#if !defined(CTHANGBANDTK)
	/* Default pet command settings */
#if defined(GUMBANDTK)
	p_ptr->pet_follow_distance = 6;
#else
	p_ptr->pet_follow_distance = PET_FOLLOW_DIST;
#endif
	p_ptr->pet_open_doors = FALSE;
	p_ptr->pet_pickup_items = FALSE;
#endif

#endif /* ZANGBANDTK */
}

#if !defined(CTHANGBANDTK) && !defined(D11ANGBANDTK) && !defined(EYANGBANDTK) && !defined(GUMBANDTK) && !defined(STEAMBANDTK) && !defined(SANGBANDTK)
/*
 * Each player starts out with a few items, given as tval/sval pairs.
 * In addition, he always has some food and a few torches.
 */
static const byte player_init[MAX_CLASS][3][2] =
{
#if defined(ANGBANDTK) || defined(KANGBANDTK)

	{
		/* Warrior */
#ifdef SV_POTION_BERSERK_STRENGTH
		{ TV_POTION, SV_POTION_BERSERK_STRENGTH },
#else
		{ TV_POTION, SV_POTION_BESERK_STRENGTH },
#endif
		{ TV_SWORD, SV_BROAD_SWORD },
		{ TV_HARD_ARMOR, SV_CHAIN_MAIL }
	},

	{
		/* Mage */
		{ TV_MAGIC_BOOK, 0 },
		{ TV_SWORD, SV_DAGGER },
		{ TV_SCROLL, SV_SCROLL_WORD_OF_RECALL }
	},

	{
		/* Priest */
		{ TV_PRAYER_BOOK, 0 },
		{ TV_HAFTED, SV_MACE },
		{ TV_POTION, SV_POTION_HEALING }
	},

	{
#if defined(ANGBANDTK)
		/* Rogue */
		{ TV_MAGIC_BOOK, 0 },
#endif
#if defined(KANGBANDTK)
		/* Rogue (now uses illusions -KMW-) */
		{ TV_ILLUSION_BOOK, 0 },
#endif /* KANGBANDTK */
		{ TV_SWORD, SV_SMALL_SWORD },
		{ TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR }
	},

	{
		/* Ranger */
		{ TV_MAGIC_BOOK, 0 },
		{ TV_SWORD, SV_BROAD_SWORD },
		{ TV_BOW, SV_LONG_BOW }
	},

	{
		/* Paladin */
		{ TV_PRAYER_BOOK, 0 },
		{ TV_SWORD, SV_BROAD_SWORD },
		{ TV_SCROLL, SV_SCROLL_PROTECTION_FROM_EVIL }
#if defined(PSIANGBANDTK)
	},

	{
		/* Psionicist */
		{ TV_PSI_BOOK, 0 },
		{ TV_SWORD, SV_DAGGER },
		{ TV_PSI_BOOK, 15 }
#endif
#if defined(KANGBANDTK)
	},

	{
		/* Illusionist  -KMW-  */
		{ TV_ILLUSION_BOOK, 0 },
		{ TV_SWORD, SV_DAGGER },
		{ TV_SCROLL, SV_SCROLL_WORD_OF_RECALL }
	},

	{
		/* Druid -KMW- */
		{ TV_NATURE_BOOK, 0 },
		{ TV_HAFTED, SV_MACE },
		{ TV_POTION, SV_POTION_HEALING }
#endif /* KANGBANDTK */
	}
#endif /* ANGBANDTK, KANGBANDTK */

#if defined(OANGBANDTK)
	{
		/* Warrior */
		{TV_POTION, SV_POTION_BERSERK_STR},
		{TV_SWORD, SV_LONG_SWORD},
		{TV_HARD_ARMOR, SV_CHAIN_MAIL}
	},

	{
		/* Mage */
		{TV_MAGIC_BOOK, 0},
		{TV_SCROLL, SV_SCROLL_TELEPORT},
		{TV_SCROLL, SV_SCROLL_WORD_OF_RECALL}
	},

	{
		/* Priest */
		{TV_PRAYER_BOOK, 0},
		{TV_HAFTED, SV_MACE},
		{TV_POTION, SV_POTION_HEALING}
	},

	{
		/* Rogue */
		{TV_MAGIC_BOOK, 0},
		{TV_SWORD, SV_DAGGER},
		{TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR}
	},

	{
		/* Ranger */
		{TV_DRUID_BOOK, 0},
		{TV_SWORD, SV_SMALL_SWORD},
		{TV_BOW, SV_SHORT_BOW}
	},

	{
		/* Paladin */
		{TV_PRAYER_BOOK, 0},
		{TV_HAFTED, SV_MACE},
		{TV_POTION, SV_POTION_HEROISM}
	},

	{
		/* Druid */
		{TV_DRUID_BOOK, 0},
		{TV_POTION, SV_POTION_CURE_POISON},
		{TV_POTION, SV_POTION_HEALING}
	},

	{
		/* Necromancer */
		{TV_NECRO_BOOK, 0},
		{TV_HAFTED, SV_WHIP},
		{TV_CLOAK, SV_CLOAK}
	},

	{
		/* Assassin */
		{TV_NECRO_BOOK, 0},
		{TV_SWORD, SV_MAIN_GAUCHE},
		{TV_BOW, SV_SLING}
	}
#endif /* OANGBANDTK */

#if defined(ZANGBANDTK)

	{
		/* Warrior */
		{TV_RING, SV_RING_RES_FEAR}, /* Warriors need it! */
		{TV_SWORD, SV_BROAD_SWORD},
		{TV_HARD_ARMOR, SV_CHAIN_MAIL}
	},

	{
		/* Mage */
		{TV_SORCERY_BOOK, 0}, /* Hack: for realm1 book */
		{TV_SWORD, SV_DAGGER},
		{TV_DEATH_BOOK, 0} /* Hack: for realm2 book */
	},

	{
		/* Priest */
		{TV_SORCERY_BOOK, 0}, /* Hack: for Life / Death book */
		{TV_HAFTED, SV_MACE},
		{TV_DEATH_BOOK, 0} /* Hack: for realm2 book */
	},

	{
		/* Rogue */
		{TV_SORCERY_BOOK, 0}, /* Hack: for realm1 book */
		{TV_SWORD, SV_DAGGER},
		{TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR}
	},

	{
		/* Ranger */
		{TV_NATURE_BOOK, 0},
		{TV_SWORD, SV_DAGGER},
		{TV_DEATH_BOOK, 0} /* Hack: for realm2 book */
	},

	{
		/* Paladin */
		{TV_SORCERY_BOOK, 0},
		{TV_SWORD, SV_BROAD_SWORD},
		{TV_SCROLL, SV_SCROLL_PROTECTION_FROM_EVIL}
	},

	{
		/* Warrior-Mage */
		{TV_SORCERY_BOOK, 0}, /* Hack: for realm1 book */
		{TV_SWORD, SV_SHORT_SWORD},
		{TV_DEATH_BOOK, 0} /* Hack: for realm2 book */
	},

	{
		/* Chaos Warrior */
		{TV_SORCERY_BOOK, 0}, /* Hack: For realm1 book */
		{TV_SWORD, SV_BROAD_SWORD},
		{TV_HARD_ARMOR, SV_METAL_SCALE_MAIL}
	},

	{
		/* Monk */
		{TV_SORCERY_BOOK, 0},
		{TV_POTION, SV_POTION_HEALING},
		{TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR},
	},

	{
		/* Mindcrafter */
		{TV_SWORD, SV_DAGGER},
		{TV_POTION, SV_POTION_RESTORE_MANA},
		{TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR},
	},

	{
		/* High Mage */
		{TV_SORCERY_BOOK, 0}, /* Hack: for realm1 book */
		{TV_SWORD, SV_DAGGER},
		{TV_RING, SV_RING_SUSTAIN_INT}
	}

#endif /* ZANGBANDTK */
};

#endif /* !CTHANGBANDTK */

/*
 * Init players with some belongings
 *
 * Having an item makes the player "aware" of its purpose.
 */
static void player_outfit(void)
{
#if defined(GUMBANDTK)
	static const byte gum_player_init[MAX_CLASS][3][2] =
	{
		/* Warrior */
		{ { TV_RING, SV_RING_RES_FEAR }, { TV_SWORD, SV_LONG_SWORD }, { TV_HARD_ARMOR, SV_CHAIN_MAIL } },
		/* Mage */
		{ { TV_SORCERY_BOOK, 0 }, { TV_SWORD, SV_DAGGER }, { TV_DEATH_BOOK, 0 } },
		/* Priest */
		{ { TV_SORCERY_BOOK, 0 }, { TV_HAFTED, SV_MACE }, { TV_DEATH_BOOK, 0 } },
		/* Rogue */
		{ { TV_SORCERY_BOOK, 0 }, { TV_SWORD, SV_DAGGER }, { TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR } },
		/* Ranger */
		{ { TV_NATURE_BOOK, 0 }, { TV_SWORD, SV_SHORT_SWORD }, { TV_BOW, SV_SHORT_BOW } },
		/* Paladin */
		{ { TV_SORCERY_BOOK, 0 }, { TV_SWORD, SV_BROAD_SWORD }, { TV_HARD_ARMOR, SV_SCALE_MAIL } },
		/* Warrior-Mage */
		{ { TV_ARCANE_BOOK, 0 }, { TV_SWORD, SV_BROAD_SWORD }, { TV_SOFT_ARMOR, SV_HARD_LEATHER_ARMOR } },
		/* Chaos Warrior */
		{ { TV_SORCERY_BOOK, 0 }, { TV_SWORD, SV_BROAD_SWORD }, { TV_HARD_ARMOR, SV_SCALE_MAIL } },
		/* Monk */
		{ { TV_SORCERY_BOOK, 0 }, { TV_POTION, SV_POTION_HEALING }, { TV_SOFT_ARMOR, SV_ROBE } },
		/* Mindcrafter */
		{ { TV_SWORD, SV_SHORT_SWORD }, { TV_POTION, SV_POTION_RESTORE_MANA }, { TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR } },
		/* High Mage */
		{ { TV_SORCERY_BOOK, 0 }, { TV_SWORD, SV_DAGGER }, { TV_RING, SV_RING_SUSTAIN_INT } },
		/* Weaponmaster */
		{ { TV_RING, SV_RING_RES_FEAR }, { TV_POTION, SV_POTION_HEROISM }, { TV_HARD_ARMOR, SV_CHAIN_MAIL } },
		/* Archer */
		{ { TV_RING, SV_RING_RES_FEAR }, { TV_BOW, SV_SLING }, { TV_SOFT_ARMOR, SV_HARD_LEATHER_ARMOR } },
		/* Beastmaster */
		{ { TV_POTION, SV_POTION_BESERK_STRENGTH }, { TV_SWORD, SV_BROAD_SWORD }, { TV_HARD_ARMOR, SV_CHAIN_MAIL } },
	};
	int i, tv, sv;
	object_type forge;
	object_type *q_ptr = &forge;

	if ((p_ptr->prace == RACE_GOLEM) || (p_ptr->prace == RACE_VAMPIRE))
	{
		object_prep(q_ptr, lookup_kind(TV_SCROLL, SV_SCROLL_SATISFY_HUNGER));
		q_ptr->number = (byte) rand_range(5, 8);
		object_aware(q_ptr);
		object_known(q_ptr);
		q_ptr->ident |= IDENT_STOREB;
		(void) inven_carry(q_ptr, FALSE);
	}
	else
	{
		object_prep(q_ptr, lookup_kind(TV_FOOD, SV_FOOD_RATION));
		q_ptr->number = (byte) rand_range(5, 8);
		object_aware(q_ptr);
		object_known(q_ptr);
		(void) inven_carry(q_ptr, FALSE);
	}

	if ((p_ptr->pclass == CLASS_HIGH_MAGE) && (p_ptr->realm1 == REALM_SORCERY))
	{
		q_ptr = &forge;
		object_prep(q_ptr, lookup_kind(TV_WAND, SV_WAND_MAGIC_MISSILE));
		q_ptr->pval = 10 + randint(10);
		object_aware(q_ptr);
		object_known(q_ptr);
		(void) inven_carry(q_ptr, FALSE);
	}

	if (p_ptr->pclass == CLASS_WEAPONMASTER)
	{
		if (!p_ptr->wm_choice) p_ptr->wm_choice = TV_SWORD;
		q_ptr = &forge;
		switch (p_ptr->wm_choice)
		{
			case TV_HAFTED: object_prep(q_ptr, lookup_kind(TV_HAFTED, SV_MACE)); break;
			case TV_POLEARM: object_prep(q_ptr, lookup_kind(TV_POLEARM, SV_PIKE)); break;
			case TV_AXE: object_prep(q_ptr, lookup_kind(TV_AXE, SV_LIGHT_WAR_AXE)); break;
			default: object_prep(q_ptr, lookup_kind(TV_SWORD, SV_BROAD_SWORD)); break;
		}
		q_ptr->number = 1;
		object_aware(q_ptr);
		object_known(q_ptr);
		q_ptr->ident |= IDENT_STOREB;
		(void) inven_carry(q_ptr, FALSE);
	}

	if (p_ptr->pclass == CLASS_ARCHER)
	{
		q_ptr = &forge;
		object_prep(q_ptr, lookup_kind(TV_SHOT, SV_AMMO_LIGHT));
		q_ptr->number = 20;
		object_aware(q_ptr);
		object_known(q_ptr);
		q_ptr->ident |= IDENT_STOREB;
		(void) inven_carry(q_ptr, FALSE);
	}

	q_ptr = &forge;
	if (p_ptr->prace == RACE_VAMPIRE)
	{
		object_prep(q_ptr, lookup_kind(TV_SCROLL, SV_SCROLL_DARKNESS));
		q_ptr->number = (byte) rand_range(5, 8);
		object_aware(q_ptr);
		object_known(q_ptr);
		q_ptr->ident |= IDENT_STOREB;
		(void) inven_carry(q_ptr, FALSE);
	}
	else
	{
		object_prep(q_ptr, lookup_kind(TV_LITE, SV_LITE_TORCH));
		q_ptr->number = (byte) rand_range(4, 8);
		q_ptr->pval = 2000;
		object_aware(q_ptr);
		object_known(q_ptr);
		(void) inven_carry(q_ptr, FALSE);
	}

	for (i = 0; i < 3; i++)
	{
		tv = gum_player_init[p_ptr->pclass][i][0];
		sv = gum_player_init[p_ptr->pclass][i][1];
		if (tv == TV_SORCERY_BOOK)
			tv = TV_LIFE_BOOK + p_ptr->realm1 - 1;
		else if (tv == TV_DEATH_BOOK)
			tv = TV_LIFE_BOOK + p_ptr->realm2 - 1;
		else if ((tv == TV_RING) && (sv == SV_RING_RES_FEAR) &&
			(p_ptr->prace == RACE_BARBARIAN))
			sv = SV_RING_SUSTAIN_STR;
		q_ptr = &forge;
		object_prep(q_ptr, lookup_kind(tv, sv));
		q_ptr->ident |= IDENT_STOREB;
		object_aware(q_ptr);
		object_known(q_ptr);
		(void) inven_carry(q_ptr, FALSE);
	}
	player_psyche(TRUE);
#elif defined(CTHANGBANDTK)
	extern void cth_init_starting_skills(int race);
	object_type forge;
	object_type *q_ptr = &forge;

	cth_init_starting_skills(p_ptr->prace);
	cur_town = 0;
	cur_dungeon = 0;
	wildx = town_defs[0].x;
	wildy = town_defs[0].y;
	p_ptr->ritual = MAX_TOWNS + 1;
	p_ptr->energy = 1050;
	if (skill_set[SKILL_THAUMATURGY].value > 0)
		hack_chaos_feature = TRUE;
	if (skill_set[SKILL_SHAMAN].value > 0)
		spirits[rand_int(2)].pact = TRUE;

	/* Give the player some food (or Satisfy Hunger scrolls for undead/golems) */
	switch (p_ptr->prace)
	{
		case RACE_GOLEM:
		case RACE_SKELETON:
		case RACE_ZOMBIE:
		case RACE_VAMPIRE:
		case RACE_SPECTRE:
			object_prep(q_ptr, lookup_kind(TV_SCROLL, SV_SCROLL_SATISFY_HUNGER));
			q_ptr->number = (byte) rand_range(2, 5);
			q_ptr->ident |= IDENT_STOREB;
			break;
		default:
			object_prep(q_ptr, lookup_kind(TV_FOOD, SV_FOOD_RATION));
			q_ptr->number = (byte) rand_range(3, 7);
			break;
	}
	object_aware(q_ptr);
	object_known(q_ptr);
	(void) inven_carry(q_ptr, FALSE);

	/* Give the player light (or Scrolls of Light + Darkness for Vampires) */
	if (p_ptr->prace == RACE_VAMPIRE)
	{
		object_prep(q_ptr, lookup_kind(TV_SCROLL, SV_SCROLL_LIGHT));
		q_ptr->number = (byte) rand_range(3, 7);
		q_ptr->ident |= IDENT_STOREB;
		object_aware(q_ptr);
		object_known(q_ptr);
		(void) inven_carry(q_ptr, FALSE);

		object_prep(q_ptr, lookup_kind(TV_SCROLL, SV_SCROLL_DARKNESS));
		q_ptr->number = (byte) rand_range(2, 5);
		q_ptr->ident |= IDENT_STOREB;
		object_aware(q_ptr);
		object_known(q_ptr);
		(void) inven_carry(q_ptr, FALSE);
	}
	else
	{
		object_prep(q_ptr, lookup_kind(TV_LITE, SV_LITE_TORCH));
		q_ptr->number = (byte) rand_range(3, 7);
		q_ptr->pval = rand_range(3, 7) * 500;
		object_aware(q_ptr);
		object_known(q_ptr);
		(void) inven_carry(q_ptr, FALSE);
	}

	/* Give spellcasters a starting spellbook matching their arcane skill */
	if (skill_set[SKILL_MANA].value > 0)
	{
		int book_tv = 0;
		if (skill_set[SKILL_SORCERY].value > 0) book_tv = TV_SORCERY_BOOK;
		else if (skill_set[SKILL_THAUMATURGY].value > 0) book_tv = TV_THAUMATURGY_BOOK;
		else if (skill_set[SKILL_CONJURATION].value > 0) book_tv = TV_CONJURATION_BOOK;
		else if (skill_set[SKILL_NECROMANCY].value > 0) book_tv = TV_NECROMANCY_BOOK;
		if (book_tv)
		{
			object_prep(q_ptr, lookup_kind(book_tv, 0));
			q_ptr->number = 1;
			object_aware(q_ptr);
			object_known(q_ptr);
			(void) inven_carry(q_ptr, FALSE);
		}
	}

	/* Give the player their template's 3 standard starting items */
	{
		static const byte cth_player_init[MAX_TEMPLATE][3][2] = {
			{ { TV_RING, SV_RING_RES_FEAR }, { TV_SWORD, SV_CUTLASS }, { TV_CHARM, 0 } },
			{ { TV_POTION, SV_POTION_SPEED }, { TV_SWORD, SV_RAPIER }, { TV_SOFT_ARMOR, SV_HARD_LEATHER_ARMOR } },
			{ { TV_RING, SV_RING_FREE_ACTION }, { TV_SWORD, SV_BROAD_SWORD }, { TV_SHIELD, SV_SMALL_METAL_SHIELD } },
			{ { TV_RING, SV_RING_SUSTAIN_DEX }, { TV_SCROLL, SV_SCROLL_MONSTER_CONFUSION }, { TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR } },
			{ { TV_RING, SV_RING_SUSTAIN_WIS }, { TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR }, { TV_SCROLL, SV_SCROLL_MONSTER_CONFUSION } },
			{ { TV_RING, SV_RING_RESIST_POIS }, { TV_SWORD, SV_DAGGER }, { TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR } },
			{ { TV_BOW, SV_LONG_BOW }, { TV_ARROW, SV_AMMO_NORMAL }, { TV_SOFT_ARMOR, SV_HARD_LEATHER_ARMOR } },
			{ { TV_HAFTED, SV_QUARTERSTAFF }, { TV_POTION, SV_POTION_HEALING }, { TV_SCROLL, SV_SCROLL_PROTECTION_FROM_EVIL } },
			{ { TV_RING, SV_RING_SUSTAIN_WIS }, { TV_SWORD, SV_SHORT_SWORD }, { TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR } },
			{ { TV_RING, SV_RING_SUSTAIN_INT }, { TV_POTION, SV_POTION_RESTORE_MANA }, { TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR } },
			{ { TV_RING, SV_RING_SUSTAIN_INT }, { TV_SWORD, SV_SMALL_SWORD }, { TV_SOFT_ARMOR, SV_SOFT_LEATHER_ARMOR } },
			{ { TV_RING, SV_RING_SUSTAIN_INT }, { TV_POTION, SV_POTION_RESTORE_MANA }, { TV_RING, SV_RING_SUSTAIN_WIS } },
			{ { TV_SWORD, SV_DAGGER }, { TV_BOOTS, SV_PAIR_OF_HARD_LEATHER_BOOTS }, { TV_CLOAK, SV_CLOAK } }
		};
		int idx;
		for (idx = 0; idx < 3; idx++)
		{
			int tv = cth_player_init[p_ptr->ptemplate][idx][0];
			int sv = cth_player_init[p_ptr->ptemplate][idx][1];
			int k_idx;
			if (!tv) continue;
			if (tv == TV_RING && sv == SV_RING_RES_FEAR && p_ptr->prace == RACE_BARBARIAN)
				sv = SV_RING_SUSTAIN_STR;
			k_idx = lookup_kind(tv, sv);
			if (!k_idx) continue;
			object_prep(q_ptr, k_idx);
			if (tv == TV_ARROW)
				q_ptr->number = (byte) rand_range(15, 45);
			else
				q_ptr->number = 1;
			if (tv == TV_CHARM)
				q_ptr->pval = 0;
			if (tv == TV_SWORD && p_ptr->ptemplate == TPL_ASSASSIN)
				q_ptr->name2 = EGO_BRAND_POIS;
			q_ptr->ident |= IDENT_STOREB;
			object_aware(q_ptr);
			object_known(q_ptr);
			(void) inven_carry(q_ptr, FALSE);
		}
	}
	return;
#elif defined(STEAMBANDTK)
	{
		int i;
		int social_class_type;
		bool automata;
		const start_item *e_ptr;
		object_type *i_ptr;
		object_type object_type_body;

		/* Initialize Steamband skills and vital pools */
		for (i = 0; i < N_SKILLS; i++)
		{
			p_ptr->skills[i] = skills[i];
		}
		skill_raceinit();
		skill_classinit();
		skill_cleanup();
		p_ptr->update |= (PU_BONUS | PU_HP | PU_MANA);
		update_stuff();
		p_ptr->chp = p_ptr->mhp;
		p_ptr->cwp = p_ptr->mwp;
		p_ptr->csp = p_ptr->msp;

		/* Calculate social class type */
		social_class_type = p_ptr->sc / 5;

		/* Determine living state */
		if ((p_ptr->prace == RACE_AUTOMATA) ||
			(p_ptr->prace == RACE_STEAM_MECHA))
		{
			automata = TRUE;
		}
		else automata = FALSE;

		/* Wonderland Mode treats social_class_type as "middle" (type 4) */
		if (p_ptr->wonderland) social_class_type = 4;

		/* Old Ones start with no equipment (upstream steamband-0.4.1 birth.c:1787) */
		if (p_ptr->prace != RACE_OLD_ONE)
		{

		/* Get local object */
		i_ptr = &object_type_body;
		object_prep(i_ptr, lookup_kind(TV_FLASK, 0));

		/* Give the player food (or oil flasks for automata) based on Social Class */
		switch (social_class_type)
		{
			case 1:
				if (!automata) object_prep(i_ptr, lookup_kind(TV_FOOD, SV_FOOD_ONION));
				i_ptr->number = (byte)rand_range(1, 5);
				break;
			case 2: case 3:
				if (!automata) object_prep(i_ptr, lookup_kind(TV_FOOD, SV_FOOD_POTATO));
				i_ptr->number = (byte)rand_range(2, 5);
				break;
			case 4: case 5: case 6: case 7:
				if (!automata) object_prep(i_ptr, lookup_kind(TV_FOOD, SV_FOOD_HADDOCKS));
				i_ptr->number = (byte)rand_range(2, 6);
				break;
			case 17: case 16: case 15: case 14:
				if (!automata) object_prep(i_ptr, lookup_kind(TV_FOOD, SV_FOOD_CHEESE));
				i_ptr->number = (byte)rand_range(8, 12);
				break;
			case 19: case 18:
				if (!automata) object_prep(i_ptr, lookup_kind(TV_FOOD, SV_FOOD_PIGEON_PIE));
				i_ptr->number = (byte)rand_range(6, 9);
				break;
			case 20:
				if (!automata) object_prep(i_ptr, lookup_kind(TV_FOOD, SV_FOOD_MEAT_PIE));
				i_ptr->number = (byte)rand_range(4, 8);
				break;
			default: /* "Middle Class" type 8-13 is default */
				if (!automata) object_prep(i_ptr, lookup_kind(TV_FOOD, SV_FOOD_MEAT_PIE));
				i_ptr->number = (byte)rand_range(3, 6);
				break;
		}

		if (p_ptr->wonderland)
			i_ptr->number += 5;

		object_aware(i_ptr);
		object_known(i_ptr);
		(void)inven_carry(i_ptr);

		/* Start off with lots of ID mechanisms if wonderland */
		if (p_ptr->wonderland)
		{
			i_ptr = &object_type_body;
			object_prep(i_ptr, lookup_kind(TV_MECHANISM, SV_MECHANISM_IDENTIFY));
			i_ptr->number = 70;
			object_aware(i_ptr);
			object_known(i_ptr);
			(void)inven_carry(i_ptr);
		}

		/* Give the player light based on Social Class */
		if (!p_ptr->wonderland)
		{
			i_ptr = &object_type_body;
			switch (social_class_type)
			{
				case 1:
					object_prep(i_ptr, lookup_kind(TV_LITE, SV_LITE_TAPER));
					apply_magic(i_ptr, 0, FALSE, FALSE, FALSE);
					i_ptr->number = (byte)rand_range(1, 5);
					i_ptr->pval = rand_range(1, 6) * 150;
					break;
				case 2: case 3:
					object_prep(i_ptr, lookup_kind(TV_LITE, SV_LITE_CANDLE_TALLOW));
					apply_magic(i_ptr, 0, FALSE, FALSE, FALSE);
					i_ptr->number = (byte)rand_range(2, 5);
					i_ptr->pval = rand_range(1, 6) * 300;
					break;
				case 4: case 5: case 6: case 7:
					object_prep(i_ptr, lookup_kind(TV_LITE, SV_LITE_CANDLE_WAX));
					apply_magic(i_ptr, 0, FALSE, FALSE, FALSE);
					i_ptr->number = (byte)rand_range(2, 6);
					i_ptr->pval = rand_range(2, 7) * 400;
					break;
				case 17: case 16: case 15: case 14:
					object_prep(i_ptr, lookup_kind(TV_LITE, SV_LITE_TORCH));
					apply_magic(i_ptr, 0, FALSE, FALSE, FALSE);
					i_ptr->number = (byte)rand_range(3, 7);
					i_ptr->pval = rand_range(6, 9) * 500;
					break;
				case 19: case 18:
					object_prep(i_ptr, lookup_kind(TV_LITE, SV_LITE_LANTERN));
					apply_magic(i_ptr, 0, FALSE, FALSE, FALSE);
					i_ptr->number = 1;
					i_ptr->pval = rand_range(1, 7) * 400;
					break;
				case 20:
					object_prep(i_ptr, lookup_kind(TV_LITE, SV_LITE_LANTERN));
					apply_magic(i_ptr, 0, FALSE, FALSE, FALSE);
					i_ptr->number = 1;
					i_ptr->pval = rand_range(4, 8) * 600;
					break;
				default: /* type 8-13 - Middle Class is default */
					object_prep(i_ptr, lookup_kind(TV_LITE, SV_LITE_TORCH));
					apply_magic(i_ptr, 0, FALSE, FALSE, FALSE);
					i_ptr->number = (byte)rand_range(3, 6);
					i_ptr->pval = rand_range(5, 8) * 500;
					break;
			}
			object_aware(i_ptr);
			object_known(i_ptr);
			(void)inven_carry(i_ptr);
		}

		/* Force Automata and Steam Mecha to equip tin chassis parts */
		if (automata)
		{
			i_ptr = &object_type_body;
			object_prep(i_ptr, lookup_kind(TV_MECHA_TORSO, SV_MECHA_TORSO_TIN));
			i_ptr->number = 1;
			i_ptr->pval = 1;
			object_aware(i_ptr);
			object_known(i_ptr);
			object_copy(&inventory[INVEN_BODY], i_ptr);

			object_prep(i_ptr, lookup_kind(TV_MECHA_HEAD, SV_MECHA_HEAD_TIN));
			i_ptr->number = 1;
			i_ptr->pval = 1;
			object_aware(i_ptr);
			object_known(i_ptr);
			object_copy(&inventory[INVEN_HEAD], i_ptr);

			object_prep(i_ptr, lookup_kind(TV_MECHA_ARMS, SV_MECHA_ARMS_TIN));
			i_ptr->number = 1;
			i_ptr->pval = 1;
			object_aware(i_ptr);
			object_known(i_ptr);
			object_copy(&inventory[INVEN_HANDS], i_ptr);

			object_prep(i_ptr, lookup_kind(TV_MECHA_FEET, SV_MECHA_FEET_TIN));
			i_ptr->number = 1;
			i_ptr->pval = 1;
			object_aware(i_ptr);
			object_known(i_ptr);
			object_copy(&inventory[INVEN_FEET], i_ptr);
		}

		/* Give the player their class starting equipment */
		for (i = 0; i < MAX_START_ITEMS; i++)
		{
			e_ptr = &(cp_ptr->start_items[i]);
			i_ptr = &object_type_body;

			if (e_ptr->tval > 0)
			{
				int k_idx = lookup_kind(e_ptr->tval, e_ptr->sval);
				if (!k_idx) continue;

				/* Automata cannot drink tonics; give *Identify* instead */
				if ((automata) && (e_ptr->tval == TV_TONIC))
				{
					object_prep(i_ptr, lookup_kind(TV_MECHANISM,
						SV_MECHANISM_STAR_IDENTIFY));
				}
				else
				{
					object_prep(i_ptr, k_idx);
				}

				i_ptr->pval = e_ptr->pval;
				i_ptr->number = (byte)rand_range(e_ptr->min, e_ptr->max);

				object_aware(i_ptr);
				object_known(i_ptr);
				(void)inven_carry(i_ptr);

				/* Give starting ammo for firearms */
				if (e_ptr->tval == TV_GUN)
				{
					if (i_ptr->ammo_tval == TV_AMMO)
					{
						object_prep(i_ptr, lookup_kind(TV_AMMO, SV_AMMO_LIGHT));
						i_ptr->number = (byte)rand_range(18, 20);
					}
					else if (i_ptr->ammo_tval == TV_BULLET)
					{
						object_prep(i_ptr, lookup_kind(TV_BULLET, SV_AMMO_NORMAL));
						i_ptr->number = (byte)rand_range(16, 18);
					}
					else if (i_ptr->ammo_tval == TV_SHOT)
					{
						object_prep(i_ptr, lookup_kind(TV_SHOT, SV_AMMO_BSHOT));
						i_ptr->number = (byte)rand_range(14, 16);
					}
					i_ptr->ident |= (IDENT_BROKEN);
					object_aware(i_ptr);
					object_known(i_ptr);
					(void)inven_carry(i_ptr);
				}
			}
		}

		} /* p_ptr->prace != RACE_OLD_ONE */

		/* Prevent allocation of mecha items for non-mecha characters */
		if (!automata)
		{
			for (i = 1; i < z_info->k_max; i++)
			{
				object_kind *k_ptr = &k_info[i];
				if (k_ptr->flags3 & (TR3_MECHA_GEN))
				{
					permit_kind_table[i] = FALSE;
				}
			}
		}
	}
	return;
#endif /* CTHANGBANDTK / STEAMBANDTK */
#if (defined(ANGBANDTK) || defined(KANGBANDTK) || defined(OANGBANDTK)) && !defined(STEAMBANDTK)

	int i, tv, sv;

	object_type *i_ptr;
	object_type object_type_body;


	/* Get local object */
	i_ptr = &object_type_body;

	/* Hack -- Give the player some food */
#if defined(EYANGBANDTK)
	{
		static const start_item ey_start_kit[5] = {
			{TV_LITE, SV_LANTERN, 1, 1},
			{TV_FLASK, SV_FLASK_LANTERN, 5, 5},
			{TV_CLOAK, SV_CLOAK, 1, 1},
			{TV_SCROLL, SV_SCROLL_PHASE_DOOR, 1, 1},
			{TV_POTION, SV_POTION_CURE_LIGHT, 1, 1}
		};
		static const int ey_w_choice[18][2] = {
			{TV_SWORD, SV_DAGGER}, {TV_SWORD, SV_SHORT_SWORD}, {TV_SWORD, SV_BROAD_SWORD},
			{TV_BLUNT, SV_CLUB}, {TV_BLUNT, SV_MACE}, {TV_BLUNT, SV_QUARTERSTAFF},
			{TV_POLEARM, SV_HATCHET}, {TV_POLEARM, SV_SHORTSPEAR}, {TV_POLEARM, SV_LONGSPEAR},
			{TV_SWORD, SV_LONG_SWORD}, {TV_SWORD, SV_BASTARD_SWORD}, {TV_SWORD, SV_TWO_HANDED_SWORD},
			{TV_BLUNT, SV_BULLWHIP}, {TV_BLUNT, SV_MORNING_STAR}, {TV_BLUNT, SV_FLAIL},
			{TV_POLEARM, SV_AWL_PIKE}, {TV_POLEARM, SV_BROAD_AXE}, {TV_POLEARM, SV_GLAIVE}
		};
		const start_item *e_ptr;

		/* Food */
		object_prep(i_ptr, lookup_kind(TV_FOOD, SV_FOOD_RATION));
		i_ptr->number = (byte)rand_range(4, 7);
		object_aware(i_ptr);
		object_known(i_ptr);
		(void)inven_carry(i_ptr);

		/* Light / start kit */
		if (adult_start_kit)
		{
			for (i = 0; i < 5; i++)
			{
				e_ptr = &ey_start_kit[i];
				i_ptr = &object_type_body;
				if (e_ptr->tval)
				{
					object_prep(i_ptr, lookup_kind(e_ptr->tval, e_ptr->sval));
					if ((e_ptr->tval == TV_LITE) && (e_ptr->sval == SV_LANTERN))
						i_ptr->timeout = 5000;
					i_ptr->number = (byte)rand_range(e_ptr->min, e_ptr->max);
					object_aware(i_ptr);
					object_known(i_ptr);
					(void)inven_carry(i_ptr);
				}
			}
		}
		else
		{
			i_ptr = &object_type_body;
			object_prep(i_ptr, lookup_kind(TV_LITE, SV_TORCH));
			i_ptr->number = (byte)rand_range(4, 7);
			i_ptr->timeout = rand_range(4, 6) * 500;
			object_aware(i_ptr);
			object_known(i_ptr);
			(void)inven_carry(i_ptr);
		}

		/* Starting weapon */
		if (!(cp_ptr->flags & CF_WEAPON_NONE))
		{
			int wtval = 0, wsval = 0, best_dam = 0, cur_dam;
			int last = (cp_ptr->flags & CF_WEAPON_GOOD) ? 17 : 8;
			for (i = 0; i < last; i++)
			{
				if ((cp_ptr->flags & CF_BLESS_WEAPON) && (ey_w_choice[i][0] != TV_BLUNT))
					continue;
				i_ptr = &object_type_body;
				object_prep(i_ptr, lookup_kind(ey_w_choice[i][0], ey_w_choice[i][1]));
				i_ptr->pfx_idx = rp_ptr->prefix;
				if (adj_str_hold[p_stat(A_STR)] < object_weight(i_ptr) / 10)
					continue;
				cur_dam = (object_ds(i_ptr) + 1) * object_dd(i_ptr) * calc_blows(i_ptr, TRUE);
				if (cur_dam > best_dam)
				{
					best_dam = cur_dam;
					wtval = ey_w_choice[i][0];
					wsval = ey_w_choice[i][1];
				}
			}
			if (wtval)
			{
				i_ptr = &object_type_body;
				object_prep(i_ptr, lookup_kind(wtval, wsval));
				i_ptr->pfx_idx = rp_ptr->prefix;
				object_aware(i_ptr);
				object_known(i_ptr);
				(void)inven_carry(i_ptr);
			}
		}

		/* Class starting items */
		for (i = 0; i < MAX_START_ITEMS; i++)
		{
			int k_idx;
			e_ptr = &(cp_ptr->start_items[i]);
			if (e_ptr->tval <= 0) continue;
			k_idx = lookup_kind(e_ptr->tval, e_ptr->sval);
			if (!k_idx) continue;
			i_ptr = &object_type_body;
			object_prep(i_ptr, k_idx);
			i_ptr->number = (byte)rand_range(e_ptr->min, e_ptr->max);
			i_ptr->origin_nature = ORIGIN_BIRTH;
			object_aware(i_ptr);
			object_known(i_ptr);
			(void)inven_carry(i_ptr);
		}
		(void)tv; (void)sv;
		return;
	}
#endif /* EYANGBANDTK */
	object_prep(i_ptr, lookup_kind(TV_FOOD, SV_FOOD_RATION));
#if defined(EASYBANDTK)
	if (birth_ironman && birth_no_stores)
		i_ptr->number = (byte)rand_range(5, 10);
	else
		i_ptr->number = (byte)rand_range(3, 7);
#else
	i_ptr->number = rand_range(3, 7);
#endif
	object_aware(i_ptr);
	object_known(i_ptr);
	(void)inven_carry(i_ptr);


	/* Get local object */
	i_ptr = &object_type_body;

	/* Hack -- Give the player some torches */
#if defined(EYANGBANDTK)
	object_prep(i_ptr, lookup_kind(TV_LITE, SV_TORCH));
#else
	object_prep(i_ptr, lookup_kind(TV_LITE, SV_LITE_TORCH));
#endif
#if defined(EASYBANDTK)
	if (birth_ironman && birth_no_stores)
		i_ptr->number = (byte)rand_range(5, 10);
	else
		i_ptr->number = (byte)rand_range(3, 7);
#else
	i_ptr->number = rand_range(3, 7);
#endif
#if defined(SANGBANDTK)
	i_ptr->pval = rand_range(4, 7) * 500;
#else
	i_ptr->pval = rand_range(3, 7) * 500;
#endif
	object_aware(i_ptr);
	object_known(i_ptr);
	(void)inven_carry(i_ptr);

	/* Hack -- Give the player three useful objects */
#if defined(ANIMEBANDTK)
	{
		const start_item *e_ptr;
		/* Give player some sake */
		i_ptr = &object_type_body;
		object_prep(i_ptr, lookup_kind(TV_FOOD, SV_FOOD_BOTTLE_OF_SAKE));
		i_ptr->number = (byte)rand_range(1, 3);
		object_aware(i_ptr);
		object_known(i_ptr);
		(void)inven_carry(i_ptr);

		/* Magic Knight starts wielding a Magic Knight Sword */
		if (p_ptr->pclass == C_MAGIC_KNIGHT)
		{
			i_ptr = &object_type_body;
			object_prep(i_ptr, lookup_kind(TV_SWORD, SV_MAGIC_KNIGHT_SWORD));
			i_ptr->number = 1;
			i_ptr->pval = 1;
			switch (p_ptr->pgroove)
			{
				case G_FIRE:  i_ptr->name2 = EGO_BRAND_FIRE; break;
				case G_WATER: i_ptr->name2 = EGO_BRAND_ACID; break;
				case G_WIND:  i_ptr->name2 = EGO_BRAND_COLD; break;
				case G_METAL: i_ptr->name2 = EGO_BRAND_ELEC; break;
				case G_DRUNK: i_ptr->name2 = EGO_BRAND_POIS; break;
				case G_SAND:  i_ptr->name2 = EGO_ATTACKS;    break;
			}
			object_aware(i_ptr);
			object_known(i_ptr);
			object_copy(&inventory[INVEN_WIELD], i_ptr);
		}

		for (i = 0; i < MAX_START_ITEMS; i++)
		{
			int k_idx;
			e_ptr = &(cp_ptr->start_items[i]);
			if (e_ptr->tval <= 0) continue;
			k_idx = lookup_kind(e_ptr->tval, e_ptr->sval);
			if (!k_idx) continue;
			i_ptr = &object_type_body;
			object_prep(i_ptr, k_idx);
			i_ptr->number = (byte)rand_range(e_ptr->min, e_ptr->max);
			object_aware(i_ptr);
			object_known(i_ptr);
			(void)inven_carry(i_ptr);
		}
	}
#elif defined(D11ANGBANDTK) || defined(EYANGBANDTK) || defined(KANGBANDTK) || \
	defined(OANGBANDTK) || \
	(defined(ANGBANDTK) && !defined(ANGBANDTK283) && !defined(DRANGBANDTK) && \
	!defined(EASYBANDTK) && !defined(PSIANGBANDTK) && !defined(SANGBANDTK) && \
	!defined(STEAMBANDTK))
	{
		const start_item *e_ptr;
		for (i = 0; i < MAX_START_ITEMS; i++)
		{
			int k_idx;
			e_ptr = &(cp_ptr->start_items[i]);
			if (e_ptr->tval <= 0) continue;
			k_idx = lookup_kind(e_ptr->tval, e_ptr->sval);
			if (!k_idx) continue;
			i_ptr = &object_type_body;
			object_prep(i_ptr, k_idx);
			i_ptr->number = (byte)rand_range(e_ptr->min, e_ptr->max);
			object_aware(i_ptr);
			object_known(i_ptr);
			(void)inven_carry(i_ptr);
		}
	}
#elif defined(SANGBANDTK)
	{
		bool large = ((p_ptr->prace == RACE_HALF_TROLL) ||
			(p_ptr->prace == RACE_GIANT) || (p_ptr->prace == RACE_ENT));
		p_ptr->exp = 3;
		p_ptr->barehand = S_KARATE;
		p_ptr->food_bloated = (!large ? PY_FOOD_MAX : PY_FOOD_MAX * 2);
		p_ptr->food_full = (!large ? PY_FOOD_FULL : PY_FOOD_FULL * 2);
		p_ptr->food_hungry = (!large ? PY_FOOD_ALERT : PY_FOOD_ALERT * 2);
		p_ptr->food_weak = (!large ? PY_FOOD_WEAK : PY_FOOD_WEAK * 2);
		p_ptr->food_fainting = (!large ? PY_FOOD_FAINT : PY_FOOD_FAINT * 2);
		p_ptr->food_starving = (!large ? PY_FOOD_STARVE : PY_FOOD_STARVE * 2);
		p_ptr->food = p_ptr->food_full - 1;
		p_ptr->humid = 0; p_ptr->wind = 0; p_ptr->temp = 0;
		for (i = 0; i < 10; i++) change_weather(0, 0, 0);
		(void)tv; (void)sv;
	}
#else
	for (i = 0; i < 3; i++)
	{
		/* Look up standard equipment */
		tv = player_init[p_ptr->pclass][i][0];
		sv = player_init[p_ptr->pclass][i][1];

		/* Get local object */
		i_ptr = &object_type_body;

		/* Hack -- Give the player an object */
		object_prep(i_ptr, lookup_kind(tv, sv));
		object_aware(i_ptr);
		object_known(i_ptr);
		(void)inven_carry(i_ptr);
	}
#endif /* ANIMEBANDTK */

#endif /* ANGBANDTK, KANGBANDTK */

#if LDL_HAS_Z_SUBSYSTEMS

	int i, tv, sv;

	object_type forge;
	object_type *q_ptr;


	/* Get local object */
	q_ptr = &forge;

	/* Give the player some food */
	switch (p_ptr->prace)
	{
		case RACE_GOLEM:
		case RACE_SKELETON:
		case RACE_ZOMBIE:
#if defined(ZANGBAND_262)
		case RACE_GHOUL:
#endif
		case RACE_VAMPIRE:
		case RACE_SPECTRE:
			{
				/* Scrolls of satisfy hunger */
				object_prep(q_ptr, lookup_kind(TV_SCROLL, SV_SCROLL_SATISFY_HUNGER));
				q_ptr->number = (byte) rand_range(2, 5);
				object_aware(q_ptr);
				object_known(q_ptr);

				/* These objects are "storebought" */
				q_ptr->ident |= IDENT_STOREB;

				(void) inven_carry(q_ptr);

				break;
			}
		default:
			{
				/* Food rations */
				object_prep(q_ptr, lookup_kind(TV_FOOD, SV_FOOD_RATION));
				q_ptr->number = (byte) rand_range(3, 7);
				object_aware(q_ptr);
				object_known(q_ptr);
				(void) inven_carry(q_ptr);
			}
	}

	/* Get local object */
	q_ptr = &forge;

	if (p_ptr->prace == RACE_VAMPIRE)
	{
		/* Hack -- Give the player scrolls of DARKNESS! */
		object_prep(q_ptr, lookup_kind(TV_SCROLL, SV_SCROLL_DARKNESS));

		q_ptr->number = (byte) rand_range(2, 5);

		object_aware(q_ptr);
		object_known(q_ptr);

		/* These objects are "storebought" */
		q_ptr->ident |= IDENT_STOREB;

		(void) inven_carry(q_ptr);
	}
	else
	{
		/* Hack -- Give the player some torches */
		object_prep(q_ptr, lookup_kind(TV_LITE, SV_LITE_TORCH));
		q_ptr->number = (byte) rand_range(3, 7);
#if defined(ZANGBAND_262)
		q_ptr->timeout = rand_range(3, 7) * 500;
#else
		q_ptr->pval = rand_range(3, 7) * 500;
#endif
		object_aware(q_ptr);
		object_known(q_ptr);
		(void) inven_carry(q_ptr);
	}

	/* Get local object */
	q_ptr = &forge;

	if (p_ptr->pclass == CLASS_RANGER)
	{
		/* Hack -- Give the player some arrows */
		object_prep(q_ptr, lookup_kind(TV_ARROW, SV_AMMO_NORMAL));
		q_ptr->number = (byte) rand_range(15, 20);

		/* These objects are "storebought" */
		q_ptr->ident |= IDENT_STOREB;

		object_aware(q_ptr);
		object_known(q_ptr);
		(void) inven_carry(q_ptr);

		/* Hack -- Give the player some arrows */
		object_prep(q_ptr, lookup_kind(TV_BOW, SV_SHORT_BOW));

		/* These objects are "storebought" */
		q_ptr->ident |= IDENT_STOREB;

		object_aware(q_ptr);
		object_known(q_ptr);
		(void) inven_carry(q_ptr);
	}
	else if (p_ptr->pclass == CLASS_HIGH_MAGE)
	{
		/* Hack -- Give the player some arrows */
		object_prep(q_ptr, lookup_kind(TV_WAND, SV_WAND_MAGIC_MISSILE));
		q_ptr->number = 1;
		q_ptr->pval = (byte) rand_range(25, 30);

		/* These objects are "storebought" */
		q_ptr->ident |= IDENT_STOREB;

		object_aware(q_ptr);
		object_known(q_ptr);
		(void) inven_carry(q_ptr);
	}

	/* Hack -- Give the player three useful objects */
	for (i = 0; i < 3; i++)
	{
		/* Look up standard equipment */
		tv = player_init[p_ptr->pclass][i][0];
		sv = player_init[p_ptr->pclass][i][1];

		/* Hack to initialize spellbooks */
#if defined(FRAZBANDTK)
		if (!old_magic_user)
		{
			if (tv == TV_SORCERY_BOOK || tv == TV_DEATH_BOOK ||
				tv == TV_NATURE_BOOK)
				tv = TV_SPELLBOOK;
		}
		else
#endif
		if (tv == TV_SORCERY_BOOK)
			tv = TV_LIFE_BOOK + p_ptr->realm1 - 1;
		else if (tv == TV_DEATH_BOOK)
			tv = TV_LIFE_BOOK + p_ptr->realm2 - 1;

		else if (tv == TV_RING && sv == SV_RING_RES_FEAR &&
			p_ptr->prace == RACE_BARBARIAN)
			/* Barbarians do not need a ring of resist fear */
			sv = SV_RING_SUSTAIN_STR;

		/* Get local object */
		q_ptr = &forge;

		/* Hack -- Give the player an object */
		object_prep(q_ptr, lookup_kind(tv, sv));

		/* Assassins begin the game with a poisoned dagger */
		if (tv == TV_SWORD && p_ptr->pclass == CLASS_ROGUE &&
			p_ptr->realm1 == REALM_DEATH) /* Only assassins get a poisoned weapon */
		{
#if defined(ZANGBAND_262)
			add_ego_flags(q_ptr, EGO_BRAND_POIS);
#else
			q_ptr->name2 = EGO_BRAND_POIS;
#endif
		}

		/* These objects are "storebought" */
		q_ptr->ident |= IDENT_STOREB;

		object_aware(q_ptr);
		object_known(q_ptr);
		(void) inven_carry(q_ptr);
	}

#if defined(FRAZBANDTK)
	if (!old_magic_user)
	{
		extern void fraz_give_start_spells(void);
		fraz_give_start_spells();
	}
#endif

#endif /* ZANGBANDTK */
}

/*
 * Create a new character.
 *
 * Note that we may be called with "junk" leftover in the various
 * fields, so we must be sure to clear them first.
 */
#if defined(SANGBANDTK)
bool player_birth(void)
#else
void player_birth(void)
#endif
{
	int i, j;

	validate_bg();

	/* Set up the character creation display */
	angtk_eval("angband_birth", "setup", NULL);

	/* Wait until the Term is fed a keypress, signalling completion. */
#if defined(SANGBANDTK)
	(void) inkey(FALSE);
#else
	(void) inkey();
#endif

#if defined(OANGBANDTK)
	/* Now that the player information is available, we are able to generate 
	 * random artifacts.
	 */
	initialize_random_artifacts();
#endif /* */

#if LDL_HAS_Z_SUBSYSTEMS
	/* Create a note file if that option is set */
	if (take_notes)
	{
		add_note_type(NOTE_BIRTH);
	}
#endif /* */

#if defined(DRANGBANDTK) || defined(ANGBANDTK283)
	message_add(" ");
	message_add("  ");
	message_add("====================");
	message_add("  ");
	message_add(" ");
#elif defined(ANGBANDTK) || defined(KANGBANDTK) || defined(OANGBANDTK)
	message_add(" ", MSG_GENERIC);
	message_add("  ", MSG_GENERIC);
	message_add("====================", MSG_GENERIC);
	message_add("  ", MSG_GENERIC);
	message_add(" ", MSG_GENERIC);
#endif /* A */
#if defined(ZANGBANDTK)
	/* Note player birth in the message recall */
#if defined(ZANGBAND_262)
	message_add(" ", TERM_WHITE);
	message_add("  ", TERM_WHITE);
	message_add("====================", TERM_WHITE);
	message_add("  ", TERM_WHITE);
	message_add(" ", TERM_WHITE);
#else
	message_add(" ");
	message_add("  ");
	message_add("====================");
	message_add("  ");
	message_add(" ");
#endif
#endif /* K, O, Z */

	/* Hack -- outfit the player */
	player_outfit();

#if defined(D11ANGBANDTK)
	/* D11-Hack: Initialize training, Drow abilities, and quick spells */
	p_ptr->training = 0;
	p_ptr->abilities = 1;
	for (i = 0; i < 10; i++)
		p_ptr->quick_spells[i] = (byte)-1;
#endif /* D11ANGBANDTK */

#if defined(KANGBANDTK)
	/* setup oldpx and oldpy so generate routines know about birth -KMW- */
	p_ptr->oldpx = 0;
	p_ptr->oldpy = 0;
#endif /* KANGBANDTK */

#if defined(SANGBANDTK)
	if ((p_ptr->inn_name <= 0) || (p_ptr->inn_name >= MAX_INN_NAMES))
		p_ptr->inn_name = randint(MAX_INN_NAMES - 1);
	for (j = 0; j < MAX_STORES; j++)
	{
		store_init(j);
		store_maint(j, TRUE);
	}
	history_clear();
	history_add("Started the adventure of a lifetime.", HISTORY_PLAYER_BIRTH, 0);
	(void)i;
#elif defined(ANGBANDTK) || defined(KANGBANDTK) || defined(GUMBANDTK)
	/* Shops */
	for (j = 0; j < MAX_STORES; j++)
	{
		/* Initialize */
		store_init(j);

		/* Ignore home */
		if (j == STORE_HOME) continue;

		/* Maintain the shop (ten times) */
		for (i = 0; i < 10; i++) store_maint(j);
	}
#endif /* ANGBANDTK, KANGBANDTK */

#if defined(OANGBANDTK)
	/* Shops */
	for (j = 0; j < MAX_STORES; j++)
	{
		/* Initialize */
		store_init(j);

		/* Ignore home */
		if (j == STORE_HOME) continue;

		/* Save for last */
		if (j == STORE_BLACKM) continue;

		/* Maintain the shop (ten times) */
		for (i = 0; i < 10; i++) store_maint(j);
	}

	/* Maintain the black market (ten times) */
	for (i = 0; i < 10; i++)
		store_maint(STORE_BLACKM);
#endif /* OANGBANDTK */

#if defined(ZANGBANDTK)
#if defined(CTHANGBANDTK)
	for (j = 0; j < MAX_STORES_TOTAL; j++)
	{
		store_init(j);

		/* Ignore unused, home, hall, and pawnbrokers */
		if ((store[j].type != 99) &&
			(store[j].type != STORE_HOME) &&
			(store[j].type != STORE_HALL) &&
			(store[j].type != STORE_PAWN))
		{
			for (i = 0; i < 10; i++) store_maint(j);
		}
	}
#elif defined(ZANGBAND_262) || defined(GUMBANDTK)
	/* Wilderness and towns are initialized by play_game() after player_birth() */
#else
	/* Init the shops */
	for (i = 1; i < max_towns; i++)
	{
		for (j = 0; j < MAX_STORES; j++)
		{
			/* Initialize */
			store_init(i, j);
		}
	}
#endif
#endif /* ZANGBANDTK */

#if defined(OANGBANDTK) || defined(TNB_SQUELCH)
	/* Unsquelch all items */
	for (i = 0; i < MAX_K_IDX; i++)
		k_info[i].squelch = FALSE;
#endif /* OANGBANDTK, TNB_SQUELCH */
#if defined(SANGBANDTK)
	return TRUE;
#endif
}

#if defined(ZANGBANDTK)

static void init_quests(int num_random)
{
#if defined(CTHANGBANDTK)
	/* Generate random quests (upstream cthangband-4.1.0 birth.c:2118-2180, 2566-2637) */
	int i, j;
	(void) num_random;
	MAX_Q_IDX = randint(20) + 10 + (2 * MAX_CAVES);
	if (MAX_Q_IDX > MAX_QUESTS) MAX_Q_IDX = MAX_QUESTS;
	for (i = (MAX_CAVES * 2); i < MAX_Q_IDX; i++)
	{
		bool same_level;
		int tries = 0;
		do
		{
			same_level = FALSE;
			do
			{
				int r_idx = 0, tmp = rand_range(1, 10);
				switch (tmp)
				{
					case 1:  r_idx = rand_range(181, 220); break;
					case 2:  r_idx = rand_range(221, 260); break;
					case 3:  r_idx = rand_range(261, 300); break;
					case 4:  r_idx = rand_range(301, 340); break;
					case 5:  r_idx = rand_range(341, 380); break;
					case 6:  r_idx = rand_range(381, 420); break;
					case 7:  r_idx = rand_range(421, 460); break;
					case 8:  r_idx = rand_range(461, 500); break;
					case 9:  r_idx = rand_range(501, 530); break;
					case 10: r_idx = rand_range(531, 560); break;
					default: r_idx = rand_range(87, 573);  break;
				}
				if (r_info[r_idx].flags2 & RF2_MULTIPLY) r_idx = 0;
				for (j = 2; j < i && r_idx; j++)
				{
					if (q_list[j].r_idx == r_idx) r_idx = 0;
				}
				q_list[i].r_idx = r_idx;
			} while (!q_list[i].r_idx);

			q_list[i].level = r_info[q_list[i].r_idx].level;
			q_list[i].level -= rand_range(2, 3 + (q_list[i].level / 6));
			if (q_list[i].level < 2) q_list[i].level = 2;

			for (j = 2; j < i; j++)
			{
				if (q_list[i].level == q_list[j].level)
				{
					same_level = TRUE;
					break;
				}
			}
			if (++tries > 200) break;
		} while (same_level);

		if (r_info[q_list[i].r_idx].flags1 & RF1_UNIQUE)
			r_info[q_list[i].r_idx].flags1 |= RF1_ALWAYS_GUARD;

		tries = 0;
		j = rand_range(1, MAX_CAVES) - 1;
		while (((q_list[i].level <= dun_defs[j].offset) ||
			(q_list[i].level >= dun_defs[j].max_level + dun_defs[j].offset) ||
			(q_list[i].level == dun_defs[j].first_level + dun_defs[j].offset) ||
			(q_list[i].level == dun_defs[j].second_level + dun_defs[j].offset)) &&
			(++tries < 200))
		{
			j = rand_range(1, MAX_CAVES) - 1;
		}
		q_list[i].dungeon = j;
		q_list[i].level -= dun_defs[j].offset;
		if (q_list[i].level < 1) q_list[i].level = 1;

		if ((r_info[q_list[i].r_idx].flags1 & RF1_UNIQUE) ||
			(r_info[q_list[i].r_idx].flags2 & RF2_MULTIPLY))
		{
			q_list[i].max_num = 1;
		}
		else
		{
			int num = (r_info[q_list[i].r_idx].flags1 & RF1_FRIENDS) ? 10 : 5;
			num += rand_range(1, (q_list[i].level / 3) + 5);
			q_list[i].max_num = num;
		}
	}
	return;
#elif defined(GUMBANDTK)
	(void) num_random;
	return;
#else
	int i, j;
	
	/* Init the random quests */
#if defined(ZANGBAND_262)
	p_ptr->inside_quest = MIN_RANDOM_QUEST;
	(void)process_dungeon_file("q_info.txt", INIT_ASSIGN);
#else
	init_flags = INIT_ASSIGN;
	p_ptr->inside_quest = MIN_RANDOM_QUEST;
	process_dungeon_file("q_info.txt", 0, 0, 0, 0);
#endif
	p_ptr->inside_quest = 0;

	/* Prepare allocation table */
	get_mon_num_prep(monster_quest, NULL);

	/* Generate quests */
	for (i = MIN_RANDOM_QUEST + num_random - 1; i >= MIN_RANDOM_QUEST; i--)
	{
		quest_type *q_ptr = &quest[i];
		monster_race *r_ptr;
		monster_race *quest_r_ptr;
		int r_idx;

		q_ptr->status = QUEST_STATUS_TAKEN;

		for (j = 0; j < MAX_TRIES; j++)
		{
#if defined(ZANGBAND_262)
			/*
			 * Random monster out of depth
			 * (depending on level + number of quests)
			 */
			int level = q_ptr->level + 6 +
				randint1(q_ptr->level * num_random / 200 + 1) +
				randint1(q_ptr->level * num_random / 200 + 1);
			r_idx = get_mon_num(level);
			r_ptr = &r_info[r_idx];

			/* Look at the monster - only "hard" monsters for quests */
			if (r_ptr->flags1 & (RF1_NEVER_MOVE | RF1_FRIENDS)) continue;
#if defined(FRAZBANDTK)
			if ((r_ptr->flags7 & RF7_FRIENDLY) ||
				r_ptr->default_group > GP_MAX_HOSTILE) continue;
			if (r_ptr->flags7 & RF7_SPOWER) continue;
			if (r_ptr->flags2 & RF2_UNKILLABLE) continue;
#endif
#else
			/*
			 * Random monster 5 - 10 levels out of depth
			 * (depending on level)
			 */
			r_idx =
				get_mon_num(q_ptr->level + 4 + randint(q_ptr->level / 10));
			r_ptr = &r_info[r_idx];
#endif

			/* Save the index if the monster is deeper than out current monster */
			if (!q_ptr->r_idx || (r_info[r_idx].level >
					r_info[q_ptr->r_idx].level))
			{
				q_ptr->r_idx = r_idx;
			}

			/*
			 * Accept monsters that are 2 - 6 levels
			 * out of depth depending on the quest level
			 */
			if (r_ptr->level > (q_ptr->level + (q_ptr->level / 20) + 1))
				break;
		}

		quest_r_ptr = &r_info[q_ptr->r_idx];

		/* Get the number of monsters */
		if (quest_r_ptr->flags1 & RF1_UNIQUE)
		{
			/* Mark uniques */
			quest_r_ptr->flags1 |= RF1_QUESTOR;

			q_ptr->max_num = 1;
		}
#if !defined(FRAZBANDTK)
		else if (quest_r_ptr->flags3 & RF3_UNIQUE_7)
		{
			/* Mark uniques */
			quest_r_ptr->flags1 |= RF1_QUESTOR;

			q_ptr->max_num = randint(quest_r_ptr->max_num);
		}
#endif /* !FRAZBANDTK */
		else
		{
			q_ptr->max_num =
				5 + (s16b) rand_int(q_ptr->level / 3 +
				5) / quest_r_ptr->rarity;
		}
	}

	/* Init the two main quests (Oberon + Serpent) */
#if defined(ZANGBAND_262)
	p_ptr->inside_quest = QUEST_OBERON;
	(void)process_dungeon_file("q_info.txt", INIT_ASSIGN);
	quest[QUEST_OBERON].status = QUEST_STATUS_TAKEN;

	p_ptr->inside_quest = QUEST_SERPENT;
	(void)process_dungeon_file("q_info.txt", INIT_ASSIGN);
#else
	init_flags = INIT_ASSIGN;
	p_ptr->inside_quest = QUEST_OBERON;
	process_dungeon_file("q_info.txt", 0, 0, 0, 0);
	quest[QUEST_OBERON].status = QUEST_STATUS_TAKEN;

	p_ptr->inside_quest = QUEST_SERPENT;
	process_dungeon_file("q_info.txt", 0, 0, 0, 0);
#endif
	quest[QUEST_SERPENT].status = QUEST_STATUS_TAKEN;
	p_ptr->inside_quest = 0;
#endif /* !CTHANGBANDTK */
}

#endif /* ZANGBANDTK */

static void birth_init(void)
{
	int i;

	if (birth_ptr == NULL)
	{
		/* Wipe the player */
	#if defined(SANGBANDTK)
	player_wipe(FALSE);
#else
	player_wipe();
#endif

		/* Allocate structure to be freed later */
		birth_ptr = (struct birth_info *) Tcl_Alloc(sizeof(struct birth_info));

		birth_ptr->stage = BIRTH_GENDER;
		birth_ptr->has_prev = FALSE;
		birth_ptr->valid = FALSE;
#if defined(ZANGBANDTK)
		birth_ptr->max_quest = 0;
#endif /* ZANGBANDTK */

		/* Point-based generation */
		for (i = 0; i < A_MAX; i++)
		{
			birth_ptr->stats[i] = 10;
		}

#if defined(KANGBANDTK)

		/* Initialize plot names */
		init_flags = INIT_SHOW_TEXT | INIT_ASSIGN;
		process_dungeon_file("pl_info.txt", 0, 0, 0, 0);

#endif /* KANGBANDTK */			

#if defined(ZANGBANDTK) && !defined(CTHANGBANDTK)

		/* Hack -- A table of realm names for Tcl_GetIndexFromObj() */
		birth_ptr->realm_name[0] = "None";
		for (i = 1; i < MAX_REALM + 1; i++)
		{
			birth_ptr->realm_name[i] = (char *) realm_names[i];
		}
		birth_ptr->realm_name[MAX_REALM + 1] = NULL;			

#elif defined(CTHANGBANDTK)
		birth_ptr->realm_name[0] = "None";
		birth_ptr->realm_name[1] = "Sorcery";
		birth_ptr->realm_name[2] = "Thaumaturgy";
		birth_ptr->realm_name[3] = "Conjuration";
		birth_ptr->realm_name[4] = "Necromancy";
		birth_ptr->realm_name[5] = NULL;
#endif /* ZANGBANDTK */
	}
}

static int birth_stage(int stage)
{
	/* Initialize if needed */
	birth_init();

	if (birth_ptr->stage != stage)
	{
		Tcl_SetResult(g_interp, format("birth stage is \"%s\"",
			keyword_birth[birth_ptr->stage - 1]), TCL_VOLATILE);
	
		return TCL_ERROR;
	}

	return TCL_OK;
}

/*
 * (birth) stat bonus $stat
 * (birth) stat current $stat
 * (birth) stat max $stat
 */
int
objcmd_birth_stat(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	static CONST char *cmdOptions[] = {
		"bonus", "classbonus", "current", "max", "racebonus", NULL
	};
	enum {IDX_BONUS, IDX_CBONUS, IDX_CURRENT, IDX_MAX, IDX_RBONUS} option;

	int stat;

	/* Check the stage */
	if (birth_stage(BIRTH_GENERATE) != TCL_OK)
	{
		return TCL_ERROR;
	}

	if (Tcl_GetIndexFromObj(interp, objV[1], cmdOptions, "option", 0, 
		(int *) &option) != TCL_OK)
	{
		return TCL_ERROR;
	}

	if (Tcl_GetIndexFromObj(interp, objV[2], keyword_stat,
		"stat", 0, &stat) != TCL_OK)
	{
		return TCL_ERROR;
	}

	switch (option)
	{
		case IDX_BONUS:
		{
			/* Race/Class bonus */
#if defined(SANGBANDTK)
			int j = rp_ptr->r_adj[stat];
#else
			int j = rp_ptr->r_adj[stat] + cp_ptr->c_adj[stat];
#endif

			/* Return bonus */
			IntResult(interp, j);
			
			/* Done */
			break;
		}

		case IDX_CBONUS:
		{
#if defined(SANGBANDTK)
			IntResult(interp, 0);
#else
			IntResult(interp, cp_ptr->c_adj[stat]);
#endif
			break;
		}

		case IDX_CURRENT:
		{
			/* Return the current value */
			IntResult(interp, birth_ptr->stat_use[stat]);

			/* Done */
			break;
		}

		case IDX_MAX:
		{
			/* Race/Class bonus */
#if defined(SANGBANDTK)
			int j = rp_ptr->r_adj[stat];
#else
			int j = rp_ptr->r_adj[stat] + cp_ptr->c_adj[stat];
#endif

			/* Obtain the "maximal" stat */
			int m = adjust_stat(17, j, TRUE);

			/* Return max allowable */
			IntResult(interp, m);

			/* Done */
			break;
		}

		case IDX_RBONUS:
		{
			IntResult(interp, rp_ptr->r_adj[stat]);
			break;
		}
	}

	return TCL_OK;
}

/*
 * (birth) class $class
 */
int
objcmd_birth_class(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	int class;

	/* Check the stage */
	if (birth_stage(BIRTH_CLASS) != TCL_OK)
	{
		return TCL_ERROR;
	}

    if (Tcl_GetIndexFromObj(interp, objV[1], keyword_class,
    	"class", 0, &class) != TCL_OK)
    {
    	return TCL_ERROR;
    }
    
	/* Set class */
#if defined(SANGBANDTK)
	p_ptr->realm = NONE;
	mp_ptr = &magic_info[NONE];
	birth_ptr->stage = BIRTH_GENERATE;
	(void)class;
#elif defined(CTHANGBANDTK)
	p_ptr->ptemplate = class;
	cp_ptr = &template_info[p_ptr->ptemplate];
	mp_ptr = &magic_info;
	birth_ptr->stage = BIRTH_REALM_1;
#else
	p_ptr->pclass = class;
#if defined(DRANGBANDTK) || defined(ANGBANDTK283) || defined(EASYBANDTK) || defined(PSIANGBANDTK)
	cp_ptr = &class_info[p_ptr->pclass];
	mp_ptr = &magic_info[p_ptr->pclass];
#elif defined(EYANGBANDTK) || defined(STEAMBANDTK)
	cp_ptr = &c_info[p_ptr->pclass];
#elif defined(ANGBANDTK) || defined(KANGBANDTK)
	cp_ptr = &c_info[p_ptr->pclass];
	mp_ptr = &cp_ptr->spells;
#else
	cp_ptr = &class_info[p_ptr->pclass];
	mp_ptr = &magic_info[p_ptr->pclass];
#endif

#if defined(ANGBANDTK) || defined(OANGBANDTK)
	birth_ptr->stage = BIRTH_GENERATE;
#endif /* ANGBANDTK, OANGBANDTK */
#if defined(KANGBANDTK)
	birth_ptr->stage = BIRTH_PLOT;
#endif /* KANGBANDTK */
#if defined(ZANGBANDTK)
	birth_ptr->stage = BIRTH_REALM_1;
#endif /* ZANGBANDTK */
#endif /* CTHANGBANDTK */

	return TCL_OK;
}

/*
 * (birth) done
 */
int
objcmd_birth_done(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	/* Check the stage */
	if (birth_stage(BIRTH_GENERATE) != TCL_OK)
	{
		return TCL_ERROR;
	}

	if (!birth_ptr->valid)
	{
		/* Set the error */
		Tcl_SetResult(interp,
			"character has not been generated yet", TCL_STATIC);

		/* Failure */
		return TCL_ERROR;
	}

#if defined(ZANGBANDTK)
	/* Initialize the quests */
	init_quests(birth_ptr->max_quest);
#endif /* ZANGBANDTK */

	/* Verify name? */

	Tcl_Free((char *) birth_ptr);
	birth_ptr = NULL;

	return TCL_OK;
}

/*
 * (birth) done_options
 */
int
objcmd_birth_done_options(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
#if defined(ANGBANDTK) || defined(KANGBANDTK) || defined(OANGBANDTK)
	int i;
#endif /* A, K, O */

	/* Check the stage */
	if (birth_stage(BIRTH_GENERATE) != TCL_OK)
	{
		return TCL_ERROR;
	}

#if defined(ZANGBAND_262)
	init_options(OPT_FLAG_BIRTH | OPT_FLAG_SERVER | OPT_FLAG_PLAYER);
#endif /* ZANGBAND_262 */

#if defined(DRANGBANDTK) || defined(ANGBANDTK283)
	(void) i;
#elif defined(EYANGBANDTK)
	for (i = 0; i < OPT_BIRTH; i++)
	{
		op_ptr->opt_adult[i] = op_ptr->opt_birth[i];
	}
	for (i = 0; i < OPT_CHEAT; i++)
	{
		op_ptr->opt_score[i] = op_ptr->opt_cheat[i];
	}
#elif defined(SANGBANDTK)
	/* Sangband handles birth/cheat options directly */
	(void)i;
#elif defined(OANGBANDTK)

	/* Set adult options from birth options */
	for (i = OPT_BIRTH; i < OPT_CHEAT; i++)
	{
		op_ptr->opt[OPT_ADULT + (i - OPT_BIRTH)] = op_ptr->opt[i];
	}

	/* Clear cheat and score options on fresh birth (upstream OAngband birth.c:1800-1812) */
	for (i = OPT_CHEAT; i < OPT_ADULT; i++)
	{
		op_ptr->opt[i] = FALSE;
		op_ptr->opt[OPT_SCORE + (i - OPT_CHEAT)] = FALSE;
	}

#elif defined(ANGBANDTK) || defined(KANGBANDTK)

	/* Set adult options from birth options */
	for (i = OPT_BIRTH; i < OPT_CHEAT; i++)
	{
		op_ptr->opt[OPT_ADULT + (i - OPT_BIRTH)] = op_ptr->opt[i];
	}

	/* Reset score options from cheat options */
	for (i = OPT_CHEAT; i < OPT_ADULT; i++)
	{
		op_ptr->opt[OPT_SCORE + (i - OPT_CHEAT)] = op_ptr->opt[i];
	}

#endif /* ANGBANDTK, KANGBANDTK, OANGBANDTK */

	return TCL_OK;
}

/*
 * (birth) gender $gender
 */
int
objcmd_birth_gender(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	int gender;

	/* Check the stage */
	if (birth_stage(BIRTH_GENDER) != TCL_OK)
	{
		return TCL_ERROR;
	}

	if (Tcl_GetIndexFromObj(interp, objV[1], keyword_gender,
		"gender", 0, &gender) != TCL_OK)
	{
		return TCL_ERROR;
	}

	/* Set sex */
	p_ptr->psex = gender;
	sp_ptr = &sex_info[p_ptr->psex];

	birth_ptr->stage = BIRTH_RACE;

	return TCL_OK;
}

/*
 * (birth) get_player
 */
int
objcmd_birth_get_player(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	/* Check the stage */
	if (birth_stage(BIRTH_GENERATE) != TCL_OK)
	{
		return TCL_ERROR;
	}

	/* Roll for base hitpoints */
	get_extra();

	/* Roll for age/height/weight */
	get_ahw();

	/* Roll for social class */
	get_history();

	/* Roll for gold */
	get_money();

#if defined(ZANGBANDTK)

	/* Hack -- get a chaos patron even if you are not a chaos warrior */
	p_ptr->chaos_patron = (s16b) rand_int(MAX_PATRON);

	/* The character has no mutations */
	p_ptr->muta1 = 0;
	p_ptr->muta2 = 0;
	p_ptr->muta3 = 0;

#if LDL_HAS_Z_SUBSYSTEMS
	/* Initialize the virtues */
	get_virtues();
#endif

#endif /* ZANGBANDTK */

	/* Calculate the bonuses, hitpoints, and mana/chi */
	p_ptr->update |= (PU_BONUS | PU_HP | PU_MANA);

	/* Update stuff */
	update_stuff();

	/* Fully healed */
	p_ptr->chp = p_ptr->mhp;
#if defined(STEAMBANDTK)
	p_ptr->cwp = p_ptr->mwp;
#endif /* STEAMBANDTK */

	/* Fully rested */
	p_ptr->csp = p_ptr->msp;
#if defined(CTHANGBANDTK)
	p_ptr->cchi = p_ptr->mchi;
#endif /* CTHANGBANDTK */

	/* Note that a valid character exists */
	birth_ptr->valid = TRUE;

	return TCL_OK;
}

/*
 * (birth) get_stats
 */
int
objcmd_birth_get_stats(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	/* Check the stage */
	if (birth_stage(BIRTH_GENERATE) != TCL_OK)
	{
		return TCL_ERROR;
	}

	/* Get a new character */
	get_stats();

	return TCL_OK;
}

/*
 * (birth) info $option
 */
int
objcmd_birth_info(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	static CONST char *infoName[] = {"has_prev", "stat_limit",
#if defined(KANGBANDTK)
		"plot_name",
#endif /* KANGBANDTK */
#if defined(ZANGBANDTK)
		"realm_name", "max_quest",
#endif /* ZANGBANDTK */
		NULL};
	int option;

	/* Initialize if needed */
	birth_init();

	if (Tcl_GetIndexFromObj(interp, objV[1], infoName, "option", 0,
		&option) != TCL_OK)
	{
		return TCL_ERROR;
	}

	switch (option)
	{
		case 0: /* has_prev */
			BooleanResult(interp, birth_ptr->has_prev);
			break;

		case 1: /* stat_limit */
			IntResult(interp, STAT_LIMIT);
			break;
	
#if defined(KANGBANDTK)

		case 2: /* plot_name */
		{
			Tcl_Obj *listObjPtr = Tcl_NewListObj(0, NULL);
			int i;
			for (i = 0; i < z_info->q_max; i++)
			{
				Tcl_ListObjAppendElement(interp, listObjPtr,
					Tcl_NewStringObj(plots[i].name, -1));
			}
			Tcl_SetObjResult(interp, listObjPtr);
			break;
		}

#endif /* KANGBANDTK */
			
#if defined(ZANGBANDTK)

		case 2: /* realm_name */
		{
			Tcl_Obj *listObjPtr = Tcl_NewListObj(0, NULL);
			int realms[MAX_REALM + 1];
			int i, n = get_realms(realms);
			for (i = 0; i < n; i++)
			{
				Tcl_ListObjAppendElement(interp, listObjPtr,
					Tcl_NewStringObj(birth_ptr->realm_name[realms[i]], -1));
			}
			Tcl_SetObjResult(interp, listObjPtr);
			break;
		}
			
		case 3: /* max_quest */
#if defined(CTHANGBANDTK) || defined(GUMBANDTK)
			IntResult(interp, 0);
#else
			IntResult(interp, MAX_RANDOM_QUEST - MIN_RANDOM_QUEST + 1);
#endif
			break;

#endif /* ZANGBANDTK */
	}

	return TCL_OK;
}

/*
 * (birth) name $name
 */
int
objcmd_birth_name(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	const char *p, *s;
	int len, base_len = 0;
	Tcl_DString extDString;
	char base[64];

	/* Initialize if needed */
	birth_init();

	/* set name */
	/* Here or in "player" command? */
	s = Tcl_GetStringFromObj(objV[1], &len);
	for (p = s; *p; p = Tcl_UtfNext(p))
	{
		Tcl_UniChar uniCh;
		int utfCharLen;

		utfCharLen = Tcl_UtfToUniChar(p, &uniCh);

		/* Control characters are not allowed */
		if (Tcl_UniCharIsControl(uniCh))
		{
			/* Set the error */
			Tcl_SetResult(interp,
				format("illegal char '%d' in character name",
				uniCh), TCL_VOLATILE);

			/* Failure */
			return TCL_ERROR;
		}

		/* This should restrict to valid OS filename characters */
		if (Tcl_UniCharIsAlnum(uniCh))
		{
			memcpy(base + base_len, p, utfCharLen);
			base_len += utfCharLen;
		}
		else
		{
			base[base_len++] = '_';
		}
	}

	/* Convert UTF8 to native encoding */
	Tcl_UtfToExternalDString(NULL, s, len, &extDString);

	/* Max 15 characters, 32-1 bytes */
	if ((Tcl_DStringLength(&extDString) > 31) || (Tcl_NumUtfChars(s, len) > 15))
	{
		/* Set the error */
		Tcl_SetResult(interp,
			format("character name \"%s\" too long", s), TCL_VOLATILE);

		Tcl_DStringFree(&extDString);

		/* Failure */
		return TCL_ERROR;
	}

	(void) strcpy(op_ptr_full_name, Tcl_DStringValue(&extDString));
	Tcl_DStringFree(&extDString);

/*	process_player_name(FALSE);*/
	Tcl_UtfToExternalDString(NULL, base, base_len, &extDString);
	len = Tcl_DStringLength(&extDString);
	(void) strncpy(op_ptr_base_name, Tcl_DStringValue(&extDString), MIN(len, 31));
	Tcl_DStringFree(&extDString);

	return TCL_OK;
}

/*
 * (birth) option $option ?$value?
 */
int
objcmd_birth_option(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
#if defined(OANGBANDTK) || defined(ZANGBANDTK)
	int objC = objc - infoCmd->depth;
#endif /* */
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	static CONST char *optionName[] = {
#if defined(OANGBANDTK)
		"maximize", "preserve",
#endif /* */
#if defined(ZANGBANDTK)
		"max_quest",
#endif /* ZANGBANDTK */
		NULL};
	int option;

	/* Initialize if needed */
	birth_init();

    if (Tcl_GetIndexFromObj(interp, objV[1], optionName, "option",
    	0, &option) != TCL_OK)
    {
    	return TCL_ERROR;
    }

	switch (option)
	{
#if defined(OANGBANDTK)

		case 0: /* maximize */
		{
			int i;
			ASSERT_OPTION(optionName, option, "maximize");
			if (objC == 2)
			{
				BooleanResult(interp, p_ptr_maximize);
				break;
			}
			if (Tcl_GetBooleanFromObj(interp, objV[2], &i) != TCL_OK)
				return TCL_ERROR;
#if !defined(OANGBANDTK)
			p_ptr_maximize = i;
#endif
			break;
		}

		case 1: /* preserve */
		{
			int i;
			ASSERT_OPTION(optionName, option, "preserve");
			if (objC == 2)
			{
				BooleanResult(interp, p_ptr_preserve);
				break;
			}
			if (Tcl_GetBooleanFromObj(interp, objV[2], &i) != TCL_OK)
				return TCL_ERROR;
			p_ptr_preserve = i;
			break;
		}

#endif /* O */

#if defined(ZANGBANDTK)

		case 0: /* max_quest */
		{
			int i;
			ASSERT_OPTION(optionName, option, "max_quest");
			if (objC == 2)
			{
				BooleanResult(interp, birth_ptr->max_quest);
				break;
			}
		    if (Tcl_GetIntFromObj(interp, objv[3], &i) != TCL_OK)
		    	return TCL_ERROR;
#if defined(CTHANGBANDTK) || defined(GUMBANDTK)
			birth_ptr->max_quest = 0;
#else
			if ((i < 0) || (i > MAX_RANDOM_QUEST - MIN_RANDOM_QUEST + 1))
			{
				/* Set the error */
				FormatResult(interp, "max_quest must be between 0 and %d",
					MAX_RANDOM_QUEST - MIN_RANDOM_QUEST + 1);

				/* Failure */
				return TCL_ERROR;
			}
			birth_ptr->max_quest = i;
#endif
			break;
		}

#endif /* ZANGBANDTK */

		default: /* catch errors */
			FormatResult(interp, "unhandled option index \"%d\"", option);
			return TCL_ERROR;
	}

	return TCL_OK;
}

/*
 * (birth) load_prev
 */
int
objcmd_birth_load_prev(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	/* Check the stage */
	if (birth_stage(BIRTH_GENERATE) != TCL_OK)
	{
		return TCL_ERROR;
	}

	/* Require a previous roll */
	if (!birth_ptr->has_prev)
	{
		/* Set the error */
		Tcl_SetResult(interp, "no previous roll exists", TCL_STATIC);

		/* Failure */
		return TCL_ERROR;
	}

	/* Save current, restore previous roll */
	load_prev_data();

	/* Calculate the bonuses, hitpoints, and mana/chi */
	p_ptr->update |= (PU_BONUS | PU_HP | PU_MANA);

	/* Update stuff */
	update_stuff();

	/* Fully healed */
	p_ptr->chp = p_ptr->mhp;
#if defined(STEAMBANDTK)
	p_ptr->cwp = p_ptr->mwp;
#endif /* STEAMBANDTK */

	/* Fully rested */
	p_ptr->csp = p_ptr->msp;
#if defined(CTHANGBANDTK)
	p_ptr->cchi = p_ptr->mchi;
#endif /* CTHANGBANDTK */

	return TCL_OK;
}

/*
 * (birth points) cost $stat
 */
int
objcmd_birth_points_cost(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	int stat;

	/* Check the stage */
	if (birth_stage(BIRTH_GENERATE) != TCL_OK)
	{
		return TCL_ERROR;
	}

	if (!p_ptr_point_based)
	{
		Tcl_SetResult(interp, "not using point-based generation", TCL_STATIC);
		return TCL_ERROR;
	}

	/* Get the stat */
	if (Tcl_GetIndexFromObj(interp, objV[1], keyword_stat,
		"stat", 0, &stat) != TCL_OK)
	{
		return TCL_ERROR;
	}

	/* Return the cost for this stat */
	IntResult(interp, birth_stat_costs[birth_ptr->stats[stat] - 10]);

	return TCL_OK;
}

/*
 * (birth points) stat $stat ?$value?
 */
int
objcmd_birth_points_stat(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
	int objC = objc - infoCmd->depth;
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	int stat;

	/* Check the stage */
	if (birth_stage(BIRTH_GENERATE) != TCL_OK)
	{
		return TCL_ERROR;
	}

	if (!p_ptr_point_based)
	{
		Tcl_SetResult(interp, "not using point-based generation", TCL_STATIC);
		return TCL_ERROR;
	}

	/* Get the stat */
	if (Tcl_GetIndexFromObj(interp, objV[1], keyword_stat,
		"stat", 0, &stat) != TCL_OK)
	{
		return TCL_ERROR;
	}

	if (objC == 3)
	{
		int i, value, cost = 0;

		/* Get the desired stat value */
		if (Tcl_GetIntFromObj(interp, objV[2], &value) != TCL_OK)
		{
			return TCL_ERROR;
		}

		/* Restrict stat value */
		if ((value < 10) || (value > 18))
		{
			Tcl_SetResult(interp,
				format("illegal stat \"%d\": must be from 10 to 18", value),
				TCL_VOLATILE);

			return TCL_ERROR;
		}

		/* Check each stat */
		for (i = 0; i < A_MAX; i++)
		{
			int n = (i == stat) ? value : birth_ptr->stats[i];
			
			/* Total cost */
			cost += birth_stat_costs[n - 10];
		}

		/* Restrict cost */
		if (cost > 48)
		{
			Tcl_SetResult(interp, "stat cost is too high", TCL_STATIC);
			return TCL_ERROR;
		}

		/* Save the new value */
		birth_ptr->stats[stat] = value;

		/* Variable stat maxes */
		if (p_ptr_maximize)
		{
			/* Reset stats */
			p_ptr->stat_cur[stat] = p_ptr->stat_max[stat] =
				birth_ptr->stats[stat];

/* "birth stat current" wants it */
#if defined(SANGBANDTK)
birth_ptr->stat_use[stat] = modify_stat_value(birth_ptr->stats[stat],
	rp_ptr->r_adj[stat]);
#else
birth_ptr->stat_use[stat] = modify_stat_value(birth_ptr->stats[stat],
	rp_ptr->r_adj[stat] + cp_ptr->c_adj[stat]);
#endif
		}

		/* Fixed stat maxes */
		else
		{
			/* Obtain a "bonus" for "race" and "class" */
#if defined(SANGBANDTK)
			int bonus = rp_ptr->r_adj[stat];
#else
			int bonus = rp_ptr->r_adj[stat] + cp_ptr->c_adj[stat];
#endif

			/* Apply the racial/class bonuses */
			p_ptr->stat_cur[stat] = p_ptr->stat_max[stat] =
				modify_stat_value(birth_ptr->stats[stat], bonus);

/* "birth stat current" wants it */
birth_ptr->stat_use[stat] = p_ptr->stat_cur[stat];
		}

		return TCL_OK;
	}

	/* Return the current stat value */
	IntResult(interp, birth_ptr->stats[stat]);

	return TCL_OK;
}

/*
 * (birth) race $race
 */
int
objcmd_birth_race(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	int race;

	/* Check the stage */
	if (birth_stage(BIRTH_RACE) != TCL_OK)
	{
		return TCL_ERROR;
	}

	if (Tcl_GetIndexFromObj(interp, objV[1], keyword_race,
		"race", 0, &race) != TCL_OK)
	{
		return TCL_ERROR;
	}

	/* Set race */
	p_ptr->prace = race;
	rp_ptr = &race_info[p_ptr->prace];
#if defined(EYANGBANDTK)
	if (rp_ptr->special > 0)
	{
		int j;
		for (j = 0; j < RACE_SPECIAL_LEVELS; j++)
			rsp_ptr[j] = &race_special_info[(rp_ptr->special) - 1][j];
	}
#endif

#if defined(ZANGBANDTK) && !defined(CTHANGBANDTK)

	/* Give beastman a mutation at character birth */
	if (p_ptr->prace == RACE_BEASTMAN)
	{
		hack_mutation = TRUE;
	}

#endif /* ZANGBANDTK */

	birth_ptr->stage = BIRTH_CLASS;

	return TCL_OK;
}

/*
 * (birth) reset
 */
int
objcmd_birth_reset(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	/* Initialize if needed */
	birth_init();

	birth_ptr->stage = BIRTH_GENDER;
	birth_ptr->has_prev = FALSE;
	birth_ptr->valid = FALSE;
#if defined(ZANGBANDTK)
	birth_ptr->max_quest = 0;
#endif /* ZANGBANDTK */
#if defined(CTHANGBANDTK)
	cth_birth_realm1 = 0;
	cth_birth_realm2 = 0;
#endif /* CTHANGBANDTK */

	/* Wipe the player */
#if defined(SANGBANDTK)
	player_wipe(FALSE);
#else
	player_wipe();
#endif

#if defined(ZANGBANDTK) && !defined(CTHANGBANDTK)
	hack_mutation = FALSE;
#endif /* ZANGBANDTK */

	return TCL_OK;
}

/*
 * (birth) save_prev
 */
int
objcmd_birth_save_prev(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	/* Check the stage */
	if (birth_stage(BIRTH_GENERATE) != TCL_OK)
	{
		return TCL_ERROR;
	}

	/* We already rolled a valid character */
	if (!birth_ptr->valid)
	{
		/* Set the error */
		Tcl_SetResult(interp,
			"character has not been generated yet", TCL_STATIC);

		/* Failure */
		return TCL_ERROR;
	}

	/* Remember the current character */
	save_prev_data();

	/* Note that a previous roll exists */
	birth_ptr->has_prev = TRUE;

	return TCL_OK;
}

#if defined(KANGBANDTK)

/*
 * (birth) plot $plot
 */
int
objcmd_birth_plot(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
/*	int objC = objc - infoCmd->depth; */
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	int plot;

	/* Check the stage */
	if (birth_stage(BIRTH_PLOT) != TCL_OK)
	{
		return TCL_ERROR;
	}

	if (Tcl_GetIntFromObj(interp, objV[1], &plot) != TCL_OK)
	{
		return TCL_ERROR;
	}
	if ((plot < 1) || (plot > 10))
	{
		Tcl_AppendResult(interp, "illegal plot number", NULL);
		return TCL_ERROR;
	}

	/* Set plot number */
	p_ptr->plot_num = plot;

	birth_ptr->stage = BIRTH_GENERATE;

	return TCL_OK;
}

#endif /* KANGBANDTK */

#if defined(ZANGBANDTK)

/*
 * (birth) realm1 $realm
 */
int
objcmd_birth_realm1(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
/*	int objC = objc - infoCmd->depth; */
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	int j, n, realm, realms[MAX_REALM + 1];

	/* Check the stage */
	if (birth_stage(BIRTH_REALM_1) != TCL_OK)
	{
		return TCL_ERROR;
	}

	/*
	 * Note: Sometimes only one realm is allowed for a given class,
	 * including "no magic". In these cases it is required that the
	 * single allowed realm is passed back via the "realm1" and
	 * "realm2" options. The user would simply not be presented with
	 * this single so-called choice.
	 */

	if (Tcl_GetIndexFromObj(interp, objV[1], (CONST char **) birth_ptr->realm_name,
		"realm", 0, &realm) != TCL_OK)
    {
    	return TCL_ERROR;
    }

	n = get_realms(realms);
	for (j = 0; j < n; j++)
	{
		if (realms[j] == realm) break;
	}
	if (j == n)
	{
		/* Set the error */
		Tcl_SetResult(interp,
			format("invalid first realm \"%s\"",
			Tcl_GetStringFromObj(objV[1], NULL)), TCL_VOLATILE);

		/* Failure */
		return TCL_ERROR;
	}

#if defined(CTHANGBANDTK)
	cth_birth_realm1 = realm;
#else
	p_ptr->realm1 = realm;
#endif

	birth_ptr->stage = BIRTH_REALM_2;

	return TCL_OK;
}

/*
 * (birth) realm2 $realm
 */
int
objcmd_birth_realm2(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
/*	int objC = objc - infoCmd->depth; */
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	int j, n, realm, realms[MAX_REALM + 1];

	/* Check the stage */
	if (birth_stage(BIRTH_REALM_2) != TCL_OK)
	{
		return TCL_ERROR;
	}

	if (Tcl_GetIndexFromObj(interp, objV[1], (CONST char **) birth_ptr->realm_name,
		"realm", 0, &realm) != TCL_OK)
    {
    	return TCL_ERROR;
    }

	n = get_realms(realms);
	for (j = 0; j < n; j++)
	{
		if (realms[j] == realm) break;
	}
	if (j == n)
	{
		/* Set the error */
		Tcl_SetResult(interp,
			format("invalid second realm \"%s\"",
			Tcl_GetStringFromObj(objV[1], NULL)), TCL_VOLATILE);

		/* Failure */
		return TCL_ERROR;
	}

#if defined(CTHANGBANDTK)
	cth_birth_realm2 = realm;
#else
	p_ptr->realm2 = realm;
#endif

	birth_ptr->stage = BIRTH_GENERATE;

	return TCL_OK;
}

#if defined(FRAZBANDTK)
extern int fraz_num_mag_actions(void);
extern int fraz_num_avail_mag_targets(void);
extern cptr fraz_mag_action_name(int i);
extern cptr fraz_mag_target_name(int i);
extern bool fraz_class_has_magic(int pclass);
extern bool fraz_class_needs_god(int pclass);
extern int fraz_get_compatible_gods(int prace, int *god_ids, cptr *names, int max_gods);
extern bool fraz_get_magic_presets(int *first_out, int *last_out);
extern bool fraz_get_preset_info(int idx, cptr *name, cptr *desc1, cptr *desc2,
	int *actions, int *targets);
extern void fraz_get_magic_budget(int *action_pts, int *min_actions,
	int *target_pts, int *min_targets);
extern void fraz_apply_magic_scores(const int *actions, const int *targets);
extern void fraz_apply_default_magic(void);

/*
 * (birth) fraz_magic $subcmd ?args...?
 */
int
objcmd_birth_fraz_magic(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
	int objC = objc - infoCmd->depth;
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	static char *subcmds[] = {
		"has_magic", "needs_god", "gods", "set_god", "system",
		"names", "presets", "budget", "apply_preset", "apply_custom",
		"apply_default", NULL
	};
	int idx;

	if (objC < 2)
	{
		Tcl_WrongNumArgs(interp, infoCmd->depth + 1, objv, "subcommand ?args?");
		return TCL_ERROR;
	}
	if (Tcl_GetIndexFromObj(interp, objV[1], subcmds, "subcommand", 0, &idx) != TCL_OK)
		return TCL_ERROR;

	switch (idx)
	{
		case 0: /* has_magic */
			IntResult(interp, fraz_class_has_magic(p_ptr->pclass) ? 1 : 0);
			return TCL_OK;

		case 1: /* needs_god */
			IntResult(interp, fraz_class_needs_god(p_ptr->pclass) ? 1 : 0);
			return TCL_OK;

		case 2: /* gods */
		{
			int gids[32];
			cptr names[32];
			int n = fraz_get_compatible_gods(p_ptr->prace, gids, names, 32);
			int i;
			Tcl_Obj *listObj = Tcl_NewListObj(0, NULL);
			for (i = 0; i < n; i++)
			{
				Tcl_Obj *pair = Tcl_NewListObj(0, NULL);
				Tcl_ListObjAppendElement(interp, pair, Tcl_NewIntObj(gids[i]));
				Tcl_ListObjAppendElement(interp, pair, Tcl_NewStringObj(names[i], -1));
				Tcl_ListObjAppendElement(interp, listObj, pair);
			}
			Tcl_SetObjResult(interp, listObj);
			return TCL_OK;
		}

		case 3: /* set_god <id> */
		{
			int gid;
			if (objC < 3 || Tcl_GetIntFromObj(interp, objV[2], &gid) != TCL_OK)
				return TCL_ERROR;
			p_ptr->chaos_patron = gid;
			return TCL_OK;
		}

		case 4: /* system ?new|old? */
		{
			if (objC >= 3)
			{
				cptr val = Tcl_GetStringFromObj(objV[2], NULL);
				if (streq(val, "old"))
				{
					old_magic_user = TRUE;
				}
				else
				{
					old_magic_user = FALSE;
					p_ptr->realm1 = 0;
					p_ptr->realm2 = 0;
					if (birth_ptr->stage == BIRTH_REALM_1 ||
						birth_ptr->stage == BIRTH_REALM_2)
					{
						birth_ptr->stage = BIRTH_GENERATE;
					}
				}
			}
			Tcl_SetObjResult(interp, Tcl_NewStringObj(old_magic_user ? "old" : "new", -1));
			return TCL_OK;
		}

		case 5: /* names */
		{
			int i, na = fraz_num_mag_actions(), nt = fraz_num_avail_mag_targets();
			Tcl_Obj *res = Tcl_NewListObj(0, NULL);
			Tcl_Obj *aList = Tcl_NewListObj(0, NULL);
			Tcl_Obj *tList = Tcl_NewListObj(0, NULL);
			for (i = 0; i < na; i++)
				Tcl_ListObjAppendElement(interp, aList, Tcl_NewStringObj(fraz_mag_action_name(i), -1));
			for (i = 0; i < nt; i++)
				Tcl_ListObjAppendElement(interp, tList, Tcl_NewStringObj(fraz_mag_target_name(i), -1));
			Tcl_ListObjAppendElement(interp, res, aList);
			Tcl_ListObjAppendElement(interp, res, tList);
			Tcl_SetObjResult(interp, res);
			return TCL_OK;
		}

		case 6: /* presets */
		{
			int first_p = 0, last_p = -1, p, i;
			int na = fraz_num_mag_actions(), nt = fraz_num_avail_mag_targets();
			Tcl_Obj *listObj = Tcl_NewListObj(0, NULL);
			if (fraz_get_magic_presets(&first_p, &last_p))
			{
				for (p = first_p; p <= last_p; p++)
				{
					cptr name, d1, d2;
					int acts[16], tgts[32];
					char desc[256];
					Tcl_Obj *item, *aList, *tList;

					if (!fraz_get_preset_info(p, &name, &d1, &d2, acts, tgts))
						continue;
					if (d1 && d1[0])
						strnfmt(desc, sizeof(desc), "%s %s", d1, d2 ? d2 : "");
					else
						strnfmt(desc, sizeof(desc), "%s", d2 ? d2 : "");

					item = Tcl_NewListObj(0, NULL);
					Tcl_ListObjAppendElement(interp, item, Tcl_NewIntObj(p));
					Tcl_ListObjAppendElement(interp, item, Tcl_NewStringObj(name, -1));
					Tcl_ListObjAppendElement(interp, item, Tcl_NewStringObj(desc, -1));
					aList = Tcl_NewListObj(0, NULL);
					for (i = 0; i < na; i++)
						Tcl_ListObjAppendElement(interp, aList, Tcl_NewIntObj(acts[i]));
					tList = Tcl_NewListObj(0, NULL);
					for (i = 0; i < nt; i++)
						Tcl_ListObjAppendElement(interp, tList, Tcl_NewIntObj(tgts[i]));
					Tcl_ListObjAppendElement(interp, item, aList);
					Tcl_ListObjAppendElement(interp, item, tList);
					Tcl_ListObjAppendElement(interp, listObj, item);
				}
			}
			Tcl_SetObjResult(interp, listObj);
			return TCL_OK;
		}

		case 7: /* budget */
		{
			int ap = 0, tp = 0, i;
			int min_a[16], min_t[32];
			int na = fraz_num_mag_actions(), nt = fraz_num_avail_mag_targets();
			Tcl_Obj *res = Tcl_NewListObj(0, NULL);
			Tcl_Obj *aList = Tcl_NewListObj(0, NULL);
			Tcl_Obj *tList = Tcl_NewListObj(0, NULL);
			fraz_get_magic_budget(&ap, min_a, &tp, min_t);
			Tcl_ListObjAppendElement(interp, res, Tcl_NewIntObj(ap));
			for (i = 0; i < na; i++)
				Tcl_ListObjAppendElement(interp, aList, Tcl_NewIntObj(min_a[i]));
			Tcl_ListObjAppendElement(interp, res, aList);
			Tcl_ListObjAppendElement(interp, res, Tcl_NewIntObj(tp));
			for (i = 0; i < nt; i++)
				Tcl_ListObjAppendElement(interp, tList, Tcl_NewIntObj(min_t[i]));
			Tcl_ListObjAppendElement(interp, res, tList);
			Tcl_SetObjResult(interp, res);
			return TCL_OK;
		}

		case 8: /* apply_preset <idx> */
		{
			int pidx;
			int acts[16], tgts[32];
			if (objC < 3 || Tcl_GetIntFromObj(interp, objV[2], &pidx) != TCL_OK)
				return TCL_ERROR;
			if (!fraz_get_preset_info(pidx, NULL, NULL, NULL, acts, tgts))
			{
				Tcl_SetResult(interp, "invalid magic preset index", TCL_STATIC);
				return TCL_ERROR;
			}
			old_magic_user = FALSE;
			p_ptr->realm1 = 0;
			p_ptr->realm2 = 0;
			fraz_apply_magic_scores(acts, tgts);
			if (birth_ptr->stage == BIRTH_REALM_1 || birth_ptr->stage == BIRTH_REALM_2)
				birth_ptr->stage = BIRTH_GENERATE;
			return TCL_OK;
		}

		case 9: /* apply_custom <actionList> <targetList> */
		{
			int na = fraz_num_mag_actions(), nt = fraz_num_avail_mag_targets();
			int ac = 0, tc = 0, i;
			Tcl_Obj **av = NULL, **tv = NULL;
			int acts[16], tgts[32];
			if (objC < 4) return TCL_ERROR;
			if (Tcl_ListObjGetElements(interp, objV[2], &ac, &av) != TCL_OK) return TCL_ERROR;
			if (Tcl_ListObjGetElements(interp, objV[3], &tc, &tv) != TCL_OK) return TCL_ERROR;
			if (ac < na || tc < nt) return TCL_ERROR;
			for (i = 0; i < na; i++)
				if (Tcl_GetIntFromObj(interp, av[i], &acts[i]) != TCL_OK) return TCL_ERROR;
			for (i = 0; i < nt; i++)
				if (Tcl_GetIntFromObj(interp, tv[i], &tgts[i]) != TCL_OK) return TCL_ERROR;
			old_magic_user = FALSE;
			p_ptr->realm1 = 0;
			p_ptr->realm2 = 0;
			fraz_apply_magic_scores(acts, tgts);
			if (birth_ptr->stage == BIRTH_REALM_1 || birth_ptr->stage == BIRTH_REALM_2)
				birth_ptr->stage = BIRTH_GENERATE;
			return TCL_OK;
		}

		case 10: /* apply_default */
		{
			old_magic_user = FALSE;
			p_ptr->realm1 = 0;
			p_ptr->realm2 = 0;
			fraz_apply_default_magic();
			if (birth_ptr->stage == BIRTH_REALM_1 || birth_ptr->stage == BIRTH_REALM_2)
				birth_ptr->stage = BIRTH_GENERATE;
			return TCL_OK;
		}
	}
	return TCL_OK;
}
#endif /* FRAZBANDTK */

#endif /* ZANGBANDTK */

static CommandInit commandInit[] = {
	{0, "birth", 0, 0, (char *) NULL, (Tcl_ObjCmdProc *) NULL, (ClientData) 0},
		{1, "class", 2, 2, "className", objcmd_birth_class, (ClientData) 0},
		{1, "done", 0, 0, (char *) NULL, objcmd_birth_done, (ClientData) 0},
		{1, "done_options", 0, 0, (char *) NULL, objcmd_birth_done_options, (ClientData) 0},
		{1, "gender", 2, 2, "genderName", objcmd_birth_gender, (ClientData) 0},
		{1, "get_player", 0, 0, (char *) NULL, objcmd_birth_get_player, (ClientData) 0},
		{1, "get_stats", 0, 0, (char *) NULL, objcmd_birth_get_stats, (ClientData) 0},
		{1, "info", 2, 2, "option", objcmd_birth_info, (ClientData) 0},
		{1, "load_prev", 0, 0, (char *) NULL, objcmd_birth_load_prev, (ClientData) 0},
		{1, "name", 2, 2, "playerName", objcmd_birth_name, (ClientData) 0},
		{1, "option", 2, 3, "optionName ?value?", objcmd_birth_option, (ClientData) 0},
#if defined(KANGBANDTK)
		{1, "plot", 2, 2, "plotNumber", objcmd_birth_plot, (ClientData) 0},
#endif /* */
		{1, "points", 0, 0, (char *) NULL, (Tcl_ObjCmdProc *) NULL, (ClientData) 0},
			{2, "cost", 2, 2, "stat", objcmd_birth_points_cost, (ClientData) 0},
			{2, "stat", 2, 3, "stat ?value?", objcmd_birth_points_stat, (ClientData) 0},
		{1, "race", 2, 2, "raceName", objcmd_birth_race, (ClientData) 0},
#if defined(ZANGBANDTK)
		{1, "realm1", 2, 2, "realmName", objcmd_birth_realm1, (ClientData) 0},
		{1, "realm2", 2, 2, "realmName", objcmd_birth_realm2, (ClientData) 0},
#endif /* */
#if defined(FRAZBANDTK)
		{1, "fraz_magic", 0, 0, "subcmd ?args?", objcmd_birth_fraz_magic, (ClientData) 0},
#endif
		{1, "reset", 0, 0, (char *) NULL, objcmd_birth_reset, (ClientData) 0},
		{1, "save_prev", 0, 0, (char *) NULL, objcmd_birth_save_prev, (ClientData) 0},
		{1, "stat", 3, 3, "option statName", objcmd_birth_stat, (ClientData) 0},
	{0, (char *) NULL, 0, 0, (char *) NULL, (Tcl_ObjCmdProc *) NULL, (ClientData) 0}
};

void init_birth(void)
{
	/* Tcl commands */
	(void) CommandInfo_Init(g_interp, commandInit, NULL);
}

