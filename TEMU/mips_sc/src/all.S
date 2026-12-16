#include "trap.h"
   .set noat
   .globl main
   .text
main:
   li     $at, 0x10101010        # $at = 0x10101010（lui + ori）
   li     $v0, 0x01011111        # $v0 = 0x01011111（lui + ori）
   and    $t0, $at, $v0          # $t0 = $at & $v0
   or     $t1, $at, $v0          # $t1 = $at | $v0
   xor    $t2, $at, $v0          # $t2 = $at ^ $v0
   addu   $t3, $at, $v0          # $t3 = $at + $v0
   andi   $t4, $at, 0x0f0f       # $t4 = $at & 0x0f0f
   ori    $t5, $at, 0x00ff       # $t5 = $at | 0x00ff
   addiu  $t6, $at, -4           # $t6 = $at + (-4)，无溢出例外
   addi   $t7, $at, 0x100        # $t7 = $at + 0x100
   sll    $s0, $at, 4            # $s0 = $at << 4
   li     $t8, 4                 # $t8 = 4，移位量
   srav   $s1, $at, $t8          # $s1 = $at >> $t8（算术右移）
   li     $t9, -16               # $t9 = -16
   srav   $s2, $t9, $t8          # $s2 = $t9 >> $t8（负数符号位保留）
   andi   $s3, $v0, 0xfff0       # $s3 = $v0 & 0xfff0
   addu   $a0, $t1, $t2          # $a0 = $t1 + $t2
   addu   $a1, $t3, $a0          # $a1 = $t3 + $a0
   xor    $a2, $a1, $at          # $a2 = $a1 ^ $at
   or     $a3, $a2, $v0          # $a3 = $a2 | $v0
   andi   $v1, $at, 0xff00       # $v1 = $at & 0xff00
   li     $gp, 0x1234            # $gp = 0x1234
   addu   $sp, $gp, $gp          # $sp = $gp + $gp
   li     $fp, -1                # $fp = -1（0xffffffff）
   addu   $k0, $sp, $fp          # $k0 = $sp + $fp
   li     $k1, 0x7fff            # $k1 = 0x7fff
   addu   $k1, $k1, $k1          # $k1 = $k1 + $k1

   li     $s4, 0x80010000        # $s4 = .data 段基址
   li     $t0, 0x11223344        # $t0 = 0x11223344
   sw     $t0, 0($s4)            # [0x80010000] = $t0
   lw     $t1, 0($s4)            # $t1 = [0x80010000]
   li     $t2, 0xaa              # $t2 = 0xaa
   sb     $t2, 1($s4)            # [0x80010001] = 0xaa，只改低字节
   lw     $t3, 0($s4)            # $t3 = [0x80010000]
   lb     $t4, 3($s4)            # $t4 = 符号扩展的 [0x80010003]
   li     $t5, 0x80              # $t5 = 0x80
   sb     $t5, 3($s4)            # [0x80010003] = 0x80
   lb     $t6, 3($s4)            # $t6 = 0xffffff80，符号扩展
   addiu  $s5, $s4, 4            # $s5 = $s4 + 4（下一个字）
   sw     $t0, -4($s5)           # 负偏移写回 [0x80010000]
   lw     $t7, -4($s5)           # 负偏移读 [0x80010000]

   li     $a0, 3                 # $a0 = 3，循环计数
   li     $a1, 0                 # $a1 = 0，比较基准
loop:
   addi   $a0, $a0, -1           # $a0 = $a0 - 1
   bne    $a0, $a1, loop         # $a0 != 0 则跳回 loop，共 3 次
   beq    $a1, $a1, skip         # 恒成立，跳过下一条
   addiu  $s5, $a1, 0x777        # 不执行
skip:
   addiu  $s6, $a1, 0x123        # $s6 = 0x123

   addiu  $s7, $a1, 0x5a5a       # $s7 = 0x5a5a
   addiu  $v1, $s7, -1           # $v1 = $s7 - 1

   la     $t9, jump              # $t9 = jump 标签地址（lui + ori）
   jalr   $ra, $t9               # $ra = PC + 8，跳转到 $t9
   addiu  $s5, $a1, 0xeee        # 不执行
jump:
   HIT_GOOD_TRAP                
