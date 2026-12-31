proc ReadWord {axi addr} {
    create_hw_axi_txn bench_read $axi -address $addr -type read
    run_hw_axi bench_read -quiet
    set value [lindex [report_hw_axi_txn bench_read] 1]
    delete_hw_axi_txn bench_read
    if {[scan $value %x word] != 1} {error "Invalid read at $addr: $value"}
    return $word
}

proc WriteWords {axi addr words} {
    set formatted {}
    foreach word [lreverse $words] {lappend formatted [format %08X [expr {$word & 0xffffffff}]]}
    create_hw_axi_txn bench_write $axi -address [format %08X $addr] -len [llength $words] -type write -data [join $formatted _]
    run_hw_axi bench_write -quiet
    delete_hw_axi_txn bench_write
}

proc Download {axi path} {
    set start [clock milliseconds]
    set f [open $path rb]
    fconfigure $f -translation binary
    set addr 0x1c000000
    WriteWords $axi 0x80000000 {0}
    set first 0
    set last 0
    while {1} {
        set bytes [read $f 1024]
        if {[string length $bytes] == 0} break
        if {[string length $bytes] % 4 != 0} {error "Unaligned image $path"}
        binary scan $bytes i* words
        if {$addr == 0x1c000000} {set first [lindex $words 0]}
        set last [lindex $words end]
        WriteWords $axi $addr $words
        incr addr [string length $bytes]
    }
    close $f
    foreach {probe expected} [list 1c000000 $first [format %08X [expr {$addr-4}]] $last] {
        set actual [ReadWord $axi $probe]
        if {($actual & 0xffffffff) != ($expected & 0xffffffff)} {
            error "DDR verification at $probe read $actual expected $expected"
        }
    }
    WriteWords $axi 0x40000000 {0}
    puts "BOARD_DOWNLOAD $path bytes=[expr {$addr-0x1c000000}] duration_ms=[expr {[clock milliseconds]-$start}]"
}

proc Probe {name} {
    set results [get_hw_probes -quiet $name]
    if {[llength $results] != 1} {error "VIO probe $name not unique: $results"}
    return [lindex $results 0]
}

proc SetVio {probe value} {
    set_property OUTPUT_VALUE $value $probe
    commit_hw_vio $probe
}

proc GetVio {probe} {
    set raw [get_property INPUT_VALUE $probe]
    if {[scan $raw %x value] != 1} {error "Unreadable VIO $probe: $raw"}
    return $value
}

proc ResetAndDownload {vio axi reset status sw cpu_hold num flag selector path} {
    SetVio $cpu_hold 2
    SetVio $sw $selector
    SetVio $reset 0
    after 100
    SetVio $reset 1
    set deadline [expr {[clock milliseconds]+30000}]
    while {1} {
        refresh_hw_vio $vio
        set ready [GetVio $status]
        if {($ready & 7) == 7} break
        if {[clock milliseconds]>=$deadline} {error "DDR timeout: status=$ready"}
        after 100
    }
    puts "BOARD_DDR_READY $ready"
    Download $axi $path
    refresh_hw_vio $vio
    if {[GetVio $num] != 0 || [GetVio $flag] != 0} {error "CPU reset not held"}
}

if {$argc != 5} {error "Usage: run_bench_v2.tcl BIT LTX MANIFEST CSV CPU_FREQ_MHZ"}
lassign $argv bit ltx manifest out cpu_freq_mhz
open_hw_manager
connect_hw_server
open_hw_target
set devices [get_hw_devices -quiet xc7a200t_0]
if {[llength $devices] != 1} {error "Expected one xc7a200t_0; found: $devices"}
set dev [lindex $devices 0]
puts "BOARD_DEVICE $dev"
set_property PROBES.FILE $ltx $dev
set_property FULL_PROBES.FILE $ltx $dev
set_property PROGRAM.FILE $bit $dev
program_hw_devices $dev
refresh_hw_device $dev
set vio [lindex [get_hw_vios] 0]
set axi [lindex [get_hw_axis hw_axi_1] 0]
if {$vio eq "" || $axi eq ""} {error "VIO or JTAG AXI absent"}
set reset [Probe resetn_vio]
set status [Probe ddr_status_vio]
set sw [Probe switch_vio]
set cpu_hold [Probe btn_step_vio]
set num [Probe num_data]
set flag [Probe led_rg0_OBUF]
set script [open $manifest r]
set csv [open $out w]
puts $csv "image,case,mode,flag,cpu_count_64,soc_count_64,cpu_sec,soc_sec,wall_ms"
while {[gets $script line] >= 0} {
    if {$line eq "" || [string match "#*" $line]} continue
    lassign [split $line "\t"] label path case_id timeout_ms mode
    if {$timeout_ms eq ""} {set timeout_ms 660000}
    if {$mode eq ""} {set mode "bench64"}
    set selector [expr {127-$case_id}]
    if {$mode eq "allbench64"} {
        set selector [expr {31 - $case_id}]
    } elseif {$mode ne "allbench"} {
        set selector 0
    }
    ResetAndDownload $vio $axi $reset $status $sw $cpu_hold $num $flag [format %02X $selector] $path
    SetVio $cpu_hold 3
    set start [clock milliseconds]
    while {1} {
        refresh_hw_vio $vio
        set code [GetVio $flag]
        set elapsed [expr {[clock milliseconds]-$start}]
        if {$code != 0 || $elapsed >= $timeout_ms} break
        after 150
    }
    set cpu64 0
    set soc64 0
    if {$code != 0} {
        if {$mode eq "allbench"} {
            refresh_hw_vio $vio
            set soc64 [expr {[GetVio $num] & 0xffffffff}]
            SetVio $sw [format %02X [expr {$selector + 128}]]
            after 150
            refresh_hw_vio $vio
            set cpu64 [expr {[GetVio $num] & 0xffffffff}]
        } else {
            set cpu_lo 0
            set cpu_hi 0
            set soc_lo 0
            set soc_hi 0
            for {set check 0} {$check<10} {incr check} {
                set cpu_lo [expr {[ReadWord $axi 1FAF8000] & 0xffffffff}]
                set cpu_hi [expr {[ReadWord $axi 1FAF8004] & 0xffffffff}]
                set soc_lo [expr {[ReadWord $axi 1FAF8008] & 0xffffffff}]
                set soc_hi [expr {[ReadWord $axi 1FAF800C] & 0xffffffff}]
                if {$cpu_lo != 0 || $cpu_hi != 0 || $soc_lo != 0 || $soc_hi != 0} break
                after 100
            }
            set cpu64 [expr {($cpu_hi << 32) | $cpu_lo}]
            set soc64 [expr {($soc_hi << 32) | $soc_lo}]
        }
    }
    set cpu_sec [format "%.4f" [expr {double($cpu64) / ($cpu_freq_mhz * 1000000.0)}]]
    set soc_sec [format "%.4f" [expr {double($soc64) / 100000000.0}]]
    set row "$label,$case_id,$mode,$code,$cpu64,$soc64,$cpu_sec,$soc_sec,$elapsed"
    puts "BOARD_RESULT $row"
    puts $csv $row
    flush $csv
}
SetVio $cpu_hold 2
close $script
close $csv
close_hw_target
disconnect_hw_server
close_hw_manager
exit
