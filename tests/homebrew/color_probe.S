/* SPDX-License-Identifier: GPL-2.0-or-later
 * Original GBA homebrew test; no commercial ROM, BIOS or Nintendo logo.
 * Mode 3 BG2: green when released, red when A is held. */
.syntax unified
.cpu arm7tdmi
.arm
.section .text,"ax",%progbits
.global _start
_start:
    b entry
    .space 0x9c, 0
    .ascii "RG COLORTEST"  /* 12 bytes, 0xa0 */
    .ascii "RGT0"          /* game code */
    .ascii "00"            /* maker code */
    .byte 0x96, 0, 0
    .space 7, 0
    .byte 0, 0, 0, 0       /* version, checksum (patched), reserved */
    .org 0xc0
entry:
    ldr r0, =0x04000000
    ldr r1, =0x0403        /* mode 3 + BG2 */
    strh r1, [r0]
    ldr r4, =0x04000130    /* KEYINPUT, active low */
    ldr r5, =0x06000000
    ldr r6, =38400
    mov r7, #0xffffffff
loop:
    ldrh r1, [r4]
    tst r1, #1
    moveq r2, #31         /* BGR555 red */
    movne r2, #0x3e0      /* green */
    cmp r2, r7
    beq loop
    mov r7, r2
    mov r0, r5
    mov r3, r6
fill:
    strh r2, [r0], #2
    subs r3, r3, #1
    bne fill
    b loop
    .ltorg
