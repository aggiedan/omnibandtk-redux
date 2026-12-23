/* File: savefile-ey.c */
/* Purpose: Read EyAngband 0.5.2 savefile summary for Load Game browser */

#include <tcl.h>
#include <setjmp.h>
#include "angband.h"
#include "tnb.h"
#include "interp.h"
#include "util-dll.h"

#define EY_SF_BUF_MAX 4096

typedef struct t_ey_savefile_info {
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
} t_ey_savefile_info;

static byte s_vers_major;
static byte s_vers_minor;
static byte s_vers_patch;
static byte s_vers_extra;

static FILE *fff;
static byte xor_byte;
static u32b v_check;
static u32b x_check;
static byte s_buf[EY_SF_BUF_MAX];
static byte *data_head = s_buf;
static byte *data_next;
static u32b data_size;
static jmp_buf jmpb;
static u32b eof_cnt;

static t_ey_savefile_info ey_sf_body;
static t_ey_savefile_info *ey_sf = &ey_sf_body;

static void fill_buffer(void)
{
	if (data_size == 0)
	{
		data_size = (u32b) fread(data_head, 1, EY_SF_BUF_MAX, fff);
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

static bool older_than(byte x, byte y, byte z)
{
	if (s_vers_major < x) return TRUE;
	if (s_vers_major > x) return FALSE;
	if (s_vers_minor < y) return TRUE;
	if (s_vers_minor > y) return FALSE;
	if (s_vers_patch < z) return TRUE;
	return FALSE;
}

static void rd_lore_skip(bool unique)
{
	u16b save_flags;
	rd_u16b(&save_flags);
	if (save_flags & 0x0001) strip_bytes(2);
	if (save_flags & 0x0002) strip_bytes(2);
	if (save_flags & 0x0004) strip_bytes(2);
	if (save_flags & 0x0008) strip_bytes(2);
	if (save_flags & 0x0010) strip_bytes(1);
	strip_bytes(3); /* r_ignore, r_drop_gold, r_drop_item */
	if (save_flags & 0x0020) strip_bytes(1);
	if (save_flags & 0x0040) strip_bytes(1);
	if (save_flags & 0x0080) strip_bytes(1);
	if (save_flags & 0x0100) strip_bytes(1);
	if (save_flags & 0x0200) strip_bytes(1);
	if (save_flags & 0x0400) strip_bytes(4);
	if (save_flags & 0x0800) strip_bytes(4);
	if (save_flags & 0x1000) strip_bytes(4);
	if (save_flags & 0x2000) strip_bytes(4);
	if (save_flags & 0x4000) strip_bytes(4);
	if (save_flags & 0x8000) strip_bytes(4);
	if (!unique) strip_bytes(1); /* cur_unique */
}

static errr rd_savefile_ey_aux(void)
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

	if (older_than(0, 5, 1)) return -1;

	xor_byte = s_vers_extra;
	v_check = 0L;
	x_check = 0L;

	/* sf_xtra, sf_when, sf_lives, sf_saves */
	strip_bytes(4 + 4 + 2 + 2);

	/* rd_randomizer: u16b Rand_place + RAND_DEG * u32b */
	strip_bytes(2 + RAND_DEG * 4);

	/* rd_options: 2 bytes + (4+4+2)*2 + MAX_SQ_TYPES + 2 + 8*2 */
	strip_bytes(2 + 20 + MAX_SQ_TYPES + 2 + 16);

	/* rd_messages */
	rd_s16b(&tmp16s);
	if (tmp16s < 0 || tmp16s > 8192) return -1;
	for (i = 0; i < tmp16s; i++)
	{
		rd_string(buf, sizeof(buf));
		strip_bytes(2);
	}

	/* Unique monster lore */
	rd_u16b(&tmp16u);
	if (tmp16u > z_info->u_max) return -1;
	for (i = 0; i < tmp16u; i++)
	{
		strip_bytes(1 + 2); /* dead + depth */
		rd_lore_skip(TRUE);
	}

	/* Race monster lore */
	rd_u16b(&tmp16u);
	if (tmp16u > z_info->r_max) return -1;
	for (i = 0; i < tmp16u; i++)
	{
		rd_lore_skip(FALSE);
	}

	/* Object memory */
	rd_u16b(&tmp16u);
	if (tmp16u > z_info->k_max) return -1;
	strip_bytes(tmp16u);

	/* Alchemy */
	rd_u16b(&tmp16u);
	if (tmp16u != SV_POTION_MAX) return -1;
	strip_bytes(tmp16u);

	/* Quests */
	rd_u16b(&tmp16u);
	if (tmp16u > z_info->q_max) return -1;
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

	/* Artifacts */
	rd_u16b(&tmp16u);
	if (tmp16u > z_info->a_max) return -1;
	strip_bytes(tmp16u);

	/* rd_extra */
	rd_string(ey_sf->full_name, sizeof(ey_sf->full_name));
	rd_string(ey_sf->died_from, sizeof(ey_sf->died_from));
	rd_string(buf, sizeof(buf)); /* history */

	rd_byte(&ey_sf->prace);
	if (ey_sf->prace >= z_info->p_max) return -1;
	rd_byte(&ey_sf->pclass);
	if (ey_sf->pclass >= z_info->c_max) return -1;
	rd_byte(&ey_sf->psex);

	/* hitdie(1) + expfact(2) + age/ht/ht_b/wt/wt_b(10) + A_MAX*3 + fame(2) + au/au_b(8) + max_exp/exp/exp_frac(10) */
	strip_bytes(1 + 2 + 10 + A_MAX * 3 + 2 + 8 + 10);

	rd_s16b(&ey_sf->lev);
	if (ey_sf->lev < 1 || ey_sf->lev > PY_MAX_LEVEL) return -1;

	/* mhp/chp/chp_frac(6) + msp/csp/csp_frac(6) + max_lev(2) */
	strip_bytes(6 + 6 + 2);

	rd_s16b(&ey_sf->max_depth);
	ey_sf->depth = ey_sf->max_depth;

	/* sc(2) + 33 timed s16b flags(66) + RS_MAX*2 + search_byte(1) + 3 seeds(12) + panic/winner/noscore(6) */
	strip_bytes(2 + 33 * 2 + RS_MAX * 2 + 1 + 12 + 6);

	rd_byte(&ey_sf->is_dead);
	strip_bytes(1 + 4); /* feeling + feeling_cnt */
	rd_s32b(&ey_sf->turn);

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

	(void) WIPE(ey_sf, t_ey_savefile_info);

	if (setjmp(jmpb) == 0)
	{
		err = rd_savefile_ey_aux();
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
		ExtToUtf_SetArrayValueString(varName, "name", ey_sf->full_name);
		SetArrayValueLong(varName, "lev", ey_sf->lev);
		SetArrayValueLong(varName, "depth", ey_sf->depth);
		SetArrayValueLong(varName, "max_depth", ey_sf->max_depth);
		ExtToUtf_SetArrayValueString(varName, "class",
			(char *) CLASS_NAME(ey_sf->pclass));
		ExtToUtf_SetArrayValueString(varName, "race",
			(char *) p_name + p_info[ey_sf->prace].name);
		SetArrayValueLong(varName, "turn", ey_sf->turn);
		SetArrayValueLong(varName, "is_dead", ey_sf->is_dead);
		ExtToUtf_SetArrayValueString(varName, "died_from", ey_sf->died_from);
	}

	return err;
}
