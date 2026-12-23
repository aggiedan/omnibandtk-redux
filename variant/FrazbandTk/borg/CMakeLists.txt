ADD_SUBDIRECTORY (ldl041)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/FrazbandTk/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/FrazbandTk/borg
)
