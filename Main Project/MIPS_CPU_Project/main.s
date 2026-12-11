# CSE332 Group 01 - test program for the single-cycle MIPS CPU
# Stores 1..10 at address 100, then finds max ($t0), min ($t1), mean ($t2).
# Expected result: $t0 = 10, $t1 = 1, $t2 = 5

main:
    li   $t3, 100           # array base address
    li   $t4, 10            # array size
    li   $t5, 0             # loop counter
    li   $t6, 1             # value to store

store_loop:
    sw   $t6, 0($t3)
    addi $t3, $t3, 4
    addi $t6, $t6, 1
    addi $t5, $t5, 1
    bne  $t5, $t4, store_loop

    jal  find_max
    move $s0, $v0           # keep results in saved registers:
    jal  find_min           # divide uses temporaries, so $t0-$t2
    move $s1, $v0           # are filled in only at the end
    jal  find_mean
    move $t2, $v0
    move $t0, $s0
    move $t1, $s1

end_loop:
    j    end_loop           # halt

# ---- find_max: returns largest element in $v0 ----
find_max:
    li   $t3, 100
    lw   $t7, 0($t3)        # current max = a[0]
    li   $t5, 0             # i = 0 (checks all 10 elements)
max_loop:
    lw   $t8, 0($t3)
    slt  $at, $t8, $t7
    bne  $at, $zero, skip_max
    move $t7, $t8
skip_max:
    addi $t3, $t3, 4
    addi $t5, $t5, 1
    slt  $at, $t5, $t4
    bne  $at, $zero, max_loop
    move $v0, $t7
    jr   $ra

# ---- find_min: returns smallest element in $v0 ----
find_min:
    li   $t3, 100
    lw   $t7, 0($t3)
    li   $t5, 0
min_loop:
    lw   $t8, 0($t3)
    slt  $at, $t7, $t8
    bne  $at, $zero, skip_min
    move $t7, $t8
skip_min:
    addi $t3, $t3, 4
    addi $t5, $t5, 1
    slt  $at, $t5, $t4
    bne  $at, $zero, min_loop
    move $v0, $t7
    jr   $ra

# ---- find_mean: returns sum / 10 in $v0 ----
find_mean:
    move $s7, $ra           # save return address (jal divide overwrites $ra)
    li   $t3, 100
    li   $t5, 0             # sum
    li   $t6, 0             # count
mean_loop:
    lw   $t7, 0($t3)
    add  $t5, $t5, $t7
    addi $t3, $t3, 4
    addi $t6, $t6, 1
    slt  $at, $t6, $t4
    bne  $at, $zero, mean_loop
    move $a0, $t5
    jal  divide
    move $ra, $s7           # restore return address
    jr   $ra

# ---- divide: $v0 = $a0 / 10 by repeated subtraction ----
divide:
    move $t8, $a0
    li   $t9, 10
    li   $v0, 0
div_loop:
    sub  $t8, $t8, $t9
    slt  $at, $t8, $zero
    bne  $at, $zero, div_end
    addi $v0, $v0, 1
    j    div_loop
div_end:
    jr   $ra
