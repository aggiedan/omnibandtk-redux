ADD_SUBDIRECTORY (apw292)
ADD_SUBDIRECTORY (ldl293)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/AngbandTk/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/AngbandTk/borg
)

