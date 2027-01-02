ADD_SUBDIRECTORY (ldl041s)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/SteambandTk/borg
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/SteambandTk/borg
	COMPONENT DevBorgs
)
