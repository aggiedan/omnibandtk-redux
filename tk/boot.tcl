# File: boot.tcl

# Purpose: pick a variant

#
# Copyright (c) 1997-2009 Tim Baker
#
# This software may be copied and distributed for educational, research, and
# not for profit purposes provided that this copyright and statement are
# included in all such copies.
#

# set env(DB_ALLOC) v=1,x=1

if {0 && [info exists env(TKCON)]} {
	source $env(TKCON)
	tkcon::Init -exec "" -root .tkcon
}

set UseTile 0

namespace eval Boot {
}

proc Boot::Boot {} {

	global tcl_platform
	variable Priv

	# Determine the full path of the OmnibandTk directory
	set path [file dirname [info script]]
	if {$tcl_platform(platform) eq "windows"} {
		set path [file attributes $path -longname]
	}
	if {[file pathtype $path] ne "absolute"} {
		set path [file join [pwd] $path]
	}
	set path [CleanPath $path]
	set Priv(root) [file dirname $path]

	# Create list of installed variants
	# Use -directory option in case Priv(root) contains any glob-sensitive chars
	set glob [glob -nocomplain -types d -directory [file join $Priv(root) variant] *]
	set glob [lsort -dictionary $glob]
	set Priv(variant,name) {}
	set Priv(variant,label) {}
	set Priv(variant,tkLabel) {}
	set Priv(variant,shlib) {}
	foreach path $glob {
		set shlib [file join $path angband[info sharedlibextension]]
		if {[file exists $shlib]} {
			set name [file tail $path]
			lappend Priv(variant,name) $name
			lappend Priv(variant,shlib) $shlib
			set displayName $name
			set tkName $name
			set ver ""
			set vfile [file join $path version.txt]
			if {[file exists $vfile]} {
				set chan [open $vfile]
				set ver [string trim [gets $chan]]
				close $chan
				if {$ver ne ""} {
					if {[regexp {^(.+)-([0-9][^-]*)$} $name -> base suffix] && [string match "${suffix}*" $ver]} {
						set tkName $base
						set displayName $base
					}
				}
			}
			regsub {Tk$} $displayName "" shortName
			regsub {r[0-9]+$} $ver "" baseVer
			if {$baseVer ne ""} {
				set label "$shortName $baseVer"
			} else {
				set label $shortName
			}
			if {$ver ne ""} {
				set tkLabel "$tkName $ver"
			} else {
				set tkLabel $tkName
			}
			lappend Priv(variant,label) $label
			lappend Priv(variant,tkLabel) $tkLabel
		}
	}

	wm withdraw .
	if {[llength [info commands console]]} {
		console hide
	}

	# Do this *before* the ttk import stuff
	if {[tk windowingsystem] eq "x11" && ![winfo exists .tkcon]} {
		set dirs [glob -nocomplain -type d -directory [file join $Priv(root) lib] tkcon-*]
		if {[llength $dirs]} {
			set tkcon [file join [lindex $dirs end] tkcon.tcl]
			if {[file exists $tkcon]} {
				uplevel #0 [list source $tkcon]
				set ::tkcon::PRIV(showOnStartup) 0
				set ::tkcon::PRIV(protocol) {tkcon hide}
				tkcon::Init -exec "" -root .tkcon
				bind all <Control-KeyPress-C> {
					after idle {tkcon show}
					break
				}
			}
		}
	}

	catch {
#		error "Skip using tile"
#		package require tile
		namespace eval ::ttk {
			namespace export button checkbutton entry radiobutton notebook \
				scrollbar
		}
		namespace eval :: {
			namespace import -force ttk::button ttk::checkbutton \
				ttk::radiobutton ttk::notebook ttk::scrollbar
		}
		set ::UseTile 1
	}

	# If there is only one installed variant, don't ask
	if {[llength $Priv(variant,shlib)] == 1} {
		boot [lindex $Priv(variant,shlib) 0]

	# Try default variant
	} elseif {[TryDefaultVariant]} {
	
	# More than one installed variant, allow the user to choose one
	} else {
uplevel #0 [list source [file join $Priv(root) tk library utils.tcl]]
		Boot::ChooseVariant
	}

	# Clean up
	namespace delete ::Boot

	return
}

# /home/./tnb/foo/../bar ==> /home/tnb/bar
proc Boot::CleanPath {path} {

	return [file normalize $path]

###

	set result {}
	foreach elem [file split $path] {
		if {$elem eq "."} continue
		if {$elem eq ".."} {
			set result [lrange $result 0 end-1]
			continue
		}
		lappend result $elem
	}

	return [file join {*}$result]
}

proc Boot::TryDefaultVariant {} {

	variable Priv

	set path [file join $Priv(root) tk config variant]
	if {![file exists $path]} {
		return 0
	}

	set chan [open $path]
	set string [string trim [gets $chan]]
	close $chan

	if {[string length $string]} {
		set i [lsearch -exact $Priv(variant,name) $string]
		if {$i == -1} {
			return 0
		}
		set shlib [lindex $Priv(variant,shlib) $i]
		boot $shlib
		return 1
	}

	return 0
}

proc Boot::SaveDefaultVariant {name} {

	variable Priv

	set path [file join $Priv(root) tk config variant]

	if {!$Priv(always)} {
		if {[file exists $path]} {
			file delete $path
		}
		return
	}

	set chan [open $path w]
	puts $chan $name
	close $chan

	return
}

# Boot::MakeDivider --
#
#	Creates a typical divider.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Boot::MakeDivider {divider orient} {

	if {[tk windowingsystem] eq "x11"} {
		set relief sunken
	}
	if {[tk windowingsystem] eq "win32"} {
		set relief groove
	}
	switch -- $orient {
		x {set option -height}
		y {set option -width}
	}

	return [frame $divider -borderwidth 1 $option 2 -relief $relief]
}

proc Boot::VariantInfo {name} {

	# Returns: {title meta summary highlights lineage lastUpstream}
	switch -- $name {
		AngbandTk-2.8.3 {
			return [list \
				"Angband 2.8.3" \
				"Ben Harrison's classic Angband checkpoint" \
				"The iconic late-1990s Vanilla Angband release that established the modern clean codebase, classic town layout, and traditional 100-level descent to Morgoth." \
				"Classic 2.8.3 gameplay, traditional spellbooks, and authentic options." \
				"" \
				"February 1998"]
		}
		AngbandTk-2.9.3 {
			return [list \
				"Angband 2.9.3" \
				"Robert Ruehlmann's definitive Angband release" \
				"Polished Vanilla Angband with refined dungeon generation, expanded monster and artifact lists, and quality-of-life improvements while preserving the classic 100-level crawl." \
				"Classic 100-level dungeon, expanded monsters and artifacts, and refined gameplay options." \
				"" \
				"July 2001"]
		}
		AnimebandTk {
			return [list \
				"Animeband" \
				"Ernest Huang's anime-themed Angband variant" \
				"A lighthearted, action-packed overhaul of Angband replacing Tolkien monsters, items, races, and classes with anime archetypes, signature techniques, and special powers." \
				"Anime races and classes, themed monsters and artifacts, and signature special abilities." \
				"Derived from Angband 2.9.3." \
				"March 2008"]
		}
		CthAngbandTk {
			return [list \
				"CthAngband" \
				"Dean Anderson's Lovecraftian skill-based variant" \
				"Merges Angband with H.P. Lovecraft's Cthulhu Mythos and a deep skill-advancement system. Explore a multi-town wilderness, manage sanity and corruption, and master arcane or shamanic arts." \
				"27 trainable skills, 13 character templates, 4 magic schools, Shaman spirit pacts, wilderness travel, and quests." \
				"Derived from ZAngband 2.1.0 (from Angband 2.8.x)." \
				"2001"]
		}
		D11AngbandTk {
			return [list \
				"D11Angband" \
				"Stefan \"Dunkelelf\" Jurisch's Underdark-themed variant" \
				"An Angband variant inspired by the Underdark, featuring playable Drow and Drider races, attribute training, customizable Word of Recall depths, and quick-cast spells." \
				"Drow and Drider racial powers, attribute training, Quick Spells, and backpack storage artifact." \
				"Derived from Angband 2.9.3." \
				"2001"]
		}
		DiscbandTk {
			return [list \
				"Discband" \
				"Joel Kleitman's Discworld-themed Zangband variant" \
				"Set in Terry Pratchett's Discworld atop classic Zangband. Roam Ankh-Morpork and the surrounding wilderness with Discworld races, classes, humor, and themed quests." \
				"Ankh-Morpork town and wilderness, Discworld races and classes, dual-realm magic, and quests." \
				"Derived from ZAngband 2.4.0." \
				"2000"]
		}
		DrangbandTk {
			return [list \
				"DrAngband" \
				"Aaron Mandelbaum, Tom Morton & Dr. Andrew White's dragon variant" \
				"Play as one of 10 distinct dragon races (or Pixie/Yeek) in a dragon-centric take on Angband. Grow stronger to unlock devastating breath weapons and wear up to six rings at once." \
				"10 playable dragon races, breath weapons (U), 6 ring slots, weapon skills, and monster mana." \
				"Derived from Vanilla Angband (2.8.x / 2.9.x lineage)." \
				"July 2001"]
		}
		EasybandTk {
			return [list \
				"Easyband" \
				"Andres Zanzani's beginner-friendly Angband variant" \
				"Designed for a faster, more forgiving dungeon crawl with generous starting options, streamlined inventory management, and powerful survival conveniences." \
				"PowPlayer and Snip races, auto-squelch, Blood of Life, and quick Identify/Cure commands." \
				"Derived from Angband 2.9.2." \
				"June 2001"]
		}
		EyAngbandTk {
			return [list \
				"EyAngband" \
				"Eytan Zweig's revamped Angband variant" \
				"Overhauls Angband's magic, traps, alchemy, and character races with distinctive mechanics like musical instruments, redesigned monster AI, and custom town architecture." \
				"Revamped magic and alchemy, monster traps, musical instrument slot, and custom town layout." \
				"Derived from Vanilla Angband (2.9.3 / 3.0.x lineage)." \
				"2004"]
		}
		FrazbandTk {
			return [list \
				"Frazband" \
				"Benjamin Mann's Zangband-based variant" \
				"Builds on Zangband's scrolling wilderness and fields engine with a reworked magic system, the Wizardry realm, selectable difficulty levels, and tougher monster groups." \
				"Wizardry realm, selectable difficulty levels, improved monster AI, and Sauron/Morgoth quests." \
				"Derived from ZAngband 2.6.2." \
				"2002"]
		}
		GumbandTk {
			return [list \
				"Gumband" \
				"Joseph W. Dixon & R. Dan Henry's classic Zangband variant" \
				"A sprawling Zangband-derived variant packed with character-building options: 23 races, 14 classes, 7 magic realms, 4 mutation sets, and a Psyche stat." \
				"23 races, 14 classes (Weaponmaster, Archer, Beastmaster), 7 magic realms, mutations, and quests." \
				"Derived from ZAngband 2.2.x." \
				"January 2010"]
		}
		KAngbandTk {
			return [list \
				"KAngband" \
				"Ken Wigle, Mark Howson & John I'anson-Holton's quest variant" \
				"Expands Vanilla Angband with selectable story plots, structured dungeon quests, an Arena for gladiatorial combat, and additional town buildings." \
				"Selectable plot quests, Arena battles, Race Legends Hall of Fame, and classic Angband gameplay." \
				"Derived from Angband 2.9.3 (incorporating quest/arena ideas from ZAngband)." \
				"2001"]
		}
		OAngbandTk {
			return [list \
				"OAngband" \
				"Leon Marrick & Bahman Rabii's Opinion Angband" \
				"Rebalances Vanilla Angband around tactical combat, meaningful equipment choices, class specialties, item sets, and smarter monsters without bloating the dungeon." \
				"Refactored combat engine, class specialties, item sets, monster traps, and point-based birth." \
				"Derived from Vanilla Angband (2.8.3 / 2.9.x lineage)." \
				"2006"]
		}
		PsiAngbandTk {
			return [list \
				"PsiAngband" \
				"Aram Harrow, Matthias Kurzke, Jonathan Ellis & Mawende's psionics variant" \
				"A psionics-focused Angband variant introducing the Psionicist class, Psionic Foci, metapsionic disciplines, force walls, trap kits, and a town Bookstore." \
				"Psionicist class, Psionic Foci, force walls, monster trap kits, and Bookstore building." \
				"Derived from Angband 2.9.2." \
				"June 2001"]
		}
		SangbandTk {
			return [list \
				"Sangband" \
				"Leon Marrick's Skills Angband" \
				"Replaces rigid character classes with 36 trainable skills and 65 talents. Forge your own weapons, infuse essences, brew potions, swear oaths, and shape any build you imagine." \
				"Classless 36-skill / 65-talent progression, 14 races, forging and alchemy, oaths, and quests." \
				"Derived from Vanilla Angband (2.8.x) and OAngband." \
				"2009"]
		}
		SteambandTk {
			return [list \
				"Steamband" \
				"Courtney Campbell's Victorian steampunk variant" \
				"Descend an inverted Victorian dungeon using firearms, tonics, clockwork mechanisms, ray guns, steamware implants, and Wound Points across 25 races and 225 skills." \
				"25 races (Automaton, Steam-Mecha, Fae), 225 skills, Library quests, Steamware Lab, and Wound Points." \
				"Derived from EyAngband and NPPAngband (Angband 2.9.x / 3.0.x lineage)." \
				"December 2007"]
		}
		ZAngbandTk-2.4.0 {
			return [list \
				"ZAngband 2.4.0" \
				"Topi Ylinen & Robert Ruehlmann's classic Zelazny Angband" \
				"The classic ZAngband checkpoint featuring Roger Zelazny's Amber theme, dual-realm spellcasting, random and fixed quests, mutations, and classic wilderness towns." \
				"Dual-realm magic, classic wilderness and quests, mutations, pets, and Amber lore." \
				"Derived from Vanilla Angband (2.8.x lineage)." \
				"January 2000"]
		}
		ZAngbandTk-2.6.2 {
			return [list \
				"ZAngband 2.6.2" \
				"Steven Fuerst & the ZAngband Development Team" \
				"Major evolution of ZAngband introducing a seamless fractal scrolling wilderness, the fields engine for terrain and spell effects, expanded quests, and refined gameplay." \
				"Fractal scrolling wilderness, fields engine, dual-realm magic, mutations, and pets." \
				"" \
				"August 2001"]
		}
		default {
			return [list \
				$name \
				"Installed OmnibandTk Redux variant" \
				"Select this variant and click OK to launch." \
				"" \
				"" \
				""]
		}
	}
}
# Variants that have passed the full 9/9 playtest checklist (docs/PLAYTEST_CHECKLIST.md)
proc Boot::VariantTested {name} {

	if {$name in {
		AngbandTk-2.8.3
		AngbandTk-2.9.3
		D11AngbandTk
		DiscbandTk
		EasybandTk
		FrazbandTk
		KAngbandTk
		OAngbandTk
		SteambandTk
		ZAngbandTk-2.4.0
		ZAngbandTk-2.6.2
	}} {
		return 1
	}
	return 0
}

proc Boot::FilterVariants {win lb} {

	variable Priv

	# Preserve currently selected variant if it stays visible
	set prevName ""
	set sel [$lb curselection]
	if {[llength $sel]} {
		set prevName [lindex $Priv(variant,name) [lindex $sel 0]]
	}

	set Priv(hover) -1
	set Priv(variant,name) {}
	set Priv(variant,label) {}
	set Priv(variant,tkLabel) {}
	set Priv(variant,shlib) {}
	set Priv(variant,tested) {}

	set total [llength $Priv(all,name)]
	set testedCount 0
	foreach name $Priv(all,name) label $Priv(all,label) tkLabel $Priv(all,tkLabel) shlib $Priv(all,shlib) {
		set tested [VariantTested $name]
		if {$tested} {
			incr testedCount
		}
		if {!$tested && !$Priv(showUntested)} {
			continue
		}
		lappend Priv(variant,name) $name
		lappend Priv(variant,label) $label
		lappend Priv(variant,tkLabel) $tkLabel
		lappend Priv(variant,shlib) $shlib
		lappend Priv(variant,tested) $tested
	}

	# Dim untested entries slightly so playtested variants stand out
	set i 0
	foreach tested $Priv(variant,tested) {
		if {$tested} {
			$lb itemconfigure $i -foreground White -selectforeground White
		} else {
			$lb itemconfigure $i -foreground "#808080" -selectforeground "#CCCCCC"
		}
		incr i
	}

	# Update header message
	set untestedCount [expr {$total - $testedCount}]
	if {$Priv(showUntested)} {
		$win.message configure -text "Welcome to OmnibandTk Redux v0.4.2-beta. Showing all $total installed variants ($testedCount playtested, $untestedCount untested). Hover or select any variant to view its details."
	} else {
		$win.message configure -text "Welcome to OmnibandTk Redux v0.4.2-beta. Showing $testedCount playtested variants ($untestedCount untested hidden). Hover or select any variant to view its details."
	}

	# Restore selection or default to row 0
	$lb selection clear 0 end
	set newIdx 0
	if {$prevName ne ""} {
		set found [lsearch -exact $Priv(variant,name) $prevName]
		if {$found >= 0} {
			set newIdx $found
		}
	}
	if {[llength $Priv(variant,name)] > 0} {
		$lb selection set $newIdx
		$lb activate $newIdx
		$lb see $newIdx
		ShowVariantDesc $win $newIdx
	}

	return
}

proc Boot::ShowVariantDesc {win idx} {

	variable Priv

	if {$idx eq "" || $idx < 0 || $idx >= [llength $Priv(variant,name)]} {
		return
	}

	set name [lindex $Priv(variant,name) $idx]
	set tkLabel [lindex $Priv(variant,tkLabel) $idx]
	set tested [lindex $Priv(variant,tested) $idx]
	lassign [VariantInfo $name] title meta summary highlights lineage lastUpstream

	set txt $win.frameBody.frameDesc.text
	$txt configure -state normal
	$txt delete 1.0 end

	$txt insert end "$title\n" title
	$txt insert end "$tkLabel  \u2014  $meta\n" meta
	if {$lastUpstream ne ""} {
		$txt insert end "Released : $lastUpstream\n" meta
	}
	if {$tested} {
		$txt insert end "Status: Playtested\n\n" statusOk
	} else {
		$txt insert end "Status: Untested (not yet playtested)\n\n" statusUntested
	}
	$txt insert end "$summary" body
	if {$highlights ne ""} {
		$txt insert end "\n\n" body
		$txt insert end "Key Features:\n" label
		$txt insert end $highlights body
	}
	if {$lineage ne ""} {
		$txt insert end "\n\n" body
		$txt insert end "Lineage:\n" label
		$txt insert end $lineage body
	}

	$txt configure -state disabled
	return
}

proc Boot::Motion_Variant {win lb x y} {

	variable Priv

	set row [$lb nearest $y]
	set bbox [$lb bbox $row]
	if {$bbox eq ""} {
		Leave_Variant $win $lb
		return
	}
	lassign $bbox bx by bw bh
	if {$y < $by || $y > ($by + $bh)} {
		Leave_Variant $win $lb
		return
	}
	if {$row == $Priv(hover)} return
	set Priv(hover) $row
	ShowVariantDesc $win $row
	return
}

proc Boot::Leave_Variant {win lb} {

	variable Priv

	if {$Priv(hover) == -1} return
	set Priv(hover) -1
	set sel [$lb curselection]
	if {[llength $sel]} {
		ShowVariantDesc $win [lindex $sel 0]
	}
	return
}

proc Boot::ChooseVariant {} {

	variable Priv
	global tcl_platform

	set win .chooseVariant
	toplevel $win
	wm title $win "OmnibandTk Redux v0.4.2-beta - Choose Variant"
	wm protocol $win WM_DELETE_WINDOW "set Boot::Priv(button) cancel"

	# Set the window icon on Win32
	if {[tk windowingsystem] eq "win32"} {
		wm iconbitmap . -default [file join $Priv(root) tk image angbandtk.ico]
	}

	# Preserve full discovered list for hide/show untested filtering
	set Priv(all,name) $Priv(variant,name)
	set Priv(all,label) $Priv(variant,label)
	set Priv(all,tkLabel) $Priv(variant,tkLabel)
	set Priv(all,shlib) $Priv(variant,shlib)
	set Priv(hover) -1
	set Priv(showUntested) 1

	#
	# Message
	#

	message $win.message -width 660 -anchor w -justify left -text ""

	#
	# Body: Listbox (left) + Description Pane (right)
	#

	set body $win.frameBody
	frame $body -borderwidth 0

	set frameList $body.frameList
	frame $frameList -borderwidth 1 -relief sunken -background Black
	set lb $frameList.listbox
	listbox $lb -width 24 -height 18 \
		-yscrollcommand "$frameList.yscroll set" \
		-borderwidth 0 -highlightthickness 0 \
		-background Black -foreground White \
		-selectbackground "#0044AA" -selectforeground White \
		-activestyle none -exportselection 0 \
		-listvariable ::Boot::Priv(variant,label)
	scrollbar $frameList.yscroll -orient vertical -command "$lb yview"
	pack $lb -side left -fill both -expand yes
	pack $frameList.yscroll -side left -fill y

	set frameDesc $body.frameDesc
	frame $frameDesc -borderwidth 1 -relief sunken -background Black
	set txt $frameDesc.text
	text $txt -width 46 -height 18 -wrap word \
		-padx 12 -pady 10 -borderwidth 0 -highlightthickness 0 \
		-background Black -foreground White -cursor arrow \
		-yscrollcommand "$frameDesc.yscroll set"
	scrollbar $frameDesc.yscroll -orient vertical -command "$txt yview"
	pack $txt -side left -fill both -expand yes
	pack $frameDesc.yscroll -side left -fill y

	# Description pane text styles (matching NSBirth Race/Class dark panes)
	set baseFont [font actual [$lb cget -font]]
	array set fOpts $baseFont
	set family $fOpts(-family)
	set size $fOpts(-size)
	set titleSize [expr {$size > 0 ? $size + 5 : $size - 5}]
	set subHeadSize [expr {$size > 0 ? $size + 1 : $size - 1}]
	$txt tag configure title -font [list $family $titleSize bold] -foreground White
	$txt tag configure meta -font [list $family $size italic] -foreground "#B8C4D8"
	$txt tag configure statusOk -font [list $family $size bold] -foreground "#66FF66"
	$txt tag configure statusUntested -font [list $family $size bold] -foreground "#FFCC44"
	$txt tag configure label -font [list $family $subHeadSize bold] -foreground White
	$txt tag configure body -font [list $family $size] -foreground "#EAEAEA"
	$txt configure -state disabled

	grid $frameList -row 0 -column 0 -sticky nsew
	grid $frameDesc -row 0 -column 1 -sticky nsew -padx {8 0}
	grid rowconfigure $body 0 -weight 1
	grid columnconfigure $body 0 -weight 0
	grid columnconfigure $body 1 -weight 1

	# Selection, keyboard navigation, double-click, and hover-help bindings
	bind $lb <<ListboxSelect>> [list apply {{win lb} {
		set sel [$lb curselection]
		if {[llength $sel]} {
			Boot::ShowVariantDesc $win [lindex $sel 0]
		}
	}} $win $lb]
	bind $lb <Double-Button-1> "set Boot::Priv(button) ok"
	bind $lb <Motion> [list Boot::Motion_Variant $win $lb %x %y]
	bind $lb <Leave> [list Boot::Leave_Variant $win $lb]

	#
	# Footer: Checkbutton (left) + Buttons (right)
	#

	set footer $win.frameFooter
	frame $footer -borderwidth 0

	set frameChecks $footer.frameChecks
	frame $frameChecks -borderwidth 0

	checkbutton $frameChecks.showUntested -text "Show untested variants" \
		-variable ::Boot::Priv(showUntested) \
		-command [list Boot::FilterVariants $win $lb]

	set Priv(always) 0
	checkbutton $frameChecks.check -text "Always choose this variant" \
		-variable ::Boot::Priv(always)

	pack $frameChecks.showUntested -side left -anchor w
	pack $frameChecks.check -side left -anchor w -padx {16 0}

	set frameBtn $footer.frameButton
	frame $frameBtn -borderwidth 0
	button $frameBtn.buttonCont -text OK -command "set Boot::Priv(button) ok" \
		-width 11
	button $frameBtn.buttonQuit -text Quit -command "set Boot::Priv(button) cancel" \
		-width 11
	pack $frameBtn.buttonCont -side left
	pack $frameBtn.buttonQuit -side left -padx {6 0}

	pack $frameChecks -side left -anchor w
	pack $frameBtn -side right -anchor e

	NSUtils::SetDefaultButton $win $frameBtn.buttonCont
	bind $win <KeyPress-Return> "NSUtils::InvokeDefaultButton $win"
	bind $win <KeyPress-Escape> "NSUtils::InvokeButton $frameBtn.buttonQuit"

	pack $win.message -side top -fill x -padx 10 -pady {10 6}
	pack $body -side top -fill both -expand yes -padx 10 -pady {0 8}
	pack [MakeDivider $win.divider x] -side top -fill x -padx 10
	pack $footer -side top -fill x -padx 10 -pady 10

	FilterVariants $win $lb
	focus $lb

	# Center the window after layout measurement
	update idletasks
	set reqW [winfo reqwidth $win]
	set reqH [winfo reqheight $win]
	wm minsize $win $reqW $reqH
	set x [expr {([winfo screenwidth $win] - $reqW) / 2 - [winfo vrootx $win]}]
	set y [expr {([winfo screenheight $win] - $reqH) / 3 - [winfo vrooty $win]}]
	wm geometry $win +$x+$y

	# Wait for a button click
	grab $win
	tkwait variable ::Boot::Priv(button)
	grab release $win

	if {$Priv(button) eq "cancel"} exit

	# Tell angband.exe which DLL to load
	set row [lindex [$lb curselection] 0]
	if {$row eq ""} { set row 0 }
	set shlib [lindex $Priv(variant,shlib) $row]
	boot $shlib

	SaveDefaultVariant [lindex $Priv(variant,name) $row]

	destroy $win

	return
}

Boot::Boot

