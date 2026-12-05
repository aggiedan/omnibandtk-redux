# JamTk Project File
Version 1.0
ProjectDef Jam 1.0
Deps Dbwin
Reqs
Opts
# STOP
Directory [Path .. dbwin tcl]
Jamfile dbwin.jamtk

proc PostBuild#$Oop {oop} {

# use "jam install"
return

	if {[string equal [Info $oop command] clean]} return

	set shLib dbwin[info sharedlibextension]

	set path [Path .. CommonTk lib Dbwin $shLib]
	set path [CleanPath $path]

	# Location of built dbwin
	set path0 [Path .. dbwin tcl [Global BUILD_NAME] $shLib]
	set path0 [CleanPath $path0]

	# The build failed
	if {![file exists $path0]} {
		Error $oop "! Uh-oh! It seems that $shLib was not built. Fix errors and try again."
		Info $oop sawError 1
		return
	}

	# Copy dbwin to our tk/library/Dbwin directory if it is newer
	if {![file exists $path] || ([file mtime $path0] > [file mtime $path])} {
		Comment $oop "# Hooray! Dbwin was built properly!"
		Comment $oop "# Copying:\n#    $path0\n#    ==> $path"
		if {![Info $oop dryRun]} {
			file copy -force $path0 $path
		}
	}

	return
}

