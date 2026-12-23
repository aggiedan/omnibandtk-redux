ADD_SUBDIRECTORY (ldl102)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/SangbandTk/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/SangbandTk/borg
)
