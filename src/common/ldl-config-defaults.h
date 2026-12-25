/* File: ldl-config-defaults.h */

/*
 * Purpose: Default capability macro definitions for OmnibandTk variants.
 *
 * Each variant provides its own variant/<Name>/src/ldl-config.h (included
 * before this file via #include <ldl-config.h> in tnb.h) to declare only
 * the capabilities that differ from its base engine family defaults.
 */

#ifndef _INCLUDE_LDL_CONFIG_DEFAULTS_H_
#define _INCLUDE_LDL_CONFIG_DEFAULTS_H_

/* Option / cheat storage styles (LDL_OPT_STYLE) */
#define LDL_OPT_STYLE_OP_PTR 1  /* op_ptr->opt[i], op_ptr->opt[OPT_CHEAT+i] (Angband 2.9.x, K, O, Sang, Steam) */
#define LDL_OPT_STYLE_283    2  /* op_ptr->opt[i], p_ptr->cheat[i] (Angband 2.8.3, Drangband) */
#define LDL_OPT_STYLE_EY     3  /* options[] / options_birth[] / options_cheat[] / options_squelch[] (EyAngband) */
#define LDL_OPT_STYLE_Z240   4  /* (*option_info[i].o_var), (*cheat_info[i].o_var) (ZAngband 2.4.0, Cth, Gum, Disc) */
#define LDL_OPT_STYLE_Z262   5  /* option_info[i].o_val, p_ptr->options[i] (ZAngband 2.6.2, Frazband) */

/* 1 if variant engine calls 1-argument sound(int val) instead of 3-arg sound() */
#ifndef LDL_SOUND_1ARG
#define LDL_SOUND_1ARG 0
#endif

/* 1 if monster lore is stored inside r_info[n] instead of separate l_list[n] */
#ifndef LDL_LORE_IN_R_INFO
#if defined(ZANGBANDTK)
#define LDL_LORE_IN_R_INFO 1
#else
#define LDL_LORE_IN_R_INFO 0
#endif
#endif

/* 1 if monster_lore fields omit the r_ prefix (e.g. OAngband, Sangband) */
#ifndef LDL_LORE_NO_R_PREFIX
#if defined(OANGBANDTK)
#define LDL_LORE_NO_R_PREFIX 1
#else
#define LDL_LORE_NO_R_PREFIX 0
#endif
#endif

/* 1 if engine provides look_mon_desc(char *buf, int m_idx) */
#ifndef LDL_HAS_LOOK_MON_DESC
#if defined(ANGBANDTK) || defined(KANGBANDTK)
#define LDL_HAS_LOOK_MON_DESC 1
#else
#define LDL_HAS_LOOK_MON_DESC 0
#endif
#endif

/* 1 if r_info_flags7[], r_info_flags8[], r_info_flags9[] exist */
#ifndef LDL_HAS_R_FLAGS_789
#if defined(ZANGBANDTK)
#define LDL_HAS_R_FLAGS_789 1
#else
#define LDL_HAS_R_FLAGS_789 0
#endif
#endif

/* 1 if z_info->a_max / f_max / k_max / m_max / o_max / r_max / v_max exist */
#ifndef LDL_HAS_Z_INFO
#if defined(ANGBANDTK) || defined(KANGBANDTK)
#define LDL_HAS_Z_INFO 1
#else
#define LDL_HAS_Z_INFO 0
#endif
#endif

/* 1 if race table uses static race_info[] + MAX_RACES instead of p_info[] + z_info->p_max */
#ifndef LDL_STATIC_RACE_INFO
#if defined(ZANGBANDTK)
#define LDL_STATIC_RACE_INFO 1
#else
#define LDL_STATIC_RACE_INFO 0
#endif
#endif

/* 1 if class table uses static class_info[] + player_title[][] instead of c_info[]/c_name/c_text */
#ifndef LDL_STATIC_CLASS_INFO
#if defined(ZANGBANDTK)
#define LDL_STATIC_CLASS_INFO 1
#else
#define LDL_STATIC_CLASS_INFO 0
#endif
#endif

/* 1 if variant has a skill-based character progression UI (CthAngband, Sangband) */
#ifndef LDL_HAS_SKILLS
#define LDL_HAS_SKILLS 0
#endif

/* 1 if variant is classless (Sangband) */
#ifndef LDL_HAS_CLASSLESS_SKILLS
#define LDL_HAS_CLASSLESS_SKILLS 0
#endif

/* 1 if variant uses town buildings (g_buildingdata: KAngband, ZAngband 2.4.0, Discband) */
#ifndef LDL_HAS_BUILDINGS
#if defined(KANGBANDTK) || (defined(ZANGBANDTK) && !defined(ZANGBAND_262))
#define LDL_HAS_BUILDINGS 1
#else
#define LDL_HAS_BUILDINGS 0
#endif
#endif

/* 1 if variant has full ZAngband subsystems (mutations, mindcraft, powers, pets, wilderness, quests) */
#ifndef LDL_HAS_Z_SUBSYSTEMS
#if defined(ZANGBANDTK)
#define LDL_HAS_Z_SUBSYSTEMS 1
#else
#define LDL_HAS_Z_SUBSYSTEMS 0
#endif
#endif

/* 1 if variant uses ZAngband 2.6.2 area(y,x) + min_hgt/min_wid coordinates */
#ifndef LDL_HAS_Z262_AREA
#if defined(ZANGBAND_262)
#define LDL_HAS_Z262_AREA 1
#else
#define LDL_HAS_Z262_AREA 0
#endif
#endif

/* Option / cheat storage style */
#ifndef LDL_OPT_STYLE
#if defined(ZANGBAND_262)
#define LDL_OPT_STYLE LDL_OPT_STYLE_Z262
#elif defined(ZANGBANDTK)
#define LDL_OPT_STYLE LDL_OPT_STYLE_Z240
#else
#define LDL_OPT_STYLE LDL_OPT_STYLE_OP_PTR
#endif
#endif

/* 1 if store_will_buy() takes non-const object_type * */
#ifndef LDL_STORE_WILL_BUY_NONCONST
#define LDL_STORE_WILL_BUY_NONCONST 0
#endif

/* 1 if autosave_freq variable exists */
#ifndef LDL_HAS_AUTOSAVE_FREQ
#if defined(OANGBANDTK) || defined(ZANGBANDTK)
#define LDL_HAS_AUTOSAVE_FREQ 1
#else
#define LDL_HAS_AUTOSAVE_FREQ 0
#endif
#endif

/* 1 if verify_mana option variable exists in engine */
#ifndef LDL_HAS_VERIFY_MANA
#define LDL_HAS_VERIFY_MANA 1
#endif

/* 1 if variant defines its own keyword_term_color[16] in engine sources */
#ifndef LDL_CUSTOM_KEYWORD_TERM_COLOR
#define LDL_CUSTOM_KEYWORD_TERM_COLOR 0
#endif

/* 1 if variant defines its own macro_delete(int) in engine sources */
#ifndef LDL_CUSTOM_MACRO_DELETE
#define LDL_CUSTOM_MACRO_DELETE 0
#endif

/* 1 if variant defines its own store_cost(object_type *) in engine sources */
#ifndef LDL_CUSTOM_STORE_COST
#define LDL_CUSTOM_STORE_COST 0
#endif

/* 1 if variant defines its own item_tester_hook_cast() and item_tester_hook_study() */
#ifndef LDL_CUSTOM_SPELL_BOOK_HOOKS
#define LDL_CUSTOM_SPELL_BOOK_HOOKS 0
#endif

/* 1 if variant defines its own sense_chance(int *, int *) */
#ifndef LDL_CUSTOM_SENSE_CHANCE
#define LDL_CUSTOM_SENSE_CHANCE 0
#endif

#endif /* _INCLUDE_LDL_CONFIG_DEFAULTS_H_ */
