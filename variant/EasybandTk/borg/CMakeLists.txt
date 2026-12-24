ADD_SUBDIRECTORY (ldl230)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/EasybandTk/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/EasybandTk/borg
)
