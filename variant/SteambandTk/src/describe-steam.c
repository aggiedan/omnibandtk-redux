/* File: describe-steam.c */
/* Purpose: Object description & Tcl inspection for Steamband 0.4.1 */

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
	u32b f1 = 0, f2 = 0, f3 = 0;
	u32b fp = 0;
	bool known = object_known_p(o_ptr) ? TRUE : FALSE;

	(void) in_store;
	buf[0] = '\0';

	if (!o_ptr->k_idx) return 0;

	if (known)
	{
		object_flags(o_ptr, &f1, &f2, &f3);
		fp = o_ptr->flags_pval1 | o_ptr->flags_pval2 | o_ptr->flags_pval3;
	}
	else
	{
		object_flags_known(o_ptr, &f1, &f2, &f3);
	}

	if (o_ptr->name1 && known)
	{
		p += sprintf(p, "Artifact.  ");
	}
	else if (o_ptr->name2 && known)
	{
		p += sprintf(p, "Ego item.  ");
	}

	if (fp & TR_PVAL_MUS) p += sprintf(p, "Affects Muscle (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_AGI) p += sprintf(p, "Affects Agility (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_VIG) p += sprintf(p, "Affects Vigor (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_SCH) p += sprintf(p, "Affects Schooling (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_EGO) p += sprintf(p, "Affects Ego (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_CHR) p += sprintf(p, "Affects Charm (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_STEALTH) p += sprintf(p, "Affects Stealth (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_SEARCH) p += sprintf(p, "Affects Searching (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_INFRA) p += sprintf(p, "Affects Infravision (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_TUNNEL) p += sprintf(p, "Affects Tunneling (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_SPEED) p += sprintf(p, "Affects Speed (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_BLOWS) p += sprintf(p, "Affects Blows (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_SHOTS) p += sprintf(p, "Affects Shots (%+d).  ", o_ptr->pval);
	if (fp & TR_PVAL_MIGHT) p += sprintf(p, "Affects Might (%+d).  ", o_ptr->pval);

	if (f2 & TR2_FREE_ACT) p += sprintf(p, "Provides immunity to paralysis.  ");
	if (f2 & TR2_HOLD_LIFE) p += sprintf(p, "Provides resistance to life draining.  ");
	if (f2 & TR2_RES_FEAR) p += sprintf(p, "Provides resistance to fear.  ");
	if (f2 & TR2_RES_BLIND) p += sprintf(p, "Provides resistance to blindness.  ");
	if (f2 & TR2_RES_CONFU) p += sprintf(p, "Provides resistance to confusion.  ");
	if (f2 & TR2_SLOW_DIGEST) p += sprintf(p, "Slows metabolism.  ");
	if (f2 & TR2_FEATHER) p += sprintf(p, "Induces feather falling.  ");
	if (f2 & (TR2_REGEN_25 | TR2_REGEN_50 | TR2_REGEN_75)) p += sprintf(p, "Speeds regeneration.  ");
	if (f2 & TR2_TELEPATHY) p += sprintf(p, "Grants telepathy.  ");
	if (f2 & TR2_SEE_INVIS) p += sprintf(p, "Allows you to see invisible monsters.  ");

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
			o_ptr->weight / 10, o_ptr->weight % 10);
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

	object_desc(o_name, o_ptr, TRUE, 3);
	ExtToUtf_SetArrayValueString(varName, "name", o_name);
	SetArrayValueLong(varName, "k_idx", o_ptr->k_idx);
	SetArrayValueLong(varName, "tval", tval);
	SetArrayValueLong(varName, "sval", o_ptr->sval);
	SetArrayValueLong(varName, "number", o_ptr->number);
	SetArrayValueLong(varName, "weight", o_ptr->weight);
	SetArrayValueLong(varName, "known", known);
	SetArrayValueLong(varName, "to_h", o_ptr->to_h);
	SetArrayValueLong(varName, "to_d", o_ptr->to_d);
	SetArrayValueLong(varName, "to_a", o_ptr->to_a);
	SetArrayValueLong(varName, "ac", o_ptr->ac);
	SetArrayValueLong(varName, "dd", o_ptr->dd);
	SetArrayValueLong(varName, "ds", o_ptr->ds);
	SetArrayValueLong(varName, "pval", o_ptr->pval);
	SetArrayValueLong(varName, "activate", 0);
	SetArrayValueLong(varName, "timeout", o_ptr->timeout);
	SetArrayValueLong(varName, "artifact", (o_ptr->name1 && known) ? 1 : 0);
	SetArrayValueLong(varName, "ego", (o_ptr->name2 && known) ? 1 : 0);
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
		const char *slotName = Tcl_GetString(objv[2]);
		Tcl_ResetResult(interp);
		if (streq(slotName, "INVEN_BOW"))
		{
			index = INVEN_GUN;
		}
		else if (streq(slotName, "INVEN_ARM"))
		{
			index = INVEN_LEG;
		}
		else
		{
			if (Tcl_GetIndexFromObj(interp, objv[2], keyword_slot,
				"slot", 0, &index) != TCL_OK)
			{
				return TCL_ERROR;
			}
			index += INVEN_WIELD;
		}
	}
	else if (index >= 0 && index < (INVEN_SUBTOTAL - INVEN_WIELD))
	{
		index += INVEN_WIELD;
	}
	if (index < INVEN_WIELD || index >= INVEN_SUBTOTAL)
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

static void flags_to_list(Tcl_Interp *interp, Tcl_Obj *listObj, u32b fp, u32b f1, u32b f2, u32b f3)
{
	if (fp & TR_PVAL_MUS) append_flag(interp, listObj, "STR");
	if (fp & TR_PVAL_AGI) append_flag(interp, listObj, "INT");
	if (fp & TR_PVAL_VIG) append_flag(interp, listObj, "WIS");
	if (fp & TR_PVAL_SCH) append_flag(interp, listObj, "DEX");
	if (fp & TR_PVAL_EGO) append_flag(interp, listObj, "CON");
	if (fp & TR_PVAL_CHR) append_flag(interp, listObj, "CHR");
	if (fp & TR_PVAL_STEALTH) append_flag(interp, listObj, "STEALTH");
	if (fp & TR_PVAL_SEARCH) append_flag(interp, listObj, "SEARCH");
	if (fp & TR_PVAL_INFRA) append_flag(interp, listObj, "INFRA");
	if (fp & TR_PVAL_TUNNEL) append_flag(interp, listObj, "TUNNEL");
	if (fp & TR_PVAL_SPEED) append_flag(interp, listObj, "SPEED");
	if (fp & TR_PVAL_BLOWS) append_flag(interp, listObj, "BLOWS");
	if (fp & TR_PVAL_SHOTS) append_flag(interp, listObj, "SHOTS");
	if (fp & TR_PVAL_MIGHT) append_flag(interp, listObj, "MIGHT");

	if (f1 & TR1_SUST_MUS) append_flag(interp, listObj, "SUST_STR");
	if (f1 & TR1_SUST_AGI) append_flag(interp, listObj, "SUST_INT");
	if (f1 & TR1_SUST_VIG) append_flag(interp, listObj, "SUST_WIS");
	if (f1 & TR1_SUST_SCH) append_flag(interp, listObj, "SUST_DEX");
	if (f1 & TR1_SUST_EGO) append_flag(interp, listObj, "SUST_CON");
	if (f1 & TR1_SUST_CHR) append_flag(interp, listObj, "SUST_CHR");

	if (f2 & TR2_FREE_ACT) append_flag(interp, listObj, "FREE_ACT");
	if (f2 & TR2_HOLD_LIFE) append_flag(interp, listObj, "HOLD_LIFE");
	if (f2 & TR2_RES_FEAR) append_flag(interp, listObj, "RES_FEAR");
	if (f2 & TR2_RES_BLIND) append_flag(interp, listObj, "RES_BLIND");
	if (f2 & TR2_RES_CONFU) append_flag(interp, listObj, "RES_CONFU");
	if (f2 & TR2_SLOW_DIGEST) append_flag(interp, listObj, "SLOW_DIGEST");
	if (f2 & TR2_FEATHER) append_flag(interp, listObj, "FEATHER");
	if (f2 & (TR2_REGEN_25 | TR2_REGEN_50 | TR2_REGEN_75)) append_flag(interp, listObj, "REGEN");
	if (f2 & TR2_TELEPATHY) append_flag(interp, listObj, "TELEPATHY");
	if (f2 & TR2_SEE_INVIS) append_flag(interp, listObj, "SEE_INVIS");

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
	u32b f1 = 0, f2 = 0, f3 = 0, fp = 0;

	if (!o_ptr->k_idx) return listObj;
	if (object_known_p(o_ptr))
	{
		object_flags(o_ptr, &f1, &f2, &f3);
		fp = o_ptr->flags_pval1 | o_ptr->flags_pval2 | o_ptr->flags_pval3;
	}
	else
	{
		object_flags_known(o_ptr, &f1, &f2, &f3);
	}

	flags_to_list(interp, listObj, fp, f1, f2, f3);
	return listObj;
}

Tcl_Obj *dump_player_flags(Tcl_Interp *interp)
{
	Tcl_Obj *listObj = Tcl_NewListObj(0, NULL);
	u32b f1 = 0, f2 = 0, f3 = 0;

	player_flags(&f1, &f2, &f3);
	flags_to_list(interp, listObj, 0, f1, f2, f3);

	if (p_ptr->res[RS_ACD] > 0) append_flag(interp, listObj, "RES_ACID");
	if (p_ptr->res[RS_ELC] > 0) append_flag(interp, listObj, "RES_ELEC");
	if (p_ptr->res[RS_FIR] > 0) append_flag(interp, listObj, "RES_FIRE");
	if (p_ptr->res[RS_ICE] > 0) append_flag(interp, listObj, "RES_COLD");
	if (p_ptr->res[RS_PSN] > 0) append_flag(interp, listObj, "RES_POIS");
	if (p_ptr->res[RS_LIT] > 0) append_flag(interp, listObj, "RES_LITE");
	if (p_ptr->res[RS_DRK] > 0) append_flag(interp, listObj, "RES_DARK");
	if (p_ptr->res[RS_SND] > 0) append_flag(interp, listObj, "RES_SOUND");
	if (p_ptr->res[RS_EAR] > 0) append_flag(interp, listObj, "RES_SHARD");
	if (p_ptr->res[RS_ETH] > 0) append_flag(interp, listObj, "RES_NEXUS");
	if (p_ptr->res[RS_NTH] > 0) append_flag(interp, listObj, "RES_NETHR");
	if (p_ptr->res[RS_TIM] > 0) append_flag(interp, listObj, "RES_TIME");

	return listObj;
}


