ADD_SUBDIRECTORY (ldl041s)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/SteambandTk/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/SteambandTk/borg
)
