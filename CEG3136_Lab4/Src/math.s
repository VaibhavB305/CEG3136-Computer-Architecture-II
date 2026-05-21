.syntax unified
.cpu cortex-m4
.thumb
.text

// -----------------------------------------------------------------------------
// 1. CalcBasic — 4-Function Arithmetic
// uint32_t CalcBasic(uint32_t op, uint32_t a, uint32_t b)
// op = 1:add, 2:sub, 3:mul, 4:div
// -----------------------------------------------------------------------------
.global CalcBasic
.type CalcBasic, %function
CalcBasic:
    cmp     r0, #1
    beq     doAdd
    cmp     r0, #2
    beq     doSub
    cmp     r0, #3
    beq     doMul
    cmp     r0, #4
    beq     doDiv
    movs    r0, #0              @ invalid selector
    bx      lr

doAdd:  add     r0, r1, r2; bx lr
doSub:  sub     r0, r1, r2; bx lr
doMul:  mul     r0, r1, r2; bx lr
doDiv:
    cmp     r2, #0
    beq     divZero
    udiv    r0, r1, r2
    bx      lr
divZero:
    movs    r0, #0
    bx      lr


// -----------------------------------------------------------------------------
// 2. CalcFactorial — Recursive Factorial
// uint32_t CalcFactorial(uint32_t n)
// -----------------------------------------------------------------------------
.global CalcFactorial
.type CalcFactorial, %function
CalcFactorial:
    push {r4, lr}
    cmp  r0, #1
    bls  fact_done              @ if n <= 1
    mov  r4, r0
    subs r0, r0, #1
    bl   CalcFactorial
    mul  r0, r0, r4
    pop  {r4, lr}
    bx   lr
fact_done:
    movs r0, #1
    pop  {r4, lr}
    bx   lr


// -----------------------------------------------------------------------------
// 3. CalcFibonacci — Recursive Fibonacci
// uint32_t CalcFibonacci(uint32_t n)
// -----------------------------------------------------------------------------
.global CalcFibonacci
.type CalcFibonacci, %function


CalcFibonacci:

    CMP     R0, #0
    BEQ     fib_zero
    CMP     R0, #1
    BEQ     fib_one

    MOV     R1, #0
    MOV     R2, #1
    MOV     R3, #2

fib_loop:
    CMP     R3, R0
    BGT     fib_done

    ADD     R4, R1, R2
    MOV     R1, R2
    MOV     R2, R4
    ADD     R3, R3, #1
    B       fib_loop

fib_done:
    MOV     R0, R2
    BX      LR

fib_zero:
    MOV     R0, #0
    BX      LR

fib_one:
    MOV     R0, #1
    BX      LR



// -----------------------------------------------------------------------------
// 4. CalcGCD — Subtraction-based GCD
// uint32_t CalcGCD(uint32_t a, uint32_t b)
// -----------------------------------------------------------------------------
.global CalcGCD
.type CalcGCD, %function
CalcGCD:
    push {lr}

gcd_loop:
    cmp  r0, r1
    beq  gcd_done
    bhi  greater         @ if a > b
    subs r1, r1, r0      @ b = b - a
    b    gcd_loop
greater:
    subs r0, r0, r1      @ a = a - b
    b    gcd_loop
gcd_done:
    movs r0, r1
    pop  {lr}
    bx   lr


// -----------------------------------------------------------------------------
// 5. CalcAverage — Mean of array (integer + one decimal place)
// uint32_t CalcAverage(uint32_t *arr, uint32_t len)
// returns value *10 (so 123 means 12.3)
// -----------------------------------------------------------------------------

.global CalcAverage
.type CalcAverage, %function
CalcAverage:
    push {r4, r5, lr}
    mov  r2, r0       @ array pointer
    mov  r3, r1       @ length copy
    movs r0, #0       @ sum = 0

avg_loop:
    cmp  r1, #0
    beq  avg_done
    ldr  r4, [r2]
    adds r0, r0, r4
    adds r2, r2, #4
    subs r1, r1, #1
    b    avg_loop

avg_done:
    movs r12, #10     @ <-- USE R12, NOT R5
    mul r0, r0, r12
    udiv r0, r0, r3

    pop  {r4, r5, lr}
    bx   lr


// -----------------------------------------------------------------------------
// 6. CalcSort — Bubble Sort (ascending order)
// void CalcSort(uint32_t *arr, uint32_t len)
// -----------------------------------------------------------------------------
.global CalcSort
.type CalcSort, %function
CalcSort:
    push    {r4-r8, lr}
    mov     r4, r0              @ base pointer
    mov     r5, r1              @ len
    subs    r5, r5, #1          @ len-1 passes

outer_loop:
    cmp     r5, #0
    beq     sort_done
    movs    r6, #0              @ i = 0

inner_loop:
    cmp     r6, r5
    bge     next_pass
    add     r3, r4, r6, lsl #2  @ address of arr[i]
    ldr     r7, [r3]            @ arr[i]
    ldr     r8, [r3, #4]        @ arr[i+1]
    cmp     r7, r8
    bls     no_swap
    str     r8, [r3]
    str     r7, [r3, #4]
no_swap:
    adds    r6, r6, #1
    b       inner_loop

next_pass:
    subs    r5, r5, #1
    b       outer_loop

sort_done:
    pop     {r4-r8, lr}
    bx      lr
