# JamTk Project File
Version 1.0
ProjectDef Tcl 1.0
Deps
Reqs
Opts
# STOP
Directory [Path src jam]

proc PostBuild#$Oop {oop} {

# XXX
return

	if {[string equal [Info $oop command] clean]} return

	# jam source
	set dir0 [Info $oop directory]

	set SUFEXE [Global SUFEXE]

	# Copy to bin
	set path [Path bin [Global BUILD_SUFFIX] jam$SUFEXE]

	# Hack -- look for jam/Build.xxx
	set dir [glob -nocomplain [file join $dir0 [Global BUILD_NAME]]]
	if {![llength $dir]} return
	set dir [CleanPath [lindex $dir 0]]

	# Location of built jam
	set path0 [file join $dir jam$SUFEXE]

	# The build failed
	if {![file exists $path0]} {
		Error $oop "! Uh-oh! It seems that jam was not built. Fix errors and try again."
		Info $oop sawError 1
		return
	}

	# Copy jam to our bin/ directory if it is newer
	if {![file exists $path] || ([file mtime $path0] > [file mtime $path])} {
		Comment $oop "# Hooray! Jam was built properly!"
		Comment $oop "# Copying:\n#    $path0\n#    ==> $path"
		if {![Info $oop dryRun]} {
			file copy -force $path0 $path
		}
	}

	return
}

if {[Platform windows] && [string equal [Global toolset] BORLANDC]} {

proc SetCmds#$Oop {oop} {

	set BUILD Make.[Global BUILD_SUFFIX]

	Info $oop seconds [clock seconds]

	set SRC { command.c compile.c execwin.c expand.c filent.c
		glob.c hash.c headers.c jam.c jambase.c jamgram.c lists.c
		make.c make1.c newstr.c option.c parse.c pathunix.c regexp.c
		rules.c scan.c search.c split.c timestamp.c variable.c }
	
	set OBJ {}
	
	foreach src $SRC {
		set obj $BUILD\\[file rootname $src].obj
		Compile $oop $src $obj [list bcc32 -c -q -DNT -o$obj $src]
		lappend OBJ $obj
	}

	set EXE $BUILD\\jam0.exe
	Link $oop $EXE $OBJ [eval list bcc32 -lGn -lx -lap [list -e$EXE] $OBJ cw32.lib import32.lib]

	if {[Info $oop dryRun]} {
		AddCmd $oop "Run jam0[Global SUFEXE]" [list $EXE -n]
	} else {
		AddCmd $oop "Run jam0[Global SUFEXE]" [list $EXE]
	}

	# Also clean stuff built by jam0
	eval Clean $oop [glob -nocomplain -directory Build.[Global BUILD_SUFFIX] \
		*.obj *.exe *.lib]
#	Clean $oop [Path bin [Global BUILD_SUFFIX] jam.exe]

	if {![Info $oop dryRun]} {
		if {![file exists $BUILD]} { file mkdir $BUILD }
		set dir Build.[Global BUILD_SUFFIX]
		if {![file exists $dir]} { file mkdir $dir }
	}

	return 1
}

# BORLANDC
}

if {[Platform windows] && [string equal [Global toolset] LCC]} {

proc SetCmds#$Oop {oop} {

	set BUILD Make.[Global BUILD_SUFFIX]

	Info $oop seconds [clock seconds]

	set SRC { command.c compile.c execwin.c expand.c filent.c
		glob.c hash.c headers.c jam.c jambase.c jamgram.c lists.c
		make.c make1.c newstr.c option.c parse.c pathunix.c regexp.c
		rules.c scan.c search.c split.c timestamp.c variable.c }
	
	set OBJ {}
	
	foreach src $SRC {
		set obj $BUILD\\[file rootname $src].obj
		Compile $oop $src $obj [list lcc -c -A -DNT -Fo$obj $src]
		lappend OBJ $obj
	}

	set EXE $BUILD\\jam0.exe
	Link $oop $EXE $OBJ [eval list lcclnk -o [list $EXE] $OBJ]

	if {[Info $oop dryRun]} {
		AddCmd $oop "Run jam0[Global SUFEXE]" [list $EXE -n]
	} else {
		AddCmd $oop "Run jam0[Global SUFEXE]" [list $EXE]
	}

	# Also clean stuff built by jam0
	eval Clean $oop [glob -nocomplain -directory Build.[Global BUILD_SUFFIX] \
		*.obj *.exe *.lib]
#	Clean $oop [Path bin [Global BUILD_SUFFIX] jam.exe]

	if {![Info $oop dryRun]} {
		if {![file exists $BUILD]} { file mkdir $BUILD }
		set dir Build.[Global BUILD_SUFFIX]
		if {![file exists $dir]} { file mkdir $dir }
	}

	return 1
}

# LCC
}

if {[Platform windows] && [string equal [Global toolset] MINGW]} {

proc SetCmds#$Oop {oop} {

	set BUILD Make.[Global BUILD_SUFFIX]

	Info $oop seconds [clock seconds]

	set SRC { command.c compile.c execwin.c expand.c filent.c
		glob.c hash.c headers.c jam.c jambase.c jamgram.c lists.c
		make.c make1.c newstr.c option.c parse.c pathunix.c regexp.c
		rules.c scan.c search.c split.c timestamp.c variable.c }
	
	set OBJ {}
	
	foreach src $SRC {
		set obj $BUILD/[file rootname $src].o
		Compile $oop $src $obj [list gcc -c -Wall -DNT -o $obj $src]
		lappend OBJ $obj
	}

	set EXE $BUILD/jam0[Global SUFEXE]
	Link $oop $EXE $OBJ [eval list gcc -o [list $EXE] $OBJ]

	if {[Info $oop dryRun]} {
		AddCmd $oop "Run jam0[Global SUFEXE]" [list $EXE -n]
	} else {
		AddCmd $oop "Run jam0[Global SUFEXE]" [list $EXE]
	}

	# Also clean stuff built by jam0
	eval Clean $oop [glob -nocomplain -directory Build.[Global BUILD_SUFFIX] \
		*.o *.exe *.a]
#	Clean $oop [Path bin [Global BUILD_SUFFIX] jam.exe]

	if {![Info $oop dryRun]} {
		if {![file exists $BUILD]} { file mkdir $BUILD }
		set dir Build.[Global BUILD_SUFFIX]
		if {![file exists $dir]} { file mkdir $dir }
	}

	return 1
}

# MINGW
}

if {[Platform windows] && [string equal [Global toolset] CYGWIN]} {

proc SetCmds#$Oop {oop} {

	set BUILD Make.[Global BUILD_SUFFIX]

	Info $oop seconds [clock seconds]

	set SRC { command.c compile.c execunix.c expand.c fileunix.c
		glob.c hash.c headers.c jam.c jambase.c jamgram.c lists.c
		make.c make1.c newstr.c option.c parse.c pathunix.c regexp.c
		rules.c scan.c search.c split.c timestamp.c variable.c }
	
	set OBJ {}
	
	foreach src $SRC {
		set obj $BUILD/[file rootname $src].o
		Compile $oop $src $obj [list gcc -c -o $obj $src]
		lappend OBJ $obj
	}

	set EXE $BUILD/jam0[Global SUFEXE]
	Link $oop $EXE $OBJ [eval list gcc -o [list $EXE] $OBJ]

	if {[Info $oop dryRun]} {
		AddCmd $oop "Run jam0[Global SUFEXE]" [list $EXE -n]
	} else {
		AddCmd $oop "Run jam0[Global SUFEXE]" [list $EXE]
	}

	# Also clean stuff built by jam0
	eval Clean $oop [glob -nocomplain -directory Build.[Global BUILD_SUFFIX] \
		*.o *.exe *.a]
#	Clean $oop [Path bin [Global BUILD_SUFFIX] jam.exe]

	if {![Info $oop dryRun] && ![file exists $BUILD]} {
		file mkdir $BUILD
	}

	return 1
}

# CYGWIN
}

if {[Platform unix]} {

proc SetCmds#$Oop {oop} {

	set BUILD Make.[Global BUILD_SUFFIX]
	set CC [Global TCL_CC]

	Info $oop seconds [clock seconds]

	set SRC { command.c compile.c execunix.c expand.c fileunix.c
		glob.c hash.c headers.c jam.c jambase.c jamgram.c lists.c
		make.c make1.c newstr.c option.c parse.c pathunix.c regexp.c
		rules.c scan.c search.c split.c timestamp.c variable.c }
	
	set OBJ {}
	
	foreach src $SRC {
		set obj $BUILD/[file rootname $src].o
		Compile $oop $src $obj [list $CC -c -o $obj $src]
		lappend OBJ $obj
	}

	set EXE $BUILD/jam0[Global SUFEXE]
	Link $oop $EXE $OBJ [eval list $CC -o [list $EXE] $OBJ]

	if {[Info $oop dryRun]} {
		AddCmd $oop "Run jam0[Global SUFEXE]" [list $EXE -n]
	} else {
		AddCmd $oop "Run jam0[Global SUFEXE]" [list $EXE]
	}

	# Also clean stuff built by jam0
	eval Clean $oop [glob -nocomplain -directory Build.[Global BUILD_SUFFIX] \
		*.o mkjambase *.a]
#	Clean $oop [Path bin [Global BUILD_SUFFIX] jam]

	if {![Info $oop dryRun] && ![file exists $BUILD]} {
		file mkdir $BUILD
	}

	return 1
}

# unix
}
