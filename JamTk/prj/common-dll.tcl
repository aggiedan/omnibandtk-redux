# JamTk Project File
Version 1.0
ProjectDef Jam 1.0
Deps Dbwin Misc
Reqs
Opts
# STOP
Directory [Path .. CommonTk src common-dll]
Jamfile common-dll.jamtk
HdrCache [file join [Global BUILD_NAME] common-dll.hdrs]

proc PreBuild#$Oop {oop} {

	if {[string equal [Info $oop command] clean]} { return 0 }

	# Create the Build directory, because that's where the HdrCache goes
	MakeBuildDir $oop

	return 0
}

