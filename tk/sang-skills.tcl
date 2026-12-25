# File: sang-skills.tcl
#
# Purpose: Interactive Skill Advancement window for SangbandTk (S command)

namespace eval NSSangSkills {
	variable Priv
	set Priv(win) .sangSkills
	set Priv(selected) 0
	set Priv(done) 0
	set Priv(realmChoice) ""
}

proc NSSangSkills::Open {} {
	variable Priv

	set win $Priv(win)
	if {[winfo exists $win]} {
		wm deiconify $win
		raise $win
		return
	}

	angband player sang_skills begin
	set Priv(done) 0
	set Priv(selected) 0

	toplevel $win
	wm title $win "SangbandTk — Skill Advancement"
	wm resizable $win 1 1
	wm protocol $win WM_DELETE_WINDOW "NSSangSkills::Finish 0"

	set bg "#141414"
	set fg "White"
	set font [Value font,knowledge]
	$win configure -background $bg

	# Header bar: Unspent XP, Power, Realm
	frame $win.header -background "#1e1e26" -padx 12 -pady 8
	label $win.header.exp -text "" -font $font -background "#1e1e26" -foreground "#66ff99" -anchor w
	label $win.header.power -text "" -font $font -background "#1e1e26" -foreground "#66ccff" -anchor w
	label $win.header.realm -text "" -font $font -background "#1e1e26" -foreground "#ffcc66" -anchor e
	pack $win.header.exp -side left -padx {0 18}
	pack $win.header.power -side left -padx {0 18}
	pack $win.header.realm -side right
	pack $win.header -side top -fill x

	# Main skill list canvas + scrollbar
	frame $win.body -background $bg
	canvas $win.body.canvas -background $bg -highlightthickness 0 -borderwidth 0 \
		-width 740 -height 390 -yscrollcommand "$win.body.yscroll set"
	scrollbar $win.body.yscroll -orient vertical -command "$win.body.canvas yview"
	grid $win.body.canvas -row 0 -column 0 -sticky news
	grid $win.body.yscroll -row 0 -column 1 -sticky ns
	grid rowconfigure $win.body 0 -weight 1
	grid columnconfigure $win.body 0 -weight 1
	pack $win.body -side top -fill both -expand yes -padx 8 -pady {8 4}

	# Selected skill description + feedback message
	frame $win.info -background "#1b1b1b" -padx 10 -pady 6
	label $win.info.desc -text "" -font $font -background "#1b1b1b" -foreground "#dddddd" -anchor w -justify left -wraplength 720
	label $win.info.msg -text "" -font $font -background "#1b1b1b" -foreground "#ffaa44" -anchor w -justify left -wraplength 720
	pack $win.info.desc -side top -fill x
	pack $win.info.msg -side top -fill x -pady {3 0}
	pack $win.info -side top -fill x -padx 8 -pady {0 6}

	# Action buttons
	frame $win.btns -background $bg -padx 8 -pady 8
	button $win.btns.raise1 -text "+1% (+)" -width 10 -command "NSSangSkills::Raise 1"
	button $win.btns.raise5 -text "+5%" -width 7 -command "NSSangSkills::Raise 5"
	button $win.btns.reduce -text "-1% (-)" -width 10 -command "NSSangSkills::Reduce"
	button $win.btns.fix -text "Fix (!)" -width 9 -command "NSSangSkills::Fix"
	button $win.btns.cancel -text "Cancel (Esc)" -width 12 -command "NSSangSkills::Finish 0"
	button $win.btns.accept -text "Accept (Enter)" -width 14 -command "NSSangSkills::Finish 1"
	pack $win.btns.raise1 $win.btns.raise5 $win.btns.reduce $win.btns.fix -side left -padx {0 6}
	pack $win.btns.accept $win.btns.cancel -side right -padx {6 0}
	pack $win.btns -side bottom -fill x

	# Keyboard shortcuts matching Sangband
	bind $win <KeyPress-plus> "NSSangSkills::Raise 1; break"
	bind $win <KeyPress-equal> "NSSangSkills::Raise 1; break"
	bind $win <KeyPress-minus> "NSSangSkills::Reduce; break"
	bind $win <KeyPress-underscore> "NSSangSkills::Reduce; break"
	bind $win <KeyPress-exclam> "NSSangSkills::Fix; break"
	bind $win <KeyPress-Return> "NSSangSkills::Finish 1; break"
	bind $win <KeyPress-Escape> "NSSangSkills::Finish 0; break"
	bind $win <KeyPress-Up> "NSSangSkills::MoveSel -1; break"
	bind $win <KeyPress-Down> "NSSangSkills::MoveSel 1; break"
	bind $win <KeyPress-Left> "NSSangSkills::MoveCol -1; break"
	bind $win <KeyPress-Right> "NSSangSkills::MoveCol 1; break"

	Refresh

	# Center on screen
	update idletasks
	set sw [winfo screenwidth $win]
	set sh [winfo screenheight $win]
	set ww [winfo reqwidth $win]
	set wh [winfo reqheight $win]
	wm geometry $win "+[expr {($sw - $ww) / 2}]+[expr {($sh - $wh) / 3}]"

	grab set $win
	focus $win
	vwait ::NSSangSkills::Priv(done)

	catch { grab release $win }
	catch { destroy $win }

	# Refresh Character Window Skills tab if open
	if {[info exists ::Global(character,oop)] && [winfo exists [NSCharacterWindow::Info $::Global(character,oop) win]]} {
		catch { NSCharacterWindow::SetList $::Global(character,oop) }
	}
	return
}

proc NSSangSkills::MoveSel {delta} {
	variable Priv
	set skills [angband player sang_skills list]
	set total [llength $skills]
	set next [expr {$Priv(selected) + $delta}]
	if {$next < 0} { set next 0 }
	if {$next >= $total} { set next [expr {$total - 1}] }
	set Priv(selected) $next
	Refresh
}

proc NSSangSkills::MoveCol {dir} {
	variable Priv
	set skills [angband player sang_skills list]
	set total [llength $skills]
	set half [expr {($total + 1) / 2}]
	set next [expr {$Priv(selected) + $dir * $half}]
	if {$next >= 0 && $next < $total} {
		set Priv(selected) $next
		Refresh
	}
}

proc NSSangSkills::Select {idx} {
	variable Priv
	set Priv(selected) $idx
	Refresh
}

proc NSSangSkills::Raise {times} {
	variable Priv
	for {set i 0} {$i < $times} {incr i} {
		set rc [angband player sang_skills raise $Priv(selected)]
		if {$rc <= 0} break
	}
	Refresh
}

proc NSSangSkills::Reduce {} {
	variable Priv
	angband player sang_skills reduce $Priv(selected)
	Refresh
}

proc NSSangSkills::Fix {} {
	variable Priv
	angband player sang_skills fix $Priv(selected)
	Refresh
}

proc NSSangSkills::Finish {accept} {
	variable Priv
	set ok [angband player sang_skills commit $accept]
	if {!$ok} {
		Refresh
		return
	}
	set Priv(done) 1
}

proc NSSangSkills::Refresh {} {
	variable Priv
	set win $Priv(win)
	if {![winfo exists $win]} return

	lassign [angband player sang_skills status] exp maxExp power maxPower realmDesc mustAccept lastMsg
	$win.header.exp configure -text "Unspent XP: $exp"
	$win.header.power configure -text "Power: $power (Max: $maxPower)"
	$win.header.realm configure -text $realmDesc

	if {$mustAccept} {
		$win.btns.cancel configure -state disabled
	} else {
		$win.btns.cancel configure -state normal
	}

	set c $win.body.canvas
	$c delete all
	set font [Value font,knowledge]
	set skills [angband player sang_skills list]
	set total [llength $skills]
	set half [expr {($total + 1) / 2}]
	set rowH 26
	set padX 10
	set padY 8
	set nameW 135
	set barW 100
	set barH 12
	set pctW 46
	set costW 66
	set colW [expr {$nameW + $barW + $pctW + $costW + 18}]

	set selDesc ""
	set selCur 0
	set selMax 0
	set selCost -1

	foreach entry $skills {
		lassign $entry idx name desc cur maxVal cost
		set col [expr {$idx / $half}]
		set row [expr {$idx % $half}]
		set x0 [expr {$padX + $col * $colW}]
		set y0 [expr {$padY + $row * $rowH}]
		set yc [expr {$y0 + $rowH / 2}]
		set isSel [expr {$idx == $Priv(selected)}]

		if {$isSel} {
			set selDesc "$name: $desc"
			set selCur $cur
			set selMax $maxVal
			set selCost $cost
			$c create rectangle [expr {$x0 - 4}] $y0 [expr {$x0 + $colW - 10}] [expr {$y0 + $rowH - 1}] \
				-fill "#263850" -outline "#5588cc" -tags [list row_$idx]
		} else {
			$c create rectangle [expr {$x0 - 4}] $y0 [expr {$x0 + $colW - 10}] [expr {$y0 + $rowH - 1}] \
				-fill "#141414" -outline "" -tags [list row_$idx]
		}

		# Skill name
		set nameColor [expr {$isSel ? "#ffffff" : ($cur > 0 ? "#dddddd" : "#888888")}]
		$c create text $x0 $yc -anchor w -text $name -font $font -fill $nameColor -tags [list row_$idx]

		# Progress bar
		set bx0 [expr {$x0 + $nameW}]
		set by0 [expr {$yc - $barH / 2}]
		set bx1 [expr {$bx0 + $barW}]
		set by1 [expr {$by0 + $barH}]
		$c create rectangle $bx0 $by0 $bx1 $by1 -fill "#1c1c1c" -outline "#555555" -tags [list row_$idx]

		set ratio [expr {double($cur) / 100.0}]
		if {$ratio > 1.0} { set ratio 1.0 }
		if {$ratio < 0.0} { set ratio 0.0 }
		set fillW [expr {int(round($ratio * ($barW - 2)))}]
		if {$fillW > 0} {
			if {$cur < $maxVal} {
				set barColor "#ff9900"
			} elseif {$cur >= 100} {
				set barColor "#ffd700"
			} elseif {$cur >= 50} {
				set barColor "#33bbff"
			} else {
				set barColor "#33cc66"
			}
			$c create rectangle [expr {$bx0 + 1}] [expr {$by0 + 1}] \
				[expr {$bx0 + 1 + $fillW}] [expr {$by1 - 1}] \
				-fill $barColor -outline "" -tags [list row_$idx]
		}

		# Percentage
		if {$cur < $maxVal} {
			set pctTxt "${cur}/${maxVal}%"
			set pctColor "#ffaa00"
		} else {
			set pctTxt [format "%3d%%" $cur]
			set pctColor [expr {$cur > 0 ? "#aaffaa" : "#666666"}]
		}
		$c create text [expr {$bx1 + 6}] $yc -anchor w -text $pctTxt -font $font -fill $pctColor -tags [list row_$idx]

		# Cost
		if {$cost < 0} {
			set costTxt "MAX"
			set costColor "#ffd700"
		} elseif {$cost <= $exp} {
			set costTxt "${cost}xp"
			set costColor "#88ee88"
		} else {
			set costTxt "${cost}xp"
			set costColor "#775555"
		}
		$c create text [expr {$bx1 + $pctW + 8}] $yc -anchor w -text $costTxt -font $font -fill $costColor -tags [list row_$idx]

		$c bind row_$idx <Button-1> [list NSSangSkills::Select $idx]
		$c bind row_$idx <Double-Button-1> [list eval "NSSangSkills::Select $idx; NSSangSkills::Raise 1"]
	}

	set totalW [expr {$padX * 2 + 2 * $colW}]
	set totalH [expr {$padY * 2 + $half * $rowH}]
	$c configure -scrollregion [list 0 0 $totalW $totalH]

	$win.info.desc configure -text $selDesc
	$win.info.msg configure -text $lastMsg
	if {$selCur < $selMax} {
		$win.btns.fix configure -state normal
	} else {
		$win.btns.fix configure -state disabled
	}
}

proc NSSangSkills::Confirm {msg} {
	variable Priv
	set ans [tk_messageBox -parent $Priv(win) -type yesno -icon warning \
		-title "Skill Warning" -message $msg]
	return [expr {$ans eq "yes"}]
}

proc NSSangSkills::ChooseRealm {cannotMagic cannotPrayers} {
	variable Priv
	set Priv(realmChoice) ""
	set dlg $Priv(win).chooseRealm
	catch { destroy $dlg }
	toplevel $dlg
	wm title $dlg "Choose Magic Realm"
	wm transient $dlg $Priv(win)
	wm protocol $dlg WM_DELETE_WINDOW "set NSSangSkills::Priv(realmChoice) {}"

	label $dlg.lbl -text "Select a realm of magic to study:" -padx 16 -pady 12
	pack $dlg.lbl -side top

	frame $dlg.f -padx 16 -pady 6
	if {!$cannotMagic} {
		button $dlg.f.s -text "Sorcery (Mage)" -width 22 -command "set NSSangSkills::Priv(realmChoice) s"
		pack $dlg.f.s -side top -pady 3
	}
	if {!$cannotPrayers} {
		button $dlg.f.p -text "Piety (Priest)" -width 22 -command "set NSSangSkills::Priv(realmChoice) p"
		pack $dlg.f.p -side top -pady 3
	}
	if {!$cannotMagic} {
		button $dlg.f.d -text "Druidic Magic (Druid)" -width 22 -command "set NSSangSkills::Priv(realmChoice) d"
		button $dlg.f.n -text "Necromancy (Necromancer)" -width 22 -command "set NSSangSkills::Priv(realmChoice) n"
		pack $dlg.f.d $dlg.f.n -side top -pady 3
	}
	button $dlg.f.c -text "Cancel" -width 22 -command "set NSSangSkills::Priv(realmChoice) {}"
	pack $dlg.f.c -side top -pady {8 4}
	pack $dlg.f -side top -pady {0 10}

	update idletasks
	set px [winfo rootx $Priv(win)]
	set py [winfo rooty $Priv(win)]
	wm geometry $dlg "+[expr {$px + 180}]+[expr {$py + 100}]"

	grab set $dlg
	vwait ::NSSangSkills::Priv(realmChoice)
	catch { grab release $dlg }
	catch { destroy $dlg }
	grab set $Priv(win)
	return $Priv(realmChoice)
}
