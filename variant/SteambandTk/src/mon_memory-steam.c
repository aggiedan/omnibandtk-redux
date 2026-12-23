/* File: mon_memory-steam.c */
/* Purpose: Monster memory array export for Steamband 0.4.1 */

#include <tcl.h>
#include "angband.h"
#include "tnb.h"
#include "interp.h"
#include "util-dll.h"

void MonsterMemoryToArray(int r_idx, Tcl_Obj *objPtr)
{
	Tcl_Interp *interp = g_interp;
	const monster_race *r_ptr = &r_info[r_idx];
	const monster_lore *l_ptr = &l_list[r_idx];
	Tcl_Obj *val;

	if (r_idx <= 0 || r_idx >= z_info->r_max) return;

	val = Tcl_NewStringObj(r_ptr->text ? (r_text + r_ptr->text) : "", -1);
	Tcl_ObjSetVar2(interp, objPtr, Tcl_NewStringObj("text", -1), val, 0);

	Tcl_ObjSetVar2(interp, objPtr, Tcl_NewStringObj("level", -1),
		Tcl_NewIntObj(r_ptr->level), 0);
	Tcl_ObjSetVar2(interp, objPtr, Tcl_NewStringObj("rarity", -1),
		Tcl_NewIntObj(r_ptr->rarity), 0);
	Tcl_ObjSetVar2(interp, objPtr, Tcl_NewStringObj("ac", -1),
		Tcl_NewIntObj(r_ptr->ac), 0);
	Tcl_ObjSetVar2(interp, objPtr, Tcl_NewStringObj("speed", -1),
		Tcl_NewIntObj(r_ptr->speed), 0);
	Tcl_ObjSetVar2(interp, objPtr, Tcl_NewStringObj("mexp", -1),
		Tcl_NewLongObj(r_ptr->mexp), 0);
	Tcl_ObjSetVar2(interp, objPtr, Tcl_NewStringObj("sights", -1),
		Tcl_NewIntObj(l_ptr->r_sights), 0);
	Tcl_ObjSetVar2(interp, objPtr, Tcl_NewStringObj("deaths", -1),
		Tcl_NewIntObj(l_ptr->r_deaths), 0);
	Tcl_ObjSetVar2(interp, objPtr, Tcl_NewStringObj("pkills", -1),
		Tcl_NewIntObj(l_ptr->r_pkills), 0);
	Tcl_ObjSetVar2(interp, objPtr, Tcl_NewStringObj("tkills", -1),
		Tcl_NewIntObj(l_ptr->r_tkills), 0);
	Tcl_ObjSetVar2(interp, objPtr, Tcl_NewStringObj("unique", -1),
		Tcl_NewBooleanObj((r_ptr->flags1 & RF1_UNIQUE) ? TRUE : FALSE), 0);
	Tcl_ObjSetVar2(interp, objPtr, Tcl_NewStringObj("know_all", -1),
		Tcl_NewBooleanObj(cheat_know ? TRUE : FALSE), 0);
}
