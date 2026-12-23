ADD_SUBDIRECTORY (ldl052)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/EyAngbandTk/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/EyAngbandTk/borg
)
