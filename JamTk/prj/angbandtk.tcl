# JamTk Project File
Version 1.0
ProjectDef Jam 1.0
if {[Platform unix]} {
	Deps Dbwin Common
	Reqs DbwinCmd NoSoundCard TclZip TkHTML
	Opts Borg OpenAL SDL
}
if {[Platform windows]} {
	Deps Dbwin Common Boot
	Reqs DbwinCmd NoSoundCard TclZip TkHTML
	Opts Borg DirectSound
}
# STOP
Directory [Path .. AngbandTk]
Jamfile angbandtk.jamtk
HdrCache [file join [Global BUILD_NAME] angbandtk.hdrs]

proc PreBuild#$Oop {oop} {

	if {[string equal [Info $oop command] clean]} { return 0 }

	# Create the Build directory, because that's where the HdrCache goes
	MakeBuildDir $oop

	return 0
}

proc PostBuild#$Oop {oop} {

# use "jam install"
return

	if {![Platform windows]} return

	if {[string equal [Info $oop command] clean]} return

	set exe angband[Global SUFEXE]

	# Location to copy angband
	set path [file join [Info $oop directory] $exe]

	# Location of built angband
	set path0 [Path .. CommonTk src boot [Global BUILD_NAME] $exe]
	set path0 [CleanPath $path0]

	# The build failed
	if {![file exists $path0]} {
		if {![Info $oop dryRun]} {
			Error $oop "! Uh-oh! It seems that $exe was not built. Fix errors and try again."
			Info $oop sawError 1
		}
		return
	}

	# Copy angband to our directory if it is newer
	if {![file exists $path] || ([file mtime $path0] > [file mtime $path])} {
		Comment $oop "# Hooray! $exe was built properly!"
		Comment $oop "# Copying:\n#    $path0\n#    ==> $path"
		if {![Info $oop dryRun]} {
			file copy -force $path0 $path
		}
	}

	return
}

