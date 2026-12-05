namespace eval PDMake {

	variable Oop
}

proc PDMake::PDMake {oop projectId script} {

	variable Oop

#	Info $oop dryRun 0
	Info $oop args ""
	Info $oop projectId $projectId
	Info $oop winId [Project::Info $projectId winId]
	Info $oop win [ProjectWindow::Info [Info $oop winId] win]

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

proc PDMake::Info {oop info args} {

	global PDMake

	# Verify the object
	NSObject::CheckObject PDMake $oop

	# Set info
	if {[llength $args]} {
		switch -- $info {
			default {
				set PDMake($oop,$info) [lindex $args 0]
			}
		}

	# Get info
	} else {
		switch -- $info {
			default {
				return $PDMake($oop,$info)
			}
		}
	}

	return
}

proc PDMake::GetActions {oop} {

	return [list \
		build "Build" \
		clean "Clean" \
		args "Arguments..." \
	]
}

proc PDMake::GetCommands {oop} {

	return {}
}

proc PDMake::GetOptions {oop} {

	return {}
}

proc PDMake::DoCommand {oop command} {

	set winId [Info $oop winId]

	Info $oop dryRun [ProjectWindow::Info $winId opt,dryRun]

	switch -- $command {
		build {Build $oop}
		clean {Clean $oop}
		args {Args $oop}
	}

	return
}

proc PDMake::SetOption {oop option args} {

	if {[llength $args]} {
		Comment $oop "# Set option \"$option\" to \"$args\""
	}
	return [eval Info $oop $option $args]
}

proc PDMake::Reset {oop} {

	variable Oop $oop

	eval [Info $oop script]

	return
}

proc PDMake::Build {oop} {

	if {[PreBuild#$oop $oop]} return
	Info $oop command build
	Exec $oop Build

	return
}

proc PDMake::Clean {oop} {

	Info $oop command clean
	Exec $oop Clean clean

	return
}

proc PDMake::Args {oop} {

	set win [ProjectWindow::Info [Info $oop winId] win]
	set args [Utils::StringBox -title "Make Args" -prompt Args \
		-buttons [list OK Cancel] -parent $win -initial [Info $oop args] \
		-result result \
		-message "Enter arguments to pass to Make. Make will not be run yet."]
	if {!$result} return

	Info $oop args $args

	return
}

proc PDMake::Exec {oop msg {target ""}} {

	set directory [Info $oop directory]
	set projectId [Info $oop projectId]
	set winId [Info $oop winId]

	Comment $oop [string repeat # 80]
	Info $oop seconds [clock seconds]
	set projectName [Project::Info $projectId name]
	Comment $oop "# $msg project \"$projectName\" @ [clock format [clock seconds] -format "%I:%M:%S %p"]"

	Comment $oop "# cd $directory"
	cd $directory

	set options ""
	if {[Info $oop dryRun]} {
#		append options "--dry-run"
		append options -n
	}

	set args [Info $oop args]
	set makefile [Info $oop makefile]
	set command "make $options -f $makefile $args $target"
	Comment $oop "# $command"

	Info $oop sawError 0

	NSModule::LoadIfNeeded NSPipeToText
	NSObject::New NSPipeToText $command "PDMake::PipeCallback $oop"

	return
}

proc PDMake::Comment {oop string} {

	return [ProjectWindow::Comment [Info $oop winId] $string]
}

proc PDMake::Blurb {oop string} {

	return [ProjectWindow::Blurb [Info $oop winId] $string]
}

proc PDMake::Error {oop string} {

	return [ProjectWindow::Error [Info $oop winId] $string]
}

proc PDMake::Text {oop string} {

	return [ProjectWindow::Text [Info $oop winId] $string\n]

	return
}

proc PDMake::PipeCallback {oop message args} {

	switch -- $message {
		read {
			Text $oop [lindex $args 0]
		}
		error {
			Error $oop [lindex $args 0]
			Info $oop sawError 1
		}
		close {
			PostBuild#$oop $oop
			set seconds [Info $oop seconds]
			set diff [expr {[clock seconds] - $seconds}]
			Comment $oop "# Finished @ [clock format [clock seconds] -format "%I:%M:%S %p"] ($diff seconds)"

			if {[Info $oop sawError]} {
				Project::Fail [Info $oop projectId]
			} else {
				Project::Done [Info $oop projectId]
			}
		}
	}

	return
}

proc PDMake::Directory {directory} {

	variable Oop

	set directory [CleanPath $directory]
#	Comment $Oop "# Directory is \"$directory\""
	Info $Oop directory $directory

	return
}

proc PDMake::Makefile {makefile} {

	variable Oop

	Info $Oop makefile $makefile
#	Comment $Oop "# Makefile is \"$makefile\""

	return
}


