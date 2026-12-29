; start.s - $802000 of the collection: loads the menu (also when a game jumps here), as cartstub.s of jaguar-tools does.
; build.py gives the numbers and puts the mark that the games look for at $8023F0.
	.68000
	.org	$802000
	move	#$2700,sr
	lea	$200000,sp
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
	clr.l	$1FEFF0			; black, but the video signal goes on, as in launch.s
	move.l	#4,$1FEFF4
	move.l	#$4F564452,$1FEFF8	; 'OVDR': tells the program that starts now to leave the video on
	move.l	#$3E00,$F02100		; the GPU sets the pointer in one piece (from the 68000 it is two writes, and the object
	lea	$F03000,a0		; processor follows a half written one into nowhere: 1 start in 8 hung):
	moveq	#16-1,d0		; 32 nops first: a game's GPU program was stopped anywhere, a value it was loading may still arrive in a
.nops:	move.l	#$E400E400,(a0)+	; register, here in r0 after the movei: list address 0 (Ruiner Pinball)
	dbra	d0,.nops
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
	move.l	#$23E00,$F1A100		; the DSP too: register bank 0 (a game from the card may have ended anywhere)
	move.l	#$70007,$F0210C		; byte order of both chips as after the boot ROM
	move.l	#$70007,$F1A10C
	move.w	#$6C7,$F00028		; the video signal on: hotkey.s has just switched it off
	movea.l	#IMGSRC,a0
	movea.l	#RUNADDR,a1
	move.l	#IMGLONGS,d0
.copy:	move.l	(a0)+,(a1)+
	subq.l	#1,d0
	bne.s	.copy
	movea.l	#BSSADDR,a1
	move.l	#BSSLONGS,d0
	moveq	#0,d1
.clear:	move.l	d1,(a1)+
	subq.l	#1,d0
	bne.s	.clear
	jmp	ENTRY
