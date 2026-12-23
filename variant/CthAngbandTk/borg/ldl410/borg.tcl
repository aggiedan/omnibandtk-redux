# File: borg.tcl
# Purpose: author-specific Borg variables and commands (LDLBorg for CthAngband 4.1.0)
#
# Copyright (c) 1997-2000 Tim Baker
# Copyright (c) 2026 Dan Luera (LDLBorg for CthAngbandTk)

namespace eval Borg {

set vSetting [list \
	borg_plays_risky \
	borg_fight_sleeping \
	borg_open_doors \
	borg_pickup_loot \
	borg_auto_equip
]

set vSettingHelp(borg_plays_risky) \
"Allow LDLBorg to dive deeper and stay in combat longer before retreating."

set vSettingHelp(borg_fight_sleeping) \
"Seek out and attack sleeping monsters during exploration."

set vSettingHelp(borg_open_doors) \
"Automatically open closed doors while exploring."

set vSettingHelp(borg_pickup_loot) \
"Walk onto and pick up useful consumables (healing, escapes, food, gold)."

set vSettingHelp(borg_auto_equip) \
"Automatically pick up and wield/wear strictly better weapons, armor, and lights."

}

proc Borg::SettingSet {keyword value} {
	borg setting set $keyword $value
}

proc Borg::SettingGet {keyword} {
	return [borg setting set $keyword]
}

proc Borg::SettingDesc {keyword} {
	return [borg setting desc $keyword]
}
