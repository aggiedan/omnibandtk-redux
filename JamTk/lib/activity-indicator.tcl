# File: activity-indicator.tcl

# Purpose: "I'm alive" indicator

#
# Copyright (c) 1997-2000 Tim Baker
#

namespace eval ActivityIndicator {

# namespace eval ActivityIndicator
}

# ActivityIndicator::InitModule --
#
#	One-time-only-ever initialization.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ActivityIndicator::InitModule {} {

	return
}

# ActivityIndicator::CloseModule --
#
#	One-time-only-ever cleanup.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ActivityIndicator::CloseModule {} {

	return
}

# ActivityIndicator::ActivityIndicator --
#
#	Object constructor called by NSObject::New().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ActivityIndicator::ActivityIndicator {oop parent width height} {

	set canvas $parent.activity$oop
	canvas $canvas \
		-width $width -height $height -borderwidth 0 \
		-highlightthickness 0 -scrollregion {0 0 0 0}

	Info $oop canvas $canvas

	set blipWidth 4
	set blipHeight $height
	set blipMax [expr {$width / $blipWidth}]
	set x 0
	set y 0
	for {set i 1} {$i <= $blipMax} {incr i} {

		# Create a new blip
		$canvas create rectangle $x $y [expr {$x + $blipWidth}] \
			[expr {$y + $blipHeight - 2}] -width 0 -tags "blip blip$i"
		
		incr x $blipWidth
	}

	Info $oop max $blipMax
	Info $oop delay 100

	return
}

# ActivityIndicator::~ActivityIndicator --
#
#	Object destructor called by NSObject::Delete().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ActivityIndicator::~ActivityIndicator {oop} {

	return
}

# ActivityIndicator::Info --
#
#	Query and modify info.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ActivityIndicator::Info {oop info args} {

	global ActivityIndicator

	# Verify the object
	NSObject::CheckObject ActivityIndicator $oop

	# Set info
	if {[llength $args]} {
		switch -- $info {
			default {
				set ActivityIndicator($oop,$info) [lindex $args 0]
			}
		}

	# Get info
	} else {
		switch -- $info {
			default {
				return $ActivityIndicator($oop,$info)
			}
		}
	}

	return
}

# ActivityIndicator:: --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ActivityIndicator::Start {oop} {

	set max [Info $oop max]

	# 10 blips are active
	for {set i 1} {$i <= 10} {incr i} {

		Info $oop position,$i 0

		# Each blip is travelling in a direction
		Info $oop direction,$i right

		Info $oop delay,$i [expr {10 - $i}]
	}

	Info $oop afterId [after 10 ActivityIndicator::Step $oop]

	return
}

# ActivityIndicator:: --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ActivityIndicator::Step {oop} {

	set canvas [Info $oop canvas]
	set max [Info $oop max]

	$canvas itemconfigure blip -fill ""

	set percent 86
	for {set i 1} {$i <= 10} {incr i} {

		set delay [Info $oop delay,$i]
		if {$delay} {
			incr delay -1
			Info $oop delay,$i $delay
			continue
		}

		set position [Info $oop position,$i]
		$canvas itemconfigure blip$position -fill gray$percent
		incr percent -4

		set direction [Info $oop direction,$i]
		set position [Info $oop position,$i]

		if {$direction == "right"} {
			if {$position < $max} {
				incr position
			} else {
				set position [expr {$max - 1}]
				set direction left
			}
		} else {
			if {$position > 1} {
				incr position -1
			} else {
				set position 2
				set direction right
			}
		}

		Info $oop direction,$i $direction
		Info $oop position,$i $position
	}

	Info $oop afterId [after [Info $oop delay] ActivityIndicator::Step $oop]

	return
}

# ActivityIndicator:: --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ActivityIndicator::Stop {oop} {

	[Info $oop canvas] itemconfigure blip -fill ""
	after cancel [Info $oop afterId]

	return
}

