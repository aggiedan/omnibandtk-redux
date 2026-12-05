# File: win98Toolbar.tcl

# Purpose: a row of NSWin98ToolbarButtons

#
# Copyright (c) 1997-2000 Tim Baker
#

namespace eval NSWin98Toolbar {

# namespace eval NSWin98Toolbar
}

# NSWin98Toolbar::InitModule --
#
#	One-time-only-ever initialization.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSWin98Toolbar::InitModule {} {

	NSModule::LoadIfNeeded NSWin98ToolbarButton

	return
}

# NSWin98Toolbar::NSWin98Toolbar --
#
#	Object constructor called by NSObject::New().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSWin98Toolbar::NSWin98Toolbar {oop size parent} {

	set frame $parent.toolbar$oop
	Info $oop frame $frame
	Info $oop size $size
	Info $oop count 0

	frame $frame \
		-borderwidth 0

	Utils::DestroyObjectWithWidget NSWin98Toolbar $oop $frame

	return
}

# NSWin98Toolbar::Info --
#
#	Query and modify info.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSWin98Toolbar::Info {oop info args} {

	global NSWin98Toolbar

	# Verify the object
	NSObject::CheckObject NSWin98Toolbar $oop

	# Set info
	if {[llength $args]} {
		switch -- $info {
			default {
				set NSWin98Toolbar($oop,$info) [lindex $args 0]
			}
		}

	# Get info
	} else {
		switch -- $info {
			default {
				return $NSWin98Toolbar($oop,$info)
			}
		}
	}

	return
}

# NSWin98Toolbar::AddTool --
#
#	Add a new "button" to the right of all others.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSWin98Toolbar::AddTool {oop args} {

	global NSWin98Toolbar

	set frame [Info $oop frame]
	set size [Info $oop size]
	set count [incr NSWin98Toolbar($oop,count)]
	set button $frame.tool$count

	eval win98button $button $args
	if {![string length [$button info imageActive]]} {
		$button configure -imageactive [$button info imageNormal]
	}
	if {![string length [$button info imageDisabled]]} {
		$button configure -imagedisabled [$button info imageNormal]
	}

	pack $button -side left

	return $count
}

# NSWin98Toolbar::GetTool --
#
#	Return the full window pathname of the given "button".
#
# Arguments:
#	oop					OOP ID. See above.
#	index					1-based index of tool.
#
# Results:
#	What happened.

proc NSWin98Toolbar::GetTool {oop index} {

	set frame [Info $oop frame]
	return $frame.tool$index	
}

# NSWin98Toolbar::RemoveTool --
#
#	Remove a button from the toolbar.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSWin98Toolbar::RemoveTool {oop buttonId} {

	set frame [Info $oop frame]
	destroy $frame.tool$buttonId

	return
}

