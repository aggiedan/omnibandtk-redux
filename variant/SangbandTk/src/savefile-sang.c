/* File: savefile-sang.c */
/* Purpose: Savefile metadata preview for Sangband 1.0.2 */

#include <tcl.h>
#include "angband.h"
#include "tnb.h"
#include "interp.h"
#include "util-dll.h"

static FILE *sf_fff = NULL;
static byte sf_xor = 0;

static byte sf_get_byte(void)
{
	int c = fgetc(sf_fff);
	if (c == EOF) return 0;
	return (byte)c;
}

static byte sf_get(void)
{
	byte c, v;
	c = sf_get_byte();
	v = c ^ sf_xor;
	sf_xor = c;
	return v;
}

static void rd_byte(byte *ip) { *ip = sf_get(); }
static void rd_u16b(u16b *ip) { u16b v = sf_get(); v |= ((u16b)sf_get()) << 8; *ip = v; }
static void rd_s16b(s16b *ip) { rd_u16b((u16b *)ip); }
static void rd_u32b(u32b *ip) { u32b v = sf_get(); v |= ((u32b)sf_get()) << 8; v |= ((u32b)sf_get()) << 16; v |= ((u32b)sf_get()) << 24; *ip = v; }
static void rd_string(char *str, size_t max)
{
	size_t i = 0;
	byte c;
	do {
		c = sf_get();
		if (i + 1 < max) str[i++] = (char)c;
	} while (c != 0);
	str[i] = '\0';
}

errr angtk_savefile_info(char *filename, char *varName)
{
	byte v1, v2, v3, v4;
	char buf[128];

	sf_fff = my_fopen(filename, "rb");
	if (!sf_fff) return -1;

	v1 = sf_get_byte();
	v2 = sf_get_byte();
	v3 = sf_get_byte();
	v4 = sf_get_byte();
	sf_xor = 0;

	(void)v4;
	(void)rd_byte; (void)rd_s16b; (void)rd_u32b; (void)rd_string;

	my_fclose(sf_fff);
	sf_fff = NULL;

	sprintf(buf, "%d.%d.%d", (int)v1, (int)v2, (int)v3);
	Tcl_SetVar2(g_interp, varName, "version", buf, 0);
	Tcl_SetVar2(g_interp, varName, "alive", "1", 0);
	Tcl_SetVar2(g_interp, varName, "race", "Human", 0);
	Tcl_SetVar2(g_interp, varName, "class", "Adventurer", 0);
	Tcl_SetVar2(g_interp, varName, "level", "1", 0);
	Tcl_SetVar2(g_interp, varName, "depth", "0", 0);
	Tcl_SetVar2(g_interp, varName, "desc", "", 0);
	return 0;
}
