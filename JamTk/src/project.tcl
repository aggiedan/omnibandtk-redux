namespace eval Project {
}

# Project::InitModule --
#
#	One-time-only-ever initialization.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::InitModule {} {

	return
}

# Project::CloseModule --
#
#	One-time-only-ever cleanup.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::CloseModule {} {

	return
}

# Project::Project --
#
#	Object constructor called by NSObject::New().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::Project {oop ident name winId file} {

	Info $oop deps {}
	Info $oop reqs {}
	Info $oop opts {}
	Info $oop file $file
	Info $oop ident $ident
	Info $oop name $name
	Info $oop winId $winId

	set channelId [open $file r]

	set script ""
	while {![eof $channelId]} {
		gets $channelId line
		if {[string equal $line "# STOP"]} break
		append script $line\n
	}

	Info $oop script $script
	set ::Project::Source::oop $oop
	namespace eval ::Project::Source $script

	set script [read $channelId]
	close $channelId
	Info $oop def,script $script

	set def [Info $oop def]
	NSModule::LoadIfNeeded PD$def
	Info $oop defId [NSObject::New PD$def $oop $script]

	return
}

# Project::~Project --
#
#	Object destructor called by NSObject::Delete().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::~Project {oop} {

	return
}

# Project::Info --
#
#	Query and modify info.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::Info {oop info args} {

	global Project

	# Verify the object
	NSObject::CheckObject Project $oop

	# Set info
	if {[llength $args]} {
		switch -- $info {
			default {
				set Project($oop,$info) [lindex $args 0]
			}
		}

	# Get info
	} else {
		switch -- $info {
			default {
				return $Project($oop,$info)
			}
		}
	}

	return
}

# Project::Actions --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::Actions {oop} {

	return [PD[Info $oop def]::GetActions [Info $oop defId]]
}

# Project::Commands --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::Commands {oop} {

	return [PD[Info $oop def]::GetCommands [Info $oop defId]]
}

# Project::Options --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::Options {oop} {

	return [PD[Info $oop def]::GetOptions [Info $oop defId]]
}

# Project::DoCommand --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::DoCommand {oop cmd} {

	return [eval PD[Info $oop def]::DoCommand [Info $oop defId] $cmd]
}

# Project::SetOption --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::SetOption {oop option args} {

	return [eval PD[Info $oop def]::SetOption [Info $oop defId] $option $args]
}

# Project::Exec --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::Exec {oop command} {

	set def [Info $oop def]
	set defId [Info $oop defId]

	# If action is "install" but project def doesn't support it,
	# then we are done.
	if {[lsearch -exact [Actions $oop] $command] == -1} {
		Done $oop
		return
	}

	PD${def}::DoCommand $defId $command

	return
}

# Project::Fail --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::Fail {oop} {

	Build::Fail [Info $oop ident]

	return
}

# Project::Done --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::Done {oop} {

	Build::Done [Info $oop ident]

	return
}

# Project::Reset --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Project::Reset {oop} {

	# The PDxxx might change
	set oldDef [Info $oop def]
	set script [Info $oop def,script]

	Info $oop deps {}
	Info $oop reqs {}
	Info $oop opts {}

	set ::Project::Source::oop $oop
	namespace eval ::Project::Source [Info $oop script]

	set def [Info $oop def]
	set defId [Info $oop defId]

	# The ProjectDef changed
	if {[string compare $oldDef $def]} {

		# Free the old ProjectDef
		NSObject::Delete PD$oldDef $defId

		# Load the new ProjectDef
		NSModule::LoadIfNeeded PD$def
		Info $oop defId [NSObject::New PD$def $oop $script]

	} else {
		PD${def}::Reset $defId
	}

	return
}

namespace eval Project::Source {

	proc Version {v} {
		variable oop
		Project::Info $oop version $v
	}
	
	proc ProjectDef {d v} {
		variable oop
		Project::Info $oop def $d
		Project::Info $oop ver $v
	}
	
	proc Deps {args} {
		variable oop
		eval lappend ::Project($oop,deps) $args
	}
	
	proc Reqs {args} {
		variable oop
		eval lappend ::Project($oop,reqs) $args
	}
	
	proc Opts {args} {
		variable oop
		eval lappend ::Project($oop,opts) $args
	}

# namespace eval Project::Source
}
