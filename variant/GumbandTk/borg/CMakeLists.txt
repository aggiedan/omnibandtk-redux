ADD_SUBDIRECTORY (ldl232)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/GumbandTk/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/GumbandTk/borg
)
