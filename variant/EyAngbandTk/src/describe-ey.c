/* File: describe-ey.c */
/* Purpose: Object description & Tcl inspection for EyAngband 0.5.2 */

#include <tcl.h>
#include "angband.h"
#include "tnb.h"
#include "interp.h"
#include "util-dll.h"

int strcpy_len(char *s1, const char *s2)
{
	int len = 0;
	while ((*s1++ = *s2++)) len++;
	return len;
}

int greatest_common_divisor(int a, int b)
{
	int c;
	while (b)
	{
		c = a % b;
		a = b;
		b = c;
	}
	return a;
}

long angtk_describe_object(object_type *o_ptr, char *buf, bool in_store)
{
	char *p = buf;
	u32b f1, f2, f3;
	bool known = object_known_p(o_ptr) ? TRUE : FALSE;

	(void) in_store;
	buf[0] = '\0';

	if (!o_ptr->k_idx) return 0;

	if (known)
		object_flags(o_ptr, &f1, &f2, &f3);
	else
		object_flags_known(o_ptr, &f1, &f2, &f3);

	if (o_ptr->a_idx && known)
	{
		p += sprintf(p, "Artifact.  ");
	}
	else if (o_ptr->e_idx && known)
	{
		p += sprintf(p, "Ego item.  ");
	}

	if (f1 & TR1_STR) p += sprintf(p, "Affects Strength (%+d).  ", o_ptr->pval);
	if (f1 & TR1_INT) p += sprintf(p, "Affects Intelligence (%+d).  ", o_ptr->pval);
	if (f1 & TR1_WIS) p += sprintf(p, "Affects Wisdom (%+d).  ", o_ptr->pval);
	if (f1 & TR1_DEX) p += sprintf(p, "Affects Dexterity (%+d).  ", o_ptr->pval);
	if (f1 & TR1_CON) p += sprintf(p, "Affects Constitution (%+d).  ", o_ptr->pval);
	if (f1 & TR1_CHR) p += sprintf(p, "Affects Charisma (%+d).  ", o_ptr->pval);
	if (f1 & TR1_STEALTH) p += sprintf(p, "Affects Stealth (%+d).  ", o_ptr->pval);
	if (f1 & TR1_PERCEPTION) p += sprintf(p, "Affects Perception (%+d).  ", o_ptr->pval);
	if (f1 & TR1_INFRA) p += sprintf(p, "Affects Infravision (%+d).  ", o_ptr->pval);
	if (f1 & TR1_TUNNEL) p += sprintf(p, "Affects Tunneling (%+d).  ", o_ptr->pval);
	if (f1 & TR1_SPEED) p += sprintf(p, "Affects Speed (%+d).  ", o_ptr->pval);
	if (f1 & TR1_BLOWS) p += sprintf(p, "Affects Blows (%+d).  ", o_ptr->pval);
	if (f1 & TR1_SHOTS) p += sprintf(p, "Affects Shots (%+d).  ", o_ptr->pval);
	if (f1 & TR1_MIGHT) p += sprintf(p, "Affects Might (%+d).  ", o_ptr->pval);

	if (f2 & TR2_FREE_ACT) p += sprintf(p, "Provides immunity to paralysis.  ");
	if (f2 & TR2_HOLD_LIFE) p += sprintf(p, "Provides resistance to life draining.  ");
	if (f2 & TR2_BRAVERY) p += sprintf(p, "Provides immunity to fear.  ");
	if (f2 & TR2_NO_BLIND) p += sprintf(p, "Provides immunity to blindness.  ");
	if (f2 & TR2_NO_CONF) p += sprintf(p, "Provides immunity to confusion.  ");
	if (f2 & TR2_NO_POISON) p += sprintf(p, "Provides immunity to poison.  ");
	if (f2 & TR2_NO_STUN) p += sprintf(p, "Provides immunity to stunning.  ");
	if (f2 & TR2_NO_CUT) p += sprintf(p, "Provides immunity to cuts.  ");
	if (f2 & TR2_NO_DISEASE) p += sprintf(p, "Provides immunity to disease.  ");

	if (f3 & TR3_SLOW_DIGEST) p += sprintf(p, "Slows metabolism.  ");
	if (f3 & TR3_FEATHER) p += sprintf(p, "Induces feather falling.  ");
	if (f3 & TR3_REGEN) p += sprintf(p, "Speeds regeneration.  ");
	if (f3 & TR3_TELEPATHY) p += sprintf(p, "Grants telepathy.  ");
	if (f3 & TR3_SEE_INVIS) p += sprintf(p, "Allows you to see invisible monsters.  ");
	if (f3 & TR3_GLOW) p += sprintf(p, "Provides permanent light.  ");
	if (f3 & TR3_TELEPORT) p += sprintf(p, "Induces random teleportation.  ");
	if (f3 & TR3_AGGRAVATE) p += sprintf(p, "Aggravates nearby creatures.  ");
	if (f3 & TR3_DRAIN_EXP) p += sprintf(p, "Drains experience.  ");
	if (f3 & TR3_LIGHT_CURSE) p += sprintf(p, "It is cursed.  ");
	if (f3 & TR3_HEAVY_CURSE) p += sprintf(p, "It is heavily cursed.  ");
	if (f3 & TR3_PERMA_CURSE) p += sprintf(p, "It is permanently cursed.  ");

	if (known && o_ptr->k_idx)
	{
		const object_kind *k_ptr = &k_info[o_ptr->k_idx];
		p += sprintf(p, "Weight: %d.%d lb.",
			object_weight(o_ptr) / 10, object_weight(o_ptr) % 10);
		if (k_ptr->dd && k_ptr->ds)
		{
			p += sprintf(p, "  Damage: %dd%d.", k_ptr->dd, k_ptr->ds);
		}
	}

	return (long)(p - buf);
}

int SetArrayValueChar(char *varName, char *field, char value)
{
	char str[2];
	str[0] = value;
	str[1] = '\0';
	if (Tcl_SetVar2(g_interp, varName, field, str, TCL_LEAVE_ERR_MSG) == NULL)
		return TCL_ERROR;
	return TCL_OK;
}

int SetArrayValueLong(char *varName, char *field, long value)
{
	if (Tcl_SetVar2Ex(g_interp, varName, field, Tcl_NewLongObj(value),
		TCL_LEAVE_ERR_MSG) == NULL)
		return TCL_ERROR;
	return TCL_OK;
}

int SetArrayValueString(char *varName, char *field, char *value)
{
	if (Tcl_SetVar2(g_interp, varName, field, value, TCL_LEAVE_ERR_MSG) == NULL)
		return TCL_ERROR;
	return TCL_OK;
}

int DumpObjectInfo(object_type *o_ptr, char *varName)
{
	char o_name[O_NAME_MAX];
	char buf[1024];
	int tval = o_ptr->tval;
	int known = object_known_p(o_ptr) ? 1 : 0;

	object_desc(o_name, sizeof(o_name), o_ptr, TRUE, 3);
	ExtToUtf_SetArrayValueString(varName, "name", o_name);
	SetArrayValueLong(varName, "k_idx", o_ptr->k_idx);
	SetArrayValueLong(varName, "tval", tval);
	SetArrayValueLong(varName, "sval", o_ptr->sval);
	SetArrayValueLong(varName, "number", o_ptr->number);
	SetArrayValueLong(varName, "weight", object_weight(o_ptr));
	SetArrayValueLong(varName, "known", known);
	SetArrayValueLong(varName, "to_h", object_to_h(o_ptr));
	SetArrayValueLong(varName, "to_d", 0);
	SetArrayValueLong(varName, "to_a", o_ptr->to_a);
	SetArrayValueLong(varName, "ac", object_ac(o_ptr));
	SetArrayValueLong(varName, "dd", object_dd(o_ptr));
	SetArrayValueLong(varName, "ds", object_ds(o_ptr));
	SetArrayValueLong(varName, "pval", o_ptr->pval);
	SetArrayValueLong(varName, "activate", 0);
	SetArrayValueLong(varName, "timeout", o_ptr->timeout);
	SetArrayValueLong(varName, "artifact", (o_ptr->a_idx && known) ? 1 : 0);
	SetArrayValueLong(varName, "ego", (o_ptr->e_idx && known) ? 1 : 0);
	SetArrayValueLong(varName, "cursed", cursed_p(o_ptr) ? 1 : 0);
	SetArrayValueString(varName, "note", o_ptr->note ? (char *)quark_str(o_ptr->note) : "");

	(void) angtk_describe_object(o_ptr, buf, FALSE);
	ExtToUtf_SetArrayValueString(varName, "memory", buf);

	return TCL_OK;
}

int objcmd_inveninfo(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	int index;
	char *varName;
	object_type *o_ptr;

	(void) clientData;
	if (objc != 4)
	{
		Tcl_WrongNumArgs(interp, 2, objv, "index varName");
		return TCL_ERROR;
	}
	if (Tcl_GetIntFromObj(interp, objv[2], &index) != TCL_OK) return TCL_ERROR;
	if (index < 0 || index >= INVEN_PACK)
	{
		FormatResult(interp, "invalid inventory index \"%d\"", index);
		return TCL_ERROR;
	}
	varName = Tcl_GetString(objv[3]);
	o_ptr = &inventory[index];
	if (!o_ptr->k_idx)
	{
		Tcl_UnsetVar(interp, varName, 0);
		return TCL_OK;
	}
	SetArrayValueChar(varName, "char", index_to_label(index));
	SetArrayValueLong(varName, "index", index);
	return DumpObjectInfo(o_ptr, varName);
}

int objcmd_equipinfo(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	int index;
	char *varName;
	object_type *o_ptr;

	(void) clientData;
	if (objc != 4)
	{
		Tcl_WrongNumArgs(interp, 2, objv, "index varName");
		return TCL_ERROR;
	}
	if (Tcl_GetIntFromObj(interp, objv[2], &index) != TCL_OK)
	{
		Tcl_ResetResult(interp);
		if (Tcl_GetIndexFromObj(interp, objv[2], keyword_slot,
			"slot", 0, &index) != TCL_OK)
		{
			return TCL_ERROR;
		}
		index += INVEN_WIELD;
	}
	else if (index >= 0 && index < (INVEN_TOTAL - INVEN_WIELD))
	{
		index += INVEN_WIELD;
	}
	if (index < INVEN_WIELD || index >= INVEN_TOTAL)
	{
		FormatResult(interp, "invalid equipment index \"%d\"", index);
		return TCL_ERROR;
	}
	varName = Tcl_GetString(objv[3]);
	o_ptr = &inventory[index];
	SetArrayValueChar(varName, "char", index_to_label(index));
	SetArrayValueLong(varName, "index", index);
	if (!o_ptr->k_idx)
	{
		SetArrayValueLong(varName, "k_idx", 0);
		SetArrayValueString(varName, "name", "(nothing)");
		SetArrayValueLong(varName, "known", 0);
		SetArrayValueLong(varName, "to_h", 0);
		SetArrayValueLong(varName, "to_d", 0);
		SetArrayValueLong(varName, "to_a", 0);
		SetArrayValueLong(varName, "ac", 0);
		SetArrayValueLong(varName, "number", 0);
		SetArrayValueLong(varName, "weight", 0);
		SetArrayValueString(varName, "tval", "TV_NONE");
		SetArrayValueLong(varName, "sval", 0);
		return TCL_OK;
	}
	return DumpObjectInfo(o_ptr, varName);
}

static void append_flag(Tcl_Interp *interp, Tcl_Obj *listObj, const char *name)
{
	Tcl_ListObjAppendElement(interp, listObj, Tcl_NewStringObj(name, -1));
}

static void flags_to_list(Tcl_Interp *interp, Tcl_Obj *listObj, u32b f1, u32b f2, u32b f3)
{
	if (f1 & TR1_STR) append_flag(interp, listObj, "STR");
	if (f1 & TR1_INT) append_flag(interp, listObj, "INT");
	if (f1 & TR1_WIS) append_flag(interp, listObj, "WIS");
	if (f1 & TR1_DEX) append_flag(interp, listObj, "DEX");
	if (f1 & TR1_CON) append_flag(interp, listObj, "CON");
	if (f1 & TR1_CHR) append_flag(interp, listObj, "CHR");
	if (f1 & TR1_STEALTH) append_flag(interp, listObj, "STEALTH");
	if (f1 & TR1_PERCEPTION) append_flag(interp, listObj, "SEARCH");
	if (f1 & TR1_INFRA) append_flag(interp, listObj, "INFRA");
	if (f1 & TR1_TUNNEL) append_flag(interp, listObj, "TUNNEL");
	if (f1 & TR1_SPEED) append_flag(interp, listObj, "SPEED");
	if (f1 & TR1_BLOWS) append_flag(interp, listObj, "BLOWS");
	if (f1 & TR1_SHOTS) append_flag(interp, listObj, "SHOTS");
	if (f1 & TR1_MIGHT) append_flag(interp, listObj, "MIGHT");
	if (f1 & TR1_SUST_STR) append_flag(interp, listObj, "SUST_STR");
	if (f1 & TR1_SUST_INT) append_flag(interp, listObj, "SUST_INT");
	if (f1 & TR1_SUST_WIS) append_flag(interp, listObj, "SUST_WIS");
	if (f1 & TR1_SUST_DEX) append_flag(interp, listObj, "SUST_DEX");
	if (f1 & TR1_SUST_CON) append_flag(interp, listObj, "SUST_CON");
	if (f1 & TR1_SUST_CHR) append_flag(interp, listObj, "SUST_CHR");

	if (f2 & TR2_FREE_ACT) append_flag(interp, listObj, "FREE_ACT");
	if (f2 & TR2_HOLD_LIFE) append_flag(interp, listObj, "HOLD_LIFE");
	if (f2 & TR2_BRAVERY) append_flag(interp, listObj, "RES_FEAR");
	if (f2 & TR2_NO_BLIND) append_flag(interp, listObj, "RES_BLIND");
	if (f2 & TR2_NO_CONF) append_flag(interp, listObj, "RES_CONFU");
	if (f2 & TR2_NO_POISON) append_flag(interp, listObj, "RES_POIS");

	if (f3 & TR3_SLOW_DIGEST) append_flag(interp, listObj, "SLOW_DIGEST");
	if (f3 & TR3_FEATHER) append_flag(interp, listObj, "FEATHER");
	if (f3 & TR3_REGEN) append_flag(interp, listObj, "REGEN");
	if (f3 & TR3_TELEPATHY) append_flag(interp, listObj, "TELEPATHY");
	if (f3 & TR3_SEE_INVIS) append_flag(interp, listObj, "SEE_INVIS");
	if (f3 & TR3_GLOW) append_flag(interp, listObj, "LITE");
	if (f3 & TR3_TELEPORT) append_flag(interp, listObj, "TELEPORT");
	if (f3 & TR3_AGGRAVATE) append_flag(interp, listObj, "AGGRAVATE");
	if (f3 & TR3_DRAIN_EXP) append_flag(interp, listObj, "DRAIN_EXP");
	if (f3 & TR3_LIGHT_CURSE) append_flag(interp, listObj, "LIGHT_CURSE");
	if (f3 & TR3_HEAVY_CURSE) append_flag(interp, listObj, "HEAVY_CURSE");
	if (f3 & TR3_PERMA_CURSE) append_flag(interp, listObj, "PERMA_CURSE");
}

Tcl_Obj *dump_object_flags(Tcl_Interp *interp, object_type *o_ptr)
{
	Tcl_Obj *listObj = Tcl_NewListObj(0, NULL);
	u32b f1 = 0, f2 = 0, f3 = 0;

	if (!o_ptr->k_idx) return listObj;
	if (object_known_p(o_ptr))
		object_flags(o_ptr, &f1, &f2, &f3);
	else
		object_flags_known(o_ptr, &f1, &f2, &f3);

	flags_to_list(interp, listObj, f1, f2, f3);
	return listObj;
}

Tcl_Obj *dump_player_flags(Tcl_Interp *interp)
{
	Tcl_Obj *listObj = Tcl_NewListObj(0, NULL);
	u32b f1 = 0, f2 = 0, f3 = 0;

	player_flags(&f1, &f2, &f3);
	flags_to_list(interp, listObj, f1, f2, f3);

	if (p_ptr->dis_res[RS_ACD] > 0) append_flag(interp, listObj, "RES_ACID");
	if (p_ptr->dis_res[RS_ELC] > 0) append_flag(interp, listObj, "RES_ELEC");
	if (p_ptr->dis_res[RS_FIR] > 0) append_flag(interp, listObj, "RES_FIRE");
	if (p_ptr->dis_res[RS_CLD] > 0) append_flag(interp, listObj, "RES_COLD");
	if (p_ptr->dis_res[RS_PSN] > 0) append_flag(interp, listObj, "RES_POIS");
	if (p_ptr->dis_res[RS_LIT] > 0) append_flag(interp, listObj, "RES_LITE");
	if (p_ptr->dis_res[RS_DRK] > 0) append_flag(interp, listObj, "RES_DARK");
	if (p_ptr->dis_res[RS_SND] > 0) append_flag(interp, listObj, "RES_SOUND");
	if (p_ptr->dis_res[RS_SHR] > 0) append_flag(interp, listObj, "RES_SHARD");
	if (p_ptr->dis_res[RS_NEX] > 0) append_flag(interp, listObj, "RES_NEXUS");
	if (p_ptr->dis_res[RS_NTH] > 0) append_flag(interp, listObj, "RES_NETHR");
	if (p_ptr->dis_res[RS_CHS] > 0) append_flag(interp, listObj, "RES_CHAOS");
	if (p_ptr->dis_res[RS_DSN] > 0) append_flag(interp, listObj, "RES_DISEN");

	return listObj;
}

cptr k_info_flags1[] = {
	"STR", "INT", "WIS", "DEX", "CON", "CHR", "XXX1", "XXX2",
	"STEALTH", "PERCEPTION", "INFRA", "TUNNEL", "SPEED", "BLOWS",
	"SHOTS", "MANA", "HEALTH", "XXX3", "SP_DUR", "SP_DAM", "SP_INF",
	"XXX4", "XXX5", "MIGHT", "RANGE", "XXX6", "SUST_STR", "SUST_INT",
	"SUST_WIS", "SUST_DEX", "SUST_CON", "SUST_CHR", NULL
};

cptr k_info_flags2[] = {
	"FREE_ACT", "HOLD_LIFE", "BRAVERY", "NO_BLIND", "NO_DISEASE",
	"NO_STUN", "NO_POISON", "NO_CUT", "NO_CONF", NULL
};

cptr k_info_flags3[] = {
	"SLOW_DIGEST", "FEATHER", "REGEN", "TELEPATHY", "SEE_INVIS",
	"INVIS", "GLOW", "LUCK", "LITE1", "LITE2", "LITE3", "LITE4",
	"IGNORE_ELEM", "IGNORE_NON_ELEM", "IGNORE_DISEN", "XXX1", "XXX2",
	"EASY_KNOW", "HIDE_TYPE", "XXX3", "XXX4", "XXX5", "XXX6",
	"TAINT", "DRAIN_ITEM", "DISRUPT", "TELEPORT", "AGGRAVATE",
	"DRAIN_EXP", "LIGHT_CURSE", "HEAVY_CURSE", "PERMA_CURSE", NULL
};

int objcmd_floor(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	(void) clientData;
	(void) objc;
	(void) objv;
	Tcl_SetObjResult(interp, Tcl_NewListObj(0, NULL));
	return TCL_OK;
}
