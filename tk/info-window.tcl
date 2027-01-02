# File: info-window.tcl

# Purpose: the Info Window and related commands

#
# Copyright (c) 1997-2009 Tim Baker
#
# This software may be copied and distributed for educational, research, and
# not for profit purposes provided that this copyright and statement are
# included in all such copies.
#

namespace eval NSInfoWindow {

	namespace import ::msgcat::mc
	variable ShamanHelp

# namespace eval NSInfoWindow
}

# NSInfoWindow::InitModule --
#
#	One-time-only-ever initialization.
#
# Arguments:
#	oop					OOP ID. See above.
#
# Results:
#	What happened.

proc NSInfoWindow::InitModule {} {

	NSObject::New NSInfoWindow
}

# NSInfoWindow::CloseModule --
#
#	One-time-only-ever cleanup.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSInfoWindow::CloseModule {} {

	catch {
		destroy [Window info]
	}

	return
}

# NSInfoWindow::NSInfoWindow --
#
#	Object constructor called by NSObject::New().
#
# Arguments:
#	oop					OOP ID.
#
# Results:
#	What happened.

proc NSInfoWindow::NSInfoWindow {oop} {

	InitWindow $oop

	set win [Info $oop win]

	NSWindowManager::RegisterWindow info $win \
		"GetDefaultGeometry $win main2 main" "" ""

	# Destroy the object along with the toplevel (later)
	NSUtils::DestroyObjectWithWidget NSInfoWindow $oop $win

	#
	# Global list of application windows
	#

	Global info,oop $oop
	Window info $win

	return
}

# NSInfoWindow::~NSInfoWindow --
#
#	Object destructor called by NSObject::Delete().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSInfoWindow::~NSInfoWindow {oop} {

	return
}

# NSInfoWindow::Info --
#
#	Query and modify info.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSInfoWindow::Info {oop info args} {

	global NSInfoWindow

	# Verify the object
	NSObject::CheckObject NSInfoWindow $oop

	# Set info
	if {[llength $args]} {
		switch -- $info {
			default {
				set NSInfoWindow($oop,$info) [lindex $args 0]
			}
		}

	# Get info
	} else {
		switch -- $info {
			default {
				return $NSInfoWindow($oop,$info)
			}
		}
	}

	return
}

# NSInfoWindow::InitWindow --
#
#	Create the window associated with the object.
#
# Arguments:
#	oop					OOP ID. See above.
#
# Results:
#	.

proc NSInfoWindow::InitWindow {oop} {

	set win .info$oop
	toplevel $win
	wm title $win XXXXX

	# Start out withdrawn (hidden)
	wm withdraw $win

	# Do this *after* [wm withdraw] or it pops onscreen
	NSMainWindow::TransientToMain $win

	# Do stuff when window closes
	wm protocol $win WM_DELETE_WINDOW "NSInfoWindow::Close $oop"

	# Set instance variables
	Info $oop win $win
	Info $oop keys {}
	Info $oop rows {}
	Info $oop title ""
	Info $oop mode plain
	Info $oop hover -1

	set frame $win.frameList
	set tree [NSList::New $frame -font magic]
	$tree element create eTxt1 text -fill White
	set font [Value font,knowledge]
	$tree configure -width [expr {60 * [font measure $font W]}] \
		-height [expr {([font metrics $font -linespace] + 8) * 10}]

	NSList::OnSelection $tree \
		"NSInfoWindow::SelectionChanged $oop %T %c %S %D"

	NSList::OnInvoke $tree \
		"NSInfoWindow::Invoke $oop %r"

	bind $tree <Motion> "NSInfoWindow::Motion_Row $oop %x %y"
	bind $tree <Leave> "NSInfoWindow::Leave_Row $oop"

	Info $oop tree $tree

	#
	# Statusbar
	#

	label $win.status \
		-text [mc "Double-click an item or press a key to select, ESC to cancel"] \
		-anchor w -padx 6 -pady 2 -relief sunken -borderwidth 1 \
		-font [Value font,system]

	#
	# Geometry
	#

	grid rowconfigure $win 0 -weight 1 -minsize 0
	grid rowconfigure $win 1 -weight 0 -minsize 0
	grid columnconfigure $win 0 -weight 1 -minsize 0

	grid $win.frameList -row 0 -column 0 -sticky news
	grid $win.status -row 1 -column 0 -sticky ew
	grid remove $win.status

	#
	# Context Menu
	#

	set m $win.context
	menu $m -tearoff 0
	bind $tree <Button-3> "NSInfoWindow::ContextMenu $oop $m %X %Y"

	#
	# Feed Term when keys pressed
	#

	bind $win <KeyPress> {
		if {[string length %A]} {
			angband keypress %A
		}
	}
	bind $win <KeyPress-Escape> {
		angband keypress \033
	}

	bind $win <FocusIn> "
		if {\[string equal %W $win]} {
			focus $tree
		}
	"

	return
}

# NSInfoWindow::Close --
#
#	Description. 
#
# Arguments:
#	oop					OOP ID. See above.
#
# Results:
#	.

proc NSInfoWindow::Close {oop} {

	angband keypress \033

	return
}

# NSInfoWindow::Invoke --
#
#	When a row is double-clicked, send its shortcut key to the game.
#
# Arguments:
#	oop					OOP ID. See above.
#	row					Row index in the list.
#
# Results:
#	.

proc NSInfoWindow::Invoke {oop row} {

	set keys [Info $oop keys]
	set key [lindex $keys $row]
	if {$key ne ""} {
		angband keypress $key
	}

	return
}

# NSInfoWindow::LoadShamanHelp --
#
#	Parse lib/help/shaman.txt once and cache sphere intros, spirit favour
#	lists, and individual favour descriptions for the Recall Window.
#
# Results:
#	1 if shaman.txt was loaded, 0 otherwise.

proc NSInfoWindow::LoadShamanHelp {} {

	variable ShamanHelp

	if {[info exists ShamanHelp(loaded)]} {
		return $ShamanHelp(loaded)
	}

	set ShamanHelp(loaded) 0
	set path [Path lib help shaman.txt]
	if {![file exists $path]} {
		return 0
	}

	if {[catch {open $path r} fp]} {
		return 0
	}
	set data [read $fp]
	close $fp

	set curSphere ""
	set curSpirit ""
	set curFavour ""
	set curSkill ""
	set buf {}

	set flushBuf {
		if {[llength $buf]} {
			set para [join $buf " "]
			set buf {}
			if {$curFavour ne "" && $curSpirit ne ""} {
				lappend ShamanHelp(spirit,$curSpirit) [list $curFavour $curSkill $para]
				set ShamanHelp(favour,[string tolower $curFavour]) [list $curFavour $curSkill $para]
				set curFavour ""
				set curSkill ""
			} elseif {$curSphere ne "" && $curSpirit eq ""} {
				if {![info exists ShamanHelp(sphere,$curSphere)]} {
					set ShamanHelp(sphere,$curSphere) $para
				} else {
					append ShamanHelp(sphere,$curSphere) "\n\n$para"
				}
			}
		}
	}

	foreach rawLine [split $data "\n"] {
		set line [string trim $rawLine]

		if {$line eq ""} {
			eval $flushBuf
			continue
		}

		if {$line eq "Life Spirits"} {
			eval $flushBuf
			set curSphere life
			set curSpirit ""
			set curFavour ""
			continue
		}
		if {$line eq "Spirits of the Wild"} {
			eval $flushBuf
			set curSphere wild
			set curSpirit ""
			set curFavour ""
			continue
		}

		if {[regexp -nocase {^(Minor|Lesser|Greater|Major) Spirit of (?:the )?(Life|Wild)$} $line -> tier sphere]} {
			eval $flushBuf
			set curSphere [string tolower $sphere]
			set curSpirit "[string tolower $tier],$curSphere"
			set ShamanHelp(spirit,$curSpirit) {}
			set curFavour ""
			continue
		}

		if {$curSpirit ne "" && [regexp {^(.+?)\s+\((\d+%\s+Skill)\)$} $line -> fname fskill]} {
			eval $flushBuf
			set curFavour [string trim $fname]
			set curSkill [string trim $fskill]
			continue
		}

		if {$curSphere ne ""} {
			lappend buf $line
		}
	}
	eval $flushBuf

	set ShamanHelp(loaded) 1
	return 1
}

# NSInfoWindow::SelectionChanged --
#
#	When a row is clicked/selected, show helpful details in the Recall Window.
#
# Arguments:
#	oop					OOP ID.
#	tree				Tree widget.
#	count				Number of selected items.
#	select				Newly selected items.
#	deselect			Deselected items.

# NSInfoWindow::RowColor --
#
#	Return a display color for a structured CthAngband row (used by both
#	NSInfoWindow and NSChoiceWindow::hook_custom_choice).

proc NSInfoWindow::RowColor {title rowData} {

	set last [string trim [lindex $rowData end]]
	if {$title eq "Spirits"} {
		switch -- $last {
			"placated"     { return [Value TERM_L_GREEN] }
			"irritated"    { return [Value TERM_YELLOW] }
			"annoyed"      { return [Value TERM_ORANGE] }
			"angry"        { return [Value TERM_RED] }
			"furious"      { return [Value TERM_L_RED] }
			"too powerful" { return [Value TERM_SLATE] }
			"no pact"      { return [Value TERM_SLATE] }
		}
	} elseif {$title eq "Drow Powers"} {
		if {$last eq "useable"} {
			return [Value TERM_L_GREEN]
		} elseif {[string match "regenerating*" $last]} {
			return [Value TERM_L_BLUE]
		} elseif {$last eq "difficult"} {
			return [Value TERM_L_RED]
		}
	} elseif {$last eq "too hard"} {
		return [Value TERM_SLATE]
	}

	return White
}

# NSInfoWindow::RecallRow --
#
#	Display helpful details for a CthAngband structured row in the Recall Window.

proc NSInfoWindow::RecallRow {title rowData {cols ""}} {

	variable ShamanHelp

	if {![Value recall,show]} return
	if {![llength $rowData]} return

	set recallOop [Global recall,oop]
	if {$recallOop eq ""} return
	if {[NSRecall::Info $recallOop hook] ne ""} return

	if {$title eq "Spirits"} {
		if {![LoadShamanHelp]} return
		set fullName [lindex $rowData 1]
		set status [string trim [lindex $rowData end]]
		if {![regexp -nocase {(minor|lesser|greater|major)\s+(life|wild)\s+spirit} $fullName -> tier sphere]} {
			return
		}
		set tier [string tolower $tier]
		set sphere [string tolower $sphere]
		set headerColor [expr {$sphere eq "life" ? [Value TERM_L_BLUE] : [Value TERM_L_GREEN]}]
		set cLabel [Value TERM_YELLOW]
		set cFavour [Value TERM_L_UMBER]
		set cSkill [Value TERM_SLATE]

		set body ""
		if {[info exists ShamanHelp(sphere,$sphere)]} {
			append body "$ShamanHelp(sphere,$sphere)\n\n"
		}
		append body "\$(${cLabel})Status:\$(/) $status"
		if {$status eq "no pact"} {
			array set tierOffer {
				minor   "100 gold"
				lesser  "1,000 gold"
				greater "5,000 gold"
				major   "25,000 gold"
			}
			set offer [expr {[info exists tierOffer($tier)] ? $tierOffer($tier) : "an offering"}]
			append body " (Temple ritual requires ${offer})"
		}
		append body "\n"

		if {[info exists ShamanHelp(spirit,$tier,$sphere)]} {
			append body "\n\$(${cLabel})Favours Granted:\$(/)\n"
			foreach fav $ShamanHelp(spirit,$tier,$sphere) {
				lassign $fav fName fSkill fDesc
				append body "\$(${cFavour})${fName}\$(/) \$(${cSkill})(${fSkill})\$(/)\n${fDesc}\n\n"
			}
		}

		NSRecall::SetText $recallOop {icon none 0} $headerColor $fullName $body
		return
	}

	if {$title eq "Spirit Favours"} {
		if {![LoadShamanHelp]} return
		set fName [lindex $rowData 1]
		set skill [lindex $rowData 2]
		set fail [lindex $rowData 3]
		set info [string trim [lindex $rowData 4]]

		set key [string tolower $fName]
		set body "Skill ${skill}%  Fail ${fail}"
		if {$info ne ""} {
			append body "  (${info})"
		}
		if {[info exists ShamanHelp(favour,$key)]} {
			lassign $ShamanHelp(favour,$key) _ _ fDesc
			append body "\n\n${fDesc}"
		}
		NSRecall::SetText $recallOop {icon none 0} White $fName $body
		return
	}

	if {$title eq "Hedge Cantrips"} {
		set cName [lindex $rowData 1]
		set skill [lindex $rowData 2]
		set fail [lindex $rowData 3]
		set info [string trim [lindex $rowData 4]]

		set body "Skill ${skill}%  Fail ${fail}"
		if {$info ne ""} {
			append body "\n${info}"
		}
		NSRecall::SetText $recallOop {icon none 0} White $cName $body
		return
	}

	if {$title eq "Spellbook"} {
		set sName [lindex $rowData 1]
		set lev [lindex $rowData 2]
		set sp [lindex $rowData 3]
		set fail [lindex $rowData 4]
		set info [string trim [lindex $rowData 5]]
		set desc [string trim [lindex $rowData 6]]
		set body "Level ${lev}  Mana ${sp}  Fail ${fail}"
		if {$info ne ""} {
			append body "  (${info})"
		}
		if {$desc ne ""} {
			append body "\n${desc}"
		}
		NSRecall::SetText $recallOop {icon none 0} White $sName $body
		return
	}

	if {$title eq "Drow Powers"} {
		set pName [lindex $rowData 1]
		set lev [lindex $rowData 2]
		set fail [lindex $rowData 3]
		set status [string trim [lindex $rowData 4]]
		set body "Level ${lev}  Fail ${fail}\nStatus: ${status}"
		NSRecall::SetText $recallOop {icon none 0} [RowColor $title $rowData] $pName $body
		return
	}

	if {$title eq "Racial & Mutation Powers" || $title eq "Class Powers"} {
		set desc [string trim [lindex $rowData 1]]
		if {[regexp {^(.+?)\s+(\(.+\))$} $desc -> pName pMeta]} {
			NSRecall::SetText $recallOop {icon none 0} White [string trim $pName] $pMeta
		} else {
			NSRecall::SetText $recallOop {icon none 0} White $desc ""
		}
		return
	}

	return
}

proc NSInfoWindow::SelectionChanged {oop tree count select deselect} {

	if {!$count} return
	if {[Info $oop mode] ne "columns"} return

	set item [lindex $select 0]
	if {$item eq ""} return
	set row [NSList::Item2Row $tree $item]
	set rowData [lindex [Info $oop rows] $row]
	if {![llength $rowData]} return

	RecallRow [Info $oop title] $rowData

	return
}

proc NSInfoWindow::Motion_Row {oop x y} {

	if {[Info $oop mode] ne "columns"} return
	set tree [Info $oop tree]
	set id [$tree identify $x $y]
	if {![llength $id] || [lindex $id 0] ne "item"} {
		Info $oop hover -1
		return
	}
	set row [NSList::Item2Row $tree [lindex $id 1]]
	if {$row == [Info $oop hover]} return
	Info $oop hover $row

	set rowData [lindex [Info $oop rows] $row]
	if {[llength $rowData]} {
		RecallRow [Info $oop title] $rowData
	}

	return
}

proc NSInfoWindow::Leave_Row {oop} {

	Info $oop hover -1
	if {[Info $oop mode] ne "columns"} return
	set tree [Info $oop tree]
	set sel [$tree selection get]
	if {[llength $sel]} {
		set row [NSList::Item2Row $tree [lindex $sel 0]]
		set rowData [lindex [Info $oop rows] $row]
		if {[llength $rowData]} {
			RecallRow [Info $oop title] $rowData
		}
	}

	return
}

# NSInfoWindow::ContextMenu --
#
#	When a row is right-clicked, pop up a context menu.
#
# Arguments:
#	oop					OOP ID. See above.
#	menu				Menu widget.
#	x					Root X coordinate.
#	y					Root Y coordinate.
#
# Results:
#	.

proc NSInfoWindow::ContextMenu {oop menu x y} {

	set tree [Info $oop tree]
	set font [$menu cget -font]

	set x1 [expr {$x - [winfo rootx $tree]}]
	set y1 [expr {$y - [winfo rooty $tree]}]
	set row [NSList::Point2Row $tree $x1 $y1]

	$menu delete 0 end

	set key ""
	if {$row != -1} {
		set key [lindex [Info $oop keys] $row]
	}

	if {$key ne ""} {
		$menu add command -label [mc Select] \
			-command [list angband keypress $key] -font [BoldFont $font]
		$menu add separator
	}
	$menu add command -label [mc Close] -command {angband keypress \033}
	$menu add separator
	$menu add command -label [mc Cancel]

	tk_popup $menu $x $y

	return
}

# NSInfoWindow::SetList --
#
#	Display a list of items. Supports both legacy plain-text lists and
#	structured multi-column selectable lists when $columns is provided.
#
# Arguments:
#	oop					OOP ID. See above.
#	title				Window title.
#	info				List of lines (plain) or list of {key col0 col1 ...} rows.
#	columns				Optional list of {Header ?justify?} specs.
#
# Results:
#	.

proc NSInfoWindow::SetList {oop title info {columns {}}} {

	set win [Info $oop win]
	set tree [Info $oop tree]

	wm title $win $title

	NSList::Clear $tree
	Info $oop keys {}
	Info $oop rows $info
	Info $oop title $title

	if {![llength $columns]} {
		Info $oop mode plain
		NSList::Config $tree -columns 1
		$tree configure -showheader no -font [Value font,knowledge]
		grid remove $win.status

		foreach elem $info {
			set item [NSList::NewItem $tree]
			NSList::SetText $tree $item $elem
		}
		return
	}

	Info $oop mode columns
	set numCols [llength $columns]
	NSList::Config $tree -columns $numCols

	# Add eTxt1 shortcut-key prefix to column 0 while preserving selection rect
	set elements [$tree style elements s0]
	set selIdx [lsearch -glob $elements eSel*]
	set eSel [expr {$selIdx != -1 ? [lindex $elements $selIdx] : "eSel"}]
	$tree style elements s0 [list $eSel eTxt1 eTxt]
	$tree style layout s0 $eSel -union {eTxt1 eTxt} -pady 1 -ipady 3 -iexpand news
	$tree style layout s0 eTxt1 -padx {6 0} -expand ns
	$tree style layout s0 eTxt -padx {0 6} -expand ns

	for {set C 1} {$C < $numCols} {incr C} {
		$tree style layout s$C eTxt -padx 6 -expand ns
	}

	for {set C 0} {$C < $numCols} {incr C} {
		set colSpec [lindex $columns $C]
		set label [lindex $colSpec 0]
		set justify [lindex $colSpec 1]
		if {$justify eq ""} {
			set justify left
		}
		$tree column configure "order $C" -text $label -justify $justify \
			-expand [expr {$C == 0 ? "yes" : "no"}]
	}

	$tree configure -showheader yes -font [Value font,magic]

	set keys {}
	foreach row $info {
		set key [lindex $row 0]
		lappend keys $key

		set item [NSList::NewItem $tree]
		if {$key ne ""} {
			$tree item element configure $item 0 eTxt1 -text "$key) "
		} else {
			$tree item element configure $item 0 eTxt1 -text ""
		}

		set nameText [lindex $row 1]
		NSList::SetText $tree $item $nameText

		set dimRow 0
		for {set C 1} {$C < $numCols} {incr C} {
			set val [lindex $row [expr {$C + 1}]]
			NSList::SetTextEx $tree $item $C $val

			set trimVal [string trim $val]
			switch -- $trimVal {
				"too powerful" -
				"too hard" {
					NSList::SetTextFillEx $tree $item $C [Value TERM_L_RED]
					set dimRow 1
				}
				"furious" -
				"angry" {
					NSList::SetTextFillEx $tree $item $C [Value TERM_L_RED]
				}
				"annoyed" -
				"irritated" {
					NSList::SetTextFillEx $tree $item $C [Value TERM_YELLOW]
				}
				"placated" {
					NSList::SetTextFillEx $tree $item $C [Value TERM_L_GREEN]
				}
				"no pact" {
					NSList::SetTextFillEx $tree $item $C [Value TERM_L_BLUE]
				}
			}
		}

		if {$dimRow} {
			NSList::SetTextFill $tree $item [Value TERM_SLATE]
		}
	}

	Info $oop keys $keys

	# Size cleanly for the number of rows and columns
	set lineSpace [expr {[font metrics [Value font,magic] -linespace] + 8}]
	set visRows [llength $info]
	if {$visRows < 6} { set visRows 6 }
	if {$visRows > 16} { set visRows 16 }
	set hdrH 22
	if {[scan [$tree column bbox 0] "%d %d %d %d" left top right bottom] == 4} {
		set h [expr {$bottom - $top}]
		if {$h > 0} { set hdrH $h }
	}
	set width [expr {$numCols >= 4 ? 540 : 480}]
	$tree configure -width $width -height [expr {$lineSpace * $visRows + $hdrH}]

	grid $win.status

	return
}

