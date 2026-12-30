/* File: setting.c */

/* Purpose: the "setting" command */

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
#include "icon.h" /* FIXME: only for allow_animation */

/*
 * These constants define the commands which can be passed to a
 * SettingProc() callback routine.
 */
#define SETTING_GET 0 /* Return the current value */
#define SETTING_DEFAULT 1 /* Return the default value */
#define SETTING_SET 2 /* Set the current value */

/*
 * Foward declarations.
 */
typedef struct SettingType SettingType;
typedef struct SettingParam SettingParam;
typedef struct SettingGroup SettingGroup;
typedef struct SettingGroup_ *SettingGroupToken;

/*
 * Each setting can have a unique callback routine.
 */
typedef int (*SettingProc)(SettingParam *param);

/*
 * One of these structures exists for every game setting.
 */
struct SettingType
{
	cptr name; /* Keyword */
	cptr desc; /* Human-readable description */
	SettingProc proc;
	void *data;
	int detail; /* Hack -- quasi-event detail. See Bind_Setting() */
	bool is_compat; /* TRUE if fallback stub with no native C engine var */
};

/*
 * Contains arguments passed to a SettingProc().
 */
struct SettingParam
{
	Tcl_Interp *interp;
	int objc;
	Tcl_Obj **objv;
	SettingType *setting;
	int cmd;
};

/*
 * A related group of settings.
 */
struct SettingGroup
{
	Tcl_Interp *interp;
	int count; /* Number of settings */
	SettingType *setting; /* Array of settings */
	Tcl_HashTable hash; /* Setting name -> setting[] index */
};


#if LDL_HAS_AUTOSAVE_FREQ

/* Setting callback for autosave_freq */
static int SettingProc_autosave_freq(SettingParam *param)
{
	Tcl_Interp *interp = param->interp;
	Tcl_Obj **objv = param->objv;

	int value;
	
	switch (param->cmd)
	{
		case SETTING_GET:
			IntResult(interp, autosave_freq);
			break;
		case SETTING_DEFAULT:
			break;
		case SETTING_SET:
			if (Tcl_GetIntFromObj(interp, objv[0], &value) != TCL_OK)
			{
				return TCL_ERROR;
			}
			if (value < 0 || value > 25000) value = 0;
			autosave_freq = value;
			Bind_Setting(param->setting->detail, value);
			break;
	}

	return TCL_OK;
}

#endif /* LDL_HAS_AUTOSAVE_FREQ */

/* Setting callback for misc boolean options */
int SettingProc_bool(SettingParam *param)
{
	Tcl_Interp *interp = param->interp;
	Tcl_Obj **objv = param->objv;

	bool *var = (bool *) param->setting->data;
	int value;
	
	switch (param->cmd)
	{
		case SETTING_GET:
			BooleanResult(interp, (*var));
			break;
		case SETTING_DEFAULT:
			break;
		case SETTING_SET:
			if (Tcl_GetBooleanFromObj(interp, objv[0], &value) != TCL_OK)
			{
				return TCL_ERROR;
			}
			(*var) = value;

			/* XXX Hack -- don't generate <Setting> for Borg options */
			if (param->setting->detail != -1)
				Bind_Setting(param->setting->detail, value);
			break;
	}

	return TCL_OK;
}

/* Setting callback for allow_animation option */
int SettingProc_allow_animation(SettingParam *param)
{
	int result = SettingProc_bool(param);

	if (param->cmd == SETTING_SET)
	{
		if (allow_animation)
			angtk_start_timer();
		else
			angtk_stop_timer();
	}

	return result;
}

/* Setting callback for delay_factor */
#if defined(STEAMBANDTK) || defined(SANGBANDTK)
bool ldl_point_based = FALSE;
bool ldl_auto_roller = FALSE;
#endif

static int SettingProc_delay_factor(SettingParam *param)
{
	Tcl_Interp *interp = param->interp;
	Tcl_Obj **objv = param->objv;

	int value;
	
	switch (param->cmd)
	{
		case SETTING_GET:
			IntResult(interp, op_ptr_delay_factor);
			break;
		case SETTING_DEFAULT:
			break;
		case SETTING_SET:
			if (Tcl_GetIntFromObj(interp, objv[0], &value) != TCL_OK)
			{
				return TCL_ERROR;
			}
			if (value < 0 || value > 9) value = 9;
			op_ptr_delay_factor = value;
			Bind_Setting(param->setting->detail, value);
			break;
	}

	return TCL_OK;
}

/* Setting callback for hitpoint_warn */
static int SettingProc_hitpoint_warn(SettingParam *param)
{
	Tcl_Interp *interp = param->interp;
	Tcl_Obj **objv = param->objv;

	int value;
	
	switch (param->cmd)
	{
		case SETTING_GET:
			IntResult(interp, op_ptr_hitpoint_warn);
			break;
		case SETTING_DEFAULT:
			break;
		case SETTING_SET:
			if (Tcl_GetIntFromObj(interp, objv[0], &value) != TCL_OK)
			{
				return TCL_ERROR;
			}
			if (value < 0 || value > 9) value = 9;
			op_ptr_hitpoint_warn = value;
			Bind_Setting(param->setting->detail, value);
			break;
	}

	return TCL_OK;
}

#if LDL_OPT_STYLE == LDL_OPT_STYLE_283
#define cheat_variable(i) p_ptr->cheat[i]
#elif LDL_OPT_STYLE == LDL_OPT_STYLE_EY
#define cheat_variable(i) op_ptr->opt_cheat[i]
#elif LDL_OPT_STYLE == LDL_OPT_STYLE_OP_PTR
#define cheat_variable(i) op_ptr->opt[OPT_CHEAT+i]
#elif LDL_OPT_STYLE == LDL_OPT_STYLE_Z262
#define cheat_variable(i) p_ptr->options[i]
#elif LDL_OPT_STYLE == LDL_OPT_STYLE_Z240
#define cheat_variable(i) (*cheat_info[i].o_var)
#endif /* LDL_OPT_STYLE */

/* Setting callback for cheating options */
static int SettingProc_cheat(SettingParam *param)
{
	Tcl_Interp *interp = param->interp;
	Tcl_Obj **objv = param->objv;

	int index = (int) param->setting->data;
	int value;
	
	switch (param->cmd)
	{
		case SETTING_GET:
			BooleanResult(interp, cheat_variable(index));
			break;
		case SETTING_DEFAULT:
			break;
		case SETTING_SET:
			if (Tcl_GetBooleanFromObj(interp, objv[0], &value) != TCL_OK)
			{
				return TCL_ERROR;
			}
			cheat_variable(index) = value;
#if LDL_OPT_STYLE == LDL_OPT_STYLE_283
			if (p_ptr->cheat[index])
			{
				p_ptr->noscore |= (1 << index);
			}
#elif LDL_OPT_STYLE == LDL_OPT_STYLE_EY
			if (op_ptr->opt_cheat[index])
			{
				op_ptr->opt_score[index] = TRUE;
			}
#elif LDL_OPT_STYLE == LDL_OPT_STYLE_OP_PTR
			if (op_ptr->opt[OPT_CHEAT+index])
			{
				op_ptr->opt[OPT_SCORE+index] = TRUE;
			}
#elif LDL_OPT_STYLE == LDL_OPT_STYLE_Z262
			if (value) p_ptr->noscore |= 0x00FF;
#elif LDL_OPT_STYLE == LDL_OPT_STYLE_Z240
			noscore |= (cheat_info[index].o_set * 256 +
				cheat_info[index].o_bit);
#endif /* LDL_OPT_STYLE */
			Bind_Setting(param->setting->detail, value);
			break;
	}

	return TCL_OK;
}

#if LDL_OPT_STYLE == LDL_OPT_STYLE_Z262
#define option_variable(i) option_info[i].o_val
#elif LDL_OPT_STYLE == LDL_OPT_STYLE_Z240
#define option_variable(i) (*option_info[i].o_var)
#else
#define option_variable(i) op_ptr->opt[i]
#endif /* LDL_OPT_STYLE */

/* Setting callback for regular boolean options */
int SettingProc_opt(SettingParam *param)
{
	Tcl_Interp *interp = param->interp;
	Tcl_Obj **objv = param->objv;

	int index = (int) param->setting->data;
	int value;
	
	switch (param->cmd)
	{
		case SETTING_GET:
			BooleanResult(interp, option_variable(index));
			break;
		case SETTING_DEFAULT:
			break;
		case SETTING_SET:
			if (Tcl_GetBooleanFromObj(interp, objv[0], &value) != TCL_OK)
			{
				return TCL_ERROR;
			}
			option_variable(index) = value;
#if defined(ZANGBAND_262)
			init_options((byte)(OPT_FLAG_SERVER | OPT_FLAG_PLAYER |
				(character_generated ? 0 : OPT_FLAG_BIRTH)));
#endif /* ZANGBAND_262 */
			Bind_Setting(param->setting->detail, value);
			break;
	}

	return TCL_OK;
}

/*
 * Return the setting[] index for the setting with the given keyword.
 * Return an error if there is no such setting.
 */
int Setting_FindByName(SettingGroupToken token, char *settingName,
	int *settingIndex)
{
	SettingGroup *group = (SettingGroup *) token;
	Tcl_HashEntry *hPtr;

	/* Look up the hash table entry using the tval as a key */
	if ((hPtr = Tcl_FindHashEntry(&group->hash, settingName)) == NULL)
	{
		/* Set the error */
		FormatResult(g_interp, "unknown setting \"%s\"", settingName);

		/* Failure */
		return TCL_ERROR;
	}

	/* Return the g_setting[] index for this setting */
	(*settingIndex) = (int) Tcl_GetHashValue(hPtr);

	/* Success */
	return TCL_OK;
}

extern SettingGroupToken g_setting;
int Setting_Add(SettingGroupToken token, SettingType *data);

/*
 * Dynamic auto-registered fallback compat settings for unknown option names
 * queried by shared Tcl UI scripts on variants that don't expose them.
 */
typedef struct DynCompatSetting {
	char *name;
	bool val;
	struct DynCompatSetting *next;
} DynCompatSetting;

static DynCompatSetting *g_dyn_compat_head = NULL;

int Setting_FromObj(SettingGroupToken token, SettingType **settingPtrPtr,
	Tcl_Obj *nameObjPtr)
{
	SettingGroup *group = (SettingGroup *) token;
	char *t;
	int settingIndex;

	t = Tcl_GetString(nameObjPtr);
	if (Setting_FindByName(token, t, &settingIndex) != TCL_OK)
	{
		if (token == g_setting && t && t[0])
		{
			DynCompatSetting *node;
			SettingType setting;
			size_t len = strlen(t) + 1;

			Tcl_ResetResult(g_interp);
			node = (DynCompatSetting *) Tcl_AllocDebug(sizeof(DynCompatSetting));
			node->name = (char *) Tcl_AllocDebug(len);
			memcpy(node->name, t, len);
			node->val = FALSE;
			node->next = g_dyn_compat_head;
			g_dyn_compat_head = node;

			setting.name = node->name;
			setting.desc = node->name;
			setting.proc = SettingProc_bool;
			setting.data = (void *) &node->val;
			setting.is_compat = TRUE;
			Setting_Add(token, &setting);
			/* detail = -1 prevents Bind_Setting() from indexing past keyword_setting[] */
			group->setting[group->count - 1].detail = -1;
			(*settingPtrPtr) = &group->setting[group->count - 1];
			return TCL_OK;
		}
		return TCL_ERROR;
	}
	(*settingPtrPtr) = &group->setting[settingIndex];

	return TCL_OK;
}

int Setting_Add(SettingGroupToken token, SettingType *data)
{
	SettingGroup *group = (SettingGroup *) token;
	SettingType *settingPtr;
	int new;
	Tcl_HashEntry *hPtr;

	if (data->name == NULL)
	{
		dbwin("Setting_Add: setting name is NULL\n");
	}

	group->setting = Array_Insert(group->setting, &group->count,
		sizeof(SettingType), group->count);
	settingPtr = &group->setting[group->count - 1];

	settingPtr->name = data->name;
	settingPtr->desc = data->desc;
	settingPtr->proc = data->proc;
	settingPtr->data = data->data;
	settingPtr->is_compat = data->is_compat;

	/* XXX Hack */
	settingPtr->detail = group->count;
	
	/* Create a new hash table entry with key = setting keyword */
	hPtr = Tcl_CreateHashEntry(&group->hash, settingPtr->name, &new);
	if (!new)
		panic("Setting_Add: duplicate setting \"%s\"", settingPtr->name);

	/* Set the hash table entry with value = setting[] index */
	Tcl_SetHashValue(hPtr, group->count - 1);

	return TCL_OK;
}

SettingGroupToken Setting_Init(Tcl_Interp *interp)
{
	SettingGroup *group;

	group = (SettingGroup *) Tcl_AllocDebug(sizeof(SettingGroup));
	group->interp = interp;
	group->count = 0;
	group->setting = Array_New(0, sizeof(SettingType));
	Tcl_InitHashTable(&group->hash, TCL_STRING_KEYS);

	return (SettingGroupToken) group;
}

int
objcmd_setting(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	CommandInfo *infoCmd = (CommandInfo *) clientData;
	int objC = objc - infoCmd->depth;
	Tcl_Obj *CONST *objV = objv + infoCmd->depth;

	SettingGroupToken token = (SettingGroupToken) infoCmd->clientData;
	static CONST char *cmdOptions[] = {"default", "desc", "set", "supported", NULL};
	int index;

	SettingParam param;
	SettingType *settingPtr;
	
    if (objC < 3)
    {
		Tcl_WrongNumArgs(interp, infoCmd->depth + 1, objv, "option setting ?arg ...?");
		return TCL_ERROR;
    }

    if (Tcl_GetIndexFromObj(interp, objV[1], cmdOptions, "option", 0, 
		&index) != TCL_OK)
	{
		return TCL_ERROR;
    }

	switch (index)
	{
		case 0: /* default */
			break;

		case 1: /* desc */
			if (Setting_FromObj(token, &settingPtr, objV[2]) != TCL_OK)
			{
				return TCL_ERROR;
		    }
			ExtToUtf_SetResult(interp, (char *) settingPtr->desc);
			break;

		case 2: /* set */
			if (Setting_FromObj(token, &settingPtr, objV[2]) != TCL_OK)
			{
				return TCL_ERROR;
		    }
		    param.interp = interp;
		    param.objc = objC - 3;
		    param.objv = (Tcl_Obj **) objV + 3;
		    param.setting = settingPtr;
		    if (objC == 4)
			    param.cmd = SETTING_SET;
		    else
		    	param.cmd = SETTING_GET;
		    return (*settingPtr->proc)(&param);

		case 3: /* supported */
		{
			int settingIndex;
			if (Setting_FindByName(token, Tcl_GetString(objV[2]), &settingIndex) != TCL_OK)
			{
				Tcl_ResetResult(interp);
				BooleanResult(interp, FALSE);
				break;
			}
			BooleanResult(interp, !((SettingGroup *) token)->setting[settingIndex].is_compat);
			break;
		}
	}

	/* Success */
	return TCL_OK;
}

SettingGroupToken g_setting = NULL; /* The global setting info. */

#if defined(ZANGBANDTK) && !defined(ZANGBAND_262)
static void verify_option_table(void)
{
	u32b flag[8] = {0L};
	int i, os, ob;

	for (i = 0; option_info[i].o_desc; i++)
	{
		os = option_info[i].o_set;
		ob = option_info[i].o_bit;

		if ((os < 0) || (os >= 8))
			quit_fmt("verify_option_table: bad os=%d", os);
		if ((ob < 0) || (ob >= 32))
			quit_fmt("verify_option_table: bad ob=%d", ob);
		if (flag[os] & (1L << ob))
			quit_fmt("verify_option_table: os=%d,ob=%d already set", os, ob);

		flag[os] |= (1L << ob);
	}

	/* Report unused bits */
	for (os = 0; os < 8; os++)
	{
		for (ob = 0; ob < 32; ob++)
		{
			if (!(flag[os] & (1L << ob)))
				dbwin("verify_option_table: os=%d ob=%d unused\n", os, ob);
		}
	}
}

#endif /* ZANGBANDTK */

/*
 * Initialize all the setting/option-related stuff.
 */
void settings_init(void)
{
	SettingGroup *group;
	SettingType setting;
	int i;

	memset(&setting, 0, sizeof(setting));

#if defined(ZANGBANDTK) && !defined(ZANGBAND_262)
	verify_option_table();
#endif

	/* Allocate the game settings master */
	g_setting = Setting_Init(g_interp);

#if LDL_OPT_STYLE == LDL_OPT_STYLE_EY
	for (i = 0; i < OPT_NORMAL; i++)
	{
		if (!options[i].text) continue;
		setting.name = options[i].text;
		setting.desc = options[i].descript;
		setting.proc = SettingProc_opt;
		setting.data = (void *) i;
		Setting_Add(g_setting, &setting);
	}
	for (i = 0; i < OPT_BIRTH; i++)
	{
		if (!options_birth[i].text) continue;
		setting.name = options_birth[i].text;
		setting.desc = options_birth[i].descript;
		setting.proc = SettingProc_bool;
		setting.data = (void *) &op_ptr->opt_birth[i];
		Setting_Add(g_setting, &setting);
	}
	for (i = 0; i < OPT_CHEAT; i++)
	{
		if (!options_cheat[i].text) continue;
		setting.name = options_cheat[i].text;
		setting.desc = options_cheat[i].descript;
		setting.proc = SettingProc_cheat;
		setting.data = (void *) i;
		Setting_Add(g_setting, &setting);
	}
	for (i = 0; i < OPT_SQUELCH; i++)
	{
		if (!options_squelch[i].text) continue;
		setting.name = options_squelch[i].text;
		setting.desc = options_squelch[i].descript;
		setting.proc = SettingProc_bool;
		setting.data = (void *) &op_ptr->opt_squelch[i];
		Setting_Add(g_setting, &setting);
	}
#elif LDL_OPT_STYLE == LDL_OPT_STYLE_283
	for (i = 0; i < OPT_MAX; i++)
	{
		setting.name = option_text[i];
		setting.desc = option_desc[i];
		setting.proc = SettingProc_opt;
		setting.data = (void *) i;

		if (!setting.name || !setting.name[0] || setting.name[0] == ' ')
			continue;

		Setting_Add(g_setting, &setting);
	}
	for (i = 0; i < CHEAT_MAX; i++)
	{
#if defined(ANGBANDTK283)
		setting.name = ang283_cheat_text[i];
		setting.desc = ang283_cheat_desc[i];
#else
		setting.name = drang_cheat_text[i];
		setting.desc = drang_cheat_desc[i];
#endif
		setting.proc = SettingProc_cheat;
		setting.data = (void *) i;
		Setting_Add(g_setting, &setting);
	}
	{
		static struct { cptr name; cptr desc; bool *var; } v283_real[] = {
#if defined(ANGBANDTK283)
			{"easy_floor", "Display floor stacks in a list", &ang283_easy_floor},
			{"birth_point_based", "Generate character using a point system", &ang283_point_based},
			{"birth_auto_roller", "Generate character using autoroller", &ang283_auto_roller},
#else
			{"easy_floor", "Display floor stacks in a list", &drang_easy_floor},
			{"birth_point_based", "Generate character using a point system", &drang_point_based},
			{"birth_auto_roller", "Generate character using autoroller", &drang_auto_roller},
#endif
			{NULL, NULL, NULL}
		};
		for (i = 0; v283_real[i].name; i++)
		{
			setting.name = v283_real[i].name;
			setting.desc = v283_real[i].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) v283_real[i].var;
			Setting_Add(g_setting, &setting);
		}
		setting.name = "birth_maximize";
		setting.desc = "Maximize advantages and disadvantages";
		setting.proc = SettingProc_bool;
		setting.data = (void *) &p_ptr_maximize;
		Setting_Add(g_setting, &setting);
		setting.name = "birth_preserve";
		setting.desc = "Preserve artifacts";
		setting.proc = SettingProc_bool;
		setting.data = (void *) &p_ptr_preserve;
		Setting_Add(g_setting, &setting);
	}
#elif LDL_OPT_STYLE == LDL_OPT_STYLE_OP_PTR
	for (i = 0; i < OPT_MAX; i++)
	{
		if ((i >= OPT_CHEAT) && (i < OPT_CHEAT + CHEAT_MAX))
			continue;
		setting.name = option_text[i];
		setting.desc = option_desc[i];
		setting.proc = SettingProc_opt;
		setting.data = (void *) i;

		if (!setting.name || !setting.name[0] || setting.name[0] == ' ')
			continue;

		/* Add this setting */
		Setting_Add(g_setting, &setting);
	}
#if defined(STEAMBANDTK) || defined(SANGBANDTK)
	{
		int dummy_idx;
		if (Setting_FindByName(g_setting, "birth_point_based", &dummy_idx) != TCL_OK)
		{
			setting.name = "birth_point_based";
			setting.desc = "Generate character using a point system";
			setting.proc = SettingProc_bool;
			setting.data = (void *) &ldl_point_based;
			Setting_Add(g_setting, &setting);
		}
		if (Setting_FindByName(g_setting, "birth_auto_roller", &dummy_idx) != TCL_OK)
		{
			setting.name = "birth_auto_roller";
			setting.desc = "Generate character using autoroller";
			setting.proc = SettingProc_bool;
			setting.data = (void *) &ldl_auto_roller;
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}
#endif
#elif LDL_OPT_STYLE == LDL_OPT_STYLE_Z262 || LDL_OPT_STYLE == LDL_OPT_STYLE_Z240
#if LDL_OPT_STYLE == LDL_OPT_STYLE_Z262
	for (i = 0; i < OPT_MAX && option_info[i].o_desc; i++)
#else
	for (i = 0; option_info[i].o_desc; i++)
#endif
	{
		setting.name = option_info[i].o_text;
		setting.desc = option_info[i].o_desc;
		setting.proc = SettingProc_opt;
		setting.data = (void *) i;

		if (!setting.name || !setting.name[0] || setting.name[0] == ' ')
			continue;

		/* Add this setting */
		Setting_Add(g_setting, &setting);
	}
#endif /* LDL_OPT_STYLE */

	/* Default base delay factor to 4 across all variants for new characters
	 * (existing savefiles overwrite this when loaded by load_player()). */
	op_ptr_delay_factor = 4;

	setting.name = "delay_factor";
	setting.desc = "Base delay factor";
	setting.proc = SettingProc_delay_factor;
	setting.data = 0;
	Setting_Add(g_setting, &setting);

	setting.name = "hitpoint_warn";
	setting.desc = "Base hitpoint warning";
	setting.proc = SettingProc_hitpoint_warn;
	setting.data = 0;
	Setting_Add(g_setting, &setting);

	setting.name = "use_sound";
	setting.desc = "Play sound effects";
	setting.proc = SettingProc_bool;
	setting.data = (void *) &use_sound;
	Setting_Add(g_setting, &setting);

	setting.name = "allow_animation";
	setting.desc = "Allow animation";
	setting.proc = SettingProc_allow_animation;
	setting.data = (void *) &allow_animation;
	Setting_Add(g_setting, &setting);

#if defined(SANGBANDTK)
	{
		static struct { cptr name; cptr desc; int opt; } sang_aliases[] = {
			{ "birth_auto_roller", "Generate character using autoroller", OPT_birth_autoroll },
			{ "birth_ironman", "Play in Ironman mode", OPT_ironman_play },
			{ "smart_cheat", "Monsters exploit your weaknesses", OPT_birth_smart_cheat },
			{ "auto_haggle", "Auto-haggle in stores", OPT_never_haggle },
			{ "floor_query_flag", "Prompt for floor item selection", OPT_query_floor },
			{ "view_perma_grids", "Map remembers all perma-lit grids", OPT_remember_seen_grids },
			{ "view_torch_grids", "Map remembers all torch-lit grids", OPT_torch_light },
			{ "hilite_player", "Hilite the player with the cursor", OPT_highlight_player },
			{ NULL, NULL, 0 }
		};
		int j, dummy_idx;
		for (j = 0; sang_aliases[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) sang_aliases[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = sang_aliases[j].name;
			setting.desc = sang_aliases[j].desc;
			setting.proc = SettingProc_opt;
			setting.data = (void *) sang_aliases[j].opt;
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}
#endif /* SANGBANDTK */

#if defined(GUMBANDTK)
	{
		static struct { cptr name; cptr desc; bool *var; } gum_real[] = {
			{ "easy_floor", "Display floor stacks in a list", &easy_floor },
			{ "point_based", "Generate character using a point system", &point_based },
			{ "autoroller", "Use autoroller for character creation", &autoroller },
			{ NULL, NULL, NULL }
		};
		int j, dummy_idx;
		for (j = 0; gum_real[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) gum_real[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = gum_real[j].name;
			setting.desc = gum_real[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) gum_real[j].var;
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}
#endif /* GUMBANDTK */

#if defined(CTHANGBANDTK)
	{
		static struct { cptr name; cptr desc; bool *var; } cth_real[] = {
			{ "autoroller", "Use autoroller for character creation", &use_autoroller },
			{ "maximize_mode", "Maximize advantages and disadvantages", &maximise_mode },
			{ "point_based", "Generate character using a point system", &point_based },
			{ "easy_floor", "Display floor stacks in a list", &easy_floor },
			{ NULL, NULL, NULL }
		};
		int j, dummy_idx;
		for (j = 0; cth_real[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) cth_real[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = cth_real[j].name;
			setting.desc = cth_real[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) cth_real[j].var;
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}
#endif /* CTHANGBANDTK */

#if defined(OANGBANDTK)
	setting.name = "autosave";
	setting.desc = "Timed autosave";
	setting.proc = SettingProc_bool;
	setting.data = (void *) &autosave;
	Setting_Add(g_setting, &setting);

	setting.name = "autosave_freq";
	setting.desc = "Timed autosave frequency";
	setting.proc = SettingProc_autosave_freq;
	setting.data = 0;
	Setting_Add(g_setting, &setting);

	{
		int dummy_idx;
		if (Setting_FindByName(g_setting, "cheat_peek", &dummy_idx) != TCL_OK)
		{
			setting.name = "cheat_peek";
			setting.desc = "Cheat: Peek into object creation";
			setting.proc = SettingProc_cheat;
			setting.data = (void *) 0;
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}
#endif /* OANGBANDTK */

#if defined(ZANGBANDTK)
#if LDL_OPT_STYLE == LDL_OPT_STYLE_Z262
	{
		static struct { cptr name; cptr desc; void *var; } z262_real_vars[] = {
			{ "autosave_l", "Autosave when entering new levels", (void *) &autosave_l },
			{ "autosave_t", "Timed autosave", (void *) &autosave_t },
			{ "cheat_peek", "Peek into object creation", (void *) &cheat_peek },
			{ "cheat_hear", "Peek into monster creation", (void *) &cheat_hear },
			{ "cheat_room", "Peek into dungeon creation", (void *) &cheat_room },
			{ "cheat_xtra", "Peek into something else", (void *) &cheat_xtra },
			{ "cheat_know", "Know complete monster info", (void *) &cheat_know },
			{ "cheat_live", "Allow player to avoid death", (void *) &cheat_live },
			{ "pickup_similar", "Pick up items similar to those in pack", (void *) &pickup_similar },
			{ "verify_mana", "Verify mana before casting", (void *) &verify_mana },
			{ NULL, NULL, NULL }
		};
		int j, dummy_idx;
		for (j = 0; z262_real_vars[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) z262_real_vars[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = z262_real_vars[j].name;
			setting.desc = z262_real_vars[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = z262_real_vars[j].var;
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}
#else
	setting.name = "autosave_l";
	setting.desc = "Autosave when entering new levels";
	setting.proc = SettingProc_bool;
	setting.data = (void *) &autosave_l;
	Setting_Add(g_setting, &setting);

	setting.name = "autosave_t";
	setting.desc = "Timed autosave";
	setting.proc = SettingProc_bool;
	setting.data = (void *) &autosave_t;
	Setting_Add(g_setting, &setting);
#endif /* LDL_OPT_STYLE_Z262 */

	setting.name = "autosave_freq";
	setting.desc = "Timed autosave frequency";
	setting.proc = SettingProc_autosave_freq;
	setting.data = 0;
	Setting_Add(g_setting, &setting);
#endif /* ZANGBANDTK */

#if LDL_OPT_STYLE == LDL_OPT_STYLE_OP_PTR || LDL_OPT_STYLE == LDL_OPT_STYLE_Z240
	for (i = 0; i < CHEAT_MAX; i++)
	{
#if LDL_OPT_STYLE == LDL_OPT_STYLE_OP_PTR
		setting.name = option_text[OPT_CHEAT+i];
		setting.desc = option_desc[OPT_CHEAT+i];
#else
		setting.name = cheat_info[i].o_text;
		setting.desc = cheat_info[i].o_desc;
#endif
		setting.proc = SettingProc_cheat;
		setting.data = (void *) i;

		if (!setting.name || !setting.name[0] || setting.name[0] == ' ')
			continue;

		Setting_Add(g_setting, &setting);
	}
#endif /* LDL_OPT_STYLE_OP_PTR || LDL_OPT_STYLE_Z240 */

	/*
	 * Unified fallback table for shared Tk UI options not natively exposed
	 * by a given variant. Registered only if not already provided above,
	 * ensuring keyword_setting[] and <Setting-*> bindings always work.
	 */
	{
		static struct { cptr name; cptr desc; bool val; } ldl_compat_defaults[] = {
			{ "adult_maximize", "Maximize advantages and disadvantages", TRUE },
			{ "adult_preserve", "Preserve artifacts", TRUE },
			{ "alert_failure", "Alert user to various failures", FALSE },
			{ "alert_hitpoint", "Alert user to critical hitpoints", FALSE },
			{ "allow_quantity", "Allow quantity specification", TRUE },
			{ "always_pickup", "Pick things up by default", FALSE },
			{ "always_repeat", "Repeat obvious commands", TRUE },
			{ "always_show_list", "Always show lists of items", FALSE },
			{ "always_small_levels", "Always create unusually small dungeon levels", FALSE },
			{ "auto_destroy", "No query to destroy known worthless items", FALSE },
			{ "auto_haggle", "Auto-haggle in stores", TRUE },
			{ "auto_more", "Automatically clear -more- prompts", FALSE },
			{ "auto_notes", "Automatically take notes", FALSE },
			{ "auto_scum", "Auto-scum for good levels", FALSE },
			{ "autoroller", "Use autoroller for character creation", FALSE },
			{ "avoid_abort", "Avoid checking for user abort", FALSE },
			{ "avoid_other", "Avoid processing special colors", FALSE },
			{ "birth_auto_roller", "Generate character using autoroller", FALSE },
			{ "birth_ironman", "Play in Ironman mode", FALSE },
			{ "birth_maximize", "Maximize advantages and disadvantages", TRUE },
			{ "birth_no_artifacts", "Restrict creation of artifacts", FALSE },
			{ "birth_no_stores", "Restrict the use of stores/home", FALSE },
			{ "birth_point_based", "Generate character using a point system", FALSE },
			{ "birth_preserve", "Preserve artifacts", TRUE },
			{ "birth_rand_artifacts", "Randomize some of the artifacts", FALSE },
			{ "carry_query_flag", "Prompt before picking things up", FALSE },
			{ "cheat_hear", "Peek into monster creation", FALSE },
			{ "cheat_live", "Allow player to avoid death", FALSE },
			{ "cheat_peek", "Peek into object creation", FALSE },
			{ "cheat_room", "Peek into dungeon creation", FALSE },
			{ "cheat_xtra", "Peek into something else", FALSE },
			{ "compress_savefile", "Compress messages in savefiles", TRUE },
			{ "confirm_stairs", "Prompt before exiting a dungeon level", FALSE },
			{ "confirm_wear", "Confirm before putting on known cursed items", TRUE },
			{ "depth_in_feet", "Show dungeon level in feet", TRUE },
			{ "disturb_minor", "Disturb whenever boring things happen", TRUE },
			{ "disturb_move", "Disturb whenever any monster moves", TRUE },
			{ "disturb_near", "Disturb whenever viewable monster moves", TRUE },
			{ "disturb_other", "Disturb whenever various things happen", FALSE },
			{ "disturb_panel", "Disturb whenever map panel changes", TRUE },
			{ "disturb_pets", "Disturb whenever visible pets move", FALSE },
			{ "disturb_state", "Disturb whenever player state changes", TRUE },
			{ "disturb_trap_detect", "Disturb when leaving trap detected area", FALSE },
			{ "dungeon_align", "Generate dungeons with aligned rooms", TRUE },
			{ "dungeon_stair", "Generate dungeons with connected stairs", TRUE },
			{ "easy_alter", "Open/disarm/tunnel by walking into grid", TRUE },
			{ "easy_floor", "Display floor stacks in a list", FALSE },
			{ "easy_open", "Open/close/disarm without direction", TRUE },
			{ "easy_ring", "Easy ring wearing", TRUE },
			{ "easy_sense", "Automatically sense objects", TRUE },
			{ "expand_list", "Expand the power of the list commands", TRUE },
			{ "expand_look", "Expand the power of the look command", TRUE },
			{ "fast_flow", "Fast monster flow", FALSE },
			{ "floor_query_flag", "Prompt for floor item selection", FALSE },
			{ "flow_by_smell", "Monsters track by smell", FALSE },
			{ "flow_by_sound", "Monsters track by sound", FALSE },
			{ "flush_command", "Flush input before every command", FALSE },
			{ "flush_disturb", "Flush input whenever disturbed", FALSE },
			{ "flush_failure", "Flush input on various failures", TRUE },
			{ "fresh_after", "Flush output after every command", FALSE },
			{ "fresh_before", "Flush output before every command", TRUE },
			{ "fresh_message", "Flush output after every message", FALSE },
			{ "hidden_player", "Hide player symbol when running", FALSE },
			{ "hilite_player", "Hilite the player with the cursor", FALSE },
			{ "ironman_autoscum", "Ironman autoscum", FALSE },
			{ "ironman_downward", "Ironman downward", FALSE },
			{ "ironman_empty_levels", "Ironman empty levels", FALSE },
			{ "ironman_hard_quests", "Ironman hard quests", FALSE },
			{ "ironman_nightmare", "Ironman nightmare", FALSE },
			{ "ironman_rooms", "Ironman rooms", FALSE },
			{ "ironman_shops", "Ironman shops", FALSE },
			{ "ironman_small_levels", "Ironman small levels", FALSE },
			{ "lite_town", "Use lite town without wilderness", FALSE },
			{ "maximize_mode", "Maximize advantages and disadvantages", TRUE },
			{ "munchkin_death", "Allow player to avoid death", FALSE },
			{ "other_query_flag", "Prompt for various information", FALSE },
			{ "pickup_similar", "Pick up items similar to those in pack", FALSE },
			{ "pillar_tunnels", "Create tunnels with pillars", FALSE },
			{ "plain_descriptions", "Plain object descriptions", FALSE },
			{ "plain_savefile", "Plain savefile format", FALSE },
			{ "point_based", "Generate character using a point system", FALSE },
			{ "powerup_home", "Powerup home", FALSE },
			{ "preserve_mode", "Preserve artifacts", TRUE },
			{ "query_floor", "Prompt for floor item selection", FALSE },
			{ "quick_messages", "Activate quick messages", FALSE },
			{ "remember_recall", "Remember deepest dungeon depth", TRUE },
			{ "ring_bell", "Audible bell (on errors, etc)", TRUE },
			{ "rogue_like_commands", "Rogue-like commands", FALSE },
			{ "run_cut_corners", "When running, cut corners", TRUE },
			{ "run_ignore_doors", "When running, ignore open doors", TRUE },
			{ "run_ignore_stairs", "When running, ignore stairs", TRUE },
			{ "run_use_corners", "When running, use corners", TRUE },
			{ "show_choices", "Show choices in certain sub-windows", FALSE },
			{ "show_details", "Show details in certain sub-windows", TRUE },
#if !defined(ZANGBANDTK)
			/* ZAngbandTk owns <Setting-show_flavors> dynamically in value-manager.tcl */
			{ "show_flavors", "Show flavors in object descriptions", TRUE },
#endif
			{ "show_labels", "Show labels in object listings", TRUE },
			{ "show_weights", "Show weights in object listings", TRUE },
			{ "smart_cheat", "Monsters exploit players weaknesses", FALSE },
			{ "smart_learn", "Monsters learn from their mistakes", FALSE },
			{ "smart_monsters", "Monsters learn from their mistakes", FALSE },
			{ "smart_packs", "Monsters act smarter in groups", FALSE },
			{ "stack_force_costs", "Merge discounts when stacking", TRUE },
			{ "stack_force_notes", "Merge inscriptions when stacking", TRUE },
			{ "stupid_monsters", "Monsters behave stupidly", FALSE },
			{ "take_notes", "Allow taking notes", FALSE },
			{ "terrain_streams", "Terrain streams", FALSE },
			{ "testing_carry", "Allow monsters to carry objects", TRUE },
			{ "use_color", "Use color if possible", TRUE },
			{ "use_command", "Allow unified use command", FALSE },
			{ "use_metric", "Use metric weights", FALSE },
			{ "use_old_target", "Use old target by default", FALSE },
			{ "vanilla_town", "Use vanilla town", FALSE },
			{ "verify_destroy", "Verify destruction of objects", TRUE },
			{ "verify_destroy_junk", "Verify destruction of junk", FALSE },
			{ "verify_leave_quest", "Verify leaving a quest level", TRUE },
			{ "verify_mana", "Verify mana before casting", TRUE },
			{ "verify_special", "Verify use of special commands", TRUE },
			{ "view_bright_lite", "Use special colors for field of view", FALSE },
			{ "view_granite_lite", "Use special colors for wall grids", FALSE },
			{ "view_perma_grids", "Map remembers all perma-lit grids", TRUE },
			{ "view_reduce_lite", "Reduce lite-radius when running", FALSE },
			{ "view_reduce_view", "Reduce view-radius in town", FALSE },
			{ "view_special_lite", "Use special colors for floor grids", FALSE },
			{ "view_torch_grids", "Map remembers all torch-lit grids", FALSE },
			{ "view_yellow_lite", "Use special colors for torch-lit grids", FALSE },
			{ "wear_confirm", "Confirm before putting on known cursed items", TRUE },
			{ "wilderness_mode", "Use wilderness mode", TRUE },
			{ NULL, NULL, FALSE }
		};
		int j, dummy_idx;
		for (j = 0; ldl_compat_defaults[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) ldl_compat_defaults[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = ldl_compat_defaults[j].name;
			setting.desc = ldl_compat_defaults[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) &ldl_compat_defaults[j].val;
			setting.is_compat = TRUE;
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}

	/*
	 * Create a list of setting keywords for use with bind.c stuff.
	 */
	group = (SettingGroup *) g_setting;
	C_MAKE(keyword_setting, group->count + 1, cptr);
	for (i = 0; i < group->count; i++)
	{
		keyword_setting[i] = group->setting[i].name;
	}
	keyword_setting[i] = NULL;
}

void settings_exit(void)
{
	while (g_dyn_compat_head)
	{
		DynCompatSetting *next = g_dyn_compat_head->next;
		Tcl_FreeDebug(g_dyn_compat_head->name);
		Tcl_FreeDebug(g_dyn_compat_head);
		g_dyn_compat_head = next;
	}
	if (g_setting)
	{
		SettingGroup *group = (SettingGroup *) g_setting;
		Tcl_FreeDebug(group->setting);
		Tcl_FreeDebug(group);
	}
}

void Bind_Option(const char *name, int value)
{
	int index;

	if (Setting_FindByName(g_setting, (char *) name, &index) == TCL_OK)
	{
		SettingGroup *group = (SettingGroup *) g_setting;
		Bind_Setting(group->setting[index].detail, value);
	}
}

#ifdef ALLOW_BORG

/* Setting callback for Borg delay_factor */
static int SettingProc_borg_delay_factor(SettingParam *param)
{
	Tcl_Interp *interp = param->interp;
	Tcl_Obj **objv = param->objv;

	byte *var = (byte *) param->setting->data;
	int value;
	
	switch (param->cmd)
	{
		case SETTING_GET:
			IntResult(interp, (*var));
			break;
		case SETTING_DEFAULT:
			break;
		case SETTING_SET:
			if (Tcl_GetIntFromObj(interp, objv[0], &value) != TCL_OK)
			{
				return TCL_ERROR;
			}
			if (value < 0 || value > 9) value = 9;
			(*var) = value;
			break;
	}

	return TCL_OK;
}

ClientData borg_init_settings(SettingType *settings)
{
	SettingGroupToken token = Setting_Init(g_interp);
	SettingGroup *group = (SettingGroup *) token;
	int i;

	for (i = 0; settings[i].name; ++i)
	{
		if (streq(settings[i].name, "delay_factor"))
			settings[i].proc = SettingProc_borg_delay_factor;
		else
			settings[i].proc = SettingProc_bool;
		Setting_Add(token, &settings[i]);

		/* Hack -- See SettingProc_bool() */
		group->setting[i].detail = -1;
	}
	return token;
}

#endif /* ALLOW_BORG */

