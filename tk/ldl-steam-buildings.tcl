# File: ldl-steam-buildings.tcl
# Purpose: Native Tk Library/Guild and Steamware Lab dialogs for SteambandTk

namespace eval ::NSSteamBuildings {
	variable Priv
	set Priv(win) ".steamBuilding"
	set Priv(kind) ""
	set Priv(done) 0
	set Priv(msg) ""
}

proc ::NSSteamBuildings::Open {kind} {
	variable Priv
	set win $Priv(win)
	set Priv(kind) $kind
	set Priv(done) 0
	set Priv(msg) ""

	if {[winfo exists $win]} {
		destroy $win
	}

	toplevel $win
	if {$kind eq "library"} {
		wm title $win "SteambandTk - The Library (Adventurer's Guild)"
	} else {
		wm title $win "SteambandTk - Steamware Lab"
	}
	wm transient $win [Window main]
	wm protocol $win WM_DELETE_WINDOW "::NSSteamBuildings::Close"
	$win configure -background "#181820"

	# Header
	frame $win.hdr -background "#222230" -padx 12 -pady 8
	label $win.hdr.title -text "" -font {Helvetica 10 bold} \
		-background "#222230" -foreground "#e8e8ff" -anchor w
	pack $win.hdr.title -side left -fill x -expand yes
	pack $win.hdr -side top -fill x

	# Body container
	frame $win.body -background "#14141e" -padx 12 -pady 10
	pack $win.body -side top -fill both -expand yes

	# Status feedback strip
	label $win.msg -text "" -font {Helvetica 9} -background "#181820" \
		-foreground "#ffd27f" -anchor w -padx 12 -pady 4 -wraplength 600
	pack $win.msg -side top -fill x

	# Footer buttons
	frame $win.btns -background "#181820" -padx 12 -pady 8
	button $win.btns.close -text "Leave (Esc)" -width 14 -command "::NSSteamBuildings::Close"
	pack $win.btns.close -side right -padx 4
	pack $win.btns -side bottom -fill x

	bind $win <KeyPress-Escape> "::NSSteamBuildings::Close; break"

	Refresh

	update idletasks
	set mw [Window main]
	set x [expr {[winfo rootx $mw] + ([winfo width $mw] - [winfo reqwidth $win]) / 2}]
	set y [expr {[winfo rooty $mw] + ([winfo height $mw] - [winfo reqheight $win]) / 2}]
	if {$x < 20} { set x 20 }
	if {$y < 20} { set y 20 }
	wm geometry $win "+$x+$y"
	focus -force $win
	grab set $win
	vwait ::NSSteamBuildings::Priv(done)

	catch {grab release $win}
	if {[winfo exists $win]} {
		destroy $win
	}
	return
}

proc ::NSSteamBuildings::Close {} {
	variable Priv
	set Priv(done) 1
	set win $Priv(win)
	catch {grab release $win}
	if {[winfo exists $win]} {
		catch {destroy $win}
	}
}

proc ::NSSteamBuildings::Refresh {} {
	variable Priv
	set win $Priv(win)
	if {![winfo exists $win]} return

	foreach w [winfo children $win.body] {
		destroy $w
	}
	$win.msg configure -text $Priv(msg)

	if {$Priv(kind) eq "library"} {
		RefreshLibrary $win
	} else {
		RefreshSteamware $win
	}
}

proc ::NSSteamBuildings::RecallInfo {title color text} {
	if {![Value recall,show]} return
	set oop [Global recall,oop]
	if {[NSRecall::Info $oop hook] ne ""} return
	NSRecall::SetText $oop {icon none 0} $color $title $text
}

proc ::NSSteamBuildings::RecallQuestOffer {qlabel} {
	set depthNote "\n\n\$(#ffd27f)Depth Note:\$(/) Steamband's dungeon is inverted: Level 50 (2500') is the first floor from town, counting down toward Level 1 (50'). Guild quests are placed 1-3 floors beyond your deepest reached depth."
	if {[string match "*easy*" [string tolower $qlabel]]} {
		set desc "A lower-difficulty monster hunt assigned by the Adventurer's Guild. Eliminate the target monsters on the designated floor and return to the Library to gain Fame and claim a reward."
		set col "#66ee99"
	} elseif {[string match "*moderate*" [string tolower $qlabel]]} {
		set desc "A mid-difficulty monster hunt with tougher foes and stronger rewards. Eliminate the targets on the designated floor and return to the Library to collect your reward and Reputation."
		set col "#ffd27f"
	} elseif {[string match "*difficult*" [string tolower $qlabel]]} {
		set desc "A high-difficulty hunt that may target dangerous packs or a unique foe. Carries greater risk in exchange for higher-tier rewards and Fame upon return."
		set col "#ff9966"
	} else {
		set desc "A special Vault retrieval mission. Locate the guarded vault on the designated floor, recover the large, sealed jeweled chest, and bring it back to the Library for a major Fame boost and tailored or skill reward."
		set col "#cc99ff"
	}
	RecallInfo $qlabel $col "${desc}${depthNote}"
}

proc ::NSSteamBuildings::RecallSteamwarePart {idx nextName} {
	switch -- $idx {
		0 {
			set title "Steamware: Cybernetic Eyes"
			set desc "Optical implants that enhance vision, searching, infravision, and perception as you research and install higher tiers (Alpha through Delta)."
		}
		1 {
			set title "Steamware: Wired Reflexes"
			set desc "Nervous-system augmentations that boost reaction speed, agility, and combat readiness across tiers Alpha through Delta."
		}
		2 {
			set title "Steamware: Dermal Plating"
			set desc "Sub-dermal armored plating that increases armor class and physical durability across tiers Alpha through Delta."
		}
		3 {
			set title "Steamware: Furnace Core"
			set desc "Internal steam-core implants that enhance bodily power, endurance, and vitality across tiers Alpha through Delta."
		}
		4 {
			set title "Steamware: Retractable Spurs"
			set desc "Implanted combat spurs that augment close-quarters melee capability across tiers Alpha through Delta."
		}
		default {
			set title "Steamware Implant"
			set desc "Commission research first, then return after the required turns have elapsed to have the upgrade surgically installed."
		}
	}
	if {$nextName ne ""} {
		append desc "\n\nNext tier: $nextName"
	}
	RecallInfo $title [Value TERM_L_BLUE] $desc
}

proc ::NSSteamBuildings::RefreshLibrary {win} {
	variable Priv
	lassign [angband player ldl_steam_building library_info] rep fame curQuest quests books curMonIdx

	$win.hdr.title configure -text "The Library & Adventurer's Guild   |   Reputation: $rep (Fame: $fame)"

	set b $win.body

	# Quest section
	label $b.qhdr -text "Guild Quests" -font {Helvetica 10 bold} \
		-background "#14141e" -foreground "#a8c0ff" -anchor w
	pack $b.qhdr -side top -fill x -pady {0 4}

	if {$curQuest ne ""} {
		label $b.cur -text "Current Quest: $curQuest" -font {Helvetica 10} \
			-background "#1e2234" -foreground "#e8f0ff" -anchor w -justify left \
			-padx 10 -pady 8 -wraplength 580
		if {$curMonIdx ne "" && $curMonIdx > 0} {
			bind $b.cur <Enter> [list NSRecall::RecallMonster $curMonIdx]
		} else {
			bind $b.cur <Enter> [list ::NSSteamBuildings::RecallInfo "Current Guild Quest" "#a8c0ff" "$curQuest\n\nReturn to the Library once completed to claim your reward."]
		}
		pack $b.cur -side top -fill x -pady {0 10}
	} else {
		if {![llength $quests]} {
			label $b.noq -text "No quests currently available." -font {Helvetica 9} \
				-background "#14141e" -foreground "#8888a0" -anchor w
			pack $b.noq -side top -fill x -pady {0 10}
		} else {
			set idx 0
			foreach qlabel $quests {
				set rf [frame $b.q$idx -background "#1a1a28" -padx 8 -pady 4]
				label $rf.lbl -text $qlabel -font {Helvetica 10} \
					-background "#1a1a28" -foreground "#ffffff" -anchor w
				tk::button $rf.btn -text "Accept Quest" -relief flat -padx 10 -pady 2 \
					-background "#324472" -foreground "#ffffff" \
					-command [list ::NSSteamBuildings::TakeQuest $idx]
				bind $rf <Enter> [list ::NSSteamBuildings::RecallQuestOffer $qlabel]
				bind $rf.lbl <Enter> [list ::NSSteamBuildings::RecallQuestOffer $qlabel]
				bind $rf.btn <Enter> [list ::NSSteamBuildings::RecallQuestOffer $qlabel]
				pack $rf.lbl -side left -fill x -expand yes
				pack $rf.btn -side right
				pack $rf -side top -fill x -pady 2
				incr idx
			}
		}
	}

	# Book return section
	label $b.bhdr -text "Return Books for Skill Points" -font {Helvetica 10 bold} \
		-background "#14141e" -foreground "#a8c0ff" -anchor w
	pack $b.bhdr -side top -fill x -pady {12 4}

	if {![llength $books]} {
		label $b.nob -text "You have no books in your pack to return. Bring found books here to earn extra skill points." \
			-font {Helvetica 9} -background "#14141e" -foreground "#8888a0" \
			-anchor w -justify left -wraplength 580
		pack $b.nob -side top -fill x
	} else {
		set bi 0
		foreach entry $books {
			lassign $entry invIdx bookName
			set rf [frame $b.b$bi -background "#1a1a28" -padx 8 -pady 4]
			label $rf.lbl -text $bookName -font {Helvetica 10} \
				-background "#1a1a28" -foreground "#e8e8ff" -anchor w
			tk::button $rf.btn -text "Return Book" -relief flat -padx 10 -pady 2 \
				-background "#2e5c44" -foreground "#ffffff" \
				-command [list ::NSSteamBuildings::ReturnBook $invIdx]
			bind $rf <Enter> [list NSRecall::RecallObject inventory $invIdx]
			bind $rf.lbl <Enter> [list NSRecall::RecallObject inventory $invIdx]
			pack $rf.lbl -side left -fill x -expand yes
			pack $rf.btn -side right
			pack $rf -side top -fill x -pady 2
			incr bi
		}
	}
}

proc ::NSSteamBuildings::TakeQuest {idx} {
	variable Priv
	set res [angband player ldl_steam_building library_take $idx]
	if {$res eq ""} {
		set Priv(msg) "Quest accepted! Check your current quest above."
	} else {
		set Priv(msg) $res
	}
	Refresh
}

proc ::NSSteamBuildings::ReturnBook {invIdx} {
	variable Priv
	set Priv(msg) [angband player ldl_steam_building library_return $invIdx]
	Refresh
}

proc ::NSSteamBuildings::RefreshSteamware {win} {
	variable Priv
	lassign [angband player ldl_steam_building steamware_info] gold raceBlock parts

	$win.hdr.title configure -text "Steamware Research & Surgery Lab   |   Gold: $gold gp"

	set b $win.body

	if {$raceBlock ne ""} {
		label $b.blk -text $raceBlock -font {Helvetica 10 bold} \
			-background "#14141e" -foreground "#ff9988" -anchor w -justify left \
			-wraplength 580 -pady 12
		pack $b.blk -side top -fill x
		return
	}

	label $b.note -text "Commission research on cybernetic steamware parts, then return once research completes to have them surgically installed." \
		-font {Helvetica 9} -background "#14141e" -foreground "#a0a8c0" \
		-anchor w -justify left -wraplength 620
	pack $b.note -side top -fill x -pady {0 8}

	foreach entry $parts {
		lassign $entry idx nextName curLvl resCost resTime timeRem canInst instName instCost
		set rf [frame $b.p$idx -background "#1a1a28" -padx 10 -pady 6]

		if {$curLvl >= 4} {
			set statusTxt "Research Complete (Max Tier 4)"
			set resBtnState disabled
			set resBtnTxt "Maxed"
		} elseif {$timeRem > 0} {
			set statusTxt "Next: $nextName  |  Researching: $timeRem turns remaining"
			set resBtnState disabled
			set resBtnTxt "In Progress"
		} else {
			set statusTxt "Next: $nextName  |  Research: $resCost gp (~$resTime turns)"
			set resBtnState [expr {$gold >= $resCost ? "normal" : "disabled"}]
			set resBtnTxt "Research ($resCost gp)"
		}

		label $rf.lbl -text $statusTxt -font {Helvetica 10} \
			-background "#1a1a28" -foreground "#ffffff" -anchor w
		bind $rf <Enter> [list ::NSSteamBuildings::RecallSteamwarePart $idx $nextName]
		bind $rf.lbl <Enter> [list ::NSSteamBuildings::RecallSteamwarePart $idx $nextName]
		pack $rf.lbl -side top -fill x

		set actf [frame $rf.act -background "#1a1a28"]
		tk::button $actf.res -text $resBtnTxt -relief flat -padx 8 -pady 2 \
			-state $resBtnState \
			-background [expr {$resBtnState eq "normal" ? "#324472" : "#242432"}] \
			-foreground [expr {$resBtnState eq "normal" ? "#ffffff" : "#66667a"}] \
			-command [list ::NSSteamBuildings::DoResearch $idx]
		pack $actf.res -side left -padx {0 6}

		if {$canInst} {
			set instState [expr {$gold >= $instCost ? "normal" : "disabled"}]
			tk::button $actf.inst -text "Install $instName ($instCost gp)" -relief flat -padx 8 -pady 2 \
				-state $instState \
				-background [expr {$instState eq "normal" ? "#2e5c44" : "#242432"}] \
				-foreground [expr {$instState eq "normal" ? "#ffffff" : "#66667a"}] \
				-command [list ::NSSteamBuildings::DoInstall $idx]
			pack $actf.inst -side left
		}

		pack $actf -side top -fill x -pady {4 0}
		pack $rf -side top -fill x -pady 3
	}
}

proc ::NSSteamBuildings::DoResearch {idx} {
	variable Priv
	set Priv(msg) [angband player ldl_steam_building steamware_research $idx]
	Refresh
}

proc ::NSSteamBuildings::DoInstall {idx} {
	variable Priv
	set Priv(msg) [angband player ldl_steam_building steamware_install $idx]
	Refresh
}

proc ::NSSteamBuildings::ShowFile {title path} {
	if {![file exists $path]} return
	set f [open $path rb]
	set bytes [read $f]
	close $f
	if {[string range $bytes 0 1] eq "\xff\xfe"} {
		set raw [encoding convertfrom unicode [string range $bytes 2 end]]
	} else {
		set raw [encoding convertfrom utf-8 $bytes]
	}
	set raw [string map {"\r\n" "\n" "\r" "\n"} [string trim $raw]]
	if {$raw eq ""} return

	# Reflow hard-wrapped 70-col text files while preserving paragraph breaks and '(' tip lines
	set blocks {}
	set cur ""
	foreach line [split $raw "\n"] {
		set trimmed [string trim $line]
		if {$trimmed eq ""} {
			if {$cur ne ""} {
				lappend blocks $cur
				set cur ""
			}
		} elseif {[string index $trimmed 0] eq "("} {
			if {$cur ne ""} {
				lappend blocks $cur
			}
			set cur $trimmed
		} else {
			if {$cur eq ""} {
				set cur $trimmed
			} else {
				append cur " " $trimmed
			}
		}
	}
	if {$cur ne ""} {
		lappend blocks $cur
	}

	set win ".steamSpecialMsg"
	if {[winfo exists $win]} { destroy $win }

	toplevel $win
	wm title $win $title
	wm transient $win [Window main]
	wm resizable $win 0 0

	set doneVar ::NSSteamBuildings::Priv(msgDone)
	set $doneVar 0
	wm protocol $win WM_DELETE_WINDOW [list set $doneVar 1]

	set font [Value font,recall]
	set tipColor [Value TERM_L_BLUE]

	frame $win.frame -relief sunken -borderwidth 1 -background Black
	pack $win.frame -side top -fill both -expand yes -padx 8 -pady {8 4}

	set idx 0
	foreach blk $blocks {
		set isTip [expr {[string index $blk 0] eq "("}]
		if {$isTip} {
			set fg $tipColor
			set pad {2 2}
		} else {
			set fg White
			set pad {4 8}
		}
		label $win.frame.p$idx -text $blk -font $font -foreground $fg \
			-background Black -justify left -anchor w -wraplength 540 \
			-padx 12 -pady 2
		pack $win.frame.p$idx -side top -fill x -pady $pad
		incr idx
	}

	frame $win.btns
	button $win.btns.ok -text "Continue" -width 12 -default active \
		-command [list set $doneVar 1]
	pack $win.btns.ok -side right -padx 8 -pady {4 8}
	pack $win.btns -side bottom -fill x

	bind $win <KeyPress-Return> [list set $doneVar 1]
	bind $win <KeyPress-space> [list set $doneVar 1]
	bind $win <KeyPress-Escape> [list set $doneVar 1]

	update idletasks
	set mw [Window main]
	set x [expr {[winfo rootx $mw] + ([winfo width $mw] - [winfo reqwidth $win]) / 2}]
	set y [expr {[winfo rooty $mw] + ([winfo height $mw] - [winfo reqheight $win]) / 2}]
	if {$x < 20} { set x 20 }
	if {$y < 20} { set y 20 }
	wm geometry $win "+$x+$y"
	focus -force $win
	grab set $win
	vwait $doneVar

	catch {grab release $win}
	if {[winfo exists $win]} { destroy $win }
	return
}
