# JamTk Project File
Version 1.0
ProjectDef Jam 1.0
Deps Dbwin
Reqs
Opts
# STOP
Directory [Path .. CommonTk src sound OpenAL]
Jamfile sound.jamtk

proc FindOpenAL {oop} {

	set shLib libopenal[info sharedlibextension]
	foreach root [list [Path .. openal] [Path .. .. openal]] {
		set root [CleanPath $root]
		if {[file exists [file join $root lib $shLib]]} {
			set ::env(OPENAL_DIR) $root
			return 0
		}
	}

	Error $oop "! Could not find $shLib"
	Error $oop "! Please edit OPENAL_DIR in [file join [Info $oop directory] [Info $oop jamfile]]"

	return 1
}

proc Init#$Oop {oop} {

	FindOpenAL $oop

	return 0
}

proc PreBuild#$Oop {oop} {

	if {[FindOpenAL $oop]} {
		# Should be return 1, but Build:: doesn't handle cancels
		return 0
	}
	Comment $oop "# OPENAL_DIR=$::env(OPENAL_DIR)"
	return 0
}

