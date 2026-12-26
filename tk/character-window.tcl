# File: character-window.tcl

# Purpose: the Character Window and related commands

#
# Copyright (c) 1997-2009 Tim Baker
#
# This software may be copied and distributed for educational, research, and
# not for profit purposes provided that this copyright and statement are
# included in all such copies.
#

namespace eval NSCharacterWindow {

	variable MenuString
	variable Priv

# namespace eval NSCharacterWindow
}

# NSCharacterWindow::InitModule --
#
#	One-time-only-ever initialization.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::InitModule {} {

	variable Priv

	MsgCatInit player

	NSModule::LoadIfNeeded NSList

	set Priv(hook) {}
	lappend Priv(hook) info
	lappend Priv(hook) flag
	if {[variant CTHANGBANDTK SANGBANDTK STEAMBANDTK]} {
		lappend Priv(hook) skills
	}
	if {[variant ZANGBANDTK]} {
		lappend Priv(hook) mutation
		lappend Priv(hook) virtue
		lappend Priv(hook) note
	}

	NSObject::New NSCharacterWindow

	return
}

# NSCharacterWindow::CloseModule --
#
#	One-time-only-ever cleanup.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::CloseModule {} {

	catch {
		destroy [Window character]
	}

	return
}

# NSCharacterWindow::NSCharacterWindow --
#
#	Object constructor called by NSObject::New().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::NSCharacterWindow {oop} {

	variable Priv

	Info $oop hook ""

	InitWindow $oop

	set win [Info $oop win]
	
	NSWindowManager::RegisterWindow character $win \
		"GetDefaultGeometry $win screen main2" \
		"NSCharacterWindow::SetupCmd $oop" \
		"NSCharacterWindow::DisplayCmd $oop"

	# Destroy the object along with the toplevel (later)
	NSUtils::DestroyObjectWithWidget NSCharacterWindow $oop $win

	#
	# Global list of application windows
	#

	Global character,oop $oop
	Window character $win

	return
}

# NSCharacterWindow::~NSCharacterWindow --
#
#	Object destructor called by NSObject::Delete().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::~NSCharacterWindow {oop} {

	return
}

# NSCharacterWindow::Info --
#
#	Query and modify info.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::Info {oop info args} {

	global NSCharacterWindow

	# Verify the object
	NSObject::CheckObject NSCharacterWindow $oop

	# Set info
	if {[llength $args]} {
		switch -- $info {
			default {
				set NSCharacterWindow($oop,$info) [lindex $args 0]
			}
		}

	# Get info
	} else {
		switch -- $info {
			default {
				return $NSCharacterWindow($oop,$info)
			}
		}
	}

	return
}

# NSCharacterWindow::InitWindow --
#
#	Create the window.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::InitWindow {oop} {

	variable Priv

	set win .character$oop
	toplevel $win
	wm title $win [mc Character]

	# Start out withdrawn (hidden)
	wm withdraw $win

	# Do this *after* [wm withdraw] or it pops onscreen
	NSMainWindow::TransientToMain $win

	# Do stuff when window closes
	wm protocol $win WM_DELETE_WINDOW "NSCharacterWindow::Close $oop"

	Info $oop win $win

	#
	# Menus
	#

	InitMenus $oop

	#
	# Divider
	#

	MakeDivider $win.divider2 x

	#
	# Tabs!
	#

	set tabsId [NSObject::New NSTabs $win]
	foreach hook $Priv(hook) {
		NSTabs::Add $tabsId [mc $hook]
	}
	NSTabs::Info $tabsId invokeCmd "NSCharacterWindow::InvokeTab $oop"
	NSTabs::Info $tabsId active 1
	Info $oop tabsId $tabsId

	#
	# Content area. A black background frame is used to prevent annoying
	# flicker.
	#

	set frame $win.frame
	frame $frame \
		-borderwidth 1 -relief sunken
	frame $frame.background \
		-borderwidth 0 -background Black
	place $frame.background -x 0 -y 0 -relwidth 1.0 -relheight 1.0
	Info $oop frame $frame

	# A separate frame for each hook's stuff
	foreach hook $Priv(hook) {
		Info $oop frame,$hook [hook_$hook $oop init $frame]
	}

	#
	# Statusbar
	#

	MakeStatusBar $win.statusBar 20

	#
	# Geometry
	#

	grid rowconfig $win 0 -weight 0 -minsize 0
	grid rowconfig $win 1 -weight 0 -minsize 0
	grid rowconfig $win 2 -weight 1 -minsize 0
	grid rowconfig $win 3 -weight 0 -minsize 0
	grid columnconfig $win 0 -weight 0 -minsize 0
	grid columnconfig $win 1 -weight 1 -minsize 0
 
	grid $win.divider2 \
		-row 0 -column 0 -rowspan 1 -columnspan 2 -sticky ew
	grid [NSTabs::Info $tabsId canvas] \
		-row 1 -column 0 -rowspan 1 -columnspan 2 -sticky ew
	grid $win.frame \
		-row 2 -column 1 -rowspan 1 -columnspan 1 -sticky news
	grid $win.statusBar -in $win \
		-row 3 -column 0 -rowspan 1 -columnspan 2 -sticky ew

	#
	# Feed Term when keys pressed
	#

	bind $win <KeyPress-Escape> "NSCharacterWindow::Close $oop"
	bind $win <Control-KeyPress-w> "NSCharacterWindow::Close $oop"

	return
}

# NSCharacterWindow::InitMenus --
#
#	Create the menus.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::InitMenus {oop} {

	variable MenuString
	variable Priv

	set win [Info $oop win]

	set mod "Ctrl"

	#
	# Menu bar
	#

	set mbar [NSObject::New NSMenu $win -tearoff 0 \
		-postcommand "NSCharacterWindow::SetupMenus $oop" -identifier MENUBAR]
	Info $oop mbarId $mbar

	# Context-sensitive help
	NSMenu::Info $mbar menuSelectCmd "NSCharacterWindow::MenuSelect $oop"

	# Call our command when an entry is invoked
	NSMenu::Info $mbar invokeCmd "NSCharacterWindow::MenuInvoke $oop"

	#
	# Character Menu
	#

	NSObject::New NSMenu $mbar -tearoff 0 -identifier MENU_CHARACTER
	NSMenu::MenuInsertEntry $mbar -end MENUBAR -type cascade \
		-menu MENU_CHARACTER -label [mc Character] -underline 0 \
		-identifier M_CHARACTER

	set entries {}
	set i 1
	foreach hook $Priv(hook) {
		lappend entries [list -type radiobutton -label [mc $hook] \
			-variable NSCharacterWindow($oop,radio,hook) -value $hook \
			-accelerator $i -identifier E_HOOK_$hook]
		bind $win <KeyPress-$i> "NSCharacterWindow::SetHook $oop $hook"
		incr i
	}
	lappend entries [list -type separator]
	lappend entries [list -type command -label [mc "Change Icon"] \
		-underline 0 -identifier E_ICON]
	lappend entries [list -type command -label [mc "Change Name"] \
		-underline 0 -identifier E_NAME]
	lappend entries [list -type command -label [mc "File Character"] \
		-underline 0 -identifier E_DUMP]
	lappend entries [list -type separator]
	lappend entries [list -type command -label [mc Close] \
		-underline 0 -accelerator $mod+W -identifier E_CLOSE]

	NSMenu::MenuInsertEntries $mbar -end MENU_CHARACTER $entries

	set MenuString(M_CHARACTER) \
		"Contains character-related commands."
	set MenuString(E_ICON) \
		"Changes the character's icon."
	set MenuString(E_NAME) \
		"Changes the character's name."
	set MenuString(E_DUMP) \
		"Dumps a character record to a text file."
	set MenuString(E_CLOSE) \
		"Closes the window."

	return
}

# NSCharacterWindow::SetupMenus --
#
#	Prepare to post the menus.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::SetupMenus {oop mbarID} {

	variable Priv

	foreach hook $Priv(hook) {
		lappend identList E_HOOK_$hook
	}

	lappend identList E_NAME E_ICON
	lappend identList E_DUMP E_CLOSE

	NSMenu::MenuEnable $mbarID $identList

	return
}

# NSCharacterWindow::MenuSelect --
#
#	Displays a help string associated with a menu entry.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::MenuSelect {oop menuId index ident} {

	variable MenuString
	variable Priv

	switch -glob -- $ident {
		{} {
			set desc {}
		}
		E_HOOK_* {
			set desc "Displays this page."
		}
		default {
			if {[info exists MenuString($ident)]} {
				set desc $MenuString($ident)
			} else {
				set menu [NSMenu::Info $menuId menu]
				set desc [$menu entrycget $index -label]
			}
		}
	}

	set statusBar [Info $oop win].statusBar
	$statusBar cover set $desc
	if {($desc eq "") && ($menuId == [Info $oop mbarId])} {
		if {[$statusBar cover visible]} {
			$statusBar cover hide
		} else {
			$statusBar cover show
		}
	}

	return
}

# NSCharacterWindow::MenuInvoke --
#
#	Called when a menu entry is invoked.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::MenuInvoke {oop menuId ident} {

	variable Priv

	switch -glob -- $ident {
		E_HOOK_* {
			scan $ident "E_HOOK_%s" hook
			SetHook $oop $hook
		}
		E_ICON {
			NSModule::LoadIfNeeded NSAssign
			NSWindowManager::Display assign character
		}
		E_NAME {NSGlobal::ChangeCharacterName [Info $oop win]}
		E_DUMP {FileCharacter [Info $oop win]}
		E_CLOSE {Close $oop}
	}

	return
}

# NSCharacterWindow::DisplayCmd --
#
#	Called by NSWindowManager::Display().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::DisplayCmd {oop message first args} {

	switch -- $message {
		preDisplay {
			if {$first} {
				SetHook $oop info
			} else {
				CallHook $oop display
			}
		}
		postDisplay {
		}
		postWithdraw {
		}
	}

	return
}

# NSCharacterWindow::SetupCmd --
#
#	Called by NSWindowManager::Setup().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::SetupCmd {oop} {

	variable Priv

	set frame [Info $oop frame]
	foreach hook $Priv(hook) {
		set frame [Info $oop frame,$hook]
		pack $frame -expand yes -fill both
		update idletasks
		pack forget $frame
	}

	return
}

# NSCharacterWindow::Close --
#
#	Do something when closing the window.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::Close {oop} {

	angband keypress \033

	return
}

# NSCharacterWindow::CallHook --
#
#	Call the hook.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::CallHook {oop message args} {

	return [uplevel #0 NSCharacterWindow::hook_[Info $oop hook] $oop $message $args]
}

proc NSCharacterWindow::ScrollCanvas {c delta} {
	if {[winfo exists $c]} {
		$c yview scroll [expr {-$delta / 120 * 3}] units
	}
}

# NSCharacterWindow::OpenSteamSkills --
#
#	Open Steamband's native Tk skill advancement dialog directly from the
#	Skills tab without closing the Character window, then refresh the tab.
#
proc NSCharacterWindow::OpenSteamSkills {oop} {
	if {![llength [info procs ::NSSteamSkills::Open]]} {
		uplevel #0 [list source [CPathTk ldl-steam-skills.tcl]]
	}
	::NSSteamSkills::Open 0
	CallHook $oop display
	return
}

# NSCharacterWindow::SetHook --
#
#	Set the hook.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::SetHook {oop hook} {

	variable Priv

	set oldHook [Info $oop hook]
	if {$hook eq $oldHook} return
	if {[string length $oldHook]} {
		pack forget [Info $oop frame,$oldHook]
	}

	# Remember the hook
	Info $oop hook $hook

	set parent [Info $oop frame,$hook]
	pack $parent -expand yes -fill both

	CallHook $oop display

	# Radiobutton menu entries
	Info $oop radio,hook $hook

	set tabsId [Info $oop tabsId]
	set current [NSTabs::Info $tabsId current]
	set tabId [NSTabs::GetNthId $tabsId [lsearch -exact $Priv(hook) $hook]]
	if {$tabId != $current} {
		NSTabs::Smaller $tabsId $current
		NSTabs::Bigger $tabsId $tabId
		NSTabs::Info $tabsId current $tabId
	}

	[Info $oop win].statusBar itemconfigure t2 -text ""

	return
}

# NSCharacterWindow::InvokeTab --
#
#	Called when a tab is clicked.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSCharacterWindow::InvokeTab {oop tabsId tabId} {

	variable Priv

	set index [lsearch -exact [NSTabs::Info $tabsId id] $tabId]
	SetHook $oop [lindex $Priv(hook) $index]

	return
}

proc NSCharacterWindow::hook_info {oop message args} {

	switch -- $message {
		init {
			set frame [lindex $args 0].frameInfo
			frame $frame \
				-borderwidth 0
			NSModule::LoadIfNeeded NSCharInfoCanvas
			set infoId [NSObject::New NSCharInfoCanvas $frame]
			Info $oop hook,info,oop $infoId
			return $frame
		}
		display {
			NSCharInfoCanvas::SetInfo [Info $oop hook,info,oop]
		}
	}

	return
}

proc NSCharacterWindow::hook_flag {oop message args} {

	switch -- $message {
		init {
			set frame [lindex $args 0].frameFlags
			frame $frame \
				-borderwidth 0
			NSModule::LoadIfNeeded NSCharFlagsCanvas
			set flagsId [NSObject::New NSCharFlagsCanvas $frame]
			NSCharFlagsCanvas::Info $flagsId statusBar \
				[Info $oop win].statusBar
			Info $oop hook,flag,oop $flagsId
			return $frame
		}
		display {
			NSCharFlagsCanvas::SetInfo [Info $oop hook,flag,oop]

			# So <MouseWheel> works
			focus [NSCharFlagsCanvas::Info [Info $oop hook,flag,oop] canvas]
		}
	}

	return
}

if {[variant CTHANGBANDTK SANGBANDTK STEAMBANDTK]} {

proc NSCharacterWindow::hook_skills {oop message args} {

	switch -- $message {
		init {
			set frame [lindex $args 0].frameSkills
			frame $frame -borderwidth 0 -background Black
			set c $frame.canvas
			canvas $c -background Black -highlightthickness 0 -borderwidth 0 \
				-yscrollcommand "$frame.yscroll set"
			scrollbar $frame.yscroll -orient vertical -command "$c yview"

			if {[variant SANGBANDTK STEAMBANDTK]} {
				frame $frame.toolbar -background "#1a1a22" -padx 8 -pady 4
				if {[variant SANGBANDTK]} {
					button $frame.toolbar.manage -text "Advance Skills (S)..." \
						-command "angband keypress \x1bS"
				} else {
					button $frame.toolbar.manage -text "Advance Skills (G)..." \
						-command "NSCharacterWindow::OpenSteamSkills $oop"
				}
				pack $frame.toolbar.manage -side left
				grid $frame.toolbar -row 0 -column 0 -columnspan 2 -sticky ew
				grid rowconfig $frame 0 -weight 0 -minsize 0
				grid rowconfig $frame 1 -weight 1 -minsize 0
				grid columnconfig $frame 0 -weight 1 -minsize 0
				grid columnconfig $frame 1 -weight 0 -minsize 0
				grid $c -row 1 -column 0 -sticky news
				grid $frame.yscroll -row 1 -column 1 -sticky ns
			} else {
				grid rowconfig $frame 0 -weight 1 -minsize 0
				grid columnconfig $frame 0 -weight 1 -minsize 0
				grid columnconfig $frame 1 -weight 0 -minsize 0
				grid $c -row 0 -column 0 -sticky news
				grid $frame.yscroll -row 0 -column 1 -sticky ns
			}

			Info $oop hook,skills,canvas $c
			bind $c <MouseWheel> [list NSCharacterWindow::ScrollCanvas $c %D]
			return $frame
		}
		display {
			set c [Info $oop hook,skills,canvas]
			$c delete all
			set font [Value font,knowledge]
			if {[variant STEAMBANDTK]} {
				set y 10
				set rowH 24
				set maxPow 20
				set tabNames {
					1 "General / Racial / Class"
					2 "Melee / Ranged / Combat"
					3 "Spells / Items / Other"
				}
				foreach {tab title} $tabNames {
					set rows [angband player ldl_steam_skills list $tab]
					$c create text 14 [expr {$y + 10}] -anchor w -text $title \
						-fill "#a8c0ff" -font {Helvetica 10 bold}
					$c create line 14 [expr {$y + 20}] 610 [expr {$y + 20}] -fill "#30364c"
					incr y 26
					if {![llength $rows]} {
						$c create text 22 [expr {$y + 10}] -anchor w -text "(None)" \
							-fill "#666677" -font $font
						incr y $rowH
						continue
					}
					foreach entry $rows {
						lassign $entry sidx name rank maxv raisev desc
						set isLocked [expr {$maxv == -2}]
						set cap [expr {$isLocked ? 0 : ($raisev + 2)}]
						if {$cap > $maxPow} { set cap $maxPow }
						set canRaise [expr {!$isLocked && $maxv < $cap && $maxv < $maxPow}]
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

						set rtag srow_$sidx
						$c create rectangle 12 $y 610 [expr {$y + $rowH - 2}] \
							-fill [$c cget -background] -outline "" -tags [list $rtag]
						$c create text 20 [expr {$y + 11}] -anchor w -text $name \
							-fill $fg -font $font -tags [list $rtag]

						set bx1 255
						set bx2 415
						set by1 [expr {$y + 5}]
						set by2 [expr {$y + 17}]
						$c create rectangle $bx1 $by1 $bx2 $by2 -fill "#0a0a10" \
							-outline [expr {$isLocked ? "#262634" : "#383850"}] -tags [list $rtag]
						if {!$isLocked && $cap > 0} {
							set capX [expr {$bx1 + int(($bx2 - $bx1) * (double($cap) / double($maxPow)))}]
							$c create rectangle $bx1 $by1 $capX $by2 -fill "#1d2438" -outline "" -tags [list $rtag]
						}
						if {!$isLocked && $maxv > 0} {
							set frac [expr {double($maxv) / double($maxPow)}]
							if {$frac > 1.0} { set frac 1.0 }
							set fillX [expr {$bx1 + int(($bx2 - $bx1) * $frac)}]
							$c create rectangle $bx1 $by1 $fillX $by2 -fill $barCol -outline "" -tags [list $rtag]
						}
						if {!$isLocked && $cap > 0 && $cap < $maxPow} {
							set capX [expr {$bx1 + int(($bx2 - $bx1) * (double($cap) / double($maxPow)))}]
							$c create line $capX [expr {$by1 - 1}] $capX [expr {$by2 + 1}] \
								-fill "#ffd27f" -width 2 -tags [list $rtag]
						}

						if {$isLocked} {
							set rankTxt "  -- / 20"
							set rankCol "#606072"
						} elseif {$rank < $maxv} {
							set rankTxt [format "%2d(%2d)/20" $rank $maxv]
							set rankCol "#ffaa00"
						} else {
							set rankTxt [format "%2d / 20" $maxv]
							set rankCol "#d8e0ff"
						}
						$c create text 428 [expr {$y + 11}] -anchor w \
							-text $rankTxt -fill $rankCol -font {Courier 10} -tags [list $rtag]

						if {$isLocked} {
							set capTxt "Unavailable"
							set capCol "#995566"
						} elseif {$maxv >= $maxPow} {
							set capTxt "MAX"
							set capCol "#66ee99"
						} elseif {$maxv >= $cap} {
							set capTxt [format "At Cap (%d)" $cap]
							set capCol "#8890a4"
						} else {
							set capTxt [format "Cap: %2d" $cap]
							set capCol "#ffd27f"
						}
						$c create text 512 [expr {$y + 11}] -anchor w \
							-text $capTxt -fill $capCol -font {Helvetica 9} -tags [list $rtag]

						$c bind $rtag <Enter> [list NSRecall::RecallSteamSkill $sidx $name $rank $maxv $raisev $desc 0]

						incr y $rowH
					}
					incr y 10
				}
				$c configure -scrollregion [list 0 0 620 [expr {$y + 10}]]
				return
			}
			set skills [angband player skills]
			set total [llength $skills]
			set half [expr {($total + 1) / 2}]
			set rowH 24
			set padX 14
			set padY 12
			set nameW 145
			set barW 125
			set barH 12
			set pctW 58
			set colW [expr {$nameW + $barW + $pctW + 24}]

			set idx 0
			foreach entry $skills {
				lassign $entry name val maxVal ceil
				if {$ceil <= 0} { set ceil 100 }
				set col [expr {$idx / $half}]
				set row [expr {$idx % $half}]
				set x0 [expr {$padX + $col * $colW}]
				set y0 [expr {$padY + $row * $rowH}]
				set yc [expr {$y0 + $rowH / 2}]

				# Skill name
				set nameColor [expr {$val > 0 ? "White" : "#777777"}]
				$c create text $x0 $yc -anchor w -text $name \
					-font $font -fill $nameColor

				# Bar background track
				set bx0 [expr {$x0 + $nameW}]
				set by0 [expr {$yc - $barH / 2}]
				set bx1 [expr {$bx0 + $barW}]
				set by1 [expr {$by0 + $barH}]
				$c create rectangle $bx0 $by0 $bx1 $by1 \
					-fill "#1c1c1c" -outline "#555555"

				# Filled bar
				set ratio [expr {double($val) / double($ceil)}]
				if {$ratio > 1.0} { set ratio 1.0 }
				if {$ratio < 0.0} { set ratio 0.0 }
				set fillW [expr {int(round($ratio * ($barW - 2)))}]
				if {$fillW > 0} {
					if {$val < $maxVal} {
						set barColor "#ff9900"
					} elseif {$val >= $ceil} {
						set barColor "#ffd700"
					} elseif {$val >= 50} {
						set barColor "#33bbff"
					} else {
						set barColor "#33cc66"
					}
					$c create rectangle [expr {$bx0 + 1}] [expr {$by0 + 1}] \
						[expr {$bx0 + 1 + $fillW}] [expr {$by1 - 1}] \
						-fill $barColor -outline ""
				}

				# Percentage / rank label
				if {[variant STEAMBANDTK]} {
					if {$val < $maxVal} {
						set pctTxt "${val}/${maxVal}"
						set pctColor "#ffaa00"
					} else {
						set pctTxt [format "%2d/%d" $val $ceil]
						set pctColor [expr {$val > 0 ? "#aaffaa" : "#666666"}]
					}
				} elseif {$val < $maxVal} {
					set pctTxt "${val}/${maxVal}%"
					set pctColor "#ffaa00"
				} else {
					set pctTxt [format "%3d%%" $val]
					set pctColor [expr {$val > 0 ? "#aaffaa" : "#666666"}]
				}
				$c create text [expr {$bx1 + 8}] $yc -anchor w -text $pctTxt \
					-font $font -fill $pctColor

				incr idx
			}

			set totalW [expr {$padX * 2 + 2 * $colW}]
			set totalH [expr {$padY * 2 + $half * $rowH}]
			$c configure -scrollregion [list 0 0 $totalW $totalH]
		}
	}

	return
}

}

if {[variant ZANGBANDTK]} {

proc NSCharacterWindow::hook_mutation {oop message args} {

	switch -- $message {
		init {
			set frame [lindex $args 0].frameMutations
			set tree [NSList::New $frame]
			Info $oop hook,mutation,tree $tree

			return $frame
		}
		display {
			set tree [Info $oop hook,mutation,tree]
			NSList::Clear $tree
			foreach desc [angband player mutations] {
				set item [$tree item create]
				NSList::SetText $tree $item $desc
				$tree item lastchild root $item
			}
		}
	}

	return
}

proc NSCharacterWindow::hook_virtue {oop message args} {

	switch -- $message {
		init {
			return [Info $oop frame,mutation]
		}
		display {
			set tree [Info $oop hook,mutation,tree]
			NSList::Clear $tree
			foreach desc [angband player virtues] {
				set item [NSList::NewItem $tree]
				NSList::SetText $tree $item $desc
			}
		}
	}

	return
}

proc NSCharacterWindow::hook_note {oop message args} {

	switch -- $message {
		init {
			set frame [lindex $args 0].frameNotes
			frame $frame \
				-borderwidth 0
			set text $frame.text
			text $text -foreground White -background [Value listBG] \
				-font [Value font,knowledge] \
				-xscrollcommand "$frame.xscroll set" \
				-yscrollcommand "$frame.yscroll set"
			scrollbar $frame.xscroll \
				-orient horizontal -command "$text xview"
			scrollbar $frame.yscroll \
				-orient vertical -command "$text yview"

			qebind NSCharacterWindow::hook_note <Value-font,knowledge> \
				"$text configure -font %c"
			qebind NSCharacterWindow::hook_note <Value-listBG> \
				"$text configure -background %c"

			NSUtils::SynchScrollBar $text $frame.yscroll
			NSUtils::SynchScrollBar $text $frame.xscroll

			grid rowconfig $frame 0 -weight 1
			grid rowconfig $frame 1 -weight 0
			grid columnconfig $frame 0 -weight 1
			grid columnconfig $frame 1 -weight 0
		
			grid $text \
				-row 0 -column 0 -rowspan 1 -columnspan 1 -sticky news
			grid $frame.yscroll \
				-row 0 -column 1 -rowspan 1 -columnspan 1 -sticky ns
			grid $frame.xscroll \
				-row 1 -column 0 -rowspan 1 -columnspan 1 -sticky ew

			Info $oop hook,note,text $text

			return $frame
		}
		display {
			set text [Info $oop hook,note,text]
			$text delete 1.0 end
			set name [string range [angband player base_name] 0 7].txt
			set path [Path lib save $name]
			if {[file exists $path]} {
				set id [open $path]
				$text insert end [read $id]
				close $id
			}
		}
	}

	return
}

# ZANGBANDTK
}
