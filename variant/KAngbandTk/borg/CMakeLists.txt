ADD_SUBDIRECTORY (ldl293k)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/KAngbandTk/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/KAngbandTk/borg
)
