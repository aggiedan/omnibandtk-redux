# File: pipe-to-text.tcl

# Purpose: run command in a pipe, get output using fileevent

#
# Copyright (c) 1997-2000 Tim Baker
#

namespace eval NSPipeToText {

	variable DEBUG 0
}

# NSPipeToText::InitModule --
#
#	One-time-only-ever initialization.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSPipeToText::InitModule {} {

	set NSModule::Priv(autoReload,NSPipeToText) 1

	return
}

# NSPipeToText::CloseModule --
#
#	One-time-only-ever cleanup.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSPipeToText::CloseModule {} {
}

# NSPipeToText::NSPipeToText --
#
#	Object constructor called by NSObject::New().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSPipeToText::NSPipeToText {oop command {callback {}}} {

	variable DEBUG

	Info $oop running 0

	# execit is a utility program that redirects stderr to stdout,
	# since that seems impossible to do with Tcl. If execit doesn't
	# exist, we run without it. In that case, stderr is read when
	# the pipe is closed.
	set execit [Path bin [Global BUILD_SUFFIX] execit[Global SUFEXE]]
	if {![file exists $execit]} {
		set execit ""
	} elseif {[Platform windows]} {
		set start [Path bin [Global BUILD_SUFFIX] execit-start.exe]
		if {[file exists $start]} {
			set execit "$start $execit"
		}
	}
	if {$DEBUG} { puts "NSPipeToText::NSPipeToText: |$execit $command" }
	set pipe [open "|$execit $command" r+]

	Info $oop pipe $pipe
	Info $oop callback $callback
	Info $oop running  1

	if {$DEBUG} { puts "NSPipeToText::NSPipeToText: set blocking" }
	fconfigure $pipe -blocking no -buffering line

	fileevent $pipe readable \
		"NSPipeToText::FileEvent $oop"

	return
}

# NSPipeToText::~NSPipeToText --
#
#	Object destructor called by NSObject::Delete().
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSPipeToText::~NSPipeToText {oop} {

	variable DEBUG

	set callback [Info $oop callback]
	set pipe [Info $oop pipe]

	if {[Info $oop running]} {
	
	#	fileevent $pipe readable {}
	
		# Otherwise we get no stderr
		fconfigure $pipe -blocking yes -buffering none

		if {[catch {close $pipe} msg]} {
			if {$DEBUG} { puts "NSPipeToText::~NSPipeToText: $msg $::errorCode" }
			if {[string length $callback]} {
				uplevel #0 $callback error [list $msg $::errorCode]
			} else {
				puts "NSPipeToText::~NSPipeToText: $msg $::errorCode"
			}
		}
	}

	if {[string length $callback]} {
		uplevel #0 $callback close
	} else {
		puts "NSPipeToText::~NSPipeToText: closed $pipe"
	}

	return
}

# NSPipeToText::Info --
#
#	Query and modify info.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSPipeToText::Info {oop info args} {

	global NSPipeToText

	# Verify the object
	NSObject::CheckObject NSPipeToText $oop

	# Set info
	if {[llength $args]} {
		switch -- $info {
			default {
				set NSPipeToText($oop,$info) [lindex $args 0]
			}
		}

	# Get info
	} else {
		switch -- $info {
			default {
				return $NSPipeToText($oop,$info)
			}
		}
	}

	return
}

# NSPipeToText::FileEvent --
#
#	Called whenever the pipe becomes readable.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSPipeToText::FileEvent {oop} {

	variable DEBUG

	set callback [Info $oop callback]
	set pipe [Info $oop pipe]
	
	if {[eof $pipe]} {
		if {$DEBUG} { puts "NSPipeToText::FileEvent: EOF" }
		NSObject::Delete NSPipeToText $oop
		return
	}

	set count [gets $pipe line]
	if {$DEBUG} { puts "NSPipeToText::FileEvent: $count bytes read" }

	# Seems to fail occasionally if there isn't a complete line
	if {$count < 0} {
if 0 {
		if {[string length $callback]} {
			uplevel #0 $callback error [list "NSPipeToText::FileEvent: gets failed!"]
		} else {
			puts "NSPipeToText::FileEvent: gets failed!"
		}
}
#		NSObject::Delete NSPipeToText $oop
		return
	}

	if {[string length $callback]} {
		uplevel #0 $callback read [list $line]
	} else {
		puts "NSPipeToText::FileEvent: read \"$line\""
	}

	return
}

# NSPipeToText::Stop --
#
#	Interrupt the process by closing the pipe.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSPipeToText::Stop {oop} {

	set pipe [Info $oop pipe]

	if {![Info $oop running]} return

	if {[catch {close $pipe} msg]} {
		puts "NSPipeToText::Stop: $msg $::errorCode"
	}

	Info $oop running 0

	NSObject::Delete NSPipeToText $oop

	return
}

# NSPipeToText::Signal --
#
#	Send a signal to the pipeline process.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc NSPipeToText::Signal {oop signal} {

	if {[catch {
		set pid [lindex [pid [Info $oop pipe]] 0]
		exec kill -s $signal $pid
	} result]} {
		return $result
	}

	return ""
}

