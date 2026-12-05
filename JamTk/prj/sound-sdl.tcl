# JamTk Project File
Version 1.0
ProjectDef Jam 1.0
Deps Dbwin
Reqs
Opts
# STOP
Directory [Path .. CommonTk src sound SDL]
Jamfile sound.jamtk

proc FindSDL {oop} {

	set shLib libSDL[info sharedlibextension]
	foreach root [list [Path .. SDL] [Path .. .. SDL]] {
		set root [CleanPath $root]
		if {[file exists [file join $root lib $shLib]]} {
			set ::env(SDL_DIR) $root
			return 0
		}
	}

	Error $oop "! Could not find $shLib"
	Error $oop "! Please edit SDL_DIR in [file join [Info $oop directory] [Info $oop jamfile]]"

	return 1
}

proc Init#$Oop {oop} {

	FindSDL $oop

	return 0
}

proc PreBuild#$Oop {oop} {

	if {[FindSDL $oop]} {
		# Should be return 1, but Build:: doesn't handle cancels
		return 0
	}
	Comment $oop "# SDL_DIR=$::env(SDL_DIR)"
	return 0
}

