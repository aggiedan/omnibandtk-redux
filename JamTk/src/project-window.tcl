namespace eval ProjectWindow {

	variable MenuString
	variable Priv

# namespace eval ProjectWindow
}

# ProjectWindow::InitModule --
#
#	One-time-only-ever initialization.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::InitModule {} {

	variable Priv

	InitImageIfNeeded Image_Begin begin.gif
	InitImageIfNeeded Image_File file.gif
	InitImageIfNeeded Image_Stop stop.gif
	InitImageIfNeeded Image_Quit quit.gif
	InitImageIfNeeded Image_FoldExpand mac-expand.gif
	InitImageIfNeeded Image_FoldCollapse mac-collapse.gif

	NSModule::LoadIfNeeded ActivityIndicator
	NSModule::LoadIfNeeded NSProgressBar

	# jam.exe can read this to find Jambase
	set ::env(JAMBASE) [Path rules Jambase]

	set ::env(JAMTK_DIR) [Path]
	set ::env(JAM_RULES_DIR) [Path rules]

	set Priv(options) [list dryRun "Dry Run" force "Force Build" \
		doDeps "Update Deps" doReqs "Update Reqs" doOpts "Update Opts"]

	return
}

# ProjectWindow::CloseModule --
#
#	One-time-only-ever cleanup.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::CloseModule {} {

	return
}

# ProjectWindow::ProjectWindow --
#
#	Object constructor called by NSObject::New().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::ProjectWindow {oop} {

	Info $oop action install
	Info $oop nextFoldId 0
	Info $oop projectId 0
	Info $oop projectName ""
	Info $oop radio -1
	Info $oop seeId ""

	Info $oop progress,max,target 0

	InitWindow $oop

	Info $oop opt,doDeps 1
	Info $oop opt,doReqs 1
	
	set win [Info $oop win]
	wm geometry $win +0+0
	wm deiconify $win

	# Destroy the object along with the toplevel (later)
	Utils::DestroyObjectWithWidget ProjectWindow $oop $win

	bind $win <Control-KeyPress-n> "ProjectWindow::DoCommand $oop E_NEW_WINDOW"
	bind $win <Control-KeyPress-w> "ProjectWindow::DoCommand $oop E_CLOSE"
	bind $win <Control-KeyPress-q> "ProjectWindow::DoCommand $oop E_QUIT"
	bind $win <Control-KeyPress-t> "ProjectWindow::DoCommand $oop E_TARGET"
	bind $win <Control-KeyPress-b> "ProjectWindow::DoCommand $oop E_BEGIN"
	bind $win <Control-KeyPress-period> "ProjectWindow::DoCommand $oop E_STOP"
	bind $win <KeyPress-Delete> "ProjectWindow::DoCommand $oop E_CLEAR"
	bind $win <Control-KeyPress-a> "ProjectWindow::DoCommand $oop E_SELECT_ALL"

	return
}

# ProjectWindow::~ProjectWindow --
#
#	Object destructor called by NSObject::Delete().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::~ProjectWindow {oop} {

	return
}

# ProjectWindow::Info --
#
#	Query and modify info.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Info {oop info args} {

	global ProjectWindow

	# Verify the object
	NSObject::CheckObject ProjectWindow $oop

	# Set info
	if {[llength $args]} {
		switch -- $info {
			default {
				set ProjectWindow($oop,$info) [lindex $args 0]
			}
		}

	# Get info
	} else {
		switch -- $info {
			default {
				return $ProjectWindow($oop,$info)
			}
		}
	}

	return
}

# ProjectWindow::InitWindow --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::InitWindow {oop} {

	set win .projectWindow$oop
	toplevel $win
	wm title $win "JamTk (No Project)"

	# Start out withdrawn (hidden)
	wm withdraw $win

	# Do stuff when window closes
	wm protocol $win WM_DELETE_WINDOW "bell ; # ProjectWindow::Close $oop"

	Info $oop win $win

	# Menus
	InitMenus $oop

	#
	# Toolbar
	#

	set showLabel 1
	set showImage 1
	set toolbarId [MakeToolbar $win 18]
	NSWin98Toolbar::AddTool $toolbarId -image Image_Begin -label Begin \
		-command "ProjectWindow::DoCommand $oop E_BEGIN" \
		-height 1 -width 1 -heightlabel 14 -heightimage 18 -widthimage 18 \
		-showlabel $showLabel -showimage $showImage
	NSWin98Toolbar::AddTool $toolbarId -image Image_Stop -label Stop \
		-command "ProjectWindow::DoCommand $oop E_STOP" \
		-height 1 -width 1 -heightlabel 14 -heightimage 18 -widthimage 18 \
		-showlabel $showLabel -showimage $showImage -state disabled
	NSWin98Toolbar::AddTool $toolbarId -image Image_Quit -label Quit \
		-command "ProjectWindow::DoCommand $oop E_QUIT" \
		-height 1 -width 1 -heightlabel 14 -heightimage 18 -widthimage 18 \
		-showlabel $showLabel -showimage $showImage
	set toolbar [NSWin98Toolbar::Info $toolbarId frame]

	Info $oop button,build [NSWin98Toolbar::GetTool $toolbarId 1]
	Info $oop button,stop [NSWin98Toolbar::GetTool $toolbarId 2]
	Info $oop toolbarId $toolbarId
	
	#
	# (Gratuitous) Toolbar divider
	#

	set canvas $toolbar.divider
	canvas $canvas \
		-borderwidth 0 -highlightthickness 0 -width 9 -height 16
	set background [$canvas cget -background]
	set x 0
	set y 1
	for {set i 0} {$i < 10} {incr i} {
		set y2 [expr {$y + 2}]
		$canvas create line $x $y 6 [expr {$y - 6}] \
			-fill [Global SystemButtonHighlight]
		$canvas create line $x [expr {$y + 1}] 6 [expr {$y + 1 - 6}] \
			-fill [Global SystemButtonHighlight]
		$canvas create line $x $y2 6 [expr {$y2 - 6}] \
			-fill [Global SystemButtonShadow]
		$canvas create line $x [expr {$y2 + 1}] 6 [expr {$y2 + 1 - 6}] \
			-fill [Global SystemButtonShadow]
		incr y 6
	}
	$canvas create line 0 0 6 0 -fill $background
	$canvas create line 0 0 6 0 -fill $background -tags bottom
	pack $canvas \
		-before [NSWin98Toolbar::GetTool $toolbarId 1] -side left -fill y
#	bind $canvas <Configure> \
#		"ProjectWindow::ConfigureToolbar $oop %W %h %w"

	#
	# Progress bars
	#

	set progress $toolbar.progress
	frame $progress \
		-borderwidth 0
	frame $progress.p1 \
		-borderwidth 0
	label $progress.p1.l1 \
		-text "Projects:" -borderwidth 0
	set p1Id [NSObject::New NSProgressBar $progress.p1 150 10]
	frame $progress.p2 \
		-borderwidth 0
	label $progress.p2.l2 \
		-text "Targets:" -borderwidth 0
	set p2Id [NSObject::New NSProgressBar $progress.p2 150 10]
	pack $progress.p1.l1 \
		-side left -padx 2
	pack [NSProgressBar::Info $p1Id frame] \
		-side left
	pack $progress.p2.l2 \
		-side left -padx 2
	pack [NSProgressBar::Info $p2Id frame] \
		-side left
	pack $progress.p1 \
		-side top -anchor e
	pack $progress.p2 \
		-side top -anchor e
	pack $progress \
		-side right -padx 4
	Info $oop progressId,project $p1Id
	Info $oop progressId,target $p2Id
	
#Progress $oop project 5 10
#Progress $oop target 75 100

	#
	# Text
	#

	set frame $win.frame
	frame $frame \
		-borderwidth 1 -relief sunken
	text $frame.text \
        -yscrollcommand "$frame.yscroll set" \
        -xscrollcommand "$frame.xscroll set" \
		-font [Global font] -borderwidth 0 \
		-wrap word
    scrollbar $frame.yscroll \
        -orient vertical -command "$frame.text yview"
    scrollbar $frame.xscroll \
        -orient horizontal -command "$frame.text xview"

	Info $oop text $frame.text

	$frame.text tag configure COMMENT -foreground Blue
	$frame.text tag configure BLURB -foreground DarkGreen
	$frame.text tag configure ERROR -foreground Red

	$frame.text tag configure text1 -lmargin1 16 -lmargin2 16 -background #FFFFE0
	$frame.text tag configure text2 -lmargin1 16 -lmargin2 16 -background gray90

	bindtags $frame.text [list $frame.text $win all]
	$frame.text configure -cursor {}

	#
	# Statusbar
	#

	set statusBar $win.statusBar
	MakeStatusBar $statusBar 20
	Info $oop statusBar $statusBar

	# Activity indicator says we're busy
	set label [$win.statusBar itemcget t2 -label]
	set height [expr {[winfo reqheight $label] - [$label cget -borderwidth] * 2 
		- [$label cget -pady] * 2}]
	set actId [NSObject::New ActivityIndicator $label 100 $height]
	pack [ActivityIndicator::Info $actId canvas] -anchor center -expand yes
	Info $oop actId $actId

	#
	# Geometry
	#

    grid rowconfig $frame 0 -weight 1
    grid rowconfig $frame 1 -weight 0
    grid columnconfig $frame 0 -weight 1
    grid columnconfig $frame 1 -weight 0

    grid $frame.text \
        -row 0 -column 0 -rowspan 1 -columnspan 1 -sticky news
    grid $frame.yscroll \
        -row 0 -column 1 -rowspan 1 -columnspan 1 -sticky ns
    grid $frame.xscroll \
        -row 1 -column 0 -rowspan 1 -columnspan 1 -sticky ew

	grid rowconfig $win 1 -weight 0
	grid rowconfig $win 2 -weight 1
	grid rowconfig $win 3 -weight 0
	grid columnconfig $win 0 -weight 1
 
	if {[Platform windows]} {
	    grid [frame $win.divider -borderwidth 1 -relief sunken -height 2] \
	        -row 0 -column 0 -rowspan 1 -columnspan 1 -sticky ew
	}
	grid $toolbar \
		-row 1 -column 0 -rowspan 1 -columnspan 1 -sticky ew
	grid $frame \
		-row 2 -column 0 -rowspan 1 -columnspan 1 -sticky news
	grid $statusBar \
		-row 3 -column 0 -rowspan 1 -columnspan 1 -sticky ew

	return
}

# ProjectWindow::InitMenus --
#
#	Create menus in the toplevel associated with this object.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::InitMenus {oop} {

	variable MenuString
	variable Priv

	set win [Info $oop win]
	set mod "Ctrl"

	#
	# Menu bar
	#

	set mbarId [MakeMenu $win -tearoff 0 \
		-postcommand "ProjectWindow::MenuSetup $oop" -identifier MENUBAR]
	Info $oop mbarId $mbarId

	# Context-sensitive help
	NSMenu::Info $mbarId menuSelectCmd "ProjectWindow::MenuSelect $oop"

	# Call our command when an entry is invoked
	NSMenu::Info $mbarId invokeCmd "ProjectWindow::MenuInvoke $oop"

	#
	# File Menu
	#

	MakeMenu $mbarId -tearoff 0 -identifier MENU_FILE
	NSMenu::MenuInsertEntry $mbarId -end MENUBAR -type cascade \
		-menu MENU_FILE -label File -underline 0 \
		-identifier M_FILE

	set entries {}
	lappend entries [list -type command -label "New Window" \
		-accelerator $mod+N -identifier E_NEW_WINDOW]
	lappend entries [list -type command -label "Save As..." \
		-identifier E_SAVE_AS]
	lappend entries [list -type separator]
	lappend entries [list -type command -label Close \
		-underline 0 -accelerator $mod+W -identifier E_CLOSE]
	lappend entries [list -type command -label Quit \
		-underline 0 -accelerator $mod+Q -identifier E_QUIT]

	NSMenu::MenuInsertEntries $mbarId -end MENU_FILE $entries

	#
	# Edit Menu
	#

	MakeMenu $mbarId -tearoff 0 -identifier MENU_EDIT
	NSMenu::MenuInsertEntry $mbarId -end MENUBAR -type cascade \
		-menu MENU_EDIT -label Edit -underline 0 \
		-identifier M_EDIT

	set entries {}
	lappend entries [list -type command -label Copy \
		-underline 0 -accelerator $mod+C -identifier E_COPY]
	lappend entries [list -type command -label Clear \
		-underline 1 -accelerator Del -identifier E_CLEAR]
	lappend entries [list -type separator]
	lappend entries [list -type command -label "Select All" \
		-underline 7 -accelerator $mod+A -identifier E_SELECT_ALL]

	NSMenu::MenuInsertEntries $mbarId -end MENU_EDIT $entries

	#
	# Action Menu
	#

	MakeMenu $mbarId -tearoff 0 -identifier MENU_ACTION
	NSMenu::MenuInsertEntry $mbarId -end MENUBAR -type cascade \
		-menu MENU_ACTION -label Action -underline 0 \
		-identifier M_ACTION

	set entries {}

	NSMenu::MenuInsertEntries $mbarId -end MENU_ACTION $entries

	#
	# Project Menu
	#

	MakeMenu $mbarId -tearoff 0 -identifier MENU_PROJECT
	NSMenu::MenuInsertEntry $mbarId -end MENUBAR -type cascade \
		-menu MENU_PROJECT -label Project -underline 0 \
		-identifier M_PROJECT

	set entries {}
	set i 0
	foreach prj [ProjectMgr::Ident] {
		lappend entries [list -type radiobutton \
			-label $ProjectMgr::Project($prj,title) \
			-variable ProjectWindow($oop,radio) -value $i \
			-identifier E_PROJECT_$i]
		incr i
	}

	NSMenu::MenuInsertEntries $mbarId -end MENU_PROJECT $entries

	#
	# Options Menu
	#

	set menuId [MakeMenu $mbarId -tearoff 0 -identifier MENU_OPTIONS]
	NSMenu::MenuInsertEntry $mbarId -end MENUBAR -type cascade \
		-menu MENU_OPTIONS -label Options -underline 0 \
		-identifier M_OPTIONS

	set entries {}
	foreach {opt label} $Priv(options) {
		set ident E_OPTION_$opt
		Info $oop opt,$opt 0
		lappend entries [list -type checkbutton -label $label \
			-variable ::ProjectWindow($oop,opt,$opt) \
			-identifier $ident]
	}

	if {[Platform windows]} {

		# Toolset submenu
		set menu2 [MakeMenu $menuId -tearoff 0 -identifier MENU_TOOLSET]
		NSMenu::Info $menu2 setupMode normal
	
		Info $oop toolset [Global toolset]
		set entries2 {}
		lappend entries2 [list -type radiobutton -label Borland \
			-variable ::ProjectWindow($oop,toolset) -value BORLANDC \
			-identifier E_TOOLSET_BORLANDC]
		lappend entries2 [list -type radiobutton -label Cygwin \
			-variable ::ProjectWindow($oop,toolset) -value CYGWIN \
			-identifier E_TOOLSET_CYGWIN]
		lappend entries2 [list -type radiobutton -label LCC-Win32 \
			-variable ::ProjectWindow($oop,toolset) -value LCC \
			-identifier E_TOOLSET_LCC]
		lappend entries2 [list -type radiobutton -label Mingw \
			-variable ::ProjectWindow($oop,toolset) -value Mingw \
			-identifier E_TOOLSET_MINGW]
		NSMenu::MenuInsertEntries $mbarId -end MENU_TOOLSET $entries2
	
		lappend entries [list -type cascade -label Toolset -menu MENU_TOOLSET \
			-identifier M_TOOLSET]
	}

	NSMenu::MenuInsertEntries $mbarId -end MENU_OPTIONS $entries

	#
	# Help Menu
	#

	MakeMenu $mbarId -tearoff 0 -identifier MENU_HELP
	NSMenu::MenuInsertEntry $mbarId -end MENUBAR -type cascade \
		-menu MENU_HELP -label Help -underline 0 \
		-identifier M_HELP

	set entries {}
	lappend entries [list -type command -label Help \
		-underline 0 -identifier E_HELP]
	NSMenu::MenuInsertEntries $mbarId -end MENU_HELP $entries

	return
}

# ProjectWindow::MenuSetup --
#
#	Prepare to post the menus.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::MenuSetup {oop mbarId} {

	variable Priv

	set text [Info $oop text]

	lappend identList E_NEW_WINDOW E_SAVE_AS E_CLOSE E_QUIT
	if {[llength [$text tag ranges sel]]} {
		lappend identList E_COPY
	}
	lappend identList E_CLEAR E_SELECT_ALL

	set i 0
	foreach prj [ProjectMgr::Ident] {
		lappend identList E_PROJECT_$i
		incr i
	}

	foreach {opt label} $Priv(options) {
		lappend identList E_OPTION_$opt
	}

	lappend identList M_TOOLSET

	set projectId [Info $oop projectId]
	if {$projectId} {
		foreach {act label} [Project::Actions $projectId] {
			lappend identList PD_ACT_$act
		}
		foreach {opt label} [Project::Options $projectId] {
			lappend identList PD_OPT_$opt
		}
		foreach {cmd label} [Project::Commands $projectId] {
			lappend identList PD_CMD_$cmd
		}
	}

	lappend identList E_HELP

	NSMenu::MenuEnable $mbarId $identList

	[Info $oop statusBar] cover show

	return
}

# ProjectWindow::MenuSelect --
#
#	Displays a help string associated with a menu entry.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::MenuSelect {oop menuId index ident} {

	variable MenuString

	switch -- $ident {
		{} {
			set desc {}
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

	[Info $oop statusBar] cover set $desc
	if {![string length $desc]} {
		if {$menuId == [Info $oop mbarId]} {
			[Info $oop statusBar] cover hide
		}
	}

	return
}

# ProjectWindow::MenuInvoke --
#
#	Called when a menu entry is invoked.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::MenuInvoke {oop menuId ident} {

	DoCommand $oop $ident

	return
}

# ProjectWindow::Close --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Close {oop} {

	destroy [Info $oop win]

	return
}

# ProjectWindow::SeeEnd --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::SeeEnd {oop args} {

	set text [Info $oop text]

	# Do it
	if {[llength $args]} {
		$text see end
		Info $oop seeId ""
		return
	}

	# Already scheduled
	if {[string length [Info $oop seeId]]} return

	# If the vertical scrollbar is currently at the bottom, then
	# we will keep the text scrolled to the bottom.
	if {[string match "* 1" [$text yview]]} {
		Info $oop seeId [after 100 "ProjectWindow::SeeEnd $oop 1"]
	}

	return
}

# ProjectWindow::Text --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Text {oop string} {

	set text [Info $oop text]
	SeeEnd $oop
	$text insert end $string

	return
}

# ProjectWindow::Comment --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Comment {oop string} {

	set text [Info $oop text]
	SeeEnd $oop
	$text insert end $string\n COMMENT

	return
}

# ProjectWindow::Blurb --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Blurb {oop string} {

	set text [Info $oop text]
	SeeEnd $oop
	$text insert end $string\n BLURB

	return
}

# ProjectWindow::Error --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Error {oop string} {

	set text [Info $oop text]
	SeeEnd $oop
	$text insert end $string\n ERROR

	return
}

# ProjectWindow::DoCommand --
#
#	Do a command.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::DoCommand {oop ident} {

	set win [Info $oop win]
	set text [Info $oop text]
	set mbarId [Info $oop mbarId]

	switch -glob -- $ident {
		E_NEW_WINDOW {
#			NSObject::New ProjectWindow
		}
		E_SAVE_AS {
			set path [tk_getSaveFile -parent $win -initialfile Untitled.txt]
			if {[string length $path]} {
				Write $oop $path
				Comment $oop "# Saved to \"$path\""
			}
		}
		E_CLOSE {Close $oop}
		E_QUIT {
			set answer [tk_messageBox -message "Quit now?" -parent $win \
				-icon question -title "Quit JamTk" -type yesno]
			if {$answer == "no"} return
			exit
		}

		E_COPY {
			event generate $text <<Copy>>
		}
		E_CLEAR {
			$text delete 1.0 end
		}
		E_SELECT_ALL {
			$text tag add sel 1.0 end
		}

		E_PROJECT_* {
			scan $ident E_PROJECT_%d index

			Comment $oop [string repeat # 80]

			set projectId [Info $oop projectId]
			if {$projectId} {
				set projectName [Info $oop projectName]
				Comment $oop "# Unloading project \"$projectName\""
				foreach {act label} [Project::Actions $projectId] {
					set ident PD_ACT_$act
					NSMenu::MenuDeleteEntry $mbarId $ident
				}
				foreach {opt label} [Project::Options $projectId] {
					set ident PD_OPT_$opt
					NSMenu::MenuDeleteEntry $mbarId $ident
					unset ::ProjectWindow($oop,opt,$opt)
				}
				foreach {cmd label} [Project::Commands $projectId] {
					set ident PD_CMD_$cmd
					NSMenu::MenuDeleteEntry $mbarId $ident
				}
				if {[llength [Project::Commands $projectId]]} {
					NSMenu::MenuDeleteEntry $mbarId E_SEP_1
				}
			}

			set prj [lindex [ProjectMgr::Ident] $index]
			set projectName $ProjectMgr::Project($prj,title)

			Comment $oop "# Loading project \"$projectName\""
			ProjectMgr::LoadIfNeeded $prj $oop
			set projectId [ProjectMgr::Id $prj]

			set def [Project::Info $projectId def]
			set ver [Project::Info $projectId ver]
			wm title $win "$projectName ($def $ver)"

			Info $oop projectId $projectId
			Info $oop projectName $projectName

			# Get list of actions, add to Action menu
			set entries {}
			foreach {act label} [Project::Actions $projectId] {
				set ident PD_ACT_$act
				set accel ""
				lappend entries [list -type radiobutton -label $label \
					-variable ::ProjectWindow($oop,action) -value $act \
					-accelerator $accel -identifier $ident]
			}
			NSMenu::MenuInsertEntries $mbarId -end MENU_ACTION $entries

			# Get list of options, add to Options menu
			set entries {}
			foreach {opt label} [Project::Options $projectId] {
				set ident PD_OPT_$opt
				Info $oop opt,$opt [Project::SetOption $projectId $opt]
				lappend entries [list -type checkbutton -label $label \
					-variable ::ProjectWindow($oop,opt,$opt) \
					-identifier $ident]
			}
			NSMenu::MenuInsertEntries $mbarId -end MENU_OPTIONS $entries

			# Get list of commands, add to Options menu
			set entries {}
			foreach {cmd label} [Project::Commands $projectId] {
				if {![llength $entries]} {
					lappend entries [list -type separator -identifier E_SEP_1]
				}
				set ident PD_CMD_$cmd
				lappend entries [list -type command -label $label \
					-identifier $ident]
			}
			NSMenu::MenuInsertEntries $mbarId -end MENU_OPTIONS $entries
		}

		E_BEGIN {
			set cmd [Info $oop action]
			set ident [Project::Info [Info $oop projectId] ident]
			switch -- $cmd {
				clean {
					set projectName [Info $oop projectName]
					if {[Info $oop opt,doReqs] ||
						[Info $oop opt,doDeps] ||
						[Info $oop opt,doOpts]} {
						set message "This will clean the current project and\
							others (Reqs, Deps, Opts). Continue?"
						set answer [tk_messageBox -icon question \
							-title "Clean $projectName" \
							-message $message -type yesno -parent $win]
						if {[string equal $answer no]} return
					} else {
						set answer [tk_messageBox -message "Really delete all built targets?" \
							-icon question -title "Clean $projectName" \
							-type yesno -parent $win]
						if {$answer == "no"} return
					}
				}
			}
			set max [Build::Count $ident -1]
			Activity $oop start
			Progress $oop project 0 $max
			Progress $oop target 0 1
			Build::DoCommand $ident $cmd
		}
		E_STOP {
#			Error $oop "! The stop command is not implemented"
			set projectId [ProjectMgr::Id $::Build::Cur]
			dbwin "E_STOP $::Build::Cur\n"
			Project::DoCommand $projectId stop
		}

		E_TOOLSET_* {
			scan $ident E_TOOLSET_%s toolset
			SetToolset $toolset
		}

		E_HELP {
			Help $oop
		}

		PD_CMD_* {
			scan $ident PD_CMD_%s cmd
			set projectId [Info $oop projectId]
			Project::DoCommand $projectId $cmd
		}

		PD_OPT_* {
			scan $ident PD_OPT_%s opt
			set projectId [Info $oop projectId]
			Project::SetOption $projectId $opt [Info $oop opt,$opt]
		}
	}

	return
}

# ProjectWindow::Progress --
#
#	Do a command.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Progress {oop which cur {max 0}} {

	if {$max} {
		Info $oop progress,max,$which $max
	} else {
		set max [Info $oop progress,max,$which]
	}
	NSProgressBar::SetDoneRatio [Info $oop progressId,$which] [expr {double($cur) / $max}]

	return
}

# ProjectWindow::Help --
#
#	Display on-line help.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Help {oop} {

	set win .help

	if {![winfo exists $win]} {

		toplevel $win
		wm title $win Help
		wm geometry $win +0+0

		wm protocol $win WM_DELETE_WINDOW "wm withdraw $win"

		wm withdraw $win
	
		set frame $win.frame
		frame $frame \
			-borderwidth 1 -relief sunken
		text $frame.text \
			-yscrollcommand "$frame.yscroll set" \
			-xscrollcommand "$frame.xscroll set" \
			-font [Global font] -borderwidth 0 \
			-wrap none
		scrollbar $frame.yscroll \
			-orient vertical -command "$frame.text yview"
		scrollbar $frame.xscroll \
			-orient horizontal -command "$frame.text xview"

		grid rowconfig $frame 0 -weight 1
		grid rowconfig $frame 1 -weight 0
		grid columnconfig $frame 0 -weight 1
		grid columnconfig $frame 1 -weight 0
	
		grid $frame.text \
			-row 0 -column 0 -rowspan 1 -columnspan 1 -sticky news
		grid $frame.yscroll \
			-row 0 -column 1 -rowspan 1 -columnspan 1 -sticky ns
		grid $frame.xscroll \
			-row 1 -column 0 -rowspan 1 -columnspan 1 -sticky ew

  		pack $frame -expand yes -fill both

		set text $win.frame.text
		$text delete 1.0 end

		set id [open [Path doc help.txt]]
		$text insert end [read -nonewline $id]
		close $id

		update idletasks
	}

	wm deiconify $win
	raise $win

	return
}

# ProjectWindow::Save --
#
#	Save the text to a file.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Write {oop path} {

	set text [Info $oop text]
	set chan [open $path w]
	puts -nonewline $chan [$text get 1.0 end]
	close $chan

	return
}

# ProjectWindow::Activity --
#
#	Save the text to a file.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Activity {oop action} {

	set actId [Info $oop actId]

	if {$action == "start"} {
		[Info $oop button,build] configure -state disabled
		[Info $oop button,stop] configure -state normal
		ActivityIndicator::Start $actId
	} else {
		[Info $oop button,build] configure -state normal
		[Info $oop button,stop] configure -state disabled
		ActivityIndicator::Stop $actId
	}

	return
}

# ProjectWindow:: --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Fold_Create {oop image text} {

	set wtext [Info $oop text]

	set fold [incr ::ProjectWindow($oop,nextFoldId)]
	set tagImg img$fold
	set tagTxt txt$fold
	set tagX msg$fold

	$wtext image create end -image Image_FoldExpand -name $tagImg
	$wtext insert end $text $tagTxt \n

	$wtext tag bind $tagTxt <Enter> \
		"$wtext tag configure $tagTxt -underline yes"
	$wtext tag bind $tagTxt <Leave> \
		"$wtext tag configure $tagTxt -underline no"
	$wtext tag bind $tagTxt <ButtonPress-1> \
		"ProjectWindow::Fold_Toggle $oop $fold"

	$wtext tag configure $tagX -elide yes

	Info $oop expand,$fold 0
	Info $oop text1,$fold ""
	Info $oop text2,$fold ""

	return $fold
}

# ProjectWindow:: --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Fold_Add {oop fold text1 text2} {

	set wtext [Info $oop text]

	set tagImg img$fold
	set tagTxt txt$fold
	set tagX msg$fold

	# Insert text1
	if {[string length $text1]} {
		if {[llength [$wtext tag ranges text1$fold]]} {
			set tag text1$fold
		} else {
			set tag $tagTxt
		}
		$wtext insert "$tag.last + 1 chars" $text1\n "$tagX text1$fold text1"
	}

	# Insert text2
	if {[string length $text2]} {
		if {[llength [$wtext tag ranges $tagX]]} {
			set tag $tagX
		} else {
			set tag $tagTxt
		}
		$wtext insert $tagX.last $text2\n "$tagX text2"
	}

return

	if {[string length $text1]} {
		if {[string length [Info $oop text1,$fold]]} {
			append ::ProjectWindow($oop,text1,$fold) "\n"
		}
		append ::ProjectWindow($oop,text1,$fold) $text1
	}

	if {[string length $text2]} {
		if {[string length [Info $oop text2,$fold]]} {
			append ::ProjectWindow($oop,text2,$fold) "\n"
		}
		append ::ProjectWindow($oop,text2,$fold) $text2
	}

	return
}

# ProjectWindow:: --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Fold_Toggle {oop fold} {

	if {[Info $oop expand,$fold]} {
		Fold_Collapse $oop $fold
	} else {
		Fold_Expand $oop $fold
	}

	return
}

# ProjectWindow:: --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Fold_Expand {oop fold} {

	set wtext [Info $oop text]

	set tagImg img$fold
	set tagTxt txt$fold
	set tagX msg$fold

	set ranges [$wtext tag ranges $tagTxt]
	if {![llength $ranges]} return

	# Change the image to "expanded"
	$wtext image configure $tagImg -image Image_FoldCollapse

if 1 {
	$wtext tag configure $tagX -elide no

} else {

	# Insert text1
	$wtext insert "$tagTxt.last + 1 chars" [Info $oop text1,$fold]\n "$tagX text1"

	# Insert text2
	if {[string length [Info $oop text2,$fold]]} {
		$wtext insert $tagX.last [Info $oop text2,$fold]\n "$tagX text2"
	}
}

	# This target is expanded
	Info $oop expand,$fold 1

	return
}

# ProjectWindow:: --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Fold_Collapse {oop fold} {

	set wtext [Info $oop text]

	set tagImg img$fold
	set tagTxt txt$fold
	set tagX msg$fold

	# Change the image to "collapsed"
	$wtext image configure $tagImg -image Image_FoldExpand

if 1 {
	$wtext tag configure $tagX -elide yes

} else {
	# Delete text for this target (actions and messages)
	$wtext delete $tagX.first $tagX.last
}

	# This target is not expanded
	Info $oop expand,$fold 0

	return
}

# ProjectWindow:: --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectWindow::Fold_Cfg {oop fold args} {

	set wtext [Info $oop text]

	set tagImg img$fold
	set tagTxt txt$fold
	set tagX msg$fold

	return [eval $wtext tag configure $tagTxt $args]
}
