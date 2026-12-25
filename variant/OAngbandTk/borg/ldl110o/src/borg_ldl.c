/* File: borg_ldl.c — Modular LDLBorg adapter for OAngbandTk 1.1.0 */

#define BORG_VARIANT_LABEL "OAngbandTk 1.1.0"
#define BORG_ACTION_KEYS   "O]"
#define BORG_RACE_NAME     (rp_ptr ? (rp_name + rp_ptr->name) : "Unknown")
#define BORG_CLASS_NAME    (cp_ptr ? (cp_name + cp_ptr->name) : "Unknown")

#include "borg_ldl_core.h"
