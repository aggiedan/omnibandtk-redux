# File: module.tcl

# Purpose: record info about modules, load and reload them

#
# Copyright (c) 1997-2000 Tim Baker
#

namespace eval NSModule {

	variable Priv

# namespace eval NSModule
}

proc NSModule::AddModule {module source} {

	variable Priv

	set Priv(loaded,$module) 0
	set Priv(source,$module) $source
	set Priv(mtime,$module) 0
	set Priv(depends,$module) {}

	# We remember the file modification time when the source file
	# of a module is initially read. Later, the module can be automatically
	# reloaded if the file modification time changes.
	set Priv(autoReload,$module) 0

	return
}

proc NSModule::AddModuleIfNeeded {module source} {

	variable Priv

	if {![info exists Priv(loaded,$module)]} {
		AddModule $module $source
	}

	return
}

proc NSModule::LoadIfNeeded {module} {

	variable Priv

	# Make sure the module exists
	if {![info exists Priv(loaded,$module)]} {
		error "can't find module \"$module\""
	}

	# Already been loaded
	if {$Priv(loaded,$module)} {

		if {$Priv(autoReload,$module)} {
			if {[file mtime $Priv(source,$module)] > $Priv(mtime,$module)} {
				# Nothing
dbwin "autoReload $module (mtime)\n"
			} elseif {[CheckDepends $module]} {
				# Nothing
dbwin "autoReload $module (depends)\n"
			} else {
				return 0
			}
		} else {
			return 0
		}

		if {[llength [info commands ::${module}::CloseModule]]} {
dbwin "${module}::CloseModule\n"
			::${module}::CloseModule
		}
	}

	# Clean up previously-/partially-loaded module
	if {[llength [namespace children :: $module]]} {
dbwin "namespace delete $module\n"
		namespace delete ::$module
	}

	# Source the file
	uplevel #0 source [list $Priv(source,$module)]

	# Init the module
	if {[llength [info commands ::${module}::InitModule]]} {
		${module}::InitModule
	}

	# Okay, it's loaded
	set Priv(loaded,$module) 1

	# Remember the modification time for auto-reloading
	set Priv(mtime,$module) [file mtime $Priv(source,$module)]

dbwin "Loaded module '$module'\n"

	return 1
}

proc NSModule::RebootModule {module} {

	variable Priv

	# Already been loaded
	if {$Priv(loaded,$module)} {

		if {[llength [info commands ::${module}::CloseModule]]} {
			::${module}::CloseModule
		}
		namespace delete ::$module
		set Priv(loaded,$module) 0
	}

	# Load the module
	LoadIfNeeded $module

	return
}

proc NSModule::CloseModule {module} {

	variable Priv
dbwin "CloseModule $module\n"
	# Already been loaded
	if {$Priv(loaded,$module)} {

		if {[llength [info commands ::${module}::CloseModule]]} {
			::${module}::CloseModule
		}
		namespace delete ::$module
		set Priv(loaded,$module) 0
	}

	return
}

proc NSModule::Depends {module args} {

	variable Priv

	set Priv(depends,$module) $args

	return
}

proc NSModule::CheckDepends {module} {

	variable Priv

	foreach depends $Priv(depends,$module) {
		if {!$Priv(loaded,$depends)} continue
		if {!$Priv(autoReload,$depends)} continue
		if {[file mtime $Priv(source,$depends)] > $Priv(mtime,$depends)} {
			return 1
		}
		if {[CheckDepends $depends]} {
			return 1
		}
	}

	return 0
}

proc NSModule::IndexLoad {path} {

	variable Priv

	set Priv(dir,index) [file dirname $path]
	source $path

	return
}

proc NSModule::IndexOne {module name} {

	variable Priv

	set path [file join $Priv(dir,index) $name]
	AddModuleIfNeeded $module $path

	return
}
