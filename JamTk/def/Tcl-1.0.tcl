namespace eval PDTcl {

	variable Oop
}

proc PDTcl::PDTcl {oop projectId script} {

	variable Oop

	Info $oop args ""
	Info $oop projectId $projectId
	Info $oop winId [Project::Info $projectId winId]
	Info $oop win [ProjectWindow::Info [Info $oop winId] win]
	Info $oop script $script
 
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

	return
}

proc PDTcl::Info {oop info args} {

	global PDTcl

	# Verify the object
	NSObject::CheckObject PDTcl $oop

	# Set info
	if {[llength $args]} {
		switch -- $info {
			default {
				set PDTcl($oop,$info) [lindex $args 0]
			}
		}

	# Get info
	} else {
		switch -- $info {
			default {
				return $PDTcl($oop,$info)
			}
		}
	}

	return
}

proc PDTcl::GetActions {oop} {

	return [list \
		build "Build" \
		install "Install" \
		clean "Clean" \
	]
}

proc PDTcl::GetCommands {oop} {

	return {}
}

proc PDTcl::GetOptions {oop} {

	return {}
}

proc PDTcl::DoCommand {oop command} {

	set winId [Info $oop winId]

	Info $oop dryRun [ProjectWindow::Info $winId opt,dryRun]
	Info $oop force [ProjectWindow::Info $winId opt,force]

	switch -- $command {
		build {Build $oop}
		install {Build $oop}
		clean {CleanCmd $oop}
		stop {
			# FIXME
			Info $oop sawError 1
		}
	}

	return
}

proc PDTcl::SetOption {oop option args} {

	if {[llength $args]} {
		Comment $oop "# Set option \"$option\" to \"$args\""
	}
	return [eval Info $oop $option $args]
}

proc PDTcl::Reset {oop} {

	variable Oop $oop

	eval [Info $oop script]

	return
}

proc PDTcl::Build {oop} {

	if {[PreBuild#$oop $oop]} return

	Info $oop command build
	Exec $oop Build

	return
}

proc PDTcl::CleanCmd {oop} {

	if {[PreBuild#$oop $oop]} return

	Info $oop command clean
	Exec $oop Clean

	return
}

proc PDTcl::Exec {oop msg {target ""}} {

	set directory [Info $oop directory]
	set projectId [Info $oop projectId]
	set winId [Info $oop winId]

	Comment $oop [string repeat # 80]
	Info $oop seconds [clock seconds]
	set projectName [Project::Info $projectId name]
	Comment $oop "# $msg project \"$projectName\" @ [clock format [clock seconds] -format "%I:%M:%S %p"]"

	Comment $oop "# cd $directory"
	cd $directory

	# Force build
	if {[Info $oop force]} {
	}

	# Don't build
	if {[Info $oop dryRun]} {
	}

	Info $oop sawError 0

	Info $oop commandList {}
	Info $oop messageList {}
	Info $oop cleanList {}
	if {![SetCmds#$oop $oop]} {
		ExecEnd $oop
		return
	}

	set max [llength [Info $oop commandList]]
	ProjectWindow::Progress $winId target 0 $max
	Info $oop build,index 0

	if {![RunOneCmd $oop]} {
		ExecEnd $oop
	}
	
	return
}

proc PDTcl::RunOneCmd {oop} {

	set commandList [Info $oop commandList]
	set messageList [Info $oop messageList]
	set winId [Info $oop winId]

	if {![llength $commandList]} {
		return 0
	}

	set command [lindex $commandList 0]
	set message [lindex $messageList 0]

	Info $oop commandList [lrange $commandList 1 end]
	Info $oop messageList [lrange $messageList 1 end]

	ProjectWindow::SeeEnd $winId
	set fold [ProjectWindow::Fold_Create $winId dummy $message]
	ProjectWindow::Fold_Add $winId $fold [join $command] ""
	Info $oop build,fold $fold

	incr ::PDTcl($oop,build,index)

	if {[Info $oop dryRun]} {
		ProjectWindow::Progress $winId target [Info $oop build,index]
		if {![RunOneCmd $oop]} {
			ExecEnd $oop
		}
		return 1
	}

	NSModule::LoadIfNeeded NSPipeToText
	NSObject::New NSPipeToText $command "PDTcl::PipeCallback $oop"

	return 1
}

proc PDTcl::PipeCallback {oop message args} {

	set winId [Info $oop winId]
	set fold [Info $oop build,fold]
	set index [Info $oop build,index]

	switch -- $message {
		read {
			set string [lindex $args 0]
			ProjectWindow::Fold_Add $winId $fold "" $string
			ProjectWindow::Fold_Cfg $winId $fold -font "[Global font] bold"
		}
		error {
			set string [lindex $args 0]
			set error [lindex $args 1]

			ProjectWindow::Fold_Add $winId $fold "" $string
			ProjectWindow::Fold_Cfg $winId $fold -font "[Global font] bold"

			if {[string compare $error NONE]} {
				ProjectWindow::Fold_Cfg $winId $fold -foreground Red
				Info $oop sawError 1
			}
		}
		close {
			ProjectWindow::Progress $winId target $index
			if {[Info $oop sawError] || ![RunOneCmd $oop]} {
				ExecEnd $oop
			}
		}
	}

	return
}

proc PDTcl::ExecEnd {oop} {

	set projectId [Info $oop projectId]
	set winId [Info $oop winId]

	# Delete files after commands have run
	if {![Info $oop sawError] && [string equal [Info $oop command] clean]} {
		set files {}
		foreach file [Info $oop cleanList] {
			if {[file exists $file]} {
				lappend files $file
			}
		}
		if {[llength $files]} {
			ProjectWindow::SeeEnd $winId
			set fold [ProjectWindow::Fold_Create $winId dummy Clean]
			ProjectWindow::Fold_Add $winId $fold "file delete [join $files]" ""
			if {![Info $oop dryRun]} {
				eval file delete $files
			}
		}
	}

	PostBuild#$oop $oop
	set seconds [Info $oop seconds]
	set diff [expr {[clock seconds] - $seconds}]
	Comment $oop "# Finished @ [clock format [clock seconds] -format "%I:%M:%S %p"] ($diff seconds)"

	if {[Info $oop sawError]} {
		Project::Fail $projectId
	} else {
		Project::Done $projectId
	}

	return
}

proc PDTcl::AddCmd {oop msg cmd} {

	if {[string equal [Info $oop command] clean]} return

	lappend ::PDTcl($oop,messageList) $msg
	lappend ::PDTcl($oop,commandList) $cmd

	return
}

proc PDTcl::AddCleanCmd {oop msg cmd} {

	if {![string equal [Info $oop command] clean]} return

	lappend ::PDTcl($oop,messageList) $msg
	lappend ::PDTcl($oop,commandList) $cmd

	return
}

proc PDTcl::Compile {oop src obj cmd} {

	Info $oop buildit,$obj 0
	if {[Info $oop force] || ![file exists $obj] || ([file mtime $obj] < [file mtime $src])} {
		AddCmd $oop "Compile $src" $cmd
		Info $oop buildit,$obj 1
	}
	Clean $oop $obj

	return
}

proc PDTcl::Link {oop exe objs cmd} {

	set doLink 0
	if {[Info $oop force] || ![file exists $exe]} {
		set doLink 1
	} else {
		foreach obj $objs {
			if {[Info $oop buildit,$obj]} {
				set doLink 1
				break
			}
		}
	}
	if {$doLink} {
		AddCmd $oop "Link $exe" $cmd
	}
	Clean $oop $exe

	return
}

proc PDTcl::Clean {oop args} {

	Info $oop cleanList [concat [Info $oop cleanList] $args]

	return
}

proc PDTcl::Comment {oop string} {

	return [ProjectWindow::Comment [Info $oop winId] $string]
}

proc PDTcl::Blurb {oop string} {

	return [ProjectWindow::Blurb [Info $oop winId] $string]
}

proc PDTcl::Error {oop string} {

	return [ProjectWindow::Error [Info $oop winId] $string]
}

proc PDTcl::Text {oop string} {

	return [ProjectWindow::Text [Info $oop winId] $string\n]

	return
}

proc PDTcl::Directory {directory} {

	variable Oop

	set directory [CleanPath $directory]
#	Comment $Oop "# Directory is \"$directory\""
	Info $Oop directory $directory

	return
}

