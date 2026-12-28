/* op-1 tape: the places that need the registers by hand. No instruction of the firmware is in this file. */
.text
.align 2
.macro GO name, high, low
.global \name
.type \name, STT_FUNC
\name:
    P1.H = \high;
    P1.L = \low;
    JUMP (P1);
.size \name, .-\name
.endm

/* The tables by tape type, at the entry behind the fourth type: each goes on where another type's entry does. */
GO op1_tape_screen,  0x8fc8, 0x4470             /* the tape screen: the 4-track one, with our picture */
GO op1_tape_device,  0x8fc8, 0x7004             /* the list: "reel" */
GO op1_tape_inches,  0x8fc3, 0x7ea4             /* the tempo screen: the 4-track's speed */

.global op1_tape_title                          /* the list: the type's name, R6 its text */
.type op1_tape_title, STT_FUNC
op1_tape_title:
    R6.H = op1_tape_name;
    R6.L = op1_tape_name;
    P1.H = 0x8fc8;
    P1.L = 0x6958;
    JUMP (P1);
.size op1_tape_title, .-op1_tape_title

.global op1_tape_quality                        /* the list: the type's quality, R0 its text; the function has a frame */
.type op1_tape_quality, STT_FUNC
op1_tape_quality:
    R0.H = op1_tape_original;
    R0.L = op1_tape_original;
    UNLINK;
    RTS;
.size op1_tape_quality, .-op1_tape_quality

.global op1_tape_knob                           /* the list's second knob: its end, 4.5 for five types */
.type op1_tape_knob, STT_FUNC
op1_tape_knob:
    R6.H = 0x4090;
    R6.L = 0;
    P0.H = 0x8c0d;                              /* P1 is live here; P0 is loaded anew right behind */
    P0.L = 0x7730;
    JUMP (P0);
.size op1_tape_knob, .-op1_tape_knob

.global op1_tape_bar                            /* the list's bar: its step three quarters, for five types */
.type op1_tape_bar, STT_FUNC
op1_tape_bar:
    R6 = R2 << 8;                               /* R6 and P4 are set anew right behind */
    R2 = R2 << 9;
    R2 = R2 + R6;
    [FP + 8] = R3;
    R7 = [P3 + 4];
    P4.H = 0x8fc8;
    P4.L = 0x6b96;
    JUMP (P4);
.size op1_tape_bar, .-op1_tape_bar

.global op1_tape_marks_here                     /* the tape screen's draw: its screen in R7, the time in R6 */
.type op1_tape_marks_here, STT_FUNC
op1_tape_marks_here:
    R0 = R7;
    R1 = R6;
    P1.H = op1_tape_marks;
    P1.L = op1_tape_marks;
    JUMP (P1);
.size op1_tape_marks_here, .-op1_tape_marks_here

.global op1_tape_name_here                       /* the maker of a tape's folder: the name's room in R0, the folder at FP + 8 */
.type op1_tape_name_here, STT_FUNC
op1_tape_name_here:
    R1 = [FP + 8];
    P1.H = op1_tape_name_of;
    P1.L = op1_tape_name_of;
    JUMP (P1);
.size op1_tape_name_here, .-op1_tape_name_here

.section .rodata
.balign 4
op1_tape_name:
    .asciz "op-1"
op1_tape_original:
    .asciz "original"

/* The firmware's own first instructions of the three functions we stand in front of, put here by the loader. */
.section .bss
.balign 4
.global op1_tape_format_room
op1_tape_format_room: .space 16
.global op1_tape_media_room
op1_tape_media_room: .space 16
.global op1_tape_stage_room
op1_tape_stage_room: .space 16
