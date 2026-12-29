	.text
	.globl	_sum_longs
	.globl	sum_longs
; uint32_t sum_longs(const void *from, uint32_t longs, uint32_t sum): sum = (sum rolled left by 1) + long
_sum_longs:
sum_longs:
	move.l	4(sp),a0
	move.l	8(sp),d1
	move.l	12(sp),d0
.next:	rol.l	#1,d0
	add.l	(a0)+,d0
	subq.l	#1,d1
	bne.s	.next
	rts
	.globl	_copy_longs
	.globl	copy_longs
; void copy_longs(void *to, const void *from, uint32_t longs)
_copy_longs:
copy_longs:
	move.l	4(sp),a1
	move.l	8(sp),a0
	move.l	12(sp),d1
.more:	move.l	(a0)+,(a1)+
	subq.l	#1,d1
	bne.s	.more
	rts
	.globl	_find_vector
	.globl	find_vector
; uint16_t *find_vector(uint16_t *from, uint32_t words): behind the next word $0100 (the end of move.l #x,$100), 0: none (words up to 65536)
_find_vector:
find_vector:
	move.l	4(sp),a0
	move.l	8(sp),d0
	subq.l	#1,d0
	bmi.s	.none
	move.w	#$100,d1
.look:	cmp.w	(a0)+,d1
	dbeq	d0,.look
	bne.s	.none
	move.l	a0,d0
	rts
.none:	moveq	#0,d0
	rts
	.globl	_hotkey_code
	.globl	hotkey_code
	.globl	_hotkey_end
	.globl	hotkey_end
	.even
_hotkey_code:
hotkey_code:
	.incbin	"build/hotkey.bin"
	.long
_hotkey_end:
hotkey_end:
	.globl	_hooks_code
	.globl	hooks_code
	.globl	_hooks_end
	.globl	hooks_end
_hooks_code:
hooks_code:
	.incbin	"build/hooks.bin"
	.long
_hooks_end:
hooks_end:
	.globl	_start_cart
	.globl	start_cart
; void start_cart(uint32_t entry): the banks 6 to 11 become the cartridge, its program starts as after the boot ROM. Does not return.
; A reset of the console brings back the banks 0 to 5. The GameDrive's code at $2000 has function 6: all windows at once, bank by nibble.
_start_cart:
start_cart:
	move.l	4(sp),d7
	move.l	8(sp),d6		; which bank in which window, 4 bits each
	move	#$2700,sr
	lea	.there(pc),a0
	lea	$1FF000,a1
	move.w	#(.end-.there)/2,d0
.move:	move.w	(a0)+,(a1)+
	dbra	d0,.move
	jmp	$1FF000
	.even
.there:	lea	$200000,sp
	move.l	#200000,d0		; the GPU ends what it is doing by itself (stopped from here while running, a chip may stay stuck)
.idle:	move.l	$F02114,d1
	btst	#0,d1
	beq.s	.rest
	subq.l	#1,d0
	bne.s	.idle
.rest:	move.l	#0,$F02114
					; The sound chip: its interrupts go off first, only then it stops. A stopped chip still notes an interrupt that comes
					; ("entry begun"; only a reset clears that), the next program then begins with a wrong jump to $F1B000 and with all
					; interrupts blocked: on the MiSTer most games had no sound (rtl/jaguar_common/interrupt.v: intsert, imask).
	moveq	#4-1,d2			; several times: the end of an interrupt routine writes the old flags back
.quiet:	move.l	$F1A100,d0
	andi.l	#$4000,d0		; the register bank stays while it runs
	ori.l	#$23E08,d0		; no interrupts, latches cleared; bit 3 as 1 changes nothing
	move.l	d0,$F1A100
	move.w	#400,d1			; more than one sample
.wait:	dbra	d1,.wait
	dbra	d2,.quiet
	move.l	#0,$F1A114
	move.l	#$23E00,$F1A100
	lea	.dsp(pc),a0		; a small program takes what may still be noted, clears the block and stops by itself
	lea	$F1B000,a1
	moveq	#44-1,d0
.dspc:	move.l	(a0)+,(a1)+
	dbra	d0,.dspc
	move.l	#$F1B000,$F1A110
	move.l	#1,$F1A114
	move.w	#20000,d1
.dspw:	move.l	$F1A114,d0
	btst	#0,d0
	dbeq	d1,.dspw
	move.l	#0,$F1A114
	move.l	#19,$F1A150		; SCLK and SMODE as after the boot ROM
	move.l	#$15,$F1A154
	move.w	#$1F00,$F000E0
	move.w	#0,$F000E2		; INT2: an interrupt that came just now is over; until this write the 68000 goes before the GPU, which
					; then waits for ever while a game asks in a loop whether it is done
	clr.l	$1FEFF0			; an object list with only a STOP: black, but the video signal goes on (without it a
	move.l	#4,$1FEFF4		; monitor behind a MiSTer may lose the sync)
	move.l	#$3E00,$F02100		; the GPU sets the pointer in one piece (from the 68000 it is two writes, and the object
	lea	$F03000,a0		; processor follows a half written one into nowhere: 1 start in 8 hung):
	lea	.gpu(pc),a1
	moveq	#46-1,d0
.gpuc:	move.l	(a1)+,(a0)+
	dbra	d0,.gpuc
	move.l	#$F03000,$F02110
	move.l	#1,$F02114
.olp:	move.l	$F02114,d0
	btst	#0,d0
	bne.s	.olp
	move.l	d6,d0
	lea	$2000,a6
	jsr	24(a6)
	move.w	#0,$F00028		; video off only now: a game may clear the list above before it has its own, and the object
					; processor would run in the empty one for ever and keep the 68000 from the memory
	moveq	#0,d1			; empty memory as after power-on: Alien vs Predator hangs in its first list otherwise
	lea	$400,a0
	move.l	#($1FEFF0-$400)/4,d0	; the list with the STOP stays
	bsr.w	.wipe
	lea	$F03000,a0
	move.l	#$1000/4,d0
	bsr.w	.wipe
	lea	$F1B000,a0
	move.l	#$2000/4,d0
	bsr.w	.wipe
	move.w	#$1F00,$F000E0		; once more: an interrupt noted while they are closed blocks all that follow until it is cleared (rtl/Tom/misc.v: lvint,
	move.w	#0,$F000E2		; without the core's own cure for it). VI stays valid: Raiden never sets it and waits for the interrupt
	move.w	#$3F00,$F10020		; JINTCTRL: Jerry's interrupts off, latches cleared
	move.l	#$23E00,$F1A100		; D_FLAGS and G_FLAGS: interrupts off, latches cleared, register bank 0. Our music stops in bank 1:
	move.l	#$3E00,$F02100		; Alien vs Predator's sound program would find its values there and write to address 0, into
					; its picture list. (Stopping a running chip from here leaves it stuck: no program of our own for this.)
	move.l	d7,a0
	suba.l	a6,a6
	cmp.l	#4,$DFF044		; the list in bank 11 (hotkey_ready() in import.h), when there is one: Cannon Fodder and Trevor McFur
	bne.s	.go			; write over the one in memory before they have their own. The video is off, so two writes do no harm
	tst.l	$DFF040
	bne.s	.go
	move.l	#$F04000DF,$F00020
	tst.l	$DFF048			; the interrupt routine of hooks.s, for the games that need it (hotkey_ready() in import.h)
	beq.s	.go
	move.l	$DFF048,$100.w
	move.l	#$DFD004,$F4.w
.go:	lea	.jump+2(pc),a0		; all registers 0 and the stack at $4000 as after the boot ROM: Flip Out! uses one it never set
	move.l	d7,(a0)
	movem.l	.zero(pc),d0-d7/a0-a6
	lea	$4000,sp
	move	#$2000,sr		; open to interrupts, as after the boot ROM: some games never do it themselves
.jump:	jmp	$802000.l
.zero:	dc.l	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
; Both programs: flags to 0 and the interrupt block away, all registers of both banks 0 (Zoop is silent with those of our music), stop. As words:
; nop nop  movei #flags,r1  movei #value,r0  store r0,(r1)  nops  moveq #0,r0  moveta r0,r0..r31  moveq #0,r1..r31  (GPU: movei #$EFF0001F,r0
; movei #$F00020,r1  store r0,(r1): the object list)  movei #control,r1  moveq #0,r0  store r0,(r1)  nops  jr to itself
.dsp:
	dc.l	$E400E400,$9801A100,$00F19800,$3E000002,$BC20E400,$E400E400,$8C009000,$90019002
	dc.l	$90039004,$90059006,$90079008,$9009900A,$900B900C,$900D900E,$900F9010,$90119012
	dc.l	$90139014,$90159016,$90179018,$9019901A,$901B901C,$901D901E,$901F8C01,$8C028C03
	dc.l	$8C048C05,$8C068C07,$8C088C09,$8C0A8C0B,$8C0C8C0D,$8C0E8C0F,$8C108C11,$8C128C13
	dc.l	$8C148C15,$8C168C17,$8C188C19,$8C1A8C1B,$8C1C8C1D,$8C1E8C1F,$9801A114,$00F18C00
	dc.l	$BC20E400,$E400E400,$D7E0E400,$E400E400
.gpu:
	dc.l	$E400E400,$98012100,$00F09800,$3E000000,$BC20E400,$E400E400,$8C009000,$90019002
	dc.l	$90039004,$90059006,$90079008,$9009900A,$900B900C,$900D900E,$900F9010,$90119012
	dc.l	$90139014,$90159016,$90179018,$9019901A,$901B901C,$901D901E,$901F8C01,$8C028C03
	dc.l	$8C048C05,$8C068C07,$8C088C09,$8C0A8C0B,$8C0C8C0D,$8C0E8C0F,$8C108C11,$8C128C13
	dc.l	$8C148C15,$8C168C17,$8C188C19,$8C1A8C1B,$8C1C8C1D,$8C1E8C1F,$9800001F,$EFF09801
	dc.l	$002000F0,$BC209801,$211400F0,$8C00BC20,$E400E400,$D7E0E400
.wipe:	move.l	d1,(a0)+
	subq.l	#1,d0
	bne.s	.wipe
	rts
.end:	nop
