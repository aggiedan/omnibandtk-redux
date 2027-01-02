# File: fraz-spell.tcl

# Purpose: FrazbandTk New Magic modal spell/list picker (Home library: G / W / S)
# Matches OmnibandTk's Store / Info / Book window look-and-feel (dark treectrl
# list with a-z/A-Z key column + live Recall Window hover).

namespace eval NSFrazSpell {
	variable Priv
	variable KeyChars "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
}

# NSFrazSpell::Pick --
#
#	Modal Tk picker for Frazband's get_spell_from_grand_list().
#	entries is a list of {origIdx name lev mana fail info desc}.
#	Returns origIdx (0..N-1) or -1 if cancelled.

proc NSFrazSpell::Pick {prompt entries} {

	variable Priv

	set win .frazspellpick
	if {[winfo exists $win]} {
		destroy $win
	}

	set Priv(result) -1
	set Priv(entries) $entries
	set Priv(filtered) {}
	set Priv(filter) ""
	set Priv(hover) -1
	set Priv(sortCol) 0
	set Priv(sortDir) 1

	set retWin ""
	foreach sw {store2 store} {
		if {![catch {Window $sw} w] && [winfo exists $w] && [winfo ismapped $w]} {
			set retWin $w
			break
		}
	}

	toplevel $win
	wm title $win "Frazband Magic - $prompt"
	if {$retWin ne ""} {
		wm transient $win $retWin
	} else {
		NSMainWindow::TransientToMain $win
	}
	wm protocol $win WM_DELETE_WINDOW [list set NSFrazSpell::Priv(result) -1]

	# Top bar: prompt + live filter + buttons
	set top [frame $win.top -borderwidth 0]
	pack $top -side top -fill x -padx 6 -pady 4

	label $top.prompt -text "$prompt which spell?" -anchor w -font [Value font,system]
	pack $top.prompt -side left -padx {0 12}

	label $top.flbl -text "Filter (/):" -font [Value font,system]
	entry $top.fent -textvariable NSFrazSpell::Priv(filter) -width 22
	pack $top.flbl -side left -padx {0 4}
	pack $top.fent -side left -fill x -expand yes

	button $top.ok -text "Select" -width 8 -command [list NSFrazSpell::Accept]
	button $top.cancel -text "Cancel" -width 8 -command [list set NSFrazSpell::Priv(result) -1]
	pack $top.cancel -side right -padx {4 0}
	pack $top.ok -side right -padx {8 0}

	# Divider
	MakeDivider $win.div1 x
	pack $win.div1 -side top -fill x

	# Main dark treectrl list (matches Store / Book / Info windows)
	set frame $win.frameList
	set tree [NSList::New $frame -columns 6 -font magic]
	$tree configure -showheader yes -font [Value font,magic]

	set colSpecs {
		{"" right 0}
		{"Spell / List" left 1}
		{"Lv" right 0}
		{"SP" right 0}
		{"Fail" right 0}
		{"Info" left 0}
	}
	set col 0
	foreach spec $colSpecs {
		lassign $spec label just expand
		set isBtn [expr {$col > 0 ? "yes" : "no"}]
		$tree column configure $col -text $label -justify $just -expand $expand \
			-itemjustify $just -itembackground {} -button $isBtn
		$tree element create eFTxt$col text -fill White
		$tree style create fs$col
		$tree style elements fs$col [list eSel eFTxt$col]
		$tree style layout fs$col eSel -union [list eFTxt$col] -iexpand news
		$tree style layout fs$col eFTxt$col -padx 6 -pady 2 -squeeze x -expand ns
		incr col
	}
	$tree notify install <Header-invoke>
	$tree notify bind $tree <Header-invoke> [list NSFrazSpell::HeaderClick %C]

	set font [Value font,magic]
	set rowH [expr {[font metrics $font -linespace] + 6}]
	$tree configure -width [expr {68 * [font measure $font 0]}] \
		-height [expr {$rowH * 14}]

	pack $frame -side top -fill both -expand yes

	NSList::OnSelection $tree [list NSFrazSpell::OnSelection %T %c %S %D]
	NSList::OnInvoke $tree [list NSFrazSpell::InvokeRow %r]

	bind $tree <Motion> [list NSFrazSpell::Motion_Row %x %y]
	bind $tree <Leave> [list NSFrazSpell::Leave_Row]
	bind $tree <KeyPress> [list NSFrazSpell::OnTreeKey %A %K $top.fent]

	set Priv(tree) $tree
	set Priv(fent) $top.fent

	# Bottom status bar (matches Info/Store windows)
	MakeDivider $win.div2 x
	pack $win.div2 -side top -fill x
	label $win.status \
		-text "Press a-z, double-click, or Enter to select; / to filter; ESC to cancel (hover for Recall)" \
		-anchor w -font [Value font,system] -padx 6 -pady 2
	pack $win.status -side bottom -fill x

	# Keyboard navigation
	bind $win <Return> [list NSFrazSpell::Accept]
	bind $win <Escape> [list set NSFrazSpell::Priv(result) -1]
	bind $top.fent <Down> [list NSFrazSpell::MoveSelection 1]
	bind $top.fent <Up> [list NSFrazSpell::MoveSelection -1]

	trace add variable NSFrazSpell::Priv(filter) write [list NSFrazSpell::Populate]

	Populate

	# Center over main window
	update idletasks
	set mw [Window main]
	if {[winfo exists $mw]} {
		set x [expr {[winfo rootx $mw] + ([winfo width $mw] - [winfo reqwidth $win]) / 2}]
		set y [expr {[winfo rooty $mw] + ([winfo height $mw] - [winfo reqheight $win]) / 2}]
		if {$x < 0} { set x 40 }
		if {$y < 0} { set y 40 }
		wm geometry $win "+${x}+${y}"
	}

	focus $tree
	grab $win
	vwait NSFrazSpell::Priv(result)

	trace remove variable NSFrazSpell::Priv(filter) write [list NSFrazSpell::Populate]
	catch {grab release $win}
	if {[winfo exists $win]} {
		destroy $win
	}
	if {$retWin ne "" && [winfo exists $retWin] && [winfo ismapped $retWin]} {
		raise $retWin
		focus -force $retWin
	}

	return $Priv(result)
}

proc NSFrazSpell::OnTreeKey {char keysym fent} {
	variable Priv
	variable KeyChars

	if {$char eq "/"} {
		focus $fent
		$fent selection range 0 end
		return -code break
	}
	if {$keysym eq "Up"} {
		MoveSelection -1
		return -code break
	}
	if {$keysym eq "Down"} {
		MoveSelection 1
		return -code break
	}
	if {$char ne "" && [string length $char] == 1} {
		set idx [string first $char $KeyChars]
		if {$idx >= 0 && $idx < [llength $Priv(filtered)]} {
			set Priv(result) [lindex [lindex $Priv(filtered) $idx] 0]
			return -code break
		}
	}
}

proc NSFrazSpell::HeaderClick {col} {
	if {$col <= 0} return
	SortBy [expr {$col - 1}]
}

proc NSFrazSpell::SortBy {col} {
	variable Priv
	if {$Priv(sortCol) == $col} {
		set Priv(sortDir) [expr {-$Priv(sortDir)}]
	} else {
		set Priv(sortCol) $col
		set Priv(sortDir) 1
	}
	Populate
}

proc NSFrazSpell::CompareEntries {a b} {
	variable Priv
	set aIsList [expr {[lindex $a 5] eq "\[Spell List\]"}]
	set bIsList [expr {[lindex $b 5] eq "\[Spell List\]"}]
	if {$aIsList != $bIsList} {
		return [expr {$aIsList ? -1 : 1}]
	}
	set col $Priv(sortCol)
	set dir $Priv(sortDir)
	# Entry layout: 0=origIdx 1=name 2=lev 3=mana 4=fail 5=info 6=desc
	set va [lindex $a [expr {$col + 1}]]
	set vb [lindex $b [expr {$col + 1}]]
	if {$col == 1 || $col == 2 || $col == 3} {
		regsub -all {%} $va "" va
		regsub -all {%} $vb "" vb
		if {$va eq ""} { set va -1 }
		if {$vb eq ""} { set vb -1 }
		set cmp [expr {$va < $vb ? -1 : ($va > $vb ? 1 : 0)}]
	} else {
		set cmp [string compare -nocase $va $vb]
	}
	if {$cmp == 0} {
		set cmp [string compare -nocase [lindex $a 1] [lindex $b 1]]
	}
	return [expr {$cmp * $dir}]
}

proc NSFrazSpell::Populate {args} {
	variable Priv
	variable KeyChars
	set tree $Priv(tree)
	if {![winfo exists $tree]} return

	NSList::Clear $tree
	set Priv(filtered) {}
	set Priv(hover) -1
	set needle [string tolower [string trim $Priv(filter)]]

	set matched {}
	foreach entry $Priv(entries) {
		lassign $entry origIdx name lev mana fail info desc
		if {$needle ne "" && [string first $needle [string tolower $name]] < 0} {
			continue
		}
		lappend matched $entry
	}
	set matched [lsort -command NSFrazSpell::CompareEntries $matched]

	set rowIdx 0
	foreach entry $matched {
		lassign $entry origIdx name lev mana fail info desc
		lappend Priv(filtered) $entry
		set item [$tree item create]
		set color White
		if {$info eq "\[Spell List\]"} {
			set color [Value TERM_L_BLUE]
		}
		set keyLabel ""
		if {$rowIdx < [string length $KeyChars]} {
			set keyLabel "[string index $KeyChars $rowIdx])"
		}
		set vals [list $keyLabel $name $lev $mana $fail $info]
		for {set c 0} {$c < 6} {incr c} {
			$tree item style set $item $c fs$c
			set colColor [expr {$c == 0 ? [Value TERM_SLATE] : $color}]
			$tree item element configure $item $c eFTxt$c -text [lindex $vals $c] -fill $colColor
		}
		$tree item lastchild root $item
		incr rowIdx
	}

	if {[llength $Priv(filtered)] > 0} {
		NSList::Activate $tree "root child 0"
		RecallEntry [lindex $Priv(filtered) 0]
	}
}

proc NSFrazSpell::RecallEntry {entry} {
	if {![llength $entry]} return
	set recallOop [Global recall,oop]
	if {$recallOop eq ""} return

	lassign $entry _ name lev mana fail info desc
	set color White
	set body ""
	if {$info eq "\[Spell List\]"} {
		set color [Value TERM_L_BLUE]
		set body "Spell List"
	} else {
		set body "Level ${lev}  Mana ${mana}  Fail ${fail}"
		if {$info ne ""} {
			append body "  (${info})"
		}
	}
	if {$desc ne ""} {
		append body "\n${desc}"
	}
	catch {NSRecall::SetText $recallOop {icon none 0} $color $name $body}
}

proc NSFrazSpell::OnSelection {tree count select deselect} {
	variable Priv
	if {!$count} return
	set row [NSList::Item2Row $tree [lindex $select 0]]
	if {$row >= 0 && $row < [llength $Priv(filtered)]} {
		RecallEntry [lindex $Priv(filtered) $row]
	}
}

proc NSFrazSpell::Motion_Row {x y} {
	variable Priv
	set tree $Priv(tree)
	if {![winfo exists $tree]} return
	set row [NSList::Point2Row $tree $x $y]
	if {$row == $Priv(hover)} return
	set Priv(hover) $row
	if {$row >= 0 && $row < [llength $Priv(filtered)]} {
		RecallEntry [lindex $Priv(filtered) $row]
	}
}

proc NSFrazSpell::Leave_Row {} {
	variable Priv
	set tree $Priv(tree)
	set Priv(hover) -1
	if {![winfo exists $tree]} return
	set sel [$tree selection get]
	if {[llength $sel]} {
		set row [NSList::Item2Row $tree [lindex $sel 0]]
		if {$row >= 0 && $row < [llength $Priv(filtered)]} {
			RecallEntry [lindex $Priv(filtered) $row]
		}
	}
}

proc NSFrazSpell::MoveSelection {delta} {
	variable Priv
	set tree $Priv(tree)
	set count [llength $Priv(filtered)]
	if {!$count} return
	set sel [$tree selection get]
	if {![llength $sel]} {
		set row 0
	} else {
		set row [NSList::Item2Row $tree [lindex $sel 0]]
		incr row $delta
		if {$row < 0} { set row 0 }
		if {$row >= $count} { set row [expr {$count - 1}] }
	}
	NSList::Activate $tree "root child $row"
}

proc NSFrazSpell::InvokeRow {row} {
	variable Priv
	if {$row >= 0 && $row < [llength $Priv(filtered)]} {
		set Priv(result) [lindex [lindex $Priv(filtered) $row] 0]
	}
}

proc NSFrazSpell::Accept {} {
	variable Priv
	set tree $Priv(tree)
	set sel [$tree selection get]
	if {![llength $sel]} {
		set Priv(result) -1
		return
	}
	set row [NSList::Item2Row $tree [lindex $sel 0]]
	if {$row >= 0 && $row < [llength $Priv(filtered)]} {
		set Priv(result) [lindex [lindex $Priv(filtered) $row] 0]
	} else {
		set Priv(result) -1
	}
}
