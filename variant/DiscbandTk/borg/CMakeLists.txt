ADD_SUBDIRECTORY (ldl005)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/DiscbandTk/borg
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/DiscbandTk/borg
	COMPONENT DevBorgs
)
