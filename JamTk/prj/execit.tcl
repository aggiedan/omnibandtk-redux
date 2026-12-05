# JamTk Project File
Version 1.0
ProjectDef Tcl 1.0
Deps
Reqs
Opts
# STOP
Directory [Path src execit]

proc PostBuild#$Oop {oop} {

	if {[string equal [Info $oop command] clean]} return
	if {[Info $oop sawError]} return

	set SUFEXE [Global SUFEXE]

	set path0 [Path src execit [Global BUILD_NAME] execit0$SUFEXE]
	set path [Path bin [Global BUILD_SUFFIX] execit$SUFEXE]

	# The build failed
	if {![file exists $path0]} {
		Error $oop "! Uh-oh! It seems that execit was not built. Fix errors and try again."
		Info $oop sawError 1
		return
	}

	# Copy execit0 to execit. This is done "after" building it because
	# execit may be used to build itself by NSPipeToText. But is this necessary?
	# Does Linux keep the EXE file open while executing it? Does execvp()
	# cause the EXE file to close anyways?
	if {![file exists $path] || ([file mtime $path0] > [file mtime $path])} {
		Comment $oop "# Hooray! Execit was built properly!"
		Comment $oop "# Copying:\n#    $path0\n#    ==> $path"
		if {![Info $oop dryRun]} {
			file copy -force $path0 $path
		}
	}

	if {[Platform windows]} {
		set path0 [Path src execit [Global BUILD_NAME] execit-start0$SUFEXE]
		set path [Path bin [Global BUILD_SUFFIX] execit-start$SUFEXE]
		if {![file exists $path] || ([file mtime $path0] > [file mtime $path])} {
			Comment $oop "# Copying:\n#    $path0\n#    ==> $path"
			if {![Info $oop dryRun]} {
				file copy -force $path0 $path
			}
		}
	}

	return
}

proc SetCmds#$Oop {oop} {

	set BUILD [Global BUILD_NAME]
	Info $oop seconds [clock seconds]

	switch -- [Global toolset] {
		BORLANDC {
			set src execit-start.c
			set obj $BUILD\\execit-start.obj
			Compile $oop $src $obj [list bcc32 -c -q -o$obj $src]
			set EXE $BUILD\\execit-start0.exe
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list bcc32 -lGn -lx -lap [list -e$EXE] $OBJ cw32.lib import32.lib]

			set src execit-win.c
			set obj $BUILD\\execit-win.obj
			Compile $oop $src $obj [list bcc32 -c -q -o$obj $src]
			set EXE $BUILD\\execit0.exe
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list bcc32 -lGn -lx -lap [list -e$EXE] $OBJ cw32.lib import32.lib]

			set src execit-stop.c
			set obj $BUILD\\execit-stop.obj
			Compile $oop $src $obj [list bcc32 -c -q -o$obj $src]
			set EXE [file nativename [Path bin [Global BUILD_SUFFIX] execit-stop.exe]]
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list bcc32 -lGn -lx -lap [list -e$EXE] $OBJ cw32.lib import32.lib]
		}
		CYGWIN  {
			set src execit-start.c
			set obj $BUILD/execit-start.o
			Compile $oop $src $obj [list gcc -c -mno-cygwin -Wall -o $obj $src]
			set EXE $BUILD/execit-start0.exe
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list gcc -mno-cygwin -o [list $EXE] $OBJ]

			set src execit-win.c
			set obj $BUILD/execit-win.obj
			Compile $oop $src $obj [list gcc -c -mno-cygwin -Wall -o $obj $src]
			set EXE $BUILD/execit0.exe
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list gcc -mno-cygwin -o [list $EXE] $OBJ]

			set src execit-stop.c
			set obj $BUILD/execit-stop.obj
			Compile $oop $src $obj [list gcc -c -mno-cygwin -Wall -o $obj $src]
			set EXE [Path bin [Global BUILD_SUFFIX] execit-stop.exe]
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list gcc -mno-cygwin -o [list $EXE] $OBJ]
		}
		MINGW {
			set src execit-start.c
			set obj $BUILD/execit-start.o
			Compile $oop $src $obj [list gcc -c -Wall -o $obj $src]
			set EXE $BUILD/execit-start0.exe
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list gcc -o [list $EXE] $OBJ]

			set src execit-win.c
			set obj $BUILD/execit-win.obj
			Compile $oop $src $obj [list gcc -c -Wall -o $obj $src]
			set EXE $BUILD/execit0.exe
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list gcc -o [list $EXE] $OBJ]

			set src execit-stop.c
			set obj $BUILD/execit-stop.obj
			Compile $oop $src $obj [list gcc -c -Wall -o $obj $src]
			set EXE [Path bin [Global BUILD_SUFFIX] execit-stop.exe]
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list gcc -o [list $EXE] $OBJ]
		}
		LCC {
			set src execit-start.c
			set obj $BUILD\\execit-start.obj
			Compile $oop $src $obj [list lcc -c -A -Fo$obj $src]
			set EXE $BUILD\\execit-start0.exe
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list lcclnk -o [list $EXE] $OBJ]

			set src execit-win.c
			set obj $BUILD\\execit-win.obj
			Compile $oop $src $obj [list lcc -c -A -Fo$obj $src]
			set EXE $BUILD\\execit0.exe
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list lcclnk -o [list $EXE] $OBJ]

			set src execit-stop.c
			set obj $BUILD\\execit-stop.obj
			Compile $oop $src $obj [list lcc -c -A -Fo$obj $src]
			set EXE [file nativename [Path bin [Global BUILD_SUFFIX] execit-stop.exe]]
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list lcclnk -o [list $EXE] $OBJ]
		}
		UNIX {
			set src execit-unix.c
			set obj $BUILD/execit-unix.obj
			Compile $oop $src $obj [list [Global TCL_CC] -c -o $obj $src]
			set EXE $BUILD/execit0
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list [Global TCL_CC] -o [list $EXE] $OBJ]
		}
	}
	
	Clean $oop [glob -nocomplain -directory $BUILD *.o *.obj *.exe *.tds]

	if {![Info $oop dryRun] && ![file exists $BUILD]} {
		file mkdir $BUILD
	}

	return 1
}

