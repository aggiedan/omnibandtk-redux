# JamTk Project File
Version 1.0
ProjectDef Jam 1.0
Deps
Reqs
Opts
# STOP
Directory [Path src wincmds]
Jamfile wincmds.jamtk

proc PreBuild#$Oop {oop} {

	if {[string equal [Info $oop command] clean]} { return 0 }

	MakeBuildDir $oop

	return 0
}

