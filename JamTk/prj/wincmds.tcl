# JamTk Project File
Version 1.0
ProjectDef Tcl 1.0
Deps
Reqs
Opts
# STOP
Directory [Path src wincmds]

proc SetCmds#$Oop {oop} {

	set BUILD [Global BUILD_NAME]
	Info $oop seconds [clock seconds]

	switch -- [Global toolset] {
		BORLANDC {
			set src wincmds.c
			set obj $BUILD\\wincmds.obj
			Compile $oop $src $obj [list bcc32 -c -q -o$obj $src]
			set EXE [file nativename [Path bin [Global BUILD_SUFFIX] wincmds.exe]]
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list bcc32 -lGn -lx -lap [list -e$EXE] $OBJ cw32.lib import32.lib]
		}
		MINGW {
			set src wincmds.c
			set obj $BUILD/wincmds.obj
			Compile $oop $src $obj [list gcc -c -Wall -o $obj $src]
			set EXE [Path bin [Global BUILD_SUFFIX] wincmds.exe]
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list gcc -o [list $EXE] $OBJ]
		}
		LCC {
			set src wincmds.c
			set obj $BUILD\\wincmds.obj
			Compile $oop $src $obj [list lcc -c -A -Fo$obj $src]
			set EXE [file nativename [Path bin [Global BUILD_SUFFIX] wincmds.exe]]
			set OBJ [list $obj]
			Link $oop $EXE $OBJ [eval list lcclnk -o [list $EXE] $OBJ]
		}
	}
	
	Clean $oop [glob -nocomplain -directory $BUILD *.obj *.exe *.tds]

	if {![Info $oop dryRun] && ![file exists $BUILD]} {
		file mkdir $BUILD
	}

	return 1
}

