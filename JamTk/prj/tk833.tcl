# JamTk Project File
Version 1.0
ProjectDef Jam 1.0
Deps
Reqs
Opts
# STOP
Directory [Path .. tk8.3.3]
Jamfile tk833.jamtk
HdrCache [file join [Global BUILD_NAME] tk833.hdrs]

proc PreBuild#$Oop {oop} {

	if {[string equal [Info $oop command] clean]} { return 0 }

	# Create the Build directory, because that's where the HdrCache goes
	MakeBuildDir $oop

	return 0
}

