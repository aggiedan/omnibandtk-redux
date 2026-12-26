# File: ldl-steam-skills.tcl
# Purpose: Native Tk Skill & Stat Advancement Dialog for SteambandTk (G / store train)

namespace eval ::NSSteamSkills {
	variable Priv
	set Priv(win) ".steamSkills"
	set Priv(tab) 1
	set Priv(train) 0
	set Priv(selected) -1
	set Priv(recalled) -1
	set Priv(items) {}
	set Priv(done) 0
}

proc ::NSSteamSkills::Open {{train 0}} {
	variable Priv
	set win $Priv(win)
	set Priv(train) $train
	set Priv(tab) 1
	set Priv(selected) -1
	set Priv(recalled) -1
	set Priv(done) 0

	if {[winfo exists $win]} {
		destroy $win
	}

	toplevel $win
	if {$train} {
		wm title $win "SteambandTk - Train Skill Maximums"
	} else {
		wm title $win "SteambandTk - Skill & Stat Advancement"
	}
	wm transient $win [Window main]
	wm protocol $win WM_DELETE_WINDOW "NSSteamSkills::Close"
	$win configure -background "#181820"

	# Header / status strip
	frame $win.hdr -background "#222230" -padx 10 -pady 8
	label $win.hdr.status -text "" -font {Helvetica 10 bold} \
		-background "#222230" -foreground "#e8e8ff" -anchor w
	pack $win.hdr.status -side left -fill x -expand yes
	pack $win.hdr -side top -fill x

	# Category tabs (1=General/Racial/Class, 2=Melee/Ranged/Combat, 3=Spells/Items/Other)
	frame $win.tabs -background "#181820" -padx 10 -pady 6
	tk::button $win.tabs.t1 -text "1. General / Racial / Class" -relief flat -padx 8 -pady 3 \
		-command "NSSteamSkills::SetTab 1"
	tk::button $win.tabs.t2 -text "2. Melee / Ranged / Combat" -relief flat -padx 8 -pady 3 \
		-command "NSSteamSkills::SetTab 2"
	tk::button $win.tabs.t3 -text "3. Spells / Items / Other" -relief flat -padx 8 -pady 3 \
		-command "NSSteamSkills::SetTab 3"
	pack $win.tabs.t1 $win.tabs.t2 $win.tabs.t3 -side left -padx 3
	pack $win.tabs -side top -fill x

	# Scrollable canvas list
	frame $win.body -background "#101018" -padx 10 -pady 4
	set c $win.body.c
	canvas $c -width 620 -height 400 -background "#101018" \
		-highlightthickness 1 -highlightbackground "#333348" \
		-yscrollcommand "$win.body.sb set"
	scrollbar $win.body.sb -orient vertical -command "$c yview"
	pack $win.body.sb -side right -fill y
	pack $c -side left -fill both -expand yes
	pack $win.body -side top -fill both -expand yes

	# Mouse wheel scrolling
	bind $c <MouseWheel> "NSSteamSkills::Scroll %D"
	bind $win <MouseWheel> "NSSteamSkills::Scroll %D"

	# Action buttons
	frame $win.btns -background "#181820" -padx 10 -pady 8
	set raiseLabel [expr {$train ? "Train Max (+)" : "Raise Skill (+)"}]
	button $win.btns.raise -text $raiseLabel -width 15 -command "NSSteamSkills::Raise"
	button $win.btns.stat -text "Gain Stats (g)" -width 15 -command "NSSteamSkills::GainStats"
	button $win.btns.close -text "Done (Esc)" -width 12 -command "NSSteamSkills::Close"
	pack $win.btns.raise -side left -padx 4
	if {!$train} {
		pack $win.btns.stat -side left -padx 4
	}
	pack $win.btns.close -side right -padx 4
	pack $win.btns -side bottom -fill x

	# Keyboard shortcuts
	bind $win <KeyPress-plus> "NSSteamSkills::Raise; break"
	bind $win <KeyPress-equal> "NSSteamSkills::Raise; break"
	bind $win <KeyPress-g> "NSSteamSkills::GainStats; break"
	bind $win <KeyPress-1> "NSSteamSkills::SetTab 1; break"
	bind $win <KeyPress-2> "NSSteamSkills::SetTab 2; break"
	bind $win <KeyPress-3> "NSSteamSkills::SetTab 3; break"
	bind $win <KeyPress-h> "NSSteamSkills::NextTab; break"
	bind $win <Tab> "NSSteamSkills::NextTab; break"
	bind $win <KeyPress-Up> "NSSteamSkills::MoveSel -1; break"
	bind $win <KeyPress-Down> "NSSteamSkills::MoveSel 1; break"
	bind $win <KeyPress-Return> "NSSteamSkills::Close; break"
	bind $win <KeyPress-Escape> "NSSteamSkills::Close; break"

	Refresh

	# Center over main window
	update idletasks
	set mw [Window main]
	set x [expr {[winfo rootx $mw] + ([winfo width $mw] - [winfo reqwidth $win]) / 2}]
	set y [expr {[winfo rooty $mw] + ([winfo height $mw] - [winfo reqheight $win]) / 2}]
	if {$x < 20} { set x 20 }
	if {$y < 20} { set y 20 }
	wm geometry $win "+$x+$y"
	focus -force $win
	grab set $win
	vwait ::NSSteamSkills::Priv(done)

	catch {grab release $win}
	if {[winfo exists $win]} {
		destroy $win
	}
	return
}

proc ::NSSteamSkills::SetTab {tab} {
	variable Priv
	set Priv(tab) $tab
	set Priv(selected) -1
	set Priv(recalled) -1
	Refresh
}

proc ::NSSteamSkills::Recall {idx {force 0}} {
	variable Priv
	if {!$force && $Priv(recalled) == $idx} return
	if {![info exists Priv(row,$idx)]} return
	set Priv(recalled) $idx
	lassign $Priv(row,$idx) name rank maxv raisev desc
	NSRecall::RecallSteamSkill $idx $name $rank $maxv $raisev $desc $Priv(train)
}

proc ::NSSteamSkills::NextTab {} {
	variable Priv
	set next [expr {($Priv(tab) % 3) + 1}]
	SetTab $next
}

proc ::NSSteamSkills::Select {idx} {
	variable Priv
	set Priv(selected) $idx
	Refresh
}

proc ::NSSteamSkills::MoveSel {delta} {
	variable Priv
	if {![llength $Priv(items)]} return
	set pos [lsearch -exact $Priv(items) $Priv(selected)]
	if {$pos < 0} {
		set pos 0
	} else {
		incr pos $delta
		if {$pos < 0} { set pos 0 }
		if {$pos >= [llength $Priv(items)]} { set pos [expr {[llength $Priv(items)] - 1}] }
	}
	set Priv(selected) [lindex $Priv(items) $pos]
	Refresh
}

proc ::NSSteamSkills::Raise {} {
	variable Priv
	if {$Priv(selected) < 0} return
	if {!$Priv(train)} {
		set conflicts [angband player ldl_steam_skills conflicts $Priv(selected)]
		if {[llength $conflicts]} {
			set skillName ""
			foreach entry [angband player ldl_steam_skills list $Priv(tab)] {
				if {[lindex $entry 0] == $Priv(selected)} {
					set skillName [lindex $entry 1]
					break
				}
			}
			set bullets ""
			foreach cname $conflicts {
				append bullets "\n  - $cname"
			}
			set msg "Advancing \"$skillName\" will permanently lock out the following competing skill(s):$bullets\n\nContinue?"
			set ans [tk_messageBox -parent $Priv(win) -type yesno -default no \
				-icon warning -title "Confirm Skill Specialization" -message $msg]
			if {$ans ne "yes"} return
		}
	}
	angband player ldl_steam_skills raise $Priv(selected) $Priv(train)
	Refresh
}

proc ::NSSteamSkills::GainStats {} {
	variable Priv
	if {$Priv(train)} return
	angband player ldl_steam_skills stat_gain
	Refresh
}

proc ::NSSteamSkills::Scroll {delta} {
	variable Priv
	set c $Priv(win).body.c
	if {[winfo exists $c]} {
		$c yview scroll [expr {-$delta / 120 * 3}] units
	}
}

proc ::NSSteamSkills::SelectAndRaise {idx} {
	Select $idx
	Raise
}

proc ::NSSteamSkills::Close {} {
	variable Priv
	set Priv(done) 1
	set win $Priv(win)
	catch {grab release $win}
	if {[winfo exists $win]} {
		catch {destroy $win}
	}
}

proc ::NSSteamSkills::Refresh {} {
	variable Priv
	set win $Priv(win)
	if {![winfo exists $win]} return

	# Update tab highlights
	for {set t 1} {$t <= 3} {incr t} {
		if {$t == $Priv(tab)} {
			$win.tabs.t$t configure -background "#3a4a7a" -foreground "#ffffff"
		} else {
			$win.tabs.t$t configure -background "#252535" -foreground "#b0b0c8"
		}
	}

	# Status bar
	lassign [angband player ldl_steam_skills status] skpts sgain gold lev
	if {$Priv(train)} {
		set cost [expr {$lev * 750}]
		$win.hdr.status configure -text "Gold: $gold   |   Train Skill Max Cost: $cost gp   |   Double-click or press + to train"
	} else {
		$win.hdr.status configure -text "Skill Points: $skpts   |   Stat Growth: $sgain   |   Double-click or press + to raise"
		if {[winfo exists $win.btns.stat]} {
			if {$sgain > 0} {
				$win.btns.stat configure -state normal -text "Gain Stats ($sgain)"
			} else {
				$win.btns.stat configure -state disabled -text "Gain Stats (0)"
			}
		}
	}

	# Populate skill rows
	set c $win.body.c
	$c delete all
	array unset Priv row,*
	set rows [angband player ldl_steam_skills list $Priv(tab)]
	set Priv(items) {}

	set y 8
	set rowH 24
	foreach entry $rows {
		lassign $entry idx name rank maxv raisev desc
		lappend Priv(items) $idx
		set Priv(row,$idx) [list $name $rank $maxv $raisev $desc]
	}
	if {$Priv(selected) < 0 || [lsearch -exact $Priv(items) $Priv(selected)] < 0} {
		if {[llength $Priv(items)]} {
			set Priv(selected) [lindex $Priv(items) 0]
		} else {
			set Priv(selected) -1
		}
	}

	if {![llength $rows]} {
		$c create text 20 20 -anchor nw -text "No available skills in this category." \
			-fill "#9090a8" -font {Helvetica 10}
	}

	foreach entry $rows {
		lassign $entry idx name rank maxv raisev desc
		set maxPow 20
		set isLocked [expr {$maxv == -2}]
		set cap [expr {$isLocked ? 0 : ($raisev + 2)}]
		if {$cap > $maxPow} { set cap $maxPow }
		set canRaise [expr {!$isLocked && ($Priv(train) ? ($raisev < $maxPow) : ($maxv < $cap && $maxv < $maxPow))}]
		set isSel [expr {$idx == $Priv(selected)}]
		set bg [expr {$isSel ? "#2d3b66" : ($isLocked ? "#101016" : "#14141e")}]
		if {$isLocked} {
			set fg "#606072"
			set barCol "#2a2a36"
		} elseif {$maxv >= $maxPow} {
			set fg "#66ee99"
			set barCol "#44cc88"
		} elseif {$canRaise} {
			set fg "#ffffff"
			set barCol "#5599ff"
		} else {
			set fg "#8890a4"
			set barCol "#446699"
		}

		$c create rectangle 6 $y 604 [expr {$y + $rowH - 2}] \
			-fill $bg -outline [expr {$isSel ? "#6688dd" : "#222230"}] -tags [list row_$idx]
		$c create text 14 [expr {$y + 11}] -anchor w -text $name \
			-fill $fg -font {Helvetica 10} -tags [list row_$idx]

		# Progress bar: learned rank (maxv) out of 20, with trainable cap region & tick
		set bx1 265
		set bx2 425
		set by1 [expr {$y + 5}]
		set by2 [expr {$y + 17}]
		$c create rectangle $bx1 $by1 $bx2 $by2 -fill "#0a0a10" -outline [expr {$isLocked ? "#262634" : "#383850"}] -tags [list row_$idx]
		if {!$isLocked && $cap > 0} {
			set capX [expr {$bx1 + int(($bx2 - $bx1) * (double($cap) / double($maxPow)))}]
			$c create rectangle $bx1 $by1 $capX $by2 -fill "#1d2438" -outline "" -tags [list row_$idx]
		}
		if {!$isLocked && $maxv > 0} {
			set frac [expr {double($maxv) / double($maxPow)}]
			if {$frac > 1.0} { set frac 1.0 }
			set fillX [expr {$bx1 + int(($bx2 - $bx1) * $frac)}]
			$c create rectangle $bx1 $by1 $fillX $by2 -fill $barCol -outline "" -tags [list row_$idx]
		}
		if {!$isLocked && $cap > 0 && $cap < $maxPow} {
			set capX [expr {$bx1 + int(($bx2 - $bx1) * (double($cap) / double($maxPow)))}]
			$c create line $capX [expr {$by1 - 1}] $capX [expr {$by2 + 1}] -fill "#ffd27f" -width 2 -tags [list row_$idx]
		}

		if {$isLocked} {
			set rankTxt "  -- / 20"
			set rankCol "#606072"
		} elseif {$rank < $maxv} {
			set rankTxt [format "%2d(%2d)/20" $rank $maxv]
			set rankCol "#d8e0ff"
		} else {
			set rankTxt [format "%2d / 20" $maxv]
			set rankCol "#d8e0ff"
		}
		$c create text 438 [expr {$y + 11}] -anchor w \
			-text $rankTxt -fill $rankCol -font {Courier 10} -tags [list row_$idx]

		if {$isLocked} {
			set capTxt "Unavailable"
			set capCol "#995566"
		} elseif {$maxv >= $maxPow} {
			set capTxt "MAX"
			set capCol "#66ee99"
		} elseif {$Priv(train)} {
			set capTxt [format "Cap: %2d" $cap]
			set capCol [expr {$raisev < $maxPow ? "#88ccff" : "#aa88ff"}]
		} elseif {$maxv >= $cap} {
			set capTxt [format "At Cap (%d)" $cap]
			set capCol "#8890a4"
		} else {
			set capTxt [format "Cap: %2d" $cap]
			set capCol "#ffd27f"
		}
		$c create text 522 [expr {$y + 11}] -anchor w \
			-text $capTxt -fill $capCol -font {Helvetica 9} -tags [list row_$idx]

		$c bind row_$idx <Enter> [list NSSteamSkills::Recall $idx]
		$c bind row_$idx <Button-1> [list NSSteamSkills::Select $idx]
		if {!$isLocked} {
			$c bind row_$idx <Double-Button-1> [list NSSteamSkills::SelectAndRaise $idx]
		}

		incr y $rowH
	}

	$c configure -scrollregion [list 0 0 610 [expr {$y + 8}]]
	if {$Priv(selected) >= 0} {
		Recall $Priv(selected) 1
	}
}
