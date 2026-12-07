if {[string equal [info commands _orig_load] ""]} {
    rename load _orig_load
    proc load {path args} {
        if {[string match "*sound*" [file tail $path]]} {
            if {[string equal [info commands sound] ""]} {
                proc sound {args} { return "" }
            }
            return ""
        }
        return [uplevel 1 [list _orig_load $path] $args]
    }
}
if {[string equal [info commands _orig_wm] ""]} {
    rename wm _orig_wm
    proc wm {sub win args} {
        if {[string match "attribute*" $sub]} { return "" }
        return [uplevel 1 [list _orig_wm $sub $win] $args]
    }
}
if {[string equal [info commands spinbox] ""]} {
    proc _sb_step {w dir} {
        variable _sb::cfg
        set e $w._e
        if {[string equal [$e cget -state] "disabled"]} { return }
        set cur [$e get]
        if {![string is double -strict $cur]} { set cur $_sb::cfg($w,-from) }
        set nxt [expr {$cur + ($dir * $_sb::cfg($w,-increment))}]
        if {$nxt < $_sb::cfg($w,-from)} { set nxt $_sb::cfg($w,-from) }
        if {$nxt > $_sb::cfg($w,-to)} { set nxt $_sb::cfg($w,-to) }
        if {[expr {int($_sb::cfg($w,-increment)) == $_sb::cfg($w,-increment)}]} { set nxt [expr {int($nxt)}] }
        $e delete 0 end
        $e insert 0 $nxt
        if {[string length $_sb::cfg($w,-command)]} { uplevel #0 $_sb::cfg($w,-command) }
    }
    proc _sb_dispatch {orig w cmd args} {
        variable _sb::cfg
        set e $w._e
        switch -- $cmd {
            configure {
                set eopts {}
                foreach {opt val} $args {
                    switch -- $opt {
                        -from - -to - -increment - -command - -wrap - -format { set _sb::cfg($w,$opt) $val }
                        -state {
                            set _sb::cfg($w,-state) $val
                            set evalState $val
                            set bstate $val
                            if {[string equal $val "readonly"]} { set evalState "disabled"; set bstate "normal" }
                            lappend eopts -state $evalState
                            $w._up configure -state $bstate
                            $w._dn configure -state $bstate
                        }
                        default { lappend eopts $opt $val }
                    }
                }
                if {[llength $eopts]} { eval [list $e configure] $eopts }
                return ""
            }
            cget {
                set opt [lindex $args 0]
                if {[info exists _sb::cfg($w,$opt)]} { return $_sb::cfg($w,$opt) }
                return [$e cget $opt]
            }
            set {
                set st [$e cget -state]
                $e configure -state normal
                $e delete 0 end
                $e insert 0 [lindex $args 0]
                $e configure -state $st
                return ""
            }
            default { return [uplevel 1 [list $e $cmd] $args] }
        }
    }
    namespace eval _sb { variable cfg }
    proc spinbox {w args} {
        variable _sb::cfg
        set _sb::cfg($w,-from) 0
        set _sb::cfg($w,-to) 100
        set _sb::cfg($w,-increment) 1
        set _sb::cfg($w,-command) ""
        frame $w -borderwidth 0 -highlightthickness 0
        entry $w._e -width 6
        button $w._up -text "+" -padx 2 -pady 0 -command [list _sb_step $w 1]
        button $w._dn -text "-" -padx 2 -pady 0 -command [list _sb_step $w -1]
        pack $w._e -side left -fill y
        pack $w._up $w._dn -side left -fill y
        set orig ::_sb_frame_$w
        rename $w $orig
        interp alias {} $w {} _sb_dispatch $orig $w
        if {[llength $args]} { eval [list $w configure] $args }
        return $w
    }
}
if {[string equal [info commands lset] ""]} {
    proc lset {varName index val} {
        upvar 1 $varName list
        set list [lreplace $list $index $index $val]
        return $list
    }
}
proc fontdesc {font} { return [font actual $font] }
package provide treectrl 2.2.9
if {[string equal [info commands treectrl] ""]} {
    namespace eval _tc { variable items; variable nextId; variable active; variable notifyBinds }
    proc _tc_idx {w spec} {
        variable _tc::items; variable _tc::active
        if {[string is integer -strict $spec]} {
            if {$spec == 0} { return -1 }
            return [lsearch -exact $_tc::items($w,order) $spec]
        }
        switch -glob -- $spec {
            root { return -1 }
            "root children" { return $_tc::items($w,order) } "root child *" { return [lindex $spec 2] }
            active { if {[info exists _tc::active($w)]} { return $_tc::active($w) }; return 0 }
            first { return 0 }
            end - last { return [expr {[llength $_tc::items($w,order)] - 1}] }
            "nearest *" { return [[set w]._lb nearest [lindex $spec 2]] }
            default { return [lsearch -exact $_tc::items($w,order) $spec] }
        }
    }
    proc _tc_col_idx {w col} {
        variable _tc::items
        if {[string is integer -strict $col]} { return $col }
        for {set i 0} {$i < $_tc::items($w,cols)} {incr i} {
            if {[info exists _tc::items($w,coltag,$i)] && [string equal $_tc::items($w,coltag,$i) $col]} {
                return $i
            }
        }
        return 0
    }
    proc _tc_set_text {w id val {col 0}} {
        variable _tc::items
        set lb $w._lb
        set pos [_tc_idx $w $id]
        if {$pos >= 0} {
            set cidx [_tc_col_idx $w $col]
            set _tc::items($w,cell,$id,$cidx) $val
            set cols {}
            set ncols $_tc::items($w,cols)
            if {$ncols < 1} { set ncols 1 }
            for {set i 0} {$i < $ncols} {incr i} {
                if {[info exists _tc::items($w,cell,$id,$i)] && ![string equal $_tc::items($w,cell,$id,$i) ""]} {
                    lappend cols $_tc::items($w,cell,$id,$i)
                }
            }
            set rowText [join $cols "  |  "]
            set _tc::items($w,text,$id) $rowText
            set curSel [$lb curselection]
            $lb delete $pos
            $lb insert $pos $rowText
            foreach s $curSel { $lb selection set $s }
        }
    }
    proc _tc_dispatch {orig w cmd args} {
        variable _tc::items; variable _tc::nextId; variable _tc::active; variable _tc::notifyBinds
        set lb $w._lb
        switch -- $cmd {
            configure {
                set lopts {}
                foreach {opt val} $args {
                    switch -- $opt {
                        -background - -bg - -foreground - -fg - -font - -height - -width - -yscrollcommand - -xscrollcommand - -borderwidth - -bd - -highlightthickness - -relief - -takefocus { lappend lopts $opt $val }
                        -selectmode { if {[string equal $val "extended"]} { lappend lopts -selectmode extended } else { lappend lopts -selectmode browse } }
                    }
                }
                if {[llength $lopts]} { eval [list $lb configure] $lopts }
                return ""
            }
            cget {
                set opt [lindex $args 0]
                switch -- $opt {
                    -itemheight - -minitemheight { return 18 }
                    -showheader { return 0 }
                    default { return [$lb cget $opt] }
                }
            }
            column {
                set sub [lindex $args 0]
                switch -- $sub {
                    create {
                        set cid [expr {$_tc::items($w,cols)}]
                        incr _tc::items($w,cols)
                        set _tc::items($w,coltag,$cid) ""
                        foreach {opt val} [lrange $args 1 end] {
                            if {[string equal $opt "-tag"]} { set _tc::items($w,coltag,$cid) $val }
                        }
                        return $cid
                    }
                    configure {
                        set cid [lindex $args 1]
                        foreach {opt val} [lrange $args 2 end] {
                            if {[string equal $opt "-tag"]} { set _tc::items($w,coltag,$cid) $val }
                        }
                        return ""
                    }
                    count { return $_tc::items($w,cols) }
                    list { set res {}; for {set i 0} {$i < $_tc::items($w,cols)} {incr i} { lappend res $i }; return $res }
                    order - id - index { set spec [lindex $args 1]; if {[llength $spec] > 1} { return [lindex $spec end] }; if {[string is integer -strict $spec]} { return $spec }; return 0 }
                    cget {
                        set cid [lindex $args 1]
                        set opt [lindex $args 2]
                        if {[string equal $opt "-visible"]} { return 1 }
                        if {[string equal $opt "-tag"]} {
                            if {[info exists _tc::items($w,coltag,$cid)] && ![string equal $_tc::items($w,coltag,$cid) ""]} {
                                return $_tc::items($w,coltag,$cid)
                            }
                            return $cid
                        }
                        return ""
                    }
                    default { return "" }
                }
            }
            numcolumns { return $_tc::items($w,cols) }
            numitems { return [expr {[llength $_tc::items($w,order)] + 1}] }
            index { return [_tc_idx $w [lindex $args 0]] }
            element - state { return "" }
            style {
                set sub [lindex $args 0]
                if {[string equal $sub "elements"]} {
                    set s [lindex $args 1]
                    if {[llength $args] >= 3} { set _tc::items($w,style,$s) [lindex $args 2]; return "" }
                    if {[info exists _tc::items($w,style,$s)]} { return $_tc::items($w,style,$s) }
                    return {eSel eTxt}
                }
                return ""
            }
            notify {
                if {[string equal [lindex $args 0] "bind"] && [llength $args] >= 4} {
                    set _tc::notifyBinds($w,[lindex $args 2]) [list [lindex $args 1] [lindex $args 3]]
                }
                return ""
            }
            activate { set pos [_tc_idx $w [lindex $args 0]]; if {$pos >= 0} { set _tc::active($w) $pos; $lb activate $pos }; return "" }
            see { set pos [_tc_idx $w [lindex $args 0]]; if {$pos >= 0} { $lb see $pos }; return "" }
            select {
                set sub [lindex $args 0]
                if {[string equal $sub "clear"]} { $lb selection clear 0 end; _tc_fire_select $w } else { set pos [_tc_idx $w [lindex $args 1]]; if {$pos >= 0} { $lb selection set $pos; _tc_fire_select $w } }
                return ""
            }
            selection {
                set sub [lindex $args 0]; set sel [$lb curselection]
                switch -- $sub {
                    count { return [llength $sel] }
                    get { set out {}; foreach p $sel { lappend out [lindex $_tc::items($w,order) $p] }; return $out }
                    includes { set pos [_tc_idx $w [lindex $args 1]]; return [expr {[lsearch -exact $sel $pos] >= 0}] }
                    modify {
                        foreach id [lindex $args 2] { set p [_tc_idx $w $id]; if {$p >= 0} { $lb selection clear $p } }
                        foreach id [lindex $args 1] { set p [_tc_idx $w $id]; if {$p >= 0} { $lb selection set $p } }
                        _tc_fire_select $w
                    }
                }
                return ""
            }
            identify { set p [$lb nearest [lindex $args 1]]; if {$p >= 0 && $p < [llength $_tc::items($w,order)]} { return [list item [lindex $_tc::items($w,order) $p] column 0] }; return "" }
            item {
                set sub [lindex $args 0]
                switch -- $sub {
                    create { set id [incr _tc::nextId($w)]; lappend _tc::items($w,order) $id; set _tc::items($w,text,$id) ""; $lb insert end ""; return $id }
                    delete {
                        set target [lindex $args 1]
                        if {[string equal $target "all"] || [string equal $target "root"]} { set _tc::items($w,order) {}; $lb delete 0 end } else { set pos [_tc_idx $w $target]; if {$pos >= 0} { set _tc::items($w,order) [lreplace $_tc::items($w,order) $pos $pos]; $lb delete $pos } }
                        return ""
                    }
                    element {
                        set esub [lindex $args 1]
                        set id [lindex $args 2]
                        set col [lindex $args 3]
                        if {[string equal $esub "configure"]} {
                            foreach {opt val} [lrange $args 5 end] {
                                if {[string equal $opt "-text"]} { _tc_set_text $w $id $val $col }
                            }
                            return ""
                        }
                        if {[string equal $esub "cget"] && [string equal [lindex $args 5] "-text"]} {
                            set cidx [_tc_col_idx $w $col]
                            if {[info exists _tc::items($w,cell,$id,$cidx)]} { return $_tc::items($w,cell,$id,$cidx) }
                            if {[info exists _tc::items($w,text,$id)]} { return $_tc::items($w,text,$id) }
                            return ""
                        }
                        return ""
                    }
                    text {
                        set id [lindex $args 1]
                        if {[llength $args] >= 4} { _tc_set_text $w $id [lindex $args 3] [lindex $args 2]; return "" }
                        if {[info exists _tc::items($w,text,$id)]} { return $_tc::items($w,text,$id) }; return ""
                    }
                    rnc { return [list [lindex $args 1] 0] }
                    bbox { return [list 0 0 100 18] }
                    firstchild { if {[llength $args] >= 3} { return [lindex $args 2] }; return [lindex $_tc::items($w,order) 0] }
                    lastchild { if {[llength $args] >= 3} { return [lindex $args 2] }; return [lindex $_tc::items($w,order) end] }
                    children { return $_tc::items($w,order) }
                    count { return [expr {[llength $_tc::items($w,order)] + 1}] } order { return [_tc_idx $w [lindex $args 1]] } id { set spec [lindex $args 1]; if {[string match "root child *" $spec]} { return [lindex $_tc::items($w,order) [lindex $spec 2]] }; return $spec } index { return [_tc_idx $w [lindex $args 1]] }
                    default { return "" }
                }
            }
            xview - yview { return [uplevel 1 [list $lb $cmd] $args] }
            default { return [uplevel 1 [list $orig $cmd] $args] }
        }
    }
    proc _tc_fire_select {w} {
        variable _tc::notifyBinds; variable _tc::items
        set key "$w,[format %cSelection%c 60 62]"
        if {[info exists _tc::notifyBinds($key)]} {
            foreach {t script} $_tc::notifyBinds($key) break
            set selIds {}
            foreach p [[set w]._lb curselection] { lappend selIds [lindex $_tc::items($w,order) $p] }
            regsub -all {%T} $script [list $w] script
            regsub -all {%c} $script [llength $selIds] script
            regsub -all {%S} $script [list $selIds] script
            regsub -all {%D} $script [list {}] script
            uplevel #0 $script
        }
    }
    proc _tc_fire_invoke {w} {
        variable _tc::notifyBinds
        set key "$w,[format %cInvoke%c 60 62]"
        if {[info exists _tc::notifyBinds($key)]} {
            foreach {t script} $_tc::notifyBinds($key) break
            regsub -all {%T} $script [list $w] script
            uplevel #0 $script
        }
    }
    proc treectrl {w args} {
        variable _tc::items; variable _tc::nextId; variable _tc::active
        set _tc::items($w,order) {}; set _tc::items($w,cols) 0; set _tc::nextId($w) 0; set _tc::active($w) 0
        frame $w -borderwidth 0 -highlightthickness 0
        listbox $w._lb -bg #1e1e1e -fg White -selectbackground #3a6ea5 -selectforeground White -borderwidth 0 -highlightthickness 0 -exportselection 0
        pack $w._lb -fill both -expand yes
        bind $w._lb [format %c%cListboxSelect%c%c 60 60 62 62] [list _tc_fire_select $w]
        bind $w._lb [format %cDouble-ButtonPress-1%c 60 62] [list _tc_fire_invoke $w]
        bind $w._lb [format %cReturn%c 60 62] [list _tc_fire_invoke $w]
        set orig ::_tc_frame_$w; rename $w $orig
        interp alias {} $w {} _tc_dispatch $orig $w
        if {[llength $args]} { eval [list $w configure] $args }
        return $w
    }
}

if {[string equal [info commands panedwindow] ""]} {
    namespace eval _pw { variable cfg; variable panes }
    proc _pw_dispatch {orig w cmd args} {
        variable _pw::cfg; variable _pw::panes
        switch -- $cmd {
            configure {
                set fopts {}
                foreach {opt val} $args {
                    switch -- $opt {
                        -orient { set _pw::cfg($w,-orient) $val }
                        -opaqueresize - -sashrelief - -sashwidth - -sashpad - -handlesize - -handlepad - -showhandle - -proxyrelief - -proxyborderwidth - -proxybackground {
                            set _pw::cfg($w,$opt) $val
                        }
                        default { lappend fopts $opt $val }
                    }
                }
                if {[llength $fopts]} { eval [list $orig configure] $fopts }
                return ""
            }
            cget {
                set opt [lindex $args 0]
                if {[info exists _pw::cfg($w,$opt)]} { return $_pw::cfg($w,$opt) }
                return [$orig cget $opt]
            }
            add {
                set side top
                if {[string equal $_pw::cfg($w,-orient) "horizontal"]} { set side left }
                set child [lindex $args 0]
                if {[lsearch -exact $_pw::panes($w) $child] < 0} {
                    lappend _pw::panes($w) $child
                }
                pack $child -in $w -side $side -fill both -expand 1
                raise $child $w
                return ""
            }
            forget {
                set child [lindex $args 0]
                set idx [lsearch -exact $_pw::panes($w) $child]
                if {$idx >= 0} { set _pw::panes($w) [lreplace $_pw::panes($w) $idx $idx] }
                pack forget $child
                return ""
            }
            panes { return $_pw::panes($w) }
            sash - proxy - paneconfigure - panecget - identify { return "" }
            default { return [uplevel 1 [list $orig $cmd] $args] }
        }
    }
    proc panedwindow {w args} {
        variable _pw::cfg; variable _pw::panes
        set _pw::cfg($w,-orient) horizontal
        set _pw::panes($w) {}
        frame $w -borderwidth 0 -highlightthickness 0
        set orig ::_pw_frame_$w
        rename $w $orig
        interp alias {} $w {} _pw_dispatch $orig $w
        if {[llength $args]} { eval [list $w configure] $args }
        return $w
    }
}
if {[string equal [info commands labelframe] ""]} {
    proc labelframe {w args} {
        set fopts {}
        foreach {opt val} $args {
            switch -- $opt {
                -text - -labelanchor - -labelwidget {}
                default { lappend fopts $opt $val }
            }
        }
        return [uplevel 1 [list frame $w -relief groove -borderwidth 2] $fopts]
    }
}

namespace eval ::tk {}
foreach _cmd {button checkbutton radiobutton label frame labelframe entry text listbox canvas menu menubutton scrollbar scale spinbox toplevel message} {
    if {[string equal [info commands ::tk::$_cmd] ""] && ![string equal [info commands ::$_cmd] ""]} {
        interp alias {} ::tk::$_cmd {} ::$_cmd
    }
}
