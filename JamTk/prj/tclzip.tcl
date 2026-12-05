# JamTk Project File
Version 1.0
ProjectDef Jam 1.0
Deps
Reqs
Opts
# STOP
Directory [Path .. TclZip]
Jamfile tclzip.jamtk

proc PostBuild#$Oop {oop} {

# use "jam install"
return

	if {[string equal [Info $oop command] clean]} return

	set shLib tclzip[info sharedlibextension]

	set path [Path .. CommonTk lib TclZip $shLib]
	set path [CleanPath $path]

	# Location of built tclzip
	set path0 [Path .. TclZip [Global BUILD_NAME] $shLib]
	set path0 [CleanPath $path0]

	# The build failed
	if {![file exists $path0]} {
		Error $oop "! Uh-oh! It seems that $shLib was not built. Fix errors and try again."
		Info $oop sawError 1
		return
	}

	# Copy tclzip to our tk/library/TclZip directory if it is newer
	if {![file exists $path] || ([file mtime $path0] > [file mtime $path])} {
		Comment $oop "# Hooray! TclZip was built properly!"
		Comment $oop "# Copying:\n#    $path0\n#    ==> $path"
		if {![Info $oop dryRun]} {
			file copy -force $path0 $path
		}
	}

	return
}

