ADD_SUBDIRECTORY (ldl299)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/DrangbandTk/borg
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/DrangbandTk/borg
	COMPONENT DevBorgs
)
