; hotkey.s - Pause and Option held for 2 seconds in a game from the card: back to OverDrive. This code lies in the last bank of the cartridge window, behind the game
; (import.h writes it there, with the table below). A game sets its interrupt routine with move.l #routine,$100; import.h puts the address of a table entry there.
;   $DFC000 table, 8 entries: move.l #routine,-(sp)  jmp hotkey      $DFE000 the GameDrive's code from $2000     $DFF000 its notes from $3FE0   $DFF020 where to go
; The only memory used is the unused vector $F8 (a count and its inverse: if a game uses it itself, there is just no hotkey).
	.68000
	.org	$DFC100
	bra.s	hotkey
	movem.l	d0-d1,-(sp)		; $DFC102: from hooks.s, without an interrupt
	bra.s	look
hotkey:	movem.l	d0-d1,-(sp)
	move.w	$F000E0,d0
	btst	#0,d0			; only the interrupt of the picture counts, 60 a second
	beq.s	hk_out
look:	move.w	$F8.w,d1		; bits 0 to 2: fields, the others: how often both were held
	move.w	$FA.w,d0
	not.w	d0
	cmp.w	d0,d1
	beq.s	hk_good
	moveq	#0,d1
hk_good:	addq.w	#1,d1
	move.w	d1,d0
	andi.w	#7,d0
	bne.s	hk_store			; the pad only at every 8th
	subq.w	#8,d1			; (the carry out of the fields)
	move.w	#$81FE,$F14000		; row with Pause (bit 0)
	nop
	nop
	move.w	$F14002,d0
	btst	#0,d0
	bne.s	hk_not
	move.w	#$81F7,$F14000		; row with Option (bit 1)
	nop
	nop
	move.w	$F14002,d0
	btst	#1,d0
	bne.s	hk_not
	addq.w	#8,d1
	cmpi.w	#15*8,d1
	bcc.s	leave
	bra.s	hk_store
hk_not:	lsr.w	#1,d1			; a short dropout does not start it all over
	andi.w	#$FFF8,d1
hk_store:	move.w	d1,$F8.w
	not.w	d1
	move.w	d1,$FA.w
hk_out:	movem.l	(sp)+,d0-d1
	rts				; to the game's own routine
leave:	move	#$2700,sr
	lea	$1FEFF0,sp
	clr.l	$F8.w
	move.w	#0,$F00028		; video off for a moment: the game's list goes away
	move.w	#$1F00,$F000E0
	move.w	#0,$F000E2
	move.w	#$3F00,$F10020
	move.l	#0,$F02114		; whatever the chips are doing
	move.l	#0,$F1A114
	move.l	#$3E00,$F02100
	move.l	#$23E00,$F1A100
	move.l	#200000,d0
.blit:	move.l	$F02238,d1		; the blitter ends its work
	btst	#0,d1
	bne.s	.idle
	subq.l	#1,d0
	bne.s	.blit
.idle:	lea	$DFE000,a0
	lea	$2000,a1
	move.w	#$1000/4-1,d0
.code:	move.l	(a0)+,(a1)+
	dbra	d0,.code
	lea	$DFF000,a0
	lea	$3FE0,a1
	moveq	#8-1,d0
.note:	move.l	(a0)+,(a1)+
	dbra	d0,.note
	move.l	$DFF020,a5
	lea	.there(pc),a0
	lea	$1FF000,a1
	moveq	#(.end-.there)/2,d0
.move:	move.w	(a0)+,(a1)+
	dbra	d0,.move
	jmp	$1FF000
	.even
.there:	lea	$200000,sp
	move.l	#$543210,d0		; the banks of the collection
	lea	$2000,a6
	movem.l	a5,-(sp)
	jsr	24(a6)
	movem.l	(sp)+,a5
	jmp	(a5)
.end:	nop
