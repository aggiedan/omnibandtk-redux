AddProject AngbandTk AngbandTk angbandtk.tcl
if {[Platform windows]} {
	AddProject Boot Boot boot.tcl
}
AddProject Borg Borg borg.tcl
AddProject Common Common common-dll.tcl
AddProject Dbwin "Dbwin (Lib)" dbwin.tcl
AddProject DbwinCmd "Dbwin (Tcl)" dbwin-cmd.tcl
AddProject ExecIt ExecIt execit.tcl
AddProject Jam Jam jam.tcl
AddProject JamTk JamTk jamtk.tcl
if {[Platform windows]} {
	AddProject Install Install install.tcl
}
AddProject KAngbandTk KAngbandTk kangbandtk.tcl
AddProject Lccwrap "Lccwrap" lccwrap.tcl
AddProject Misc Misc misc.tcl
if {[Platform windows]} {
	AddProject MusicBASS "Music (BASS)" music-bass.tcl
	AddProject MusicMIDAS "Music (MIDAS)" music-midas.tcl
}
AddProject OAngbandTk OAngbandTk oangbandtk.tcl
AddProject NoSoundCard "Sound (No Card)" sound-no-card.tcl
if {[Platform unix]} {
	AddProject OpenAL "Sound (OpenAL)" sound-openal.tcl
	AddProject SDL "Sound (SDL)" sound-sdl.tcl
}
if {[Platform windows]} {
	AddProject SoundBASSSample "Sound (BASS Samples)" sound-bass.tcl
	AddProject SoundBASSStream "Sound (BASS Streams)" sound-bass-stream.tcl
	AddProject DirectSound "Sound (DirectSound)" sound-directsound.tcl
	AddProject WaveMix "Sound (WaveMix)" sound-wavemix.tcl
}
if {[Platform windows]} {
	AddProject Tcl833 "Tcl 8.3.3" tcl833.tcl
	AddProject Tk833 "Tk 8.3.3" tk833.tcl
}
AddProject TclZip TclZip tclzip.tcl
AddProject TkHTML TkHTML tkhtml.tcl
if {[Platform windows]} {
	AddProject WinCmds "Wincmds" wincmds.tcl
}
AddProject ZAngbandTk ZAngbandTk zangbandtk.tcl
AddProject Zlib Zlib zlib.tcl

