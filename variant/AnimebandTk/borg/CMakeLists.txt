ADD_SUBDIRECTORY (ldl061)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/AnimebandTk/borg
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/AnimebandTk/borg
	COMPONENT DevBorgs
)
