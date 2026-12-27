/* File: borg_ldl.c — Modular LDLBorg adapter for ZAngbandTk 2.6.2 */

#define BORG_VARIANT_LABEL "ZAngbandTk 2.6.2"
#define BORG_ACTION_KEYS   "U"
#define BORG_MIN_Y         min_hgt
#define BORG_MAX_Y         max_hgt
#define BORG_MIN_X         min_wid
#define BORG_MAX_X         max_wid
#define BORG_FEAT(y,x)     (area((x), (y))->feat)
#define BORG_MIDX(y,x)     (area((x), (y))->m_idx)
#define BORG_OIDX(y,x)     (area((x), (y))->o_idx)
#define BORG_PLAYER_NAME   (player_name)
#define BORG_RACE_NAME     (rp_ptr ? rp_ptr->title : "Unknown")

#include "borg_ldl_core.h"
