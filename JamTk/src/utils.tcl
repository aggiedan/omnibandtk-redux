proc dbwin {string} {
	puts -nonewline $string
}

# MakeMenu --
#
#	Creates a menu.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc MakeMenu {parent args} {

	NSModule::LoadIfNeeded NSMenu

	return [eval NSObject::New NSMenu $parent $args]
}

# MakeStatusBar --
#
#	Creates a statusbar.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc MakeStatusBar {statusBar args} {

	NSModule::LoadIfNeeded NSStatusBar

	lappend sizes 0
	lappend weights 1
	lappend tags t1
	
	set i 2
	foreach size $args {
		lappend sizes $size
		lappend weights 0
		lappend tags t$i
		incr i
	}
	
	statusbar $statusBar -sizes $sizes -weights $weights -tags $tags

	return
}

# MakeToolbar --
#
#	Creates a NSWin98Toolbar.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc MakeToolbar {parent size} {

	NSModule::LoadIfNeeded NSWin98Toolbar

	return [NSObject::New NSWin98Toolbar $size $parent]
}

# InitImageIfNeeded --
#
#	Creates a new photo image from the given file. If the image
#	already exists, nothing happens.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc InitImageIfNeeded {imageName fileName} {

	set imageList [image names]
	if {[lsearch -exact $imageList $imageName] == -1} {
		image create photo $imageName \
			-file [Path lib img $fileName]
	}
}


namespace eval Utils {

	set UtilsPriv(grabDepth) 0
}

# Utils::DestroyObjectWithWidget --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Utils::DestroyObjectWithWidget {class oop widget} {

	set tag DestroyObjectBindTag$class$oop
	bindtags $widget [concat [bindtags $widget] $tag]
	bind $tag <Destroy> "
		if {\[string equal \$DestroyObjectWithWidget($class,$oop) %W\]} {
			NSObject::Delete $class $oop
			unset DestroyObjectWithWidget($class,$oop)
		}
	"

	# Hack -- Because a menu clone may end up with the bind tag we
	# added to the menu, we will ignore attempts to destroy the object
	# if the original widget isn't being destroyed (ie, the clone is)
	global DestroyObjectWithWidget
	set DestroyObjectWithWidget($class,$oop) $widget

	return
}

# Utils::StringBox --
#
#	Put up a window to get a string from the user.
#
# Arguments:
#	arg1				about arg1
#
# Results:
#	What happened.

proc Utils::StringBox {args} {

    variable UtilsPriv

    set win .stringbox

	set title "Enter a string"
	set initial ""
	set message ""
	set prompt String
	set buttons [list OK Cancel]
	set parent [winfo toplevel [focus]]
	set resultVar ""

	foreach {option value} $args {
		switch -- $option {
			-buttons -
			-title  -
			-initial -
			-message -
			-prompt -
			-parent {
				set [string range $option 1 end] $value
			}
			-result {
				set resultVar $value
			}
			default {
				error "unknown option \"$option\""
			}
		}
	}

    toplevel $win -class Dialog
    wm title $win $title
    wm resizable $win no no
    wm transient $win $parent

	if {[string length $message]} {
		set msg $win.message
		message $msg \
			-text $message -width 280 -anchor w
	}

	set frame $win.frame
	frame $frame \
		-borderwidth 0
    label $frame.label -text "$prompt:"
    entry $frame.text -width 30

	# Initial text
    $frame.text insert 0 $initial

	set frame $win.frameButton
	frame $frame \
		-borderwidth 0

	set n 1
	foreach text $buttons {
	    button $frame.button$n \
			-text $text -command "set Utils::UtilsPriv(result) $n" \
			-width 9
		pack $frame.button$n \
			-side left -padx 5 -pady 0
		incr n
	}
	incr n -1

	# Set the left-most button to the default button
    $frame.button1 configure -default active

    # "pathname flash" doesn't work!
    bind $win <KeyPress-Return> \
		"tkButtonInvoke $frame.button1"

    # Escape key cancels
    bind $win <KeyPress-Escape> \
        "tkButtonInvoke $frame.button$n"

	if {[string length $message]} {
		pack $msg \
			-side top -padx 5 -pady 5 -fill x
	}
	pack $win.frame \
		-side top -padx 5 -pady 5
	pack $win.frame.label \
		-side left -padx 5 -pady 5
	pack $win.frame.text \
		-side left -padx 5 -pady 5
	pack $win.frameButton \
		-side top -padx 5 -pady 0 -anchor e
	pack [frame $win.framePad1 -borderwidth 0 -height 10] \
		-side top

	# <Destroy> handler sets UtilsPriv(result)
	bind $win <Destroy> "set Utils::UtilsPriv(result) 2"

	# Position window
	WindowPosition $win 2 3

	# Set up a grab and claim focus too
	GrabSave $win
    focus $win.frame.text

    # Select the text
    $win.frame.text selection range 0 end

    # Wait for a button press
    set UtilsPriv(result) ""
    tkwait variable Utils::UtilsPriv(result)

	# Release grab and reset focus
	GrabRelease $win
	
    set result ""

    if {[winfo exists $win]} {
        switch -- $UtilsPriv(result) {
			1 {
				set result [$win.frame.text get]
			}
		}
    }

    # Maybe the window is already destroyed
    catch {
		bind $win <Destroy> {}
		destroy $win
	}

	if {$resultVar != ""} {
		upvar $resultVar resultCode
		set resultCode [expr {$UtilsPriv(result) == 1}]
	}

    return $result
}

# WindowPosition --
#
#	Description
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc WindowPosition {win x y} {

	# Save the current focus
	set oldFocus [focus]

    # Withdraw the window, then update all the geometry information
    # so we know how big it wants to be, then center the window in the
    # display and de-iconify it.

    wm withdraw $win
    update idletasks
   
    set x2 [expr ([winfo screenwidth $win] - [winfo reqwidth $win])/$x \
	    - [winfo vrootx $win]]
    set y2 [expr ([winfo screenheight $win] - [winfo reqheight $win])/$y \
	    - [winfo vrooty $win]]
    wm geometry $win +$x2+$y2
	update idletasks

    wm deiconify $win

	# Restore focus
	catch {focus $oldFocus}

	return
}

# Utils::GrabSave --
#
#	Sets a grab on the given window, saving the current focus and
#	grab for a later call to GrabRelease().
#
# Arguments:
#	arg1				about arg1
#
# Results:
#	What happened.

proc Utils::GrabSave win {

	variable UtilsPriv

	set depth [incr UtilsPriv(grabDepth)]

	set UtilsPriv(grab,$depth,win) $win
	set UtilsPriv(grab,$depth,oldFocus) [focus]
	set UtilsPriv(grab,$depth,oldGrab) [grab current $win]
	if {$UtilsPriv(grab,$depth,oldGrab) != ""} {
		set UtilsPriv(grab,$depth,grabStatus) \
			[grab status $UtilsPriv(grab,$depth,oldGrab)]
	}
	grab $win

	return
}

# Utils::GrabRelease --
#
#	Releases the grab and restores the focus saved in GrabSave().
#
# Arguments:
#	arg1				about arg1
#
# Results:
#	What happened.

proc Utils::GrabRelease win {

	variable UtilsPriv

	set depth $UtilsPriv(grabDepth)
	incr UtilsPriv(grabDepth) -1

	if {$UtilsPriv(grab,$depth,win) != $win} {
		error "grab release on wrong window"
	}

	catch {focus $UtilsPriv(grab,$depth,oldFocus)}
	grab release $win
	if {$UtilsPriv(grab,$depth,oldGrab) != ""} {
		if {$UtilsPriv(grab,$depth,grabStatus) == "global"} {
		    grab -global $UtilsPriv(grab,$depth,oldGrab)
		} else {
		    grab $UtilsPriv(grab,$depth,oldGrab)
		}
	}

	foreach name [array names "grab,$depth,*"] {
		unset UtilsPriv($name)
	}

	return
}

