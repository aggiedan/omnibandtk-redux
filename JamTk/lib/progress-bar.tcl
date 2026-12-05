# File: progress-bar.tcl

# Purpose: an MS-Windows-like progress bar using a canvas

#
# Copyright (c) 1997-2000 Tim Baker
#

namespace eval NSProgressBar {

# namespace eval NSProgressBar
}

# NSProgressBar::NSProgressBar --
#
#	Object constructor called by NSObject::New().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSProgressBar::NSProgressBar {oop parent width height} {

	set canvas $parent.progress$oop
	canvas $canvas \
		-width $width -height $height -borderwidth 1 -relief sunken \
		-highlightthickness 0 -scrollregion {0 0 0 0}

	Info $oop frame $canvas
	Info $oop frac 0.0
	Info $oop style solidxx

	Configure $oop

	bind $canvas <Configure> "NSProgressBar::Configure $oop"

	return
}

# NSProgressBar::Info --
#
#	Query and modify info.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSProgressBar::Info {oop info args} {

	global NSProgressBar

	# Verify the object
	NSObject::CheckObject NSProgressBar $oop

	# Set info
	if {[llength $args]} {
		switch -- $info {
			default {
				set NSProgressBar($oop,$info) [lindex $args 0]
			}
		}

	# Get info
	} else {
		switch -- $info {
			default {
				return $NSProgressBar($oop,$info)
			}
		}
	}

	return
}

# NSProgressBar::SetDoneRatio --
#
#	Set the progress bar to frac% completion.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSProgressBar::SetDoneRatio {oop frac} {

	set canvas [Info $oop frame]
	set numDots [Info $oop numDots]

	set dotNum [expr {int($frac * $numDots)}]
	for {set i [Info $oop curDot]} {$i < $dotNum} {incr i} {
		$canvas itemconfigure dot$i -state normal
	}
	for {set i $dotNum} {$i < [Info $oop curDot]} {incr i} {
		$canvas itemconfigure dot$i -state hidden
	}

	Info $oop curDot $dotNum
	Info $oop frac $frac

	return
}

# NSProgressBar::Zero --
#
#	Set the progress bar to 0% completion.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSProgressBar::Zero {oop} {

	set canvas [Info $oop frame]
		
	$canvas itemconfigure dot -state hidden
	Info $oop curDot 0
	Info $oop frac 0

	return
}

# NSProgressBar::Configure --
#
#	Called when the canvas changes size.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSProgressBar::Configure {oop} {

	set canvas [Info $oop frame]
	$canvas delete dot

	set width [winfo width $canvas]
	set height [winfo height $canvas]

	set dotHeight [expr {$height - 2}]
	set dotWidth [expr {int($dotHeight * 0.66)}]
	if {$dotWidth == 0} {set dotWidth 1}
	set dotSpacing 2
	if {[string equal [Info $oop style] solid]} {
		set dotSpacing 0
	}
	set dotDist [expr {$dotWidth + $dotSpacing}]

	# Create a bunch of progress "dots", invisible for now
	set n [expr {$width / $dotDist}]
if {$dotWidth != 1} {$canvas configure -width [expr {$n * $dotDist}]}
	set x 1
	set y 1
	set d 0
	for {set i 0} {$i < $n} {incr i} {
		$canvas create rectangle $x $y [expr {$x + $dotWidth}] [expr {$y + $dotHeight - 2}] \
			-fill [Global SystemHighlight] -width 0 \
			-state hidden -tags "dot dot$i"
		incr x $dotDist
	}

	Info $oop numDots $n
	Info $oop curDot 0

	SetDoneRatio $oop [Info $oop frac]

	return
}

