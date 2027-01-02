ADD_SUBDIRECTORY (ldl102)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/SangbandTk/borg
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/SangbandTk/borg
	COMPONENT DevBorgs
)
