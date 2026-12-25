/* File: borg_ldl.c — Modular LDLBorg adapter for ZAngbandTk 2.4.0 */

#define BORG_VARIANT_LABEL "ZAngbandTk 2.4.0"
#define BORG_ACTION_KEYS   "U"
#define BORG_PY            ((int)py)
#define BORG_PX            ((int)px)
#define BORG_DEPTH         ((int)dun_level)
#define BORG_MAX_Y         cur_hgt
#define BORG_MAX_X         cur_wid
#define BORG_FEAT(y,x)     (cave[(y)][(x)].feat)
#define BORG_MIDX(y,x)     (cave[(y)][(x)].m_idx)
#define BORG_OIDX(y,x)     (cave[(y)][(x)].o_idx)
#define BORG_IS_DEAD       (death)
#define BORG_DIED_FROM     (died_from)
#define BORG_PLAYER_NAME   (player_name)
#define BORG_RACE_NAME     (rp_ptr ? rp_ptr->title : "Unknown")
#define BORG_MAX_LEV       ((int)p_ptr->max_plv)
#define BORG_MAX_DEPTH     ((int)p_ptr->max_dlv)

#include "borg_ldl_core.h"
