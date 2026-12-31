; Starts the game from Disk BASIC, and stands in for MSX-DOS while it runs.
;
; AUTOEXEC.BAS loads LETRASOL.BIN at 8800h and jumps to it. Three parts, put
; together by tools/pack_msx1.py:
;
;   8800h  this loader, up to KERNEL_AT
;   8980h  the kernel below, which goes to KERNEL
;   8B00h  the game, built by MSXgl as an MSX-DOS program, which goes to 0100h
;
; The game wants RAM from 0000h up. The BIOS and the disk's ROM want their own
; places back when they work, so the kernel stays above C000h and switches.
; It answers what MSXgl's dos.c calls: 0005h, 001Ch and the interrupt at 0038h.

	.module	loader

KERNEL    = 0xD800	; also in msx1/src/places.h
IMAGE     = 0x8800
KERNEL_AT = 0x8980
GAME_AT   = 0x8B00
KERNEL_SIZE = GAME_AT - KERNEL_AT

CHPUT     = 0x00A2
REGION    = 0x002B	; bit 7: 50 Hz
SLOTS     = 0xA8	; port: the slot of each 16 KB, 2 bits for each
SUBSLOTS  = 0xFFFF	; the same inside the slot at C000h, read upside down
RAMAD0    = 0xF341	; where the RAM for 0000h is. The disk's ROM found it
RAMAD1    = 0xF342
DISKVE    = 0xF323	; points to a pointer to what answers the disk errors
DISK      = 0xF37D	; the functions of the disk's ROM
EXPTBL    = 0xFCC1	; bit 7: this slot has slots inside

PRINT     = 0x09	; functions
OPEN      = 0x0F	; these five take an FCB
CLOSE     = 0x10
CREATE    = 0x16
WRITE     = 0x26
READ      = 0x27
FCB_SIZE  = 37
FAILED    = 0xFE	; what a function returns after a disk error

;------------------------------------------------------------------------------
	.area	_LOADER (ABS)
	.org	IMAGE

	jr	start
game_size:
	.dw	0		; written by tools/pack_msx1.py
start:
	di
	ld	a, (REGION)
	ld	(region), a
	ld	hl, #KERNEL_AT
	ld	de, #KERNEL
	ld	bc, #KERNEL_SIZE
	ldir

	; The slots as BASIC has them, and as the game wants them.
	in	a, (SLOTS)
	ld	(basic_slots), a
	and	#0xF0
	ld	b, a
	ld	a, (RAMAD0)
	and	#3
	or	b
	ld	b, a
	ld	a, (RAMAD1)
	and	#3
	add	a, a
	add	a, a
	or	b
	ld	(game_slots), a

	; The slots inside the one at C000h, if it has any.
	rlca
	rlca
	and	#3
	ld	c, a		; that slot
	ld	b, #0
	ld	hl, #EXPTBL
	add	hl, bc
	ld	a, (hl)
	and	#0x80
	ld	(has_subslots), a
	jr	z, switch
	ld	a, (SUBSLOTS)
	cpl
	ld	(basic_subslots), a
	ld	b, a
	ld	a, (RAMAD0)
	ld	de, #0xFC00	; keep all but bits 0 and 1; shift by 0
	call	inside
	ld	a, (RAMAD1)
	ld	de, #0xF302	; keep all but bits 2 and 3; shift by 2
	call	inside
	ld	a, b
	ld	(game_subslots), a

switch:
	call	to_game
	; Is there RAM in both places? They are the same RAM on no machine.
	ld	hl, #0x0000
	call	test
	ld	hl, #0x4000
	call	z, test
	jr	nz, no_ram

	ld	a, (region)	; the game wants to know 50 Hz from 60 Hz
	ld	(REGION), a
	ld	hl, #vectors
next_vector:
	ld	e, (hl)		; low byte of the address. The high one is 0
	inc	hl
	ld	d, #0
	ld	a, #0xC3	; JP
	ld	(de), a
	inc	de
	ldi
	ldi
	ld	a, (hl)
	inc	a
	jr	nz, next_vector

	ld	hl, #GAME_AT
	ld	de, #0x0100
	ld	bc, (game_size)
	ldir
	ld	hl, #error_pointer
	ld	(DISKVE), hl
	ld	sp, #KERNEL
	ei
	jp	0x0100

; Puts the slot inside A, for the bits that D does not keep, into B. Only if
; A is in the slot at C000h, which is C.
inside:
	bit	7, a
	ret	z
	ld	l, a
	and	#3
	cp	c
	ret	nz
	ld	a, l
	rrca
	rrca
	and	#3
	bit	1, e
	jr	z, merge
	add	a, a
	add	a, a
merge:
	ld	l, a
	ld	a, b
	and	d
	or	l
	ld	b, a
	ret

; Z if there is RAM at HL.
test:
	ld	a, (hl)
	cpl
	ld	(hl), a
	cp	(hl)
	ret	nz
	cpl
	ld	(hl), a
	cp	(hl)
	ret

region:
	.db	0

no_ram:
	call	to_basic
	ei
	ld	hl, #no_ram_text
print_text:
	ld	a, (hl)
	or	a
	ret	z		; to BASIC
	call	CHPUT
	inc	hl
	jr	print_text
no_ram_text:
	.ascii	"LETRASOL needs 64 KB of RAM."
	.db	13, 10, 0

vectors:
	.db	0x00
	.dw	restart
	.db	0x05
	.dw	functions
	.db	0x1C
	.dw	call_bios
	.db	0x38
	.dw	interrupt
	.db	0xFF

;------------------------------------------------------------------------------
	.area	_KERNEL (ABS)
	.org	KERNEL

; A function of the disk's ROM: C its number, DE and HL what it takes. The
; memory it reads or writes must be above 8000h, except for the FCB and for
; the text of PRINT. The answers are in A and HL. After a disk error, A is
; FAILED and HL is 0.
functions:
	ld	a, c
	or	a
	jr	z, restart
	cp	#PRINT
	jr	z, print
	ld	(caller), sp
	cp	#OPEN
	jr	z, with_fcb
	cp	#CLOSE
	jr	z, with_fcb
	cp	#CREATE
	jr	z, with_fcb
	cp	#WRITE
	jr	z, with_fcb
	cp	#READ
	jr	z, with_fcb
	di
	call	to_basic
	ei
	call	DISK
	di
	call	to_game
	ei
	ret

; The FCB of the game may be where the ROMs go, so the disk gets a copy.
with_fcb:
	push	de
	push	hl
	push	bc
	ex	de, hl
	ld	de, #fcb
	ld	bc, #FCB_SIZE
	ldir
	pop	bc
	pop	hl
	ld	de, #fcb
	di
	call	to_basic
	ei
	call	DISK
	di
	call	to_game
	pop	de
	push	hl
	ld	hl, #fcb
	ld	bc, #FCB_SIZE
	ldir
	pop	hl
	ei
	ret

; The disk's ROM jumps here when it cannot go on. What it was doing is
; forgotten: this returns to whoever called the function.
disk_error:
	di
	ld	sp, (caller)
	call	to_game
	ld	hl, #0
	ld	a, #FAILED
	ei
	ret
error_pointer:
	.dw	disk_error

print:
	ld	a, (de)
	cp	#'$'
	ret	z
	inc	de
	push	de
	ld	e, a
	ld	c, #2
	call	functions
	pop	de
	jr	print

; The computer starts again, and the game with it.
restart:
	di
	call	to_basic
	jp	0x0000

; A routine of the BIOS, at IX.
call_bios:
	di
	call	to_basic
	ei
	call	jump_ix
	di
	call	to_game
	ei
	ret
jump_ix:
	jp	(ix)

interrupt:
	call	to_basic
	call	0x0038		; it saves the registers, and turns interrupts on
	di
	call	to_game
	ei
	ret

; Only with the interrupts off. They change no register.
to_basic:
	push	af
	ld	a, (has_subslots)
	or	a
	jr	z, basic_slots_only
	ld	a, (basic_subslots)
	ld	(SUBSLOTS), a
basic_slots_only:
	ld	a, (basic_slots)
	out	(SLOTS), a
	pop	af
	ret

to_game:
	push	af
	ld	a, (has_subslots)
	or	a
	jr	z, game_slots_only
	ld	a, (game_subslots)
	ld	(SUBSLOTS), a
game_slots_only:
	ld	a, (game_slots)
	out	(SLOTS), a
	pop	af
	ret

basic_slots:	.db	0
basic_subslots:	.db	0
game_slots:	.db	0
game_subslots:	.db	0
has_subslots:	.db	0
caller:		.dw	0
fcb:		.ds	FCB_SIZE
