.data
array: .word 1, 2, 3, 4, 5, 6, 7, 8, 9, 10

.text
main:
    la $t3, array       # load address of array into $t3
    li $t4, 10          # size of array
    li $t5, 0           # loop counter
    li $t6, 1           # start value for checking

store_loop:
    sw $t6, 0($t3)
    addi $t3, $t3, 4
    addi $t6, $t6, 1
    addi $t5, $t5, 1
    bne $t5, $t4, store_loop

    la $t3, array       # reload array address
    jal find_max
    move $t0, $v0       # store max in $t0

    jal find_min
    move $t1, $v0       # store min in $t1

    jal find_mean
    move $t2, $v0       # store mean in $t2

end_loop:
    j end_loop

# --------------------------------
find_max:
    la $t3, array
    lw $t7, 0($t3)
    li $t5, 1

max_loop:
    lw $t8, 0($t3)
    slt $at, $t8, $t7
    bne $at, $zero, skip_max
    move $t7, $t8
skip_max:
    addi $t3, $t3, 4
    addi $t5, $t5, 1
    slt $at, $t5, $t4
    bne $at, $zero, max_loop
    move $v0, $t7
    jr $ra

# --------------------------------
find_min:
    la $t3, array
    lw $t7, 0($t3)
    li $t5, 1

min_loop:
    lw $t8, 0($t3)
    slt $at, $t7, $t8
    bne $at, $zero, skip_min
    move $t7, $t8
skip_min:
    addi $t3, $t3, 4
    addi $t5, $t5, 1
    slt $at, $t5, $t4
    bne $at, $zero, min_loop
    move $v0, $t7
    jr $ra

# --------------------------------
find_mean:
    la $t3, array
    li $t5, 0        # sum
    li $t6, 0        # count

mean_loop:
    lw $t7, 0($t3)
    add $t5, $t5, $t7
    addi $t3, $t3, 4
    addi $t6, $t6, 1
    slt $at, $t6, $t4
    bne $at, $zero, mean_loop
    move $a0, $t5
    jal divide
    move $v0, $v0
    jr $ra

# --------------------------------
divide:
    move $t0, $a0
    li $t1, 10
    li $t2, 0

div_loop:
    sub $t0, $t0, $t1
    slt $at, $t0, $zero
    bne $at, $zero, div_end
    addi $t2, $t2, 1
    j div_loop

div_end:
    move $v0, $t2
    jr $ra
