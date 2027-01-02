ADD_SUBDIRECTORY (ldl110o)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/OAngbandTk/borg
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/OAngbandTk/borg
	COMPONENT DevBorgs
)
