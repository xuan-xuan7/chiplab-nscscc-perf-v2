    .section .text.start, "ax", @progbits
    .globl _start
_start:
    /* Invalidate L1 I-Cache (op 0) and L1 D-Cache (op 1) via cpucfg before enabling cached DMW */
    li.w    $t0, 0x10
    cpucfg  $t5, $t0

    li.w    $t6, 0x1
    and     $t7, $t5, $t6
    bne     $t7, $t6, skip_icache_init
    li.w    $t0, 0x11
    cpucfg  $t6, $t0
    li.w    $t7, 0xffff
    and     $t0, $t6, $t7
    addi.w  $t0, $t0, 0x1
    srli.w  $t7, $t6, 16
    andi    $t7, $t7, 0xff
    li.w    $t1, 0x1
    sll.w   $t1, $t1, $t7
    srli.w  $t8, $t6, 24
    move    $t2, $zero
1:
    move    $t3, $zero
2:
    sll.w   $t4, $t3, $t8
    or      $t4, $t4, $t2
    cacop   0x0, $t4, 0
    addi.w  $t3, $t3, 0x1
    bne     $t3, $t1, 2b
    addi.w  $t2, $t2, 0x1
    bne     $t2, $t0, 1b

skip_icache_init:
    li.w    $t6, 0x4
    and     $t7, $t5, $t6
    bne     $t7, $t6, skip_dcache_init
    li.w    $t0, 0x12
    cpucfg  $t6, $t0
    li.w    $t7, 0xffff
    and     $t0, $t6, $t7
    addi.w  $t0, $t0, 0x1
    srli.w  $t7, $t6, 16
    andi    $t7, $t7, 0xff
    li.w    $t1, 0x1
    sll.w   $t1, $t1, $t7
    srli.w  $t8, $t6, 24
    move    $t2, $zero
3:
    move    $t3, $zero
4:
    sll.w   $t4, $t3, $t8
    or      $t4, $t4, $t2
    cacop   0x1, $t4, 0
    addi.w  $t3, $t3, 0x1
    bne     $t3, $t1, 4b
    addi.w  $t2, $t2, 0x1
    bne     $t2, $t0, 3b

skip_dcache_init:
    /* DMW0 (0x180): VSEG=0x0..0x1 -> PSEG=0x0..0x1, MAT=1 (CC cached), PLV0=1, PLV3=1 (0x19) */
    /* DMW1 (0x181): VSEG=0xA..0xB -> PSEG=0x0..0x1, MAT=0 (SUC uncached), PLV0=1, PLV3=1 (0xa0000009) */
    csrwr   $zero, 0x180
    csrwr   $zero, 0x181
    ori     $t0, $zero, 0x19
    csrwr   $t0, 0x180
    lu12i.w $t0, -0x60000
    ori     $t0, $t0, 0x09
    csrwr   $t0, 0x181

    /* Enable PG=1, DA=0 in CRMD (0x0) */
    ori     $t0, $zero, 0x10
    ori     $t1, $zero, 0x18
    csrxchg $t0, $t1, 0x0

    /* Zero .bss before calling main (required on real FPGA DDR) */
    la.local $t0, __bss_start
    la.local $t1, __bss_end
    bgeu    $t0, $t1, bss_done
bss_loop:
    st.w    $zero, $t0, 0
    addi.w  $t0, $t0, 4
    bltu    $t0, $t1, bss_loop
bss_done:

    /* Init 16550 UART (0xbfe001e0): 115200 8N1 on FPGA (DLL=0x36), fast DLL=0x01 in sim */
    li.w    $t1, 0xbfe001e0
    li.w    $t2, 0x07
    st.b    $t2, $t1, 2
    li.w    $t2, 0x80
    st.b    $t2, $t1, 3
    li.w    $t2, 0x00
    st.b    $t2, $t1, 1
    li.w    $t3, 0xbfafff20
    ld.w    $t3, $t3, 0
    li.w    $t2, 0x36
    beq     $zero, $t3, 6f
    li.w    $t2, 0x01
6:
    st.b    $t2, $t1, 0
    li.w    $t2, 0x03
    st.b    $t2, $t1, 3
    li.w    $t2, 0x00
    st.b    $t2, $t1, 4

    /* Set stack pointer from linker symbol __stack_top (must use la.abs for absolute symbol) */
    la.abs  $sp, __stack_top
    bl      main
5:
    b       5b

    .section .text, "ax", @progbits
    .globl setjmp
    .type setjmp, @function
setjmp:
    st.w    $ra, $a0, 0
    st.w    $sp, $a0, 4
    st.w    $fp, $a0, 8
    st.w    $s0, $a0, 12
    st.w    $s1, $a0, 16
    st.w    $s2, $a0, 20
    st.w    $s3, $a0, 24
    st.w    $s4, $a0, 28
    st.w    $s5, $a0, 32
    st.w    $s6, $a0, 36
    st.w    $s7, $a0, 40
    st.w    $s8, $a0, 44
    move    $a0, $zero
    jr      $ra

    .globl longjmp
    .type longjmp, @function
longjmp:
    ld.w    $ra, $a0, 0
    ld.w    $sp, $a0, 4
    ld.w    $fp, $a0, 8
    ld.w    $s0, $a0, 12
    ld.w    $s1, $a0, 16
    ld.w    $s2, $a0, 20
    ld.w    $s3, $a0, 24
    ld.w    $s4, $a0, 28
    ld.w    $s5, $a0, 32
    ld.w    $s6, $a0, 36
    ld.w    $s7, $a0, 40
    ld.w    $s8, $a0, 44
    move    $t0, $a1
    bne     $t0, $zero, 1f
    ori     $t0, $zero, 1
1:
    move    $a0, $t0
    jr      $ra
