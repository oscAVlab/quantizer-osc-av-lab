    .set noreorder
    .section .reset,"ax"
    .globl _reset
_reset:
    di
    ehb
    la   $sp, 0xA0007FF0
    la   $t0, _bss_start
    la   $t1, _bss_end
1:  beq  $t0, $t1, 2f
    nop
    sw   $zero, 0($t0)
    b    1b
    addiu $t0, $t0, 4
2:  la   $t0, main
    jalr $t0
    nop
3:  b 3b
    nop

    .section .gen_exc,"ax"
    .globl _gen_exc
_gen_exc:
4:  b 4b
    nop
