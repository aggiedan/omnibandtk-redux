ADD_SUBDIRECTORY (apw292)
ADD_SUBDIRECTORY (ldl293)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/AngbandTk-2.9.3/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/AngbandTk-2.9.3/borg
)

