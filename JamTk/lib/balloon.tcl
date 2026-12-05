# balloon.tcl --
#
#

namespace eval NSBalloon {

variable Priv

set Priv(balloon,first) 0
set Priv(balloon,showing) 0
set Priv(balloon,win) .balloon

set Priv(delay) 500
set Priv(delayId) {}

bind BalloonBindTag <Enter> {
    set NSBalloon::Priv(balloon,showing) 0
    set NSBalloon::Priv(balloon,first) 1
    set NSBalloon::Priv(balloon,id) \
		[after $NSBalloon::Priv(delay) \
		{NSBalloon::balloon %W $NSBalloon::Priv(balloon,%W)}]
}

bind BalloonBindTag <ButtonPress> {
    set NSBalloon::Priv(balloon,first) 0
    NSBalloon::kill_balloon
}

bind BalloonBindTag <Leave> {
    set NSBalloon::Priv(balloon,first) 0
    NSBalloon::kill_balloon
}

bind BalloonBindTag <Motion> {
    if {$NSBalloon::Priv(balloon,showing) == 0} {
        after cancel $NSBalloon::Priv(balloon,id)
        set NSBalloon::Priv(balloon,id) \
        	[after $NSBalloon::Priv(delay) {NSBalloon::balloon %W $NSBalloon::Priv(balloon,%W)}]
    }
}

# namespace eval NSBalloon
}

proc NSBalloon::set_balloon {target message} {

    variable Priv

    set Priv(balloon,$target) $message
    bindtags $target [concat [bindtags $target] BalloonBindTag]

    return
}

proc NSBalloon::kill_balloon {} {

    variable Priv

    after cancel $Priv(balloon,id)
    if {[winfo exists $Priv(balloon,win)] == 1} {
        destroy $Priv(balloon,win)
    }

	if {$Priv(balloon,showing)} {
		after cancel $Priv(delayId)
		set afterId [after 1000 {set NSBalloon::Priv(delay) 500}]
		set Priv(delayId) $afterId
	}

    set Priv(balloon,showing) 0

    return
}

proc NSBalloon::balloon {target message} {

    variable Priv

	if {![winfo exists $target]} return

    if {$Priv(balloon,first) == 1} {

        set Priv(balloon,first) 2

        # Create the balloon window
        toplevel $Priv(balloon,win) -background black
        wm overrideredirect $Priv(balloon,win) 1
        label $Priv(balloon,win).l \
            -text $message -relief flat \
            -background White -foreground Black \
            -padx 2 -pady 0 -anchor w
        pack $Priv(balloon,win).l -side left -padx 1 -pady 1

		# Set the geometry. Make sure the balloon doesn't go off
		# the right of the screen.
		UpdateIdle
        set x [expr {[winfo rootx $target] + ([winfo width $target] / 2)}]
        set y [expr {[winfo rooty $target] + [winfo height $target] + 4}]
        set reqwidth [winfo reqwidth $Priv(balloon,win)]
        set screenwidth [winfo screenwidth $target]
		if {($x + $reqwidth) > $screenwidth - 2} {
			incr x [expr {$screenwidth - ($x + $reqwidth + 2)}]
		}
        wm geometry $Priv(balloon,win) +${x}+${y}

        set Priv(balloon,showing) 1

		after cancel $Priv(delayId)
		set Priv(delay) 10
    }

    return
}
