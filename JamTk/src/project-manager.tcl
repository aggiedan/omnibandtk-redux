namespace eval ProjectMgr {

	variable Ident
	variable Project
}

# ProjectMgr::InitModule --
#
#	One-time-only-ever initialization.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectMgr::InitModule {} {

	NSModule::LoadIfNeeded Project

	# Source into this namespace
	source [Path prj index.tcl]

	return
}

# ProjectMgr::CloseModule --
#
#	One-time-only-ever cleanup.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectMgr::CloseModule {} {

	return
}

# ProjectMgr::AddProject --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectMgr::AddProject {ident title file} {

	variable Ident
	variable Project

	set Project($ident,title) $title
	set Project($ident,file) $file
	set Project($ident,oop) 0

	lappend Ident $ident

	return
}

# ProjectMgr::Load --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectMgr::LoadIfNeeded {ident winId} {

	variable Project

	# Already loaded
	if {[Id $ident]} {
		set projectId [Id $ident]

	# Load it
	} else {
		set projectId [NSObject::New Project $ident $Project($ident,title) \
			$winId [Path prj $Project($ident,file)]]
	}

	# Load dependencies
	foreach dep [Project::Info $projectId deps] {
		LoadIfNeeded $dep $winId
	}

	# Load post-requisites
	foreach req [Project::Info $projectId reqs] {
		LoadIfNeeded $req $winId
	}

	# Load optional post-requisites
	foreach opt [Project::Info $projectId opts] {
		LoadIfNeeded $opt $winId
	}

	set Project($ident,oop) $projectId

	return
}

# ProjectMgr::Id --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectMgr::Id {ident} {

	variable Project

	return $Project($ident,oop)
}


# ProjectMgr::Ident --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectMgr::Ident {} {

	variable Ident

	return $Ident
}

# ProjectMgr::Reset --
#
#	Description.
#
# Arguments:
#	arg1					about arg1
#
# Results:
#	What happened.

proc ProjectMgr::Reset {} {

	foreach ident [Ident] {
		if {[Id $ident]} {			
			Project::Reset [Id $ident]
		}
	}

	# Dependecies may have changed
	foreach ident [Ident] {
		if {[Id $ident]} {			
			LoadIfNeeded $ident [Global projectWindow]
		}
	}

	return
}

