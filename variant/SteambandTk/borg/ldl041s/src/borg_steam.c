/* File: borg_steam.c — Modular LDLBorg adapter for SteambandTk 0.4.1 */

#define BORG_VARIANT_LABEL         "SteambandTk 0.4.1"
#define BORG_ACTION_KEYS           "UpP"
#define BORG_CLASS_NAME            (cp_ptr ? (c_name + cp_ptr->name) : "Unknown")
#define BORG_MSG_VERSION(fmt, arg) message_format(MSG_GENERIC, 0, (fmt), (arg))

#include "borg_ldl_core.h"
