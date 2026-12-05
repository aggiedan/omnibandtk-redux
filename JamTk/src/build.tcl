namespace eval Build {

	variable Cur
	variable Root
	variable Time
}

# Build::InitModule --
#
#	One-time-only-ever initialization.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::InitModule {} {

	variable Cur
	variable Root
	variable Time

	set Cur ""
	set Root ""

	foreach prj [ProjectMgr::Ident] {
		set Time($prj) 0
	}

	return
}

# Build::CloseModule --
#
#	One-time-only-ever cleanup.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::CloseModule {} {

	return
}

# Build::Update --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::Update {prj} {

	variable Command
	variable Cur
	variable Progress
	variable Root

	if {$prj == ""} {
		return 0
	}

	set winId [Project::Info [Id $prj] winId]
	set doReqs [ProjectWindow::Info $winId opt,doReqs]
	set doDeps [ProjectWindow::Info $winId opt,doDeps]
	set doOpts [ProjectWindow::Info $winId opt,doOpts]

	if {$Root == ""} {
		set Root $prj
		set Progress 0

		# Always build the projects
		foreach prj2 [ProjectMgr::Ident] {
			Time $prj2 0
		}

		# Hack -- Always build "root" project
#		Time $prj 0
	}

	# We are up-to-date
	if {![NeedsBuild $prj]} {

		# Check post-requisites
		foreach req [Reqs $prj] {

			if {$doReqs && [Update $req]} {
	
				# This post-requisite needs building
				return 1
			}
		}

		# Stop all builds
		if {[string equal $prj $Root]} {
			set Cur ""
			set Root ""
			set winId [Project::Info [Id $prj] winId]
			ProjectWindow::Activity $winId stop
		}

		# We don't need building
		return 0
	}

	# Check dependencies
	foreach dep [Deps $prj] {

		if {$doDeps && [Update $dep]} {

			# This dependency needs building
			return 1
		}
	}

	# Start the build
	set Cur $prj
	Exec $prj $Command

	# We are building
	return 1
}

# Build::NeedsBuild --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::NeedsBuild {prj} {

	# Never been built
	if {![Time $prj]} {
		return 1
	}

	set winId [Project::Info [Id $prj] winId]
	set doDeps [ProjectWindow::Info $winId opt,doDeps]
	if {!$doDeps} {
		return 0
	}

	# Check dependencies
	foreach dep [Deps $prj] {

		# Never been built
		if {![Time $dep]} {
			return 1
		}

		# Was built more recently
		if {[Time $prj] < [Time $dep]} {
			return 1
		}

		# Dependency of this dependency needs build
		if {[NeedsBuild $dep]} {
			return 1
		}
	}

	return 0
}

# Build::Time --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::Time {prj args} {

	variable Time

	if {[llength $args]} {
		set Time($prj) [lindex $args 0]
	}
	return $Time($prj)
}

# Build::Deps --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::Deps {prj args} {

	return [eval Project::Info [Id $prj] deps $args]
}

# Build::Reqs --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::Reqs {prj args} {

	return [eval Project::Info [Id $prj] reqs $args]
}

# Build::Exec --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::Exec {prj command} {

	Project::Exec [Id $prj] $command

	return
}

# Build::Fail --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::Fail {prj} {

	variable Progress
	variable Cur
	variable Root

puts "Fail $prj"
	set winId [Project::Info [Id $prj] winId]
	ProjectWindow::Progress $winId project [incr Progress]

	Time $prj 0
	set Cur ""
	set Root ""

	ProjectWindow::Activity $winId stop

	return
}

# Build::Done --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::Done {prj} {

	variable Progress
	variable Root

puts "Done $prj"
	set winId [Project::Info [Id $prj] winId]
	ProjectWindow::Progress $winId project [incr Progress]

	# Remember time of build
	Time $prj [clock seconds]

	# Build from the top again
	Update $Root

	return
}

# Build::Id --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::Id {prj} {

	return [ProjectMgr::Id $prj]
}

# Build::Count --
#
#	Count the number of projects that need to be built. Used for
#	setting the progress bar.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::Count {prj count} {

	variable Count

	# First call
	if {$count == -1} {
		foreach prj2 [ProjectMgr::Ident] {
			set Count($prj2) 0
			Time $prj2 0
		}
		set count 0
	}
	
	if {[NeedsBuild $prj]} {
		if {!$Count($prj)} {
			set Count($prj) 1
			incr count
		}
	}

	set winId [Project::Info [Id $prj] winId]
	set doDeps [ProjectWindow::Info $winId opt,doDeps]
	set doReqs [ProjectWindow::Info $winId opt,doReqs]
	set doOpts [ProjectWindow::Info $winId opt,doOpts]

	if {$doDeps} {
		foreach dep [Deps $prj] {
			set count [Count $dep $count]
		}
	}
	if {$doReqs} {
		foreach req [Reqs $prj] {
			set count [Count $req $count]
		}
	}

	return $count
}

# Build::Build --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::Build {prj} {

	DoCommand $prj build

	return
}

# Build::DoCommand --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc Build::DoCommand {prj command} {

	variable Command
	variable Root

	set Command $command
	set Root ""

	# Build
	Update $prj

	return
}
