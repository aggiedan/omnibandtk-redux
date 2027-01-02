ADD_SUBDIRECTORY (ldl041)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/FrazbandTk/borg
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/FrazbandTk/borg
	COMPONENT DevBorgs
)
