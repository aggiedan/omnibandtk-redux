/* File: savefile-steam.c */
/* Purpose: Read Steamband 0.4.1 savefile summary for Load Game browser */

#include <tcl.h>
#include <setjmp.h>
#include "angband.h"
#include "tnb.h"
#include "interp.h"
#include "util-dll.h"

#define STEAM_SF_BUF_MAX 4096

typedef struct t_steam_savefile_info {
	char full_name[32];
	char died_from[80];
	byte prace;
	byte pclass;
	byte psex;
	s16b lev;
	s16b max_depth;
	s16b depth;
	byte is_dead;
	s32b turn;
} t_steam_savefile_info;

static byte s_vers_major;
static byte s_vers_minor;
static byte s_vers_patch;
static byte s_vers_extra;

static FILE *fff;
static byte xor_byte;
static u32b v_check;
static u32b x_check;
static byte s_buf[STEAM_SF_BUF_MAX];
static byte *data_head = s_buf;
static byte *data_next;
static u32b data_size;
static jmp_buf jmpb;
static u32b eof_cnt;

static t_steam_savefile_info steam_sf_body;
static t_steam_savefile_info *steam_sf = &steam_sf_body;

static void fill_buffer(void)
{
	if (data_size == 0)
	{
		data_size = (u32b) fread(data_head, 1, STEAM_SF_BUF_MAX, fff);
		data_next = data_head;
		if (data_size == 0)
		{
			if (++eof_cnt > 16) longjmp(jmpb, 1);
		}
	}
}

static byte get_byte(void)
{
	byte c;
	if (data_size == 0) fill_buffer();
	if (data_size == 0) return 0;
	c = *data_next++;
	data_size--;
	return c;
}

static byte sf_get(void)
{
	byte c, v;
	c = get_byte();
	v = c ^ xor_byte;
	xor_byte = c;
	v_check += v;
	x_check = ((x_check << 1) | (x_check >> 31)) + v;
	return v;
}

static void rd_byte(byte *ip) { *ip = sf_get(); }

static void rd_u16b(u16b *ip)
{
	(*ip) = sf_get();
	(*ip) |= ((u16b)(sf_get()) << 8);
}

static void rd_s16b(s16b *ip) { rd_u16b((u16b *)ip); }

static void rd_u32b(u32b *ip)
{
	(*ip) = sf_get();
	(*ip) |= ((u32b)(sf_get()) << 8);
	(*ip) |= ((u32b)(sf_get()) << 16);
	(*ip) |= ((u32b)(sf_get()) << 24);
}

static void rd_s32b(s32b *ip) { rd_u32b((u32b *)ip); }

static void rd_string(char *str, size_t max)
{
	size_t i;
	for (i = 0; TRUE; i++)
	{
		byte tmp8u;
		rd_byte(&tmp8u);
		if (i < max) str[i] = (char) tmp8u;
		if (!tmp8u) break;
	}
	if (max > 0) str[max - 1] = '\0';
}

static void strip_bytes(int n)
{
	byte tmp8u;
	while (n--) rd_byte(&tmp8u);
}

static errr rd_savefile_steam_aux(void)
{
	int i;
	byte tmp8u;
	u16b tmp16u;
	s16b tmp16s;
	char buf[256];

	s_vers_major = get_byte();
	s_vers_minor = get_byte();
	s_vers_patch = get_byte();
	s_vers_extra = get_byte();

	xor_byte = s_vers_extra;
	v_check = 0L;
	x_check = 0L;

	/* sf_xtra(4), sf_when(4), sf_lives(2), sf_saves(2), 2*u32b(8) */
	strip_bytes(20);

	/* rd_randomizer: tmp16u(2) + Rand_place(2) + RAND_DEG*4 */
	strip_bytes(4 + RAND_DEG * 4);

	/* rd_options: old(16) + delay(1) + hp_warn(1) + cheat(2) + autosave_freq(2)
	 * + flag[8](32) + mask[8](32) + window_flag[8](32) + window_mask[8](32) */
	strip_bytes(16 + 1 + 1 + 2 + 2 + 32 + 32 + ANGBAND_TERM_MAX * 8);

	/* rd_messages */
	rd_s16b(&tmp16s);
	if (tmp16s < 0 || tmp16s > 8192) return -1;
	for (i = 0; i < tmp16s; i++)
	{
		rd_string(buf, sizeof(buf));
		strip_bytes(2);
	}

	/* Monster lore: 4*s16b(8) + 11*byte(11) + 8*u32b(32) + 4*byte(4) = 55 bytes per race */
	rd_u16b(&tmp16u);
	if (tmp16u > z_info->r_max) return -1;
	for (i = 0; i < tmp16u; i++)
	{
		strip_bytes(55);
	}

	/* Object memory */
	rd_u16b(&tmp16u);
	if (tmp16u > z_info->k_max) return -1;
	strip_bytes(tmp16u);

	/* Quests */
	rd_u16b(&tmp16u);
	if (tmp16u > MAX_Q_IDX) return -1;
	for (i = 0; i < tmp16u; i++)
	{
		rd_byte(&tmp8u);
		if (tmp8u == QUEST_FIXED || tmp8u == QUEST_FIXED_U)
		{
			strip_bytes(1 + 2);
		}
		else if (tmp8u == QUEST_GUILD || tmp8u == QUEST_UNIQUE)
		{
			strip_bytes(1 + 1 + 1 + 2 + 2 + 2 + 1);
		}
		else if (tmp8u == QUEST_VAULT)
		{
			strip_bytes(1 + 1 + 1);
		}
	}

	/* Artifacts: 4 bytes each */
	rd_u16b(&tmp16u);
	if (tmp16u > z_info->a_max) return -1;
	strip_bytes(tmp16u * 4);

	/* rd_extra */
	rd_string(steam_sf->full_name, sizeof(steam_sf->full_name));
	rd_string(steam_sf->died_from, sizeof(steam_sf->died_from));
	for (i = 0; i < 4; i++) rd_string(buf, sizeof(buf));

	rd_byte(&steam_sf->prace);
	if (steam_sf->prace >= z_info->p_max) return -1;
	rd_byte(&steam_sf->pclass);
	if (steam_sf->pclass >= z_info->c_max) return -1;
	rd_byte(&steam_sf->psex);
	strip_bytes(1);

	/* hitdie(1) + expfact(1) + age/ht/wt/fame(8) */
	strip_bytes(1 + 1 + 8);
	/* stats: 3 * A_MAX * 2 */
	strip_bytes(3 * A_MAX * 2);
	/* skills: 4 * N_SKILLS * 2 */
	strip_bytes(4 * N_SKILLS * 2);
	/* res: 3 * RS_MAX * 2 */
	strip_bytes(3 * RS_MAX * 2);
	/* oops(24) + steamware(5 * (4+1) = 25) */
	strip_bytes(24 + 25);
	/* au(4) + au_birth(4) + max_exp(4) + exp(4) + exp_frac(2) + free_skpts(2) + free_sgain(2) */
	strip_bytes(22);

	rd_s16b(&steam_sf->lev);
	if (steam_sf->lev < 1 || steam_sf->lev > PY_MAX_LEVEL) return -1;

	/* mhp/chp/chp_frac(6) + mwp/cwp/cwp_frac(6) + msp/csp/csp_frac(6) + max_lev(2) */
	strip_bytes(20);

	rd_s16b(&steam_sf->max_depth);
	steam_sf->depth = steam_sf->max_depth;

	/* 8 + sc(2) + 2 + old_rest(2) + 39*s16b(78) + 4(old food/prot) + 11*byte(11)
	 * + 6*u32b mutations(24) + 40 + 12 + 2*u32b seeds(8) + 3*u16b special(6) */
	strip_bytes(8 + 2 + 2 + 2 + 4 + 39 * 2 + 11 + 24 + 40 + 12 + 8 + 6);

	rd_byte(&steam_sf->is_dead);
	strip_bytes(1 + 4); /* feeling + old_turn */
	rd_s32b(&steam_sf->turn);

	return 0;
}

errr angtk_savefile_info(char *filename, char *varName)
{
	errr err;

	fff = my_fopen(filename, "rb");
	if (!fff) return -1;

	data_head = s_buf;
	data_next = data_head;
	data_size = 0;
	eof_cnt = 0;

	(void) WIPE(steam_sf, t_steam_savefile_info);

	if (setjmp(jmpb) == 0)
	{
		err = rd_savefile_steam_aux();
	}
	else
	{
		err = -1;
	}

	if (ferror(fff)) err = -1;
	my_fclose(fff);

	if (!err)
	{
		ExtToUtf_SetArrayValueString(varName, "version", format("%d.%d.%d",
			s_vers_major, s_vers_minor, s_vers_patch));
		ExtToUtf_SetArrayValueString(varName, "name", steam_sf->full_name);
		SetArrayValueLong(varName, "lev", steam_sf->lev);
		SetArrayValueLong(varName, "depth", steam_sf->depth);
		SetArrayValueLong(varName, "max_depth", steam_sf->max_depth);
		ExtToUtf_SetArrayValueString(varName, "class",
			(char *) CLASS_NAME(steam_sf->pclass));
		ExtToUtf_SetArrayValueString(varName, "race",
			(char *) p_name + p_info[steam_sf->prace].name);
		SetArrayValueLong(varName, "turn", steam_sf->turn);
		SetArrayValueLong(varName, "is_dead", steam_sf->is_dead);
		ExtToUtf_SetArrayValueString(varName, "died_from", steam_sf->died_from);
	}

	return err;
}
