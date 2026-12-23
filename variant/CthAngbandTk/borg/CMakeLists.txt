ADD_SUBDIRECTORY (ldl410)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/CthAngbandTk/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/CthAngbandTk/borg
)
