# JamTk Project File
Version 1.0
ProjectDef Jam 1.0
Deps
Reqs
Opts
# STOP
Directory [Path .. dbwin lib]
Jamfile dbwin.jamtk

proc Init#$Oop {oop} {

return

	# Hack -- Set this so other Jam-based projects can find libdbwin.a
	set ::env(DBWIN_DIR) [Info $oop directory]

	return 0
}
