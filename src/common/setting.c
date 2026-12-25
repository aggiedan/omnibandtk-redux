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


#if defined(OANGBANDTK) || defined(ZANGBANDTK)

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

#endif /* OANGBANDTK, ZANGBANDTK */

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

#if defined(DRANGBANDTK) || defined(ANGBANDTK283)
#define cheat_variable(i) p_ptr->cheat[i]
#elif defined(EYANGBANDTK)
#define cheat_variable(i) op_ptr->opt_cheat[i]
#elif defined(ANGBANDTK) || defined(KANGBANDTK) || defined(OANGBANDTK)
#define cheat_variable(i) op_ptr->opt[OPT_CHEAT+i]
#endif /* ANGBANDTK, KANGBANDTK */
#if defined(ZANGBANDTK)
#if defined(ZANGBAND_262)
#define cheat_variable(i) p_ptr->options[i]
#else
#define cheat_variable(i) (*cheat_info[i].o_var)
#endif
#endif /* ZANGBANDTK */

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
#if defined(DRANGBANDTK) || defined(ANGBANDTK283)
			if (p_ptr->cheat[index])
			{
				p_ptr->noscore |= (1 << index);
			}
#elif defined(EYANGBANDTK)
			if (op_ptr->opt_cheat[index])
			{
				op_ptr->opt_score[index] = TRUE;
			}
#elif defined(ANGBANDTK) || defined(KANGBANDTK) || defined(OANGBANDTK)
			if (op_ptr->opt[OPT_CHEAT+index])
			{
				op_ptr->opt[OPT_SCORE+index] = TRUE;
			}
#endif /* ANGBANDTK, KANGBANDTK */
#if defined(ZANGBANDTK)
#if defined(ZANGBAND_262)
			if (value) p_ptr->noscore |= 0x00FF;
#else
			noscore |= (cheat_info[index].o_set * 256 +
				cheat_info[index].o_bit);
#endif
#endif /* ZANGBANDTK */
			Bind_Setting(param->setting->detail, value);
			break;
	}

	return TCL_OK;
}

#if defined(ANGBANDTK) || defined(KANGBANDTK) || defined(OANGBANDTK)
#define option_variable(i) op_ptr->opt[i]
#endif /* ANGBANDTK, KANGBANDTK, OANGBANDTK */
#if defined(ZANGBANDTK)
#if defined(ZANGBAND_262)
#define option_variable(i) option_info[i].o_val
#else
#define option_variable(i) (*option_info[i].o_var)
#endif
#endif /* ZANGBANDTK */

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

int Setting_FromObj(SettingGroupToken token, SettingType **settingPtrPtr,
	Tcl_Obj *nameObjPtr)
{
	SettingGroup *group = (SettingGroup *) token;
	char *t;
	int settingIndex;

	t = Tcl_GetString(nameObjPtr);
	if (Setting_FindByName(token, t, &settingIndex) != TCL_OK)
	{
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
	static CONST char *cmdOptions[] = {"default", "desc", "set", NULL};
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

#if defined(ZANGBANDTK) && !defined(ZANGBAND_262)
	verify_option_table();
#endif

	/* Allocate the game settings master */
	g_setting = Setting_Init(g_interp);

#if defined(EYANGBANDTK)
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
#elif defined(DRANGBANDTK) || defined(ANGBANDTK283)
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
		static bool drang_compat_val[19] = {
			FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,
			FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,
			TRUE, TRUE, FALSE, FALSE, FALSE, FALSE
		};
		static struct { cptr name; cptr desc; bool *var; } drang_compat[] = {
#if defined(ANGBANDTK283)
			{"easy_floor", "Display floor stacks in a list", &ang283_easy_floor},
			{"birth_point_based", "Generate character using a point system", &ang283_point_based},
			{"birth_auto_roller", "Generate character using autoroller", &ang283_auto_roller},
#else
			{"easy_floor", "Display floor stacks in a list", &drang_easy_floor},
			{"birth_point_based", "Generate character using a point system", &drang_point_based},
			{"birth_auto_roller", "Generate character using autoroller", &drang_auto_roller},
#endif
			{"birth_maximize", "Maximize advantages and disadvantages", &drang_compat_val[13]},
			{"birth_preserve", "Preserve artifacts", &drang_compat_val[14]},
			{"birth_ironman", "Play in Ironman mode", &drang_compat_val[15]},
			{"birth_no_stores", "Restrict the use of stores/home", &drang_compat_val[16]},
			{"birth_no_artifacts", "Restrict creation of artifacts", &drang_compat_val[17]},
			{"birth_rand_artifacts", "Randomize some of the artifacts", &drang_compat_val[18]},
			{"auto_more", "Automatically clear '-more-' prompts", &drang_compat_val[0]},
			{"verify_mana", "Verify spell cast with insufficient mana", &drang_compat_val[1]},
			{"easy_ring", "Easy ring wearing", &drang_compat_val[2]},
			{"easy_open", "Open/disarm/close without direction", &drang_compat_val[3]},
			{"easy_alter", "Open/disarm doors/traps on movement", &drang_compat_val[4]},
			{"easy_sense", "Easy item sensing", &drang_compat_val[5]},
			{"pickup_similar", "Pick up items similar to those in pack", &drang_compat_val[6]},
			{"remember_recall", "Remember Word of Recall depth", &drang_compat_val[7]},
#if !defined(ANGBANDTK283)
			{"smart_learn", "Monsters learn from their mistakes", &drang_compat_val[8]},
#endif
			{"smart_monsters", "Monsters behave stupidly", &drang_compat_val[9]},
			{"smart_packs", "Monsters act smarter in groups", &drang_compat_val[10]},
			{"verify_destroy_junk", "Verify destruction of worthless items", &drang_compat_val[11]},
			{NULL, NULL, NULL}
		};
		for (i = 0; drang_compat[i].name; i++)
		{
			setting.name = drang_compat[i].name;
			setting.desc = drang_compat[i].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) drang_compat[i].var;
			Setting_Add(g_setting, &setting);
		}
	}
#elif defined(ANGBANDTK) || defined(KANGBANDTK) || defined(OANGBANDTK)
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
#endif /* ANGBANDTK, KANGBANDTK, OANGBANDTK */
#if defined(ZANGBANDTK)
#if defined(ZANGBAND_262)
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
#endif /* ZANGBANDTK */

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

#if defined(EYANGBANDTK)
	{
		static struct { cptr name; cptr desc; bool val; } ey_compat[] = {
			{ "pickup_similar", "Pick up items similar to those in pack", FALSE },
			{ "verify_mana", "Verify mana before casting", TRUE },
			{ "remember_recall", "Remember deepest dungeon depth", TRUE },
			{ "easy_sense", "Automatically sense objects", TRUE },
			{ "easy_ring", "Easy ring wearing", TRUE },
			{ "verify_destroy_junk", "Verify destruction of junk", FALSE },
			{ "birth_maximize", "Maximize advantages and disadvantages", TRUE },
			{ "adult_maximize", "Maximize advantages and disadvantages", TRUE },
			{ "birth_preserve", "Preserve artifacts", TRUE },
			{ "adult_preserve", "Preserve artifacts", TRUE },
			{ "birth_point_based", "Generate character using a point system", FALSE },
			{ "birth_auto_roller", "Generate character using autoroller", FALSE },
			{ "easy_floor", "Display floor stacks in a list", FALSE },
			{ "use_old_target", "Use old target by default", FALSE },
			{ "carry_query_flag", "Prompt before picking things up", FALSE },
			{ "quick_messages", "Activate quick messages", FALSE },
			{ "auto_more", "Automatically clear -more- prompts", FALSE },
			{ "ring_bell", "Audible bell (on errors, etc)", TRUE },
			{ "use_color", "Use color if possible", TRUE },
			{ "disturb_move", "Disturb whenever any monster moves", TRUE },
			{ "disturb_near", "Disturb whenever viewable monster moves", TRUE },
			{ "disturb_panel", "Disturb whenever map panel changes", TRUE },
			{ "disturb_state", "Disturb whenever player state changes", TRUE },
			{ "disturb_minor", "Disturb whenever boring things happen", TRUE },
			{ "disturb_other", "Disturb whenever various things happen", FALSE },
			{ "verify_destroy", "Verify destruction of objects", TRUE },
			{ "verify_special", "Verify use of special commands", TRUE },
			{ "allow_quantity", "Allow quantity specification", TRUE },
			{ "auto_haggle", "Auto-haggle in stores", TRUE },
			{ "auto_scum", "Auto-scum for good levels", FALSE },
			{ "expand_look", "Expand the power of the look command", TRUE },
			{ "expand_list", "Expand the power of the list commands", TRUE },
			{ "view_perma_grids", "Map remembers all perma-lit grids", TRUE },
			{ "view_torch_grids", "Map remembers all torch-lit grids", FALSE },
			{ "dungeon_align", "Generate dungeons with aligned rooms", TRUE },
			{ "dungeon_stair", "Generate dungeons with connected stairs", TRUE },
			{ "flow_by_sound", "Monsters track by sound", FALSE },
			{ "flow_by_smell", "Monsters track by smell", FALSE },
			{ "smart_learn", "Monsters learn from their mistakes", FALSE },
			{ "smart_cheat", "Monsters exploit players weaknesses", FALSE },
			{ "view_reduce_lite", "Reduce lite-radius when running", FALSE },
			{ "hidden_player", "Hide player symbol when running", FALSE },
			{ "avoid_abort", "Avoid checking for user abort", FALSE },
			{ "avoid_other", "Avoid processing special colors", FALSE },
			{ "flush_failure", "Flush input on various failures", TRUE },
			{ "flush_disturb", "Flush input whenever disturbed", FALSE },
			{ "flush_command", "Flush input before every command", FALSE },
			{ "fresh_before", "Flush output before every command", TRUE },
			{ "fresh_after", "Flush output after every command", FALSE },
			{ "fresh_message", "Flush output after every message", FALSE },
			{ "compress_savefile", "Compress messages in savefiles", TRUE },
			{ "hilite_player", "Hilite the player with the cursor", FALSE },
			{ "view_yellow_lite", "Use special colors for torch-lit grids", FALSE },
			{ "view_bright_lite", "Use special colors for field of view", FALSE },
			{ "view_granite_lite", "Use special colors for wall grids", FALSE },
			{ "view_special_lite", "Use special colors for floor grids", FALSE },
			{ "easy_open", "Open/close/disarm without direction", TRUE },
			{ "easy_alter", "Open/close/disarm without direction", TRUE },
			{ "show_labels", "Show labels in object listings", TRUE },
			{ "show_weights", "Show weights in object listings", TRUE },
			{ "show_choices", "Show choices in certain sub-windows", TRUE },
			{ "show_details", "Show details in certain sub-windows", TRUE },
			{ "rogue_like_commands", "Rogue-like commands", FALSE },
			{ "always_pickup", "Pick things up by default", FALSE },
			{ "always_repeat", "Repeat obvious commands", TRUE },
			{ "depth_in_feet", "Show dungeon level in feet", TRUE },
			{ "stack_force_notes", "Merge inscriptions when stacking", TRUE },
			{ "stack_force_costs", "Merge discounts when stacking", TRUE },
			{ "show_flavors", "Show flavors in object descriptions", TRUE },
			{ "run_ignore_stairs", "When running, ignore stairs", TRUE },
			{ "run_ignore_doors", "When running, ignore open doors", TRUE },
			{ "run_cut_corners", "When running, cut corners", TRUE },
			{ "run_use_corners", "When running, use corners", TRUE },
			{ "alert_hitpoint", "Alert user to critical hitpoints", FALSE },
			{ "alert_failure", "Alert user to various failures", FALSE },
			{ "plain_descriptions", "Plain object descriptions", FALSE },
			{ "stupid_monsters", "Monsters behave stupidly", FALSE },
			{ "auto_destroy", "No query to destroy known worthless items", FALSE },
			{ "confirm_stairs", "Prompt before exiting a dungeon level", FALSE },
			{ "wear_confirm", "Confirm before putting on known cursed items", TRUE },
			{ "verify_leave_quest", "Verify leaving a quest level", TRUE },
			{ "birth_rand_artifacts", "Randomize some of the artifacts", FALSE },
			{ "smart_monsters", "Monsters learn from their mistakes", FALSE },
			{ "smart_packs", "Monsters act smarter in groups", FALSE },
			{ "cheat_xtra", "Peek into something else", FALSE },
			{ NULL, NULL, FALSE }
		};
		int j, dummy_idx;
		for (j = 0; ey_compat[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) ey_compat[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = ey_compat[j].name;
			setting.desc = ey_compat[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) &ey_compat[j].val;
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}
#endif /* EYANGBANDTK */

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
		static struct { cptr name; cptr desc; bool val; } sang_compat[] = {
			{ "birth_point_based", "Generate character using a point system", FALSE },
			{ "birth_maximize", "Maximize advantages and disadvantages", TRUE },
			{ "adult_maximize", "Maximize advantages and disadvantages", TRUE },
			{ "birth_preserve", "Preserve artifacts", TRUE },
			{ "adult_preserve", "Preserve artifacts", TRUE },
			{ "birth_rand_artifacts", "Randomize some of the artifacts", FALSE },
			{ "expand_look", "Expand the power of the look command", TRUE },
			{ "expand_list", "Expand the power of the list commands", TRUE },
			{ "always_repeat", "Repeat obvious commands", TRUE },
			{ "easy_floor", "Display floor stacks in a list", FALSE },
			{ "easy_open", "Open/close/disarm without direction", TRUE },
			{ "easy_alter", "Open/close/disarm without direction", TRUE },
			{ "auto_scum", "Auto-scum for good levels", FALSE },
			{ "dungeon_align", "Generate dungeons with aligned rooms", TRUE },
			{ "dungeon_stair", "Generate dungeons with connected stairs", TRUE },
			{ "remember_recall", "Remember deepest dungeon depth", TRUE },
			{ "flow_by_sound", "Monsters track by sound", FALSE },
			{ "flow_by_smell", "Monsters track by smell", FALSE },
			{ "smart_learn", "Monsters learn from their mistakes", FALSE },
			{ "smart_monsters", "Monsters learn from their mistakes", FALSE },
			{ "smart_packs", "Monsters act smarter in groups", FALSE },
			{ "pickup_similar", "Pick up items similar to those in pack", FALSE },
			{ "easy_sense", "Automatically sense objects", TRUE },
			{ "carry_query_flag", "Prompt before picking things up", FALSE },
			{ "auto_more", "Automatically clear -more- prompts", FALSE },
			{ "alert_failure", "Alert user to various failures", FALSE },
			{ "verify_destroy_junk", "Verify destruction of junk", FALSE },
			{ "verify_special", "Verify use of special commands", TRUE },
			{ "verify_mana", "Verify mana before casting", TRUE },
			{ "easy_ring", "Easy ring wearing", TRUE },
			{ "show_details", "Show details in certain sub-windows", TRUE },
			{ "show_choices", "Show choices in certain sub-windows", FALSE },
			{ "run_use_corners", "When running, use corners", TRUE },
			{ "disturb_near", "Disturb whenever viewable monster moves", TRUE },
			{ "disturb_other", "Disturb whenever various things happen", FALSE },
			{ "view_reduce_lite", "Reduce lite-radius when running", FALSE },
			{ "avoid_abort", "Avoid checking for user abort", FALSE },
			{ "fresh_before", "Flush output before every command", TRUE },
			{ "compress_savefile", "Compress messages in savefiles", TRUE },
			{ "other_query_flag", "Prompt for various information", FALSE },
			{ "auto_destroy", "No query to destroy known worthless items", FALSE },
			{ "cheat_peek", "Peek into object creation", FALSE },
			{ "cheat_hear", "Peek into monster creation", FALSE },
			{ "cheat_room", "Peek into dungeon creation", FALSE },
			{ "cheat_xtra", "Peek into something else", FALSE },
			{ "cheat_live", "Allow player to avoid death", FALSE },
			{ NULL, NULL, FALSE }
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
		for (j = 0; sang_compat[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) sang_compat[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = sang_compat[j].name;
			setting.desc = sang_compat[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) &sang_compat[j].val;
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}
#endif /* SANGBANDTK */

#if defined(STEAMBANDTK)
	{
		static struct { cptr name; cptr desc; bool val; } steam_compat[] = {
			{ "birth_point_based", "Generate character using a point system", FALSE },
			{ "birth_auto_roller", "Generate character using autoroller", FALSE },
			{ "birth_maximize", "Maximize advantages and disadvantages", TRUE },
			{ "birth_rand_artifacts", "Randomize some of the artifacts", FALSE },
			{ "always_repeat", "Repeat obvious commands", TRUE },
			{ "auto_scum", "Auto-scum for good levels", FALSE },
			{ "remember_recall", "Remember deepest dungeon depth", TRUE },
			{ "flow_by_sound", "Monsters track by sound", FALSE },
			{ "flow_by_smell", "Monsters track by smell", FALSE },
			{ "smart_learn", "Monsters learn from their mistakes", FALSE },
			{ "smart_monsters", "Monsters learn from their mistakes", FALSE },
			{ "smart_packs", "Monsters act smarter in groups", FALSE },
			{ "pickup_similar", "Pick up items similar to those in pack", FALSE },
			{ "stack_force_notes", "Merge inscriptions when stacking", TRUE },
			{ "stack_force_costs", "Merge discounts when stacking", TRUE },
			{ "easy_sense", "Automatically sense objects", TRUE },
			{ "verify_destroy_junk", "Verify destruction of junk", FALSE },
			{ "verify_mana", "Verify mana before casting", TRUE },
			{ "easy_ring", "Easy ring wearing", TRUE },
			{ NULL, NULL, FALSE }
		};
		int j, dummy_idx;
		for (j = 0; steam_compat[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) steam_compat[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = steam_compat[j].name;
			setting.desc = steam_compat[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) &steam_compat[j].val;
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}
#endif /* STEAMBANDTK */

#if defined(EASYBANDTK) || defined(PSIANGBANDTK)
	{
		static struct { cptr name; cptr desc; bool val; } v292_compat[] = {
			{ "birth_rand_artifacts", "Randomize some of the artifacts", FALSE },
			{ "remember_recall", "Remember deepest dungeon depth", TRUE },
			{ "pickup_similar", "Pick up items similar to those in pack", FALSE },
			{ "easy_sense", "Automatically sense objects", TRUE },
			{ "verify_destroy_junk", "Verify destruction of junk", FALSE },
			{ "verify_mana", "Verify mana before casting", TRUE },
			{ "easy_ring", "Easy ring wearing", TRUE },
			{ NULL, NULL, FALSE }
		};
		int j, dummy_idx;
		for (j = 0; v292_compat[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) v292_compat[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = v292_compat[j].name;
			setting.desc = v292_compat[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) &v292_compat[j].val;
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}
#endif /* EASYBANDTK || PSIANGBANDTK */

#if defined(GUMBANDTK)
	{
		static struct { cptr name; cptr desc; bool *var; bool val; } gum_compat[] = {
			{ "easy_floor", "Display floor stacks in a list", &easy_floor, FALSE },
			{ "point_based", "Generate character using a point system", &point_based, FALSE },
			{ "autoroller", "Use autoroller for character creation", &autoroller, TRUE },
			{ "maximize_mode", "Maximize advantages and disadvantages", NULL, TRUE },
			{ "preserve_mode", "Preserve artifacts", NULL, TRUE },
			{ "ironman_shops", "Ironman shops", NULL, FALSE },
			{ "ironman_small_levels", "Ironman small levels", NULL, FALSE },
			{ "ironman_downward", "Ironman downward", NULL, FALSE },
			{ "ironman_autoscum", "Ironman autoscum", NULL, FALSE },
			{ "ironman_hard_quests", "Ironman hard quests", NULL, FALSE },
			{ "ironman_empty_levels", "Ironman empty levels", NULL, FALSE },
			{ "ironman_rooms", "Ironman rooms", NULL, FALSE },
			{ "ironman_nightmare", "Ironman nightmare", NULL, FALSE },
			{ "lite_town", "Use lite town", NULL, FALSE },
			{ "vanilla_town", "Use vanilla town", NULL, FALSE },
			{ "terrain_streams", "Terrain streams", NULL, FALSE },
			{ "munchkin_death", "Allow player to avoid death", NULL, FALSE },
			{ "easy_alter", "Open/disarm/tunnel by walking into grid", NULL, TRUE },
			{ "use_command", "Allow unified use command", NULL, FALSE },
			{ "always_small_levels", "Always create unusually small dungeon levels", NULL, FALSE },
			{ "pillar_tunnels", "Create tunnels with pillars", NULL, FALSE },
			{ "remember_recall", "Remember deepest dungeon depth", NULL, TRUE },
			{ "pickup_similar", "Pick up items similar to those in pack", NULL, FALSE },
			{ "easy_sense", "Automatically sense objects", NULL, TRUE },
			{ "confirm_wear", "Confirm before putting on known cursed items", NULL, TRUE },
			{ "verify_mana", "Verify mana before casting", NULL, TRUE },
			{ "take_notes", "Allow taking notes", NULL, FALSE },
			{ "auto_notes", "Automatically take notes", NULL, FALSE },
			{ NULL, NULL, NULL, FALSE }
		};
		int j, dummy_idx;
		for (j = 0; gum_compat[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) gum_compat[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = gum_compat[j].name;
			setting.desc = gum_compat[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) (gum_compat[j].var ? gum_compat[j].var : &gum_compat[j].val);
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}
#endif /* GUMBANDTK */

#if defined(ANIMEBANDTK)
	{
		static struct { cptr name; cptr desc; bool val; } anime_compat[] = {
			{ "pickup_similar", "Pick up items similar to those in pack", FALSE },
			{ "verify_mana", "Verify mana before casting", TRUE },
			{ "remember_recall", "Remember deepest dungeon depth", TRUE },
			{ "easy_sense", "Automatically sense objects", TRUE },
			{ "easy_ring", "Easy ring wearing", TRUE },
			{ "verify_destroy_junk", "Verify destruction of junk", FALSE },
			{ NULL, NULL, FALSE }
		};
		int j, dummy_idx;
		for (j = 0; anime_compat[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) anime_compat[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = anime_compat[j].name;
			setting.desc = anime_compat[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) &anime_compat[j].val;
			Setting_Add(g_setting, &setting);
		}
		Tcl_ResetResult(g_interp);
	}
#endif /* ANIMEBANDTK */

#if defined(CTHANGBANDTK)
	{
		static struct { cptr name; cptr desc; bool *var; bool val; } cth_compat[] = {
			{ "autoroller", "Use autoroller for character creation", &use_autoroller, FALSE },
			{ "maximize_mode", "Maximize advantages and disadvantages", &maximise_mode, TRUE },
			{ "point_based", "Generate character using a point system", &point_based, FALSE },
			{ "easy_floor", "Display floor stacks in a list", &easy_floor, FALSE },
			{ "pickup_similar", "Pick up items similar to those in pack", NULL, FALSE },
			{ "verify_mana", "Verify mana before casting", NULL, TRUE },
			{ "remember_recall", "Remember deepest dungeon depth", NULL, TRUE },
			{ "easy_sense", "Automatically sense objects", NULL, TRUE },
			{ "easy_alter", "Open/close/disarm without direction", NULL, FALSE },
			{ "easy_ring", "Easy ring wearing", NULL, TRUE },
			{ "use_command", "Allow unified use command", NULL, FALSE },
			{ "auto_more", "Automatically clear -more- prompts", NULL, FALSE },
			{ "auto_notes", "Automatically take notes", NULL, FALSE },
			{ "take_notes", "Allow taking notes", NULL, FALSE },
			{ "disturb_pets", "Disturb whenever visible pets move", NULL, FALSE },
			{ "disturb_trap_detect", "Disturb when leaving trap detected area", NULL, FALSE },
			{ "floor_query_flag", "Prompt for floor item selection", NULL, FALSE },
			{ "query_floor", "Prompt for floor item selection", NULL, FALSE },
			{ "always_show_list", "Always show lists of items", NULL, FALSE },
			{ "plain_savefile", "Plain savefile format", NULL, FALSE },
			{ "powerup_home", "Powerup home", NULL, FALSE },
			{ "lite_town", "Use lite town", NULL, FALSE },
			{ "vanilla_town", "Use vanilla town", NULL, FALSE },
			{ "terrain_streams", "Terrain streams", NULL, FALSE },
			{ "munchkin_death", "Munchkin death", NULL, FALSE },
			{ "ironman_autoscum", "Ironman autoscum", NULL, FALSE },
			{ "ironman_downward", "Ironman downward", NULL, FALSE },
			{ "ironman_empty_levels", "Ironman empty levels", NULL, FALSE },
			{ "ironman_hard_quests", "Ironman hard quests", NULL, FALSE },
			{ "ironman_nightmare", "Ironman nightmare", NULL, FALSE },
			{ "ironman_rooms", "Ironman rooms", NULL, FALSE },
			{ "ironman_shops", "Ironman shops", NULL, FALSE },
			{ "ironman_small_levels", "Ironman small levels", NULL, FALSE },
			{ "fast_flow", "Fast monster flow", NULL, FALSE },
			{ "smart_packs", "Smart monster packs", NULL, FALSE },
			{ "always_small_levels", "Always create unusually small dungeon levels", NULL, FALSE },
			{ "pillar_tunnels", "Create tunnels with pillars", NULL, FALSE },
			{ "remember_recall", "Remember deepest dungeon depth", NULL, TRUE },
			{ "easy_alter", "Open/disarm/tunnel by walking into grid", NULL, TRUE },
			{ "easy_ring", "Auto-replace rings", NULL, FALSE },
			{ "easy_sense", "Automatically sense objects", NULL, TRUE },
			{ "pickup_similar", "Pick up items similar to those in pack", NULL, FALSE },
			{ "use_command", "Allow unified use command", NULL, FALSE },
			{ "use_metric", "Use metric weights", NULL, FALSE },
			{ "verify_destroy", "Verify destruction of objects", NULL, TRUE },
			{ "verify_destroy_junk", "Verify destruction of junk", NULL, FALSE },
			{ "verify_mana", "Verify mana before casting", NULL, TRUE },
			{ "verify_special", "Verify special commands", NULL, TRUE },
			{ "alert_hitpoint", "Alert user to critical hitpoints", NULL, FALSE },
			{ "show_details", "Show detailed object descriptions", NULL, TRUE },
			{ "allow_quantity", "Allow quantity prompts", NULL, TRUE },
			{ "run_cut_corners", "Cut corners while running", NULL, TRUE },
			{ "run_ignore_doors", "Ignore doors while running", NULL, TRUE },
			{ "run_ignore_stairs", "Ignore stairs while running", NULL, TRUE },
			{ "run_use_corners", "Follow corners while running", NULL, TRUE },
			{ "smart_monsters", "Monsters learn from their mistakes", NULL, FALSE },
			{ "smart_cheat", "Monsters exploit player weaknesses", NULL, FALSE },
			{ "smart_learn", "Monsters learn from their mistakes", NULL, FALSE },
			{ "flow_by_smell", "Monsters follow player scent", NULL, FALSE },
			{ "flow_by_sound", "Monsters follow player sound", NULL, FALSE },
			{ "testing_carry", "Allow monsters to carry objects", NULL, TRUE },
			{ "view_reduce_lite", "Reduce lite-radius when running", NULL, FALSE },
			{ "view_reduce_view", "Reduce view-radius in town", NULL, FALSE },
			{ "wilderness_mode", "Use wilderness mode", NULL, TRUE },
			{ NULL, NULL, NULL, FALSE }
		};
		int j, dummy_idx;
		for (j = 0; cth_compat[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) cth_compat[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = cth_compat[j].name;
			setting.desc = cth_compat[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) (cth_compat[j].var ? cth_compat[j].var : &cth_compat[j].val);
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
		static struct { cptr name; cptr desc; bool val; } o110_compat[] = {
			{ "birth_maximize", "Maximize stats (always enabled in Oangband 1.1.0)", TRUE },
			{ "adult_maximize", "Maximize stats (always enabled in Oangband 1.1.0)", TRUE },
			{ "easy_alter", "Open/disarm/tunnel by walking into grid", TRUE },
			{ "remember_recall", "Remember deepest dungeon depth", TRUE },
			{ "pickup_similar", "Pick up items similar to those in pack", FALSE },
			{ "easy_sense", "Automatically sense objects", TRUE },
			{ "verify_mana", "Verify mana before casting", TRUE },
			{ NULL, NULL, FALSE }
		};
		int j, dummy_idx;
		for (j = 0; o110_compat[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) o110_compat[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = o110_compat[j].name;
			setting.desc = o110_compat[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) &o110_compat[j].val;
			Setting_Add(g_setting, &setting);
		}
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
#if defined(ZANGBAND_262)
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
		static struct { cptr name; cptr desc; bool val; } z262_compat[] = {
			{ "lite_town", "Use 'lite' town without wilderness", FALSE },
			{ "always_small_levels", "Always create unusually small dungeon levels", FALSE },
			{ "show_choices", "Show choices in certain sub-windows", FALSE },
			{ "floor_query_flag", "Prompt for floor items", FALSE },
			{ "use_metric", "Use metric weights", FALSE },
			{ "verify_destroy", "Verify destruction of objects", TRUE },
			{ "verify_destroy_junk", "Verify destruction of junk", FALSE },
			{ "wilderness_mode", "Use wilderness mode", TRUE },
			{ "alert_hitpoint", "Alert user to critical hitpoints", FALSE },
			{ "disturb_pets", "Disturb when visible pets move", FALSE },
			{ "easy_alter", "Open/disarm/tunnel by walking into grid", TRUE },
			{ "easy_sense", "Automatically sense objects", TRUE },
			{ "flow_by_smell", "Monsters follow player scent", FALSE },
			{ "flow_by_sound", "Monsters follow player sound", FALSE },
			{ "pillar_tunnels", "Create tunnels with pillars", FALSE },
			{ "remember_recall", "Remember deepest dungeon depth", TRUE },
			{ "show_details", "Show detailed object descriptions", TRUE },
			{ "smart_cheat", "Monsters exploit player weaknesses", FALSE },
			{ "smart_learn", "Monsters learn from their mistakes", FALSE },
			{ "testing_carry", "Allow monsters to carry objects", TRUE },
			{ "view_reduce_lite", "Reduce lite-radius when running", FALSE },
			{ "view_reduce_view", "Reduce view-radius in town", FALSE },
			{ "munchkin_death", "Allow player to avoid death", FALSE },
			{ NULL, NULL, FALSE }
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
		for (j = 0; z262_compat[j].name; j++)
		{
			if (Setting_FindByName(g_setting, (char *) z262_compat[j].name, &dummy_idx) == TCL_OK)
				continue;
			setting.name = z262_compat[j].name;
			setting.desc = z262_compat[j].desc;
			setting.proc = SettingProc_bool;
			setting.data = (void *) &z262_compat[j].val;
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
#endif /* ZANGBAND_262 */

	setting.name = "autosave_freq";
	setting.desc = "Timed autosave frequency";
	setting.proc = SettingProc_autosave_freq;
	setting.data = 0;
	Setting_Add(g_setting, &setting);
#endif /* ZANGBANDTK */

#if !defined(ZANGBAND_262) && !defined(EYANGBANDTK) && !defined(DRANGBANDTK) && !defined(ANGBANDTK283)
	for (i = 0; i < CHEAT_MAX; i++)
	{
#if defined(ANGBANDTK) || defined(KANGBANDTK) || defined(OANGBANDTK)
		setting.name = option_text[OPT_CHEAT+i];
		setting.desc = option_desc[OPT_CHEAT+i];
#endif /* ANGBANDTK KANGBANDTK, OANGBANDTK */
#if defined(ZANGBANDTK)
		setting.name = cheat_info[i].o_text;
		setting.desc = cheat_info[i].o_desc;
#endif /* ZANGBANDTK */
		setting.proc = SettingProc_cheat;
		setting.data = (void *) i;

		if (!setting.name || !setting.name[0] || setting.name[0] == ' ')
			continue;

		Setting_Add(g_setting, &setting);
	}
#endif /* !ZANGBAND_262 */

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

