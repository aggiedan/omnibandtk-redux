# JamTk Project File
Version 1.0
ProjectDef Jam 1.0
Deps
Reqs
Opts
# STOP
Directory [Path .. TkHTML]
Jamfile tkhtml.jamtk

proc PostBuild#$Oop {oop} {

# use "jam install"
return

	if {[string equal [Info $oop command] clean]} return

	set shLib tkhtml[info sharedlibextension]

	set path [Path .. CommonTk lib TkHtml $shLib]
	set path [CleanPath $path]

	# Location of built tkhtml
	set path0 [Path .. TkHTML [Global BUILD_NAME] $shLib]
	set path0 [CleanPath $path0]

	# The build failed
	if {![file exists $path0]} {
		Error $oop "! Uh-oh! It seems that $shLib was not built. Fix errors and try again."
		Info $oop sawError 1
		return
	}

	# Copy tkhtml to our tk/library/TkHtml directory if it is newer
	if {![file exists $path] || ([file mtime $path0] > [file mtime $path])} {
		Comment $oop "# Hooray! TkHTML was built properly!"
		Comment $oop "# Copying:\n#    $path0\n#    ==> $path"
		if {![Info $oop dryRun]} {
			file copy -force $path0 $path
		}
	}

	return
}

