; launch(const uint32_t *game): game = source, address, longs, address of .bss, longs of .bss, entry. Does not return.
; The loader runs at $1FF000, out of the way of every program, and leaves the machine as a cartridge's start code does.
	.text
	.globl	_launch
	.globl	launch
_launch:
launch:	move.l	4(sp),a2
	move	#$2700,sr
	movem.l	(a2),d2-d7
	lea	loader(pc),a0
	lea	$1FF000,a1
	move.w	#(loader_end-loader)/2,d0
.move:	move.w	(a0)+,(a1)+
	dbra	d0,.move
	jmp	$1FF000
	.even
loader:	lea	$200000,sp
	move.l	#200000,d0		; the GPU ends what it is doing by itself (stopped from here while running, a chip may stay stuck)
.idle:	move.l	$F02114,d1
	btst	#0,d1
	beq.s	.rest
	subq.l	#1,d0
	bne.s	.idle
.rest:	move.l	#0,$F02114
	move.l	#0,$F1A114
	move.w	#$1F00,$F000E0
	move.w	#0,$F000E2		; INT2: an interrupt that came just now is over; until this write the 68000 goes before the GPU, which
					; then waits for ever while a game asks in a loop whether it is done
	clr.l	$1FEFF0			; an object list with only a STOP: black, but the video signal goes on (without it a
	move.l	#4,$1FEFF4		; monitor behind a MiSTer may lose the sync)
	move.l	#$4F564452,$1FEFF8	; 'OVDR': tells the program that starts now to leave the video on
	move.l	#$3E00,$F02100		; the GPU sets the pointer in one piece (from the 68000 it is two writes, and the object
	lea	$F03000,a0		; processor follows a half written one into nowhere: 1 start in 8 hung):
	move.l	#$9800001F,(a0)+
	move.l	#$EFF09801,(a0)+
	move.l	#$002000F0,(a0)+
	move.l	#$BC209801,(a0)+
	move.l	#$211400F0,(a0)+
	move.l	#$8C00BC20,(a0)+
	move.l	#$E400E400,(a0)+
	move.l	#$E400E400,(a0)+
					; movei #$EFF0001F,r0  movei #$F00020,r1  store r0,(r1)  movei #$F02114,r1  moveq #0,r0  store r0,(r1)  nop
	move.l	#$F03000,$F02110
	move.l	#1,$F02114
.olp:	move.l	$F02114,d0
	btst	#0,d0
	bne.s	.olp
	movea.l	d2,a0
	movea.l	d3,a1
.copy:	move.l	(a0)+,(a1)+
	subq.l	#1,d4
	bne.s	.copy
	movea.l	d5,a1
	moveq	#0,d1
.clear:	move.l	d1,(a1)+
	subq.l	#1,d6
	bne.s	.clear
	movea.l	d7,a0
	jmp	(a0)
	.even
loader_end:
