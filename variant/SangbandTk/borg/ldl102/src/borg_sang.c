/* File: borg_sang.c — Modular LDLBorg adapter for SangbandTk 1.0.2 */

#define BORG_VARIANT_LABEL "SangbandTk 1.0.2"
#define BORG_ACTION_KEYS   "Om"
#define BORG_MAX_Y         ((int)dungeon_hgt)
#define BORG_MAX_X         ((int)dungeon_wid)
#define BORG_RACE_NAME     (rp_ptr ? rp_ptr->title : "Unknown")
#define BORG_CLASS_NAME    "Adventurer"
#define BORG_CLEVEL        ((int)p_ptr->power)
#define BORG_MAX_LEV       ((int)p_ptr->power)
#define BORG_MAX_EXP       ((long)p_ptr->exp)

#include "borg_ldl_core.h"
