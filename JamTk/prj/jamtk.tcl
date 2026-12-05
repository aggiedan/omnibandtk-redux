# JamTk Project File
Version 1.0
ProjectDef Jam 1.0
Deps ExecIt
if {[Platform windows] && [string compare [Global toolset] CYGWIN]} {
	Deps WinCmds
}
Deps Jam
if {[Platform windows]} {
	if {[string equal [Global toolset] LCC]} {
		Deps Lccwrap
	}
}
Reqs
Opts
# STOP
Directory [Path extra]
Jamfile jamtk.jamtk

