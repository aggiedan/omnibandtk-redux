namespace eval PDJam {

	variable Oop
}

proc PDJam::InitModule {} {

	InitImageIfNeeded Image_FoldExpand mac-expand.gif
	InitImageIfNeeded Image_FoldCollapse mac-collapse.gif

	return
}

proc PDJam::CloseModule {} {
}

proc PDJam::PDJam {oop projectId script} {

	variable Oop

#	Info $oop dryRun 0
#	Info $oop force 0
	Info $oop args ""
	Info $oop projectId $projectId
	Info $oop winId [Project::Info $projectId winId]
	Info $oop win [ProjectWindow::Info [Info $oop winId] win]
	Info $oop target,num 0
	Info $oop jamfile ""
	Info $oop cachefile ""

	proc Init#$oop {oop} {
		return 0
	}
	proc PreBuild#$oop {oop} {
		return 0
	}
	proc PostBuild#$oop {oop} {
		return 0
	}

	set Oop $oop
	eval $script

	Init#$oop $oop

	# Hack -- Because the script can change depending on the toolset,
	# we must save the script and eval it every time before running jam.
	Info $oop script $script

	return
}

proc PDJam::Info {oop info args} {

	global PDJam

	# Verify the object
	NSObject::CheckObject PDJam $oop

	# Set info
	if {[llength $args]} {
		switch -- $info {
			default {
				set PDJam($oop,$info) [lindex $args 0]
			}
		}

	# Get info
	} else {
		switch -- $info {
			default {
				return $PDJam($oop,$info)
			}
		}
	}

	return
}

proc PDJam::GetActions {oop} {

	return [list \
		build "Build" \
		install "Install" \
		uninstall "Uninstall" \
		clean "Clean" \
	]
}

proc PDJam::GetCommands {oop} {

	return [list \
		args "Arguments..." \
	]
}

proc PDJam::GetOptions {oop} {

	return {}
}

proc PDJam::DoCommand {oop command} {

	set winId [Info $oop winId]

	Info $oop dryRun [ProjectWindow::Info $winId opt,dryRun]
	Info $oop force [ProjectWindow::Info $winId opt,force]

	switch -- $command {
		build {Build $oop}
		install {Install $oop}
		uninstall {Uninstall $oop}
		clean {Clean $oop}
		args {Args $oop}
		stop {
			if {[Platform windows]} {
#				Comment $oop "# Running execit-stop ..."
				exec execit-stop
#				Comment $oop "# Closing the pipe ..."
#				NSPipeToText::Stop [Info $oop pipeId]
			} else {
				Comment $oop "# kill -s SIGINT ..."
				NSPipeToText::Signal [Info $oop pipeId] SIGINT
				Comment $oop "# Waiting for processes ..."
			}
		}
	}

	return
}

proc PDJam::SetOption {oop option args} {

	if {[llength $args]} {
		Comment $oop "# Set option \"$option\" to \"$args\""
	}
	return [eval Info $oop $option $args]
}

proc PDJam::Reset {oop} {

	variable Oop $oop

	eval [Info $oop script]

	return
}

proc PDJam::Build {oop} {

	Info $oop command build
	Exec $oop Build

	return
}

proc PDJam::Install {oop} {

	Info $oop command install
	Exec $oop Install install

	return
}

proc PDJam::Uninstall {oop} {

	Info $oop command uninstall
	Exec $oop Uninstall uninstall

	return
}

proc PDJam::Clean {oop} {

	Info $oop command clean
	Exec $oop Clean clean

	return
}

proc PDJam::Args {oop} {

	set args [Utils::StringBox -title "Jam Args" -prompt Args \
		-buttons [list OK Cancel] -parent [Info $oop win] \
		-initial [Info $oop args] -result result \
		-message "Enter arguments to pass to Jam. Jam will not be run yet."]
	if {!$result} return

	Info $oop args $args

	return
}

proc PDJam::Exec {oop msg {targets ""}} {

	set directory [Info $oop directory]
	set projectId [Info $oop projectId]

	Comment $oop [string repeat # 80]
	Info $oop seconds [clock seconds]
	set projectName [Project::Info $projectId name]
	Comment $oop "# $msg project \"$projectName\" @ [clock format [clock seconds] -format "%I:%M:%S %p"]"

	if {[PreBuild#$oop $oop]} {
		Project::Fail $projectId	
		return
	}

	Comment $oop "# cd $directory"
	cd $directory

	# XXX Hack -- Project directory
	set ::env(PWD) [pwd]

	# Note: our special -x option
	set options "-x"

	# Force build
	if {[Info $oop force]} {
		append options " -a"
	}

	# Don't build
	if {[Info $oop dryRun]} {
		append options " -n"
	}

	# Header cache
	if {[Info $oop cachefile] != ""} {
		append options " -h [Info $oop cachefile]"
	}

	set args [Info $oop args]
	set jamfile [Info $oop jamfile]
	set command "jam $options -f $jamfile $args $targets"
	Comment $oop "# $command"

	Info $oop sawError 0
	Info $oop exec 0

	NSModule::LoadIfNeeded NSPipeToText
	set pipeId [NSObject::New NSPipeToText $command "PDJam::PipeCallback $oop"]

	# Remember this so we can SIGINT it
	Info $oop pipeId $pipeId

	return
}

proc PDJam::Comment {oop string} {

	return [ProjectWindow::Comment [Info $oop winId] $string]
}

proc PDJam::Blurb {oop string} {

	return [ProjectWindow::Blurb [Info $oop winId] $string]
}

proc PDJam::Error {oop string} {

	return [ProjectWindow::Error [Info $oop winId] $string]
}

proc PDJam::Text {oop string} {

	return [ProjectWindow::Text [Info $oop winId] $string\n]

	return
}

proc PDJam::MakeBuildDir {oop} {

	set dir [file join [Info $oop directory] [Global BUILD_NAME]]
	if {![file exists $dir]} {
		Text $oop "file mkdir $dir"
		if {![Info $oop dryRun]} {
			file mkdir $dir
		}
	}

	return
}

proc PDJam::PipeCallback {oop message args} {

	set winId [Info $oop winId]
	set text [ProjectWindow::Info $winId text]

	switch -- $message {
		read {
			set string [lindex $args 0]

			# This is a special message from Jam
			if {[string match @jam* $string]} {
				switch -glob -- $string {
					"@jam targets *" {
						scan $string "@jam targets %d" max
						ProjectWindow::Progress $winId target 0 $max
						Info $oop target,cur 0
					}
					"@jam make *" {
						ProjectWindow::SeeEnd $winId
						set target [incr ::PDJam($oop,target,num)]
						set string [string trim [string range $string 10 end]]

						set fold [ProjectWindow::Fold_Create $winId dummy $string]
						Info $oop target,fold $fold
						
						incr ::PDJam($oop,target,cur)

						# Collect stdout/stderr starting now
						Info $oop exec 1
					}
					"@jam actions *" {
						ProjectWindow::SeeEnd $winId
						set string [string range $string 13 end]
						set fold [Info $oop target,fold]
						ProjectWindow::Fold_Add $winId $fold $string ""
					}
					"@jam interrupt" {
						Info $oop exec 0
						update idletasks
						Info $oop sawError 1
					}
					"@jam made" {
						set cur [Info $oop target,cur]
						ProjectWindow::Progress $winId target $cur
						Info $oop exec 0
						update idletasks
					}
					"@jam failed" {
						set cur [Info $oop target,cur]
						set fold [Info $oop target,fold]
						ProjectWindow::Fold_Cfg $winId $fold \
							-foreground Red
						ProjectWindow::Progress $winId target $cur
						Info $oop exec 0
						update idletasks
						Info $oop sawError 1
					}
				}

				# Done
				return
			}

			ProjectWindow::SeeEnd $winId

			# Target is being built
			if {[Info $oop exec]} {
				set target [Info $oop target,num]
				set fold [Info $oop target,fold]

				# Collect stdout/stderr
				ProjectWindow::Fold_Add $winId $fold "" $string

				# Visually indicate there are messages
				ProjectWindow::Fold_Cfg $winId $fold -font "[Global font] bold"

				# Done
				return
			}

			# Any other messages from Jam
			Text $oop $string
		}
		error {
			set string [lindex $args 0]
			set error [lindex $args 1]
			if {[string compare $error NONE]} {
				Error $oop [lindex $args 0]
				Info $oop sawError 1
			} else {
				# i.e., running jam without execit
				Text $oop $string
			}
		}
		close {
			PostBuild#$oop $oop
			set seconds [Info $oop seconds]
			set diff [expr {[clock seconds] - $seconds}]
			if {$diff > 60} {
				set diffStr [format "%d minutes %d seconds" [expr {$diff / 60}] [expr {$diff % 60}]]
			} else {
				set diffStr "$diff seconds"
			}
			Comment $oop "# Finished @ [clock format [clock seconds] -format "%I:%M:%S %p"] ($diffStr)"

			if {[Info $oop sawError]} {
				Project::Fail [Info $oop projectId]
			} else {
				Project::Done [Info $oop projectId]
			}
		}
	}

	return
}

proc PDJam::Directory {directory} {

	variable Oop

	set directory [CleanPath $directory]
#	Comment $Oop "# Directory is \"$directory\""
	Info $Oop directory $directory

	return
}

proc PDJam::Jamfile {jamfile} {

	variable Oop

	Info $Oop jamfile $jamfile
#	Comment $Oop "# Jamfile is \"$jamfile\""

	return
}

proc PDJam::HdrCache {cachefile} {

	variable Oop

	Info $Oop cachefile $cachefile

	return
}

