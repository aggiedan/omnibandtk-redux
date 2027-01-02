ADD_SUBDIRECTORY (ldl232)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/GumbandTk/borg
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/GumbandTk/borg
	COMPONENT DevBorgs
)
