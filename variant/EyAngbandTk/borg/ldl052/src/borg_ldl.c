/* File: borg_ldl.c — Modular LDLBorg adapter for EyAngbandTk 0.5.2 */

#define BORG_VARIANT_LABEL         "EyAngbandTk 0.5.2"
#define BORG_ACTION_KEYS           "Upy"
#define BORG_CLASS_NAME            (cp_ptr ? (c_name + cp_ptr->name) : "Unknown")
#define BORG_M_MAX                 mon_max
#define BORG_MON_SLEEP(m)          ((m)->sleep)
#define BORG_MSG_VERSION(fmt, arg) message_format(MSG_GENERIC, 0, (fmt), (arg))

#include "borg_ldl_core.h"
