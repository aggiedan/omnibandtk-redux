/* File: savefile.c */

/* Purpose: savefile parsing */

/*
 * Copyright (c) 1997-2009 Tim Baker
 *
 * This software may be copied and distributed for educational, research, and
 * not for profit purposes provided that this copyright and statement are
 * included in all such copies.
 */

#if defined(ZANGBANDTK)

#include "angband.h"
#include "tnb.h"

#if defined(CTHANGBANDTK)
errr rd_tnb(void)
{
	return 0;
}

typedef struct cth_sf_reader {
	FILE *fp;
	byte xor_byte;
	int eof;
} cth_sf_reader;

static byte cth_sf_byte(cth_sf_reader *r)
{
	int ch;
	byte c, v;

	if (r->eof) return 0;
	ch = getc(r->fp);
	if (ch == EOF)
	{
		r->eof = 1;
		return 0;
	}
	c = (byte)(ch & 0xFF);
	v = c ^ r->xor_byte;
	r->xor_byte = c;
	return v;
}

static u16b cth_sf_u16b(cth_sf_reader *r)
{
	u16b v = cth_sf_byte(r);
	v |= ((u16b)cth_sf_byte(r)) << 8;
	return v;
}

static s16b cth_sf_s16b(cth_sf_reader *r)
{
	return (s16b)cth_sf_u16b(r);
}

static u32b cth_sf_u32b(cth_sf_reader *r)
{
	u32b v = cth_sf_byte(r);
	v |= ((u32b)cth_sf_byte(r)) << 8;
	v |= ((u32b)cth_sf_byte(r)) << 16;
	v |= ((u32b)cth_sf_byte(r)) << 24;
	return v;
}

static s32b cth_sf_s32b(cth_sf_reader *r)
{
	return (s32b)cth_sf_u32b(r);
}

static void cth_sf_skip(cth_sf_reader *r, int n)
{
	while (n-- > 0 && !r->eof)
		(void)cth_sf_byte(r);
}

static void cth_sf_string(cth_sf_reader *r, char *buf, int max)
{
	int i = 0;
	while (!r->eof)
	{
		byte b = cth_sf_byte(r);
		if (buf && i < max)
			buf[i] = (char)b;
		i++;
		if (!b) break;
	}
	if (buf && max > 0)
		buf[max - 1] = '\0';
}

static void cth_sf_skip_item(cth_sf_reader *r)
{
	/* k_idx(2) iy(1) ix(1) tval(1) sval(1) pval(2) discount(1) number(1)
	 * weight(2) name1(1) name2(1) timeout(2) to_h(2) to_d(2) to_a(2) ac(2)
	 * old_dd(1) old_ds(1) ident(1) marked(1) art_flags1..3(12) held_m_idx(2)
	 * xtra1(1) xtra2(1) = 44 bytes, followed by note and art_name strings */
	cth_sf_skip(r, 44);
	cth_sf_string(r, NULL, 0);
	cth_sf_string(r, NULL, 0);
}

errr angtk_savefile_info(char *filename, char *varName)
{
	cth_sf_reader r;
	byte hdr[4];
	char name[32] = "";
	char died_from_buf[80] = "";
	byte prace = 0, ptemplate = 0, psex = 0, is_dead = 0;
	int lev = 1, depth = 0, max_depth = 0;
	s32b turn_val = 0;
	int i, count;
	int has_base_ceiling;

	r.fp = my_fopen(filename, "rb");
	if (!r.fp) return 1;
	r.eof = 0;

	if (fread(hdr, 1, 4, r.fp) != 4)
	{
		my_fclose(r.fp);
		return 1;
	}

	/* CthAngband 4.0.1+ savefiles */
	if (hdr[0] < 4 || hdr[0] > 9)
	{
		my_fclose(r.fp);
		return 1;
	}
	if (hdr[0] == 4 && hdr[1] == 0 && hdr[2] == 0)
	{
		my_fclose(r.fp);
		return 1;
	}

	r.xor_byte = hdr[3];
	has_base_ceiling = !(hdr[0] < 4 || (hdr[0] == 4 && hdr[1] < 1));

	/* sf_xtra(4) sf_when(4) sf_lives(2) sf_saves(2) reserved(8) */
	cth_sf_skip(&r, 20);

	/* rd_randomizer: tmp16u(2) Rand_place(2) Rand_state[RAND_DEG](4*RAND_DEG) */
	cth_sf_skip(&r, 4 + RAND_DEG * 4);

	/* rd_options: old(16) delay(1) hp_warn(1) cheat(2) autosave(4)
	 * option_flag/mask(64) window_flag/mask(64) = 152 bytes */
	cth_sf_skip(&r, 152);

	/* rd_messages */
	count = (int)cth_sf_s16b(&r);
	if (count < 0 || count > 4096 || r.eof) { my_fclose(r.fp); return 1; }
	for (i = 0; i < count; i++)
		cth_sf_string(&r, NULL, 0);

	/* Monster memory: count * 48 bytes */
	count = (int)cth_sf_u16b(&r);
	if (count > MAX_R_IDX || r.eof) { my_fclose(r.fp); return 1; }
	cth_sf_skip(&r, count * 48);

	/* Object memory: count * 1 byte */
	count = (int)cth_sf_u16b(&r);
	if (count > MAX_K_IDX || r.eof) { my_fclose(r.fp); return 1; }
	cth_sf_skip(&r, count);

	/* Quests: count * 6 bytes */
	count = (int)cth_sf_u16b(&r);
	if (count > MAX_QUESTS || r.eof) { my_fclose(r.fp); return 1; }
	cth_sf_skip(&r, count * 6);

	/* Artifacts: count * 4 bytes */
	count = (int)cth_sf_u16b(&r);
	if (count > MAX_A_IDX || r.eof) { my_fclose(r.fp); return 1; }
	cth_sf_skip(&r, count * 4);

	/* rd_extra */
	cth_sf_string(&r, name, sizeof(name));
	cth_sf_string(&r, died_from_buf, sizeof(died_from_buf));
	for (i = 0; i < 4; i++)
		cth_sf_string(&r, NULL, 0);

	prace = cth_sf_byte(&r);
	ptemplate = cth_sf_byte(&r);
	psex = cth_sf_byte(&r);
	(void)psex;
	cth_sf_skip(&r, 1); /* oops */

	/* hitdie(1) expfact(2) age..startdate(10) stat_max/cur(24) strip(24)
	 * au(4) exp(4) exp_frac(2) = 71 bytes */
	cth_sf_skip(&r, 71);

	/* Skills */
	for (i = 0; i < MAX_SKILLS; i++)
	{
		byte val = cth_sf_byte(&r);
		cth_sf_skip(&r, has_base_ceiling ? 7 : 5);
		if (i == SKILL_TOUGH)
			lev = (val / 2 > 0) ? (val / 2) : 1;
	}

	/* mhp..chi_frac = 18 bytes */
	cth_sf_skip(&r, 18);

	/* max_dlv[MAX_CAVES] */
	for (i = 0; i < MAX_CAVES; i++)
	{
		s16b d = cth_sf_s16b(&r);
		if (d > max_depth) max_depth = d;
	}

	/* strip(8) sc(2) strip(2) + timed/muta(96) + confusing..strip12(64 + MAX_TOWNS)
	 * + seed_flavor/wild(8) + wild_grid(12*12*6=864) + panic/winner/noscore(6) */
	cth_sf_skip(&r, 12 + 96 + 64 + MAX_TOWNS + 8 + 864 + 6);

	is_dead = cth_sf_byte(&r);
	cth_sf_skip(&r, 1); /* feeling */
	cth_sf_skip(&r, 4); /* old_turn */
	turn_val = cth_sf_s32b(&r);

	if (r.eof)
	{
		my_fclose(r.fp);
		return 1;
	}

	/* If alive, advance through player_hp, spells, spirits, inventory, stores
	 * to read current dun_level from the start of rd_dungeon() */
	if (!is_dead)
	{
		count = (int)cth_sf_u16b(&r);
		if (count <= 100)
		{
			cth_sf_skip(&r, count * 2);
			cth_sf_skip(&r, MAX_SCHOOL * 12 + 128);
			for (i = 0; i < MAX_SPIRITS; i++)
			{
				cth_sf_skip(&r, 6);
				cth_sf_string(&r, NULL, 0);
			}
			while (!r.eof)
			{
				u16b slot = cth_sf_u16b(&r);
				if (slot == 0xFFFF) break;
				cth_sf_skip_item(&r);
			}
			count = (int)cth_sf_u16b(&r);
			for (i = 0; i < count && !r.eof; i++)
			{
				int j;
				byte num;
				cth_sf_skip(&r, 11); /* type..own */
				num = cth_sf_byte(&r);
				cth_sf_skip(&r, 4); /* good_buy, bad_buy */
				for (j = 0; j < num && !r.eof; j++)
					cth_sf_skip_item(&r);
			}
			if (!r.eof)
			{
				s16b d = cth_sf_s16b(&r);
				if (d >= 0 && d <= 128) depth = d;
			}
		}
	}

	my_fclose(r.fp);

	ExtToUtf_SetArrayValueString(varName, "version",
		format("%d.%d.%d", hdr[0], hdr[1], hdr[2]));
	ExtToUtf_SetArrayValueString(varName, "name", name);
	SetArrayValueLong(varName, "lev", lev);
	SetArrayValueLong(varName, "depth", depth);
	SetArrayValueLong(varName, "max_depth", max_depth);
	ExtToUtf_SetArrayValueString(varName, "class",
		(ptemplate < MAX_TEMPLATE) ? (char *)template_info[ptemplate].title : "");
	ExtToUtf_SetArrayValueString(varName, "race",
		(prace < MAX_RACES) ? (char *)race_info[prace].title : "");
	SetArrayValueLong(varName, "turn", turn_val);
	SetArrayValueLong(varName, "is_dead", is_dead ? 1 : 0);
	ExtToUtf_SetArrayValueString(varName, "died_from", died_from_buf);

	return 0;
}
#elif defined(GUMBANDTK)
errr rd_tnb(void)
{
	return 0;
}

typedef struct gum_sf_reader {
	FILE *fp;
	byte xor_byte;
	int eof;
} gum_sf_reader;

static byte gum_sf_byte(gum_sf_reader *r)
{
	int ch;
	byte c, v;

	if (r->eof) return 0;
	ch = getc(r->fp);
	if (ch == EOF)
	{
		r->eof = 1;
		return 0;
	}
	c = (byte)(ch & 0xFF);
	v = c ^ r->xor_byte;
	r->xor_byte = c;
	return v;
}

static u16b gum_sf_u16b(gum_sf_reader *r)
{
	u16b v = gum_sf_byte(r);
	v |= ((u16b)gum_sf_byte(r)) << 8;
	return v;
}

static s16b gum_sf_s16b(gum_sf_reader *r)
{
	return (s16b)gum_sf_u16b(r);
}

static u32b gum_sf_u32b(gum_sf_reader *r)
{
	u32b v = gum_sf_byte(r);
	v |= ((u32b)gum_sf_byte(r)) << 8;
	v |= ((u32b)gum_sf_byte(r)) << 16;
	v |= ((u32b)gum_sf_byte(r)) << 24;
	return v;
}

static s32b gum_sf_s32b(gum_sf_reader *r)
{
	return (s32b)gum_sf_u32b(r);
}

static void gum_sf_skip(gum_sf_reader *r, int n)
{
	while (n-- > 0 && !r->eof)
		(void)gum_sf_byte(r);
}

static void gum_sf_string(gum_sf_reader *r, char *buf, int max)
{
	int i = 0;
	while (!r->eof)
	{
		byte b = gum_sf_byte(r);
		if (buf && i < max)
			buf[i] = (char)b;
		i++;
		if (!b) break;
	}
	if (buf && max > 0)
		buf[max - 1] = '\0';
}

errr angtk_savefile_info(char *filename, char *varName)
{
	gum_sf_reader r;
	byte hdr[4];
	char name[32] = "";
	char died_from_buf[80] = "";
	byte prace = 0, pclass = 0, psex = 0, is_dead = 0;
	int lev = 1, max_depth = 0;
	s32b turn_val = 0;
	int i, count;

	r.fp = my_fopen(filename, "rb");
	if (!r.fp) return 1;
	r.eof = 0;

	if (fread(hdr, 1, 4, r.fp) != 4)
	{
		my_fclose(r.fp);
		return 1;
	}

	r.xor_byte = hdr[3];

	/* sf_xtra(4) sf_when(4) sf_lives(2) sf_saves(2) reserved(8) */
	gum_sf_skip(&r, 20);

	/* wr_randomizer: tmp16u(2) Rand_place(2) Rand_state[RAND_DEG](4*RAND_DEG) */
	gum_sf_skip(&r, 4 + RAND_DEG * 4);

	/* wr_options: old(16) delay(1) hp_warn(1) cheat(2) autosave(4)
	 * option_flag/mask(64) window_flag/mask(64) = 152 bytes */
	gum_sf_skip(&r, 152);

	/* messages */
	count = (int)gum_sf_u16b(&r);
	if (count > 4096 || r.eof) { my_fclose(r.fp); return 1; }
	for (i = 0; i < count; i++)
		gum_sf_string(&r, NULL, 0);

	/* Monster lore: count * 48 bytes */
	count = (int)gum_sf_u16b(&r);
	if (count > MAX_R_IDX || r.eof) { my_fclose(r.fp); return 1; }
	gum_sf_skip(&r, count * 48);

	/* Object memory: count * 1 byte */
	count = (int)gum_sf_u16b(&r);
	if (count > MAX_K_IDX || r.eof) { my_fclose(r.fp); return 1; }
	gum_sf_skip(&r, count);

	/* Quests: count * 5 bytes */
	count = (int)gum_sf_u16b(&r);
	if (count > 256 || r.eof) { my_fclose(r.fp); return 1; }
	gum_sf_skip(&r, count * 5);

	/* Artifacts: count * 4 bytes */
	count = (int)gum_sf_u16b(&r);
	if (count > MAX_A_IDX || r.eof) { my_fclose(r.fp); return 1; }
	gum_sf_skip(&r, count * 4);

	/* wr_extra */
	gum_sf_string(&r, name, sizeof(name));
	gum_sf_string(&r, died_from_buf, sizeof(died_from_buf));
	for (i = 0; i < 4; i++)
		gum_sf_string(&r, NULL, 0);

	prace = gum_sf_byte(&r);
	pclass = gum_sf_byte(&r);
	psex = gum_sf_byte(&r);
	(void)psex;
	/* realm1(1) realm2(1) wm_choice(1) hitdie(1) expfact(2)
	 * age(2) ht(2) wt(2) stat_max(12) stat_cur(12) pad(12)
	 * au(4) max_exp(4) exp(4) exp_frac(2) = 62 bytes */
	gum_sf_skip(&r, 62);

	lev = (int)gum_sf_s16b(&r);
	/* mhp..cpsyche (8*2=16) max_plv(2) */
	gum_sf_skip(&r, 18);
	max_depth = (int)gum_sf_s16b(&r);

	/* number_pets(1) pad(6) sc(2) pad(4) blind..tim_xtra8(37*2=74)
	 * chaos_patron(2) muta1..4(16) confusing..thefts(8) pad(20)
	 * seed_flavor(4) seed_town(4) panic/winner/noscore(6) quick_start(1) = 148 bytes */
	gum_sf_skip(&r, 148);

	is_dead = gum_sf_byte(&r);
	gum_sf_skip(&r, 1); /* feeling */
	gum_sf_skip(&r, 4); /* old_turn */
	turn_val = gum_sf_s32b(&r);

	my_fclose(r.fp);

	if (r.eof) return 1;

	ExtToUtf_SetArrayValueString(varName, "version",
		format("%d.%d.%d", hdr[0], hdr[1], hdr[2]));
	ExtToUtf_SetArrayValueString(varName, "name", name);
	SetArrayValueLong(varName, "lev", lev);
	SetArrayValueLong(varName, "depth", max_depth);
	SetArrayValueLong(varName, "max_depth", max_depth);
	ExtToUtf_SetArrayValueString(varName, "class",
		(pclass < MAX_CLASS) ? (char *)class_info[pclass].title : "");
	ExtToUtf_SetArrayValueString(varName, "race",
		(prace < MAX_RACES) ? (char *)race_info[prace].title : "");
	SetArrayValueLong(varName, "turn", turn_val);
	SetArrayValueLong(varName, "is_dead", is_dead ? 1 : 0);
	ExtToUtf_SetArrayValueString(varName, "died_from", died_from_buf);

	return 0;
}
#else /* !CTHANGBANDTK && !GUMBANDTK */

static byte s_vers_major;			/* Savefile's "version_major" */
static byte s_vers_minor;			/* Savefile's "version_minor" */
static byte s_vers_patch;			/* Savefile's "version_patch" */
static byte s_vers_extra;			/* Savefile's "version_extra" */
static u32b s_version;             /* Savefile's "version" */
static u32b s_info_xtra;			/* Operating system info */
static u32b s_info_when;			/* Time when savefile created */
static u16b s_info_lives;			/* Number of past "lives" with this file */
static u16b s_info_saves;			/* Number of "saves" during this life */

typedef struct t_savefile_info {
	bool is_dead; /* Player is dead */
	char full_name[32];	/* Full name */
	char died_from[80]; /* Cause of death */
	byte psex;			/* Sex index */
	byte prace;			/* Race index */
	byte pclass;		/* Class index */
	s16b age;			/* Characters age */
	s16b ht;			/* Height */
	s16b wt;			/* Weight */
	s16b sc;			/* Social Class */
	s32b au;			/* Current Gold */
	s16b max_depth;		/* Max depth */
	s16b depth;			/* Cur depth */
	s16b max_lev;		/* Max level */
	s16b lev;			/* Cur level */
	s32b max_exp;		/* Max experience */
	s32b exp;			/* Cur experience */
	s16b mhp;			/* Max hit pts */
	s16b chp;			/* Cur hit pts */
	s16b msp;			/* Max mana pts */
	s16b csp;			/* Cur mana pts */
	u32b turn;
	byte major_tnb, minor_tnb, patch_tnb;
} t_savefile_info;

t_savefile_info savefile_info_body, *s_info = &savefile_info_body;

static FILE     *fff;
static byte     xor_byte;
static u32b     v_check = 0L;
static u32b     x_check = 0L;

#include <setjmp.h>
static jmp_buf jmpb;
static int eof_cnt;

static bool z_older_than(byte x, byte y, byte z)
{
	/* Much older, or much more recent */
    if (s_vers_major < x) return (TRUE);
    if (s_vers_major > x) return (FALSE);

	/* Distinctly older, or distinctly more recent */
    if (s_vers_minor < y) return (TRUE);
    if (s_vers_minor > y) return (FALSE);

	/* Barely older, or barely more recent */
    if (s_vers_patch < z) return (TRUE);
    if (s_vers_patch > z) return (FALSE);

	/* Identical versions */
	return (FALSE);
}

static byte *data_head;		/* Temporary buffer */
static byte *data_next;		/* Pointer into temporary buffer */
static u32b data_size;		/* Size of buffer */

static void fill_buffer(void)
{
	/* Actually read data from the file */
	data_size = fread(data_head, 1, SAVEFILE_BUFFER_MAX, fff);

	/* Reset */
	data_next = data_head;
}

static byte get_byte(void)
{
	/* Fill/reset the buffer when empty */
	if (data_next >= data_head + data_size) fill_buffer();

	/* Handle read past EOF */
	if (!data_size)
	{
		if (eof_cnt++ > 10)
		{
			dbwin("longjmp()\n");
			/* Jump out of infinite loops */
			longjmp(jmpb, 1);
		}
		return (0);
	}
	
	/* Get the next byte to our buffer */
	return *data_next++;
}

static byte sf_get(void)
{
    byte c, v;

    /* Get a character, decode the value */
    c = get_byte();
    v = c ^ xor_byte;
    xor_byte = c;

    /* Maintain the checksum info */
    v_check += v;
    x_check += xor_byte;

    /* Return the value */
    return (v);
}

static void rd_byte(byte *ip)
{
	*ip = sf_get();
}

static void rd_u16b(u16b *ip)
{
	(*ip) = sf_get();
	(*ip) |= ((u16b)(sf_get()) << 8);
}

static void rd_s16b(s16b *ip)
{
	rd_u16b((u16b*)ip);
}

static void rd_u32b(u32b *ip)
{
	(*ip) = sf_get();
	(*ip) |= ((u32b)(sf_get()) << 8);
	(*ip) |= ((u32b)(sf_get()) << 16);
	(*ip) |= ((u32b)(sf_get()) << 24);
}

static void rd_s32b(s32b *ip)
{
	rd_u32b((u32b*)ip);
}

static void rd_string(char *str, int max)
{
	int i;

	/* Read the string */
	for (i = 0; TRUE; i++)
	{
		byte tmp8u;

		/* Read a byte */
		rd_byte(&tmp8u);

		/* Collect string while legal */
		if (i < max) str[i] = tmp8u;

		/* End of string */
		if (!tmp8u) break;
	}

	/* Terminate */
	str[max-1] = '\0';
}

static void strip_bytes(int n)
{
	byte tmp8u;

	/* Strip the bytes */
	while (n--) rd_byte(&tmp8u);
}

static void rd_item(object_type *o_ptr)
{
	char buf[128];

#if defined(ZANGBAND_262)
	s32b tmp32s;

	/* k_idx(2) iy(2) ix(2) tval(1) sval(1) pval(2) discount(1) number(1) weight(2)
	 * timeout(2) to_h(2) to_d(2) to_a(2) ac(2) dd(1) ds(1) ident(1) marked(1)
	 * flags1..3(12) held_m_idx(2) feeling(1) = 43 bytes */
	strip_bytes(43);

	/* Inscription */
	rd_string(buf, 128);
#if defined(FRAZBANDTK)
	if (buf[0]) strip_bytes(2);
#endif

	/* xtra_name */
	rd_string(buf, 128);
#if defined(FRAZBANDTK)
	if (buf[0]) strip_bytes(2);

	/* spell_list */
	rd_string(buf, 128);
	if (buf[0]) strip_bytes(2);
#endif

	/* Python object length */
	rd_s32b(&tmp32s);
	if (tmp32s > 0) strip_bytes(tmp32s);

	/* cost(4) activate(1) kn_flags1..3(12) = 17 bytes */
	strip_bytes(17);
#else /* !ZANGBAND_262 */
	/* Kind */
	strip_bytes(2);

	/* Location */
	strip_bytes(2);

	/* Type/Subtype */
	strip_bytes(2);

	/* Special pval */
	strip_bytes(2);

	strip_bytes(4);

	strip_bytes(4);

	strip_bytes(12);

    /* Old flags */
    strip_bytes(12);

	/* Monster holding object */
	strip_bytes(2);

	/* Special powers */
	strip_bytes(2);

	/* Feeling */
	if (s_version >= 1)
		strip_bytes(1);

	/* Inscription */
	rd_string(buf, 128);

	rd_string(buf, 128);

	if (!z_older_than(2, 2, 4))
	{
		s32b tmp32s;

		rd_s32b(&tmp32s);
		strip_bytes(tmp32s);
	}
#endif /* ZANGBAND_262 */
}

static void rd_monster(monster_type *m_ptr)
{
	/* Read the monster race */
	strip_bytes(2);

	/* Read the other information */
	strip_bytes(13);

	/* Invulner */
	if (s_version >= 2)
		strip_bytes(1);

	/* Smart */
    if (!(z_major == 2 && z_minor == 0 && z_patch == 6))
        strip_bytes(4);
	strip_bytes(1);
}

static void rd_lore(int r_idx)
{
	/* Count sights/deaths/kills */
	strip_bytes(8);

	/* Count wakes and ignores */
	strip_bytes(2);

	/* Extra stuff */
	strip_bytes(2);

	/* Count drops */
	strip_bytes(2);

	/* Count spells */
	strip_bytes(2);

	/* Count blows of each type */
	strip_bytes(4);

	/* Memorize flags */
	strip_bytes(24);

	/* Read the "Racial" monster limit per level */
	strip_bytes(1);

	/* Later (?) */
	strip_bytes(3);
}

static errr rd_store(int town_number, int store_number)
{
	int j;
	byte num;

	/* Read the basic info */
	strip_bytes(7);
	rd_byte(&num);
	strip_bytes(4);

#if defined(ZANGBAND_262)
	/* x(2) y(2) type(1) last_visit(4) */
	strip_bytes(9);
#else
	if (!z_older_than(2, 1, 3))
	{
		/* Read last visit */
		strip_bytes(4);
	}
#endif

	/* Read the items */
	for (j = 0; j < num; j++)
	{
		object_type forge;

		/* Read the item */
		rd_item(&forge);
	}

	/* Success */
	return (0);
}

static void rd_randomizer(void)
{
	int i;

	/* Tmp */
	strip_bytes(2);
	
	/* Place */
	strip_bytes(2);
	
	/* State */
	for (i = 0; i < RAND_DEG; i++)
	{
		strip_bytes(4);
	}
}

static void rd_options(void)
{
	/*** Oops ***/

	/* Ignore old options */
	strip_bytes(16);


	/*** Special info */

	/* Read "delay_factor" */
	strip_bytes(1);

	/* Read "hitpoint_warn" */
	strip_bytes(1);


	/*** Cheating options ***/

	strip_bytes(2);

	strip_bytes(4);


	/*** Normal Options ***/

	/* Read the option flags */
	strip_bytes(32);

	/* Read the option masks */
	strip_bytes(32);


	/*** Window Options ***/

	/* Read the window flags */
	strip_bytes(32);

	/* Read the window masks */
	strip_bytes(32);
}

static void rd_ghost(void)
{
	char buf[64];

	/* Strip name */
	rd_string(buf, 64);

	/* Strip old data */
	strip_bytes(60);
}

static void rd_extra(void)
{
	char buf[80];

	int i;

	byte tmp8u;

	rd_string(s_info->full_name, 32);

	rd_string(s_info->died_from, 80);

	for (i = 0; i < 4; i++)
	{
		rd_string(buf, 60);
	}

	/* Class/Race/Gender/Spells */
	rd_byte(&s_info->prace);
	rd_byte(&s_info->pclass);
	rd_byte(&s_info->psex);
#if defined(FRAZBANDTK)
	if (s_vers_major >= 3)
	{
		strip_bytes(NUM_MAG_ACTIONS * NUM_MAG_TARGETS);
	}
#endif /* FRAZBANDTK */
    strip_bytes(3);

	/* Special Race/Class info */
	strip_bytes(3);

	/* Age/Height/Weight */
	rd_s16b(&s_info->age);
	rd_s16b(&s_info->ht);
	rd_s16b(&s_info->wt);

	/* Read the stat info */
	strip_bytes(12);
	strip_bytes(12);

	strip_bytes(24);        /* oops */

	rd_s32b(&s_info->au);

	rd_s32b(&s_info->max_exp);
	rd_s32b(&s_info->exp);
	strip_bytes(2);

	rd_s16b(&s_info->lev);

	/* Current version */
	if (!z_older_than(2, 1, 3))
	{
		s16b tmp16s;
		
		strip_bytes(14);
		
		rd_s16b(&tmp16s);
		if (tmp16s > MAX_BACT)
		{
			dbwin("Too many (%d) building rewards!\n", tmp16s);
		}
		strip_bytes(tmp16s * 2);
	}

	/* 2.1.2 beta version */
	else if (z_major == 2 && z_minor == 1 && z_patch == 2)
	{
		strip_bytes(10 + 200 + 20 + 20 + 10 + 10);
	}

	/* 2.1.0 or older */
	else
	{
	}
	
	rd_s16b(&s_info->mhp);
	rd_s16b(&s_info->chp);
	strip_bytes(2);

	rd_s16b(&s_info->msp);
	rd_s16b(&s_info->csp);
	strip_bytes(2);

	rd_s16b(&s_info->max_lev);
	rd_s16b(&s_info->max_depth);

	/* More info */
	strip_bytes(8);
	rd_s16b(&s_info->sc);
	strip_bytes(2);

	/* Read the flags */
	strip_bytes(2); /* Old "rest" */
	strip_bytes(8);
	strip_bytes(4); /* Old "food_digested" / "protection" */
	strip_bytes(46);

	strip_bytes(24); /* tim_esp -> chaos_patron */
	strip_bytes(12); /* muta1, muta2, muta3 */

	if (s_version >= 5)
		strip_bytes(MAX_PLAYER_VIRTUES * 2 * 2);

	strip_bytes(8); /* confusing, etc */

	/* Future use */
	strip_bytes(48);

	/* Skip the flags */
	strip_bytes(12);


	/* Hack -- the "special seeds" (seed_town removed in sf_version >= 24) */
	strip_bytes((s_version < 24) ? 8 : 4);


	/* Special stuff */
	strip_bytes(6);


	/* Read "death" */
	rd_byte(&tmp8u);
	s_info->is_dead = tmp8u;

	/* Read "feeling" */
	strip_bytes(1);

	/* Turn of last "feeling" */
	strip_bytes(4);

#if defined(FRAZBANDTK)
	/* Level flags */
	strip_bytes(4);
#endif

	/* Current turn */
	rd_u32b(&s_info->turn);

#if defined(ZANGBAND_262)
	/* detected(1) detecty(2) detectx(2) */
	strip_bytes(5);
#endif
}

static errr rd_inventory(void)
{
	object_type forge;

	/* Read until done */
	while (1)
	{
		u16b n;

		/* Get the next item index */
		rd_u16b(&n);

		/* Nope, we reached the end */
		if (n == 0xFFFF) break;

		/* Read the item */
		rd_item(&forge);
	}

	/* Success */
	return (0);
}

static void rd_messages(void)
{
	int i;
	char buf[128];

	s16b num;

	/* Total */
	rd_s16b(&num);

	/* Read the messages */
	for (i = 0; i < num; i++)
	{
		/* Read the message */
		rd_string(buf, 128);

		/* Message color added in Zangband 2.5+/2.6.2 (sf_version > 10) */
		if (s_version > 10) strip_bytes(1);
	}
}

static errr rd_dungeon(void)
{
	int i, y, x;

	int ymax, xmax;

	byte count;
	byte tmp8u;

	u16b limit;
	u16b tmp16s;

	/*** Basic info ***/

	/* Header info */
	rd_s16b(&s_info->depth);
	return (0);

	/* Read the base level */
	if (!z_older_than(2, 2, 2))
	{
		strip_bytes(2);
	}
	
	strip_bytes(6);
	rd_s16b(&ymax);
	rd_s16b(&xmax);
	strip_bytes(4);

	/*** Run length decoding ***/

	/* Load the dungeon data */
	for (x = y = 0; y < ymax; )
	{
		/* Grab RLE info */
		rd_byte(&count);
		rd_byte(&tmp8u);

		/* Apply the RLE info */
		for (i = count; i > 0; i--)
		{
			/* Advance/Wrap */
			if (++x >= xmax)
			{
				/* Wrap */
				x = 0;

				/* Advance/Wrap */
				if (++y >= ymax) break;
			}
		}
	}


	/*** Run length decoding ***/

	/* Load the dungeon data */
	for (x = y = 0; y < ymax; )
	{
		/* Grab RLE info */
		rd_byte(&count);
		rd_byte(&tmp8u);

		/* Apply the RLE info */
		for (i = count; i > 0; i--)
		{
			/* Advance/Wrap */
			if (++x >= xmax)
			{
				/* Wrap */
				x = 0;

				/* Advance/Wrap */
				if (++y >= ymax) break;
			}
		}
	}

	if (!z_older_than(2,1,3))
	{
		/*** Run length decoding ***/

		/* Load the dungeon data */
		for (x = y = 0; y < ymax; )
		{
			/* Grab RLE info */
			rd_byte(&count);
			rd_byte(&tmp8u);

			/* Apply the RLE info */
			for (i = count; i > 0; i--)
			{
				/* Advance/Wrap */
				if (++x >= xmax)
				{
					/* Wrap */
					x = 0;

					/* Advance/Wrap */
					if (++y >= ymax) break;
				}
			}
		}

		/*** Run length decoding ***/

		/* Load the dungeon data */
		for (x = y = 0; y < ymax; )
		{
			/* Grab RLE info */
			rd_byte(&count);
			rd_s16b(&tmp16s);

			/* Apply the RLE info */
			for (i = count; i > 0; i--)
			{
				/* Advance/Wrap */
				if (++x >= xmax)
				{
					/* Wrap */
					x = 0;

					/* Advance/Wrap */
					if (++y >= ymax) break;
				}
			}
		}
	}

	/*** Objects ***/

	/* Read the item count */
	rd_u16b(&limit);

	/* Verify maximum */
	if (limit >= max_o_idx)
	{
		dbwin("Too many (%d) object entries!\n", limit);
		return (151);
	}

	/* Read the dungeon items */
	for (i = 1; i < limit; i++)
	{
		object_type object_type_body;
		rd_item(&object_type_body);
	}

	/*** Monsters ***/

	/* Read the monster count */
	rd_u16b(&limit);

	/* Hack -- verify */
	if (limit >= max_m_idx)
	{
		dbwin("Too many (%d) monster entries!\n", limit);
		return (161);
	}

	/* Read the monsters */
	for (i = 1; i < limit; i++)
	{
		monster_type monster_type_body;
		rd_monster(&monster_type_body);
	}

	/*** Success ***/

	/* Success */
	return (0);
}

errr rd_tnb(void)
{
	byte	fake[4];

	xor_byte = 0; rd_byte(&fake[0]);
	xor_byte = 0; rd_byte(&fake[1]);
	xor_byte = 0; rd_byte(&fake[2]);
	xor_byte = 0; rd_byte(&fake[3]);
	
	/* My extra stuff isn't present */
	if (fake[0] != 'T' ||
		fake[1] != 'N' ||
		fake[2] != 'B' ||
		fake[3] != ' ') return (0);
	
	/* Get the version info */
	xor_byte = 0; rd_byte(&s_info->major_tnb);
	xor_byte = 0; rd_byte(&s_info->minor_tnb);
	xor_byte = 0; rd_byte(&s_info->patch_tnb);

	return (0);
}

static errr rd_savefile_new_aux(void)
{
	int i, j, town_count;

	byte tmp8u;
	u16b tmp16u;
	u32b tmp32u;
	
	u32b n_x_check, n_v_check;
	u32b o_x_check, o_v_check;

	/* Version */
	xor_byte = 0; rd_byte(&s_vers_major);
	xor_byte = 0; rd_byte(&s_vers_minor);
	xor_byte = 0; rd_byte(&s_vers_patch);
	xor_byte = 0; rd_byte(&s_vers_extra);

	/* Don't read older than 2.1.0 */
	if (z_older_than(2, 1, 0))
	{
		return (0);
	}

	/* Hack -- decrypt */
	xor_byte = s_vers_extra;

	/* Clear the checksums */
	v_check = 0L;
	x_check = 0L;

#if SAVEFILE_VERSION
	/* Read the version number of the savefile */
	if (!z_older_than(2, 2, 8) &&
		!(s_vers_major == 2 && s_vers_minor == 3 && s_vers_patch == 0))
	{
		rd_u32b(&s_version);
	}
	else
	{
		s_version = 0;
	}
#endif /* SAVEFILE_VERSION */

	/* Operating system info */
	rd_u32b(&s_info_xtra);

	/* Time of savefile creation */
	rd_u32b(&s_info_when);

	/* Number of resurrections */
	rd_u16b(&s_info_lives);

	/* Number of times played */
	rd_u16b(&s_info_saves);

	/* Later use (always zero) */
	rd_u32b(&tmp32u);

	/* Later use (always zero) */
	rd_u32b(&tmp32u);

	/* Read RNG state */
	rd_randomizer();

#if defined(FRAZBANDTK)
	/* Frazband: mutate_seed, unmutate_seed, difficulty_level, old_magic_user */
	if (s_vers_major >= 3)
	{
		strip_bytes(10);
	}
#endif /* FRAZBANDTK */

	/* Then the options */
	rd_options();

	/* Then the "messages" */
	rd_messages();

	/* Monster Memory */
	rd_u16b(&tmp16u);

	/* Incompatible save files */
	if (tmp16u > max_r_idx)
	{
		dbwin("Too many (%u) monster races!\n", tmp16u);
		return (21);
	}

	/* Read the available records */
	for (i = 0; i < tmp16u; i++)
	{
		/* Read the lore */
		rd_lore(i);
	}

	/* Object Memory */
	rd_u16b(&tmp16u);

	/* Incompatible save files */
	if (tmp16u > max_k_idx)
	{
		dbwin("Too many (%u) object kinds!\n", tmp16u);
		return (22);
	}

	/* Read the object memory */
	for (i = 0; i < tmp16u; i++)
	{
		byte tmp8u;
		rd_byte(&tmp8u);
	}

	/* 2.1.3 or newer version*/
	if (!z_older_than(2, 1, 3))
	{
		u16b max_towns_load;
		u16b max_quests_load;
		s32b wild_x_size, wild_y_size;
	
		/* Number of towns */
		rd_u16b(&max_towns_load);

		/* 2.2.2 or older version */
		if (z_older_than(2, 2, 3))
		{
			/* Ignore higher numbers of towns */
			if (max_towns_load > max_towns)
				max_towns_load = max_towns;
		}

		/* Incompatible save files */
		if (max_towns_load > max_towns)
		{
			dbwin("Too many (%u) towns!\n", max_towns_load);
			return (23);
		}

		/* Number of quests */
		rd_u16b(&max_quests_load);

		/* 2.2.3 or newer version */
		if (!z_older_than(2, 2, 3))
		{
			/* Incompatible save files */
			if (max_quests_load > max_quests)
			{
				dbwin("Too many (%u) quests!\n", max_quests_load);
				return (23);
			}
		}

		for (i = 0; i < max_quests_load; i++)
		{
			if (i < max_quests)
			{
				s16b status;
				
				rd_s16b(&status);
	
				if (!z_older_than(2, 2, 0))
				{
					strip_bytes(2);
				}
				
				/* Load quest status if quest is running */
				if (status == QUEST_STATUS_TAKEN)
				{
					strip_bytes(6);
					if (z_older_than(2, 2, 0))
					{
						strip_bytes(2);
					}
					strip_bytes(2);
	
					/* Load quest item index */
					if (!z_older_than(2, 2, 1))
					{
						strip_bytes(2);
					}

					/* Load quest flags */
					if (!z_older_than(2, 2, 3))
					{
						strip_bytes(1);
					}
	
					if (z_older_than(2, 2, 0))
					{
						strip_bytes(40);
					}
				}
			}

			/* Ignore empty quests from old versions */
			else
			{
				/* Ignore empty quests */
				strip_bytes(2);

				/* Ignore quest level */
				if (!z_older_than(2, 2, 0))
				{
					strip_bytes(2);
				}
			}
		}

		/* Only in 2.2.1 and 2.2.2 */
		if (!z_older_than(2, 2, 1) && z_older_than(2, 2, 3))
		{
			strip_bytes(2);
		}

		/* Position in the wilderness */
		strip_bytes(8);

		/* Size of the wilderness */
		rd_s32b(&wild_x_size);
		rd_s32b(&wild_y_size);

		/* Incompatible save files */
#if defined(ZANGBAND_262)
		if ((wild_x_size > max_wild_size) || (wild_y_size > max_wild_size))
#else
		if ((wild_x_size > max_wild_x) || (wild_y_size > max_wild_y))
#endif
		{
			dbwin("Wilderness is too big (%u/%u)!\n", wild_x_size, wild_y_size);
			return (23);
		}

		/* Load the wilderness seeds (pre-2.6.2 only) */
		if (s_version < 9)
		{
			for (i = 0; i < wild_x_size; i++)
			{
				for (j = 0; j < wild_y_size; j++)
				{
					rd_u32b(&tmp32u);
				}
			}
		}
	}
	
	/* rr9: Load old savegame without the quest infos */
	else if (z_older_than(2, 1, 1))
	{
		rd_u16b(&tmp16u);
		strip_bytes(tmp16u * 4);
	}
	
	/* rr9: Load 2.1.1 savegame quest infos */
	else if (z_older_than(2, 1, 2))
	{
		rd_u16b(&tmp16u);
		strip_bytes(tmp16u * 5);
	}
	
	/* 2.1.2 beta version */
	else if (z_older_than(2, 1, 3))
	{
		/* Load the number of quests */
		rd_u16b(&tmp16u);

		/* Incompatible save files */
		if (tmp16u > 20)
		{
			dbwin("Too many (%u) quests!\n", tmp16u);
			return (23);
		}

		/* Load the quest information */
		strip_bytes(tmp16u * 14);
	}
					
	/* Load the Artifacts */
	rd_u16b(&tmp16u);

	/* Incompatible save files */
	if (tmp16u > max_a_idx)
	{
		dbwin("Too many (%u) artifacts!\n", tmp16u);
		return (24);
	}

	/* Read the artifact flags */
	for (i = 0; i < tmp16u; i++)
	{
		rd_byte(&tmp8u);
		rd_byte(&tmp8u);
		rd_byte(&tmp8u);
		rd_byte(&tmp8u);
	}

	/* Read the extra stuff */
	rd_extra();

	/* Dead players have no dungeon section; metadata is complete */
	if (s_info->is_dead)
	{
		return (0);
	}

	/* Read the player_hp array */
	rd_u16b(&tmp16u);

	/* Incompatible save files */
	if (tmp16u > PY_MAX_LEVEL)
	{
		dbwin("Too many (%u) hitpoint entries!\n", tmp16u);
		return (0);
	}

	/* Read the player_hp array */
	for (i = 0; i < tmp16u; i++)
	{
		strip_bytes(2);
	}

#if defined(FRAZBANDTK)
	/* New magic spell data (1224 bytes) */
	strip_bytes(1224);
#endif

	/* Read spell info */
	strip_bytes(24);

	strip_bytes(64);

#if defined(FRAZBANDTK)
	{
		s16b sl_num;
		char sl_buf[128];

		rd_s16b(&sl_num);
		for (i = 1; i < sl_num; i++)
		{
			rd_string(sl_buf, 128);
			rd_string(sl_buf, 128);
			strip_bytes(2);
		}
		/* big_luck(2) small_luck(2) */
		strip_bytes(4);
	}
#endif

	/* Read the inventory (gracefully keep rd_extra metadata if variant format diverges) */
	if (rd_inventory())
	{
		dbwin("Unable to read inventory\n");
		return (0);
	}

#if defined(ZANGBAND_262)
	/* Read towns and their stores */
	rd_u16b(&tmp16u);
	town_count = tmp16u;
	for (i = 1; i < town_count; i++)
	{
		byte numstores;
		char tbuf[128];

		/* seed(4) */
		strip_bytes(4);
		rd_byte(&numstores);
		/* type(2) pop(1) gates_x[4](4) gates_y[4](4) x(1) y(1) = 13 bytes */
		strip_bytes(13);
		rd_string(tbuf, 128);

		for (j = 0; j < numstores; j++)
		{
			if (rd_store(i, j)) return (0);
		}
	}

	/* Pet command settings: pet_follow_distance(2) open_doors(1) pickup_items(1) */
	strip_bytes(4);

	/* Read dungeon header for current depth (s_info->depth) */
	(void) rd_dungeon();
	return (0);
#else /* !ZANGBAND_262 */
	/* Read number of towns */
	if (!z_older_than(2,1,3))
	{
		rd_u16b(&tmp16u);
		town_count = tmp16u;
	}
	else
	{
		/* Only one town */
		town_count = 2;
	}

	/* Read the stores */
	rd_u16b(&tmp16u);
	for (i = 1; i < town_count; i++)
	{
		/* HACK - ignore the empty towns */
		if (z_older_than(2, 2, 3) && (i >= 6))
		{
			for (j = 0; j < tmp16u; j++)
			{
				/* Read the info into the empty town 5 (R'Lyeh) */
				if (rd_store(5, i)) {
					dbwin("Error reading store data\n");
					return (0);
				}
			}
		}
		else
		{
			for (j = 0; j < tmp16u; j++)
			{
				if (rd_store(i, j)) {
					dbwin("Error reading store data\n");
					return (0);
				}
			}
		}
	}

	/* Read the pet command settings */
	if (s_version > 2)
	{
		strip_bytes(4);
	}
	else if (!z_older_than(2, 2, 3))
	{
		strip_bytes(3);
	}

	/* Read dungeon header for current depth (s_info->depth) */
	(void) rd_dungeon();
	return (0);
#endif /* ZANGBAND_262 */

	/* Save the checksum */
	n_v_check = v_check;

	/* Read the old checksum */
	rd_u32b(&o_v_check);

	/* Verify */
	if (o_v_check != n_v_check)
	{
		dbwin("Invalid checksum\n");
		return (11);
	}

	/* Save the encoded checksum */
	n_x_check = x_check;

	/* Read the checksum */
	rd_u32b(&o_x_check);

	/* Verify */
	if (o_x_check != n_x_check)
	{
		dbwin("Invalid encoded checksum\n");
		return (11);
	}

    /* Read savefile extension */
    if (rd_tnb()) {
        dbwin("Error reading savefile extension\n");
        return (35);
    }

	/* Success */
	return (0);
}

errr angtk_savefile_info(char *filename, char *varName)
{
	errr err;

	/* The savefile is a binary file */
	fff = my_fopen(filename, "rb");

	/* Paranoia */
	if (!fff) return (-1);

	/* Temporary file buffer */
	C_MAKE(data_head, SAVEFILE_BUFFER_MAX, byte);
	
	/* Reset */
	data_next = data_head;
	data_size = 0;
	eof_cnt = 0;

	(void) WIPE(s_info, t_savefile_info);

	/* Jump out of infinite loops */
	if (setjmp(jmpb) == 0)
	{
		/* Call the sub-function */
		err = rd_savefile_new_aux();
	}
	else
	{
		err = -1;
	}

	/* Kill the buffer */
	C_KILL(data_head, SAVEFILE_BUFFER_MAX, byte);

	/* Check for errors */
	if (ferror(fff)) err = -1;

	/* Close the file */
	my_fclose(fff);

	/* Argle Bargle, Level 23 Half-Elf Ranger, Depth 33/33, Turn 1234567 */
	if (!err) {
		ExtToUtf_SetArrayValueString(varName, "version", format("%d.%d.%d",
			s_vers_major, s_vers_minor, s_vers_patch));
		if (!z_older_than(2, 1, 0)) {
			ExtToUtf_SetArrayValueString(varName, "name", s_info->full_name);
			SetArrayValueLong(varName, "lev", s_info->lev);
			SetArrayValueLong(varName, "depth", s_info->depth);
			SetArrayValueLong(varName, "max_depth", s_info->max_depth);
			ExtToUtf_SetArrayValueString(varName, "class", (char *) class_info[s_info->pclass].title);
			ExtToUtf_SetArrayValueString(varName, "race", (char *) race_info[s_info->prace].title);
			SetArrayValueLong(varName, "turn", s_info->turn);
			SetArrayValueLong(varName, "is_dead", s_info->is_dead);
			ExtToUtf_SetArrayValueString(varName, "died_from", s_info->died_from);
		}
	}

	/* Result */
	return (err);
}

#endif /* !CTHANGBANDTK */

#endif /* ZANGBANDTK */
