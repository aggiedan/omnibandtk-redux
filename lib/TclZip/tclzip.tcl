# Pure-Tcl 8.6 replacement for the legacy TclZip 1.0 extension.
# Uses Tcl 8.6's built-in `zlib` command (deflate, inflate, crc32) to read
# and write standard PKZIP archives for OmnibandTk character record dumps.

package require Tcl 8.6
package provide TclZip 1.0

namespace eval ::TclZip {
    variable state
    array set state {}
}

proc ::zip {name} {
    set cmd [uplevel 1 [list namespace which -command $name]]
    if {$cmd ne ""} {
        rename $cmd ""
    }
    set fqName $name
    if {![string match ::* $fqName]} {
        set ns [uplevel 1 {namespace current}]
        if {$ns eq "::"} {
            set fqName "::$name"
        } else {
            set fqName "${ns}::$name"
        }
    }

    set ::TclZip::state($fqName,entries) [dict create]
    set ::TclZip::state($fqName,order) {}

    interp alias {} $fqName {} ::TclZip::Dispatch $fqName
    trace add command $fqName delete [list ::TclZip::Cleanup $fqName]
    return $fqName
}

proc ::TclZip::Cleanup {fqName oldName newName op} {
    variable state
    array unset state $fqName,*
}

proc ::TclZip::Dispatch {fqName subcmd args} {
    variable state
    switch -- $subcmd {
        add {
            if {[llength $args] != 2} {
                error "wrong # args: should be \"$fqName add srcFile entryName\""
            }
            lassign $args srcFile entryName
            set fd [open $srcFile rb]
            try {
                set data [read $fd]
            } finally {
                close $fd
            }
            if {![dict exists $state($fqName,entries) $entryName]} {
                lappend state($fqName,order) $entryName
            }
            dict set state($fqName,entries) $entryName $data
            return
        }

        write {
            if {[llength $args] != 1} {
                error "wrong # args: should be \"$fqName write archivePath\""
            }
            set archivePath [lindex $args 0]
            WriteZip $fqName $archivePath
            return
        }

        read {
            if {[llength $args] != 1} {
                error "wrong # args: should be \"$fqName read archivePath\""
            }
            set archivePath [lindex $args 0]
            ReadZip $fqName $archivePath
            return
        }

        glob {
            set pattern "*"
            if {[llength $args] == 1} {
                set pattern [lindex $args 0]
            } elseif {[llength $args] > 1} {
                error "wrong # args: should be \"$fqName glob ?pattern?\""
            }
            set result {}
            foreach entry $state($fqName,order) {
                if {[string match $pattern $entry]} {
                    lappend result $entry
                }
            }
            return $result
        }

        extract {
            set toMemory 0
            if {[llength $args] >= 1 && [lindex $args 0] eq "-tomemory"} {
                set toMemory 1
                set args [lrange $args 1 end]
            }
            if {$toMemory} {
                if {[llength $args] != 1} {
                    error "wrong # args: should be \"$fqName extract -tomemory entryName\""
                }
                set entryName [lindex $args 0]
                if {![dict exists $state($fqName,entries) $entryName]} {
                    error "entry \"$entryName\" not found in archive"
                }
                return [dict get $state($fqName,entries) $entryName]
            } else {
                if {[llength $args] != 2} {
                    error "wrong # args: should be \"$fqName extract entryName destFile\""
                }
                lassign $args entryName destFile
                if {![dict exists $state($fqName,entries) $entryName]} {
                    error "entry \"$entryName\" not found in archive"
                }
                set fd [open $destFile wb]
                try {
                    puts -nonewline $fd [dict get $state($fqName,entries) $entryName]
                } finally {
                    close $fd
                }
                return
            }
        }

        default {
            error "unknown subcommand \"$subcmd\": must be add, extract, glob, read, or write"
        }
    }
}

proc ::TclZip::WriteZip {fqName archivePath} {
    variable state
    set fd [open $archivePath wb]
    try {
        set centralDir ""
        set entryCount 0
        set offset 0

        foreach entryName $state($fqName,order) {
            set rawData [dict get $state($fqName,entries) $entryName]
            set nameBytes [encoding convertto utf-8 $entryName]
            set nameLen [string length $nameBytes]
            set uncompSize [string length $rawData]
            set crc [zlib crc32 $rawData]
            set compData [zlib deflate $rawData]
            set compSize [string length $compData]
            set method 8

            # Local file header (30 bytes + filename)
            set localHdr [binary format a4sssssiiiss \
                "PK\x03\x04" \
                20 0 $method 0 0 \
                $crc $compSize $uncompSize \
                $nameLen 0]
            puts -nonewline $fd $localHdr
            puts -nonewline $fd $nameBytes
            puts -nonewline $fd $compData

            # Central directory header (46 bytes + filename)
            append centralDir [binary format a4ssssssiiisssssii \
                "PK\x01\x02" \
                20 20 0 $method 0 0 \
                $crc $compSize $uncompSize \
                $nameLen 0 0 0 0 0 $offset]
            append centralDir $nameBytes

            incr offset [expr {30 + $nameLen + $compSize}]
            incr entryCount
        }

        set cdOffset $offset
        set cdSize [string length $centralDir]
        puts -nonewline $fd $centralDir

        # End of central directory record (22 bytes)
        set eocd [binary format a4ssssiis \
            "PK\x05\x06" \
            0 0 $entryCount $entryCount \
            $cdSize $cdOffset 0]
        puts -nonewline $fd $eocd
    } finally {
        close $fd
    }
}

proc ::TclZip::ReadZip {fqName archivePath} {
    variable state
    set state($fqName,entries) [dict create]
    set state($fqName,order) {}

    set fd [open $archivePath rb]
    try {
        set data [read $fd]
    } finally {
        close $fd
    }

    set len [string length $data]
    if {$len < 22} {
        error "invalid zip archive \"$archivePath\""
    }

    # Locate End of Central Directory signature PK\x05\x06
    set eocdPos [string last "PK\x05\x06" $data]
    if {$eocdPos == -1} {
        error "end-of-central-directory not found in \"$archivePath\""
    }
    binary scan [string range $data $eocdPos [expr {$eocdPos + 21}]] a4ssssiis \
        sig diskNum cdDisk diskEntries totalEntries cdSize cdOffset commentLen
    set totalEntries [expr {$totalEntries & 0xFFFF}]
    set cdOffset [expr {$cdOffset & 0xFFFFFFFF}]

    set pos $cdOffset
    for {set i 0} {$i < $totalEntries} {incr i} {
        if {[string range $data $pos [expr {$pos + 3}]] ne "PK\x01\x02"} {
            error "corrupt central directory in \"$archivePath\""
        }
        binary scan [string range $data $pos [expr {$pos + 45}]] a4ssssssiiisssssii \
            sig verMade verNeed flags method modTime modDate \
            crc compSize uncompSize nameLen extraLen commentLen \
            diskStart intAttr extAttr localOffset
        set method [expr {$method & 0xFFFF}]
        set compSize [expr {$compSize & 0xFFFFFFFF}]
        set nameLen [expr {$nameLen & 0xFFFF}]
        set extraLen [expr {$extraLen & 0xFFFF}]
        set commentLen [expr {$commentLen & 0xFFFF}]
        set localOffset [expr {$localOffset & 0xFFFFFFFF}]

        set nameBytes [string range $data [expr {$pos + 46}] [expr {$pos + 45 + $nameLen}]]
        set entryName [encoding convertfrom utf-8 $nameBytes]
        incr pos [expr {46 + $nameLen + $extraLen + $commentLen}]

        # Read local file header to find exact payload start
        binary scan [string range $data $localOffset [expr {$localOffset + 29}]] a4sssssiiiss \
            lsig lver lflags lmethod lmtime lmdate lcrc lcomp luncomp lnameLen lextraLen
        set lnameLen [expr {$lnameLen & 0xFFFF}]
        set lextraLen [expr {$lextraLen & 0xFFFF}]
        set dataStart [expr {$localOffset + 30 + $lnameLen + $lextraLen}]
        set payload [string range $data $dataStart [expr {$dataStart + $compSize - 1}]]

        if {$method == 0} {
            set raw $payload
        } elseif {$method == 8} {
            set raw [zlib inflate $payload]
        } else {
            error "unsupported zip compression method $method for \"$entryName\""
        }

        lappend state($fqName,order) $entryName
        dict set state($fqName,entries) $entryName $raw
    }
}
