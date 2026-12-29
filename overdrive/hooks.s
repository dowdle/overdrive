; hooks.s - the hotkey for games that set their interrupt routine in a way hook_chunk() of import.h cannot change. It lies at $DFD000, behind hotkey.s.
; Such a game writes the address of its routine to $F4 instead of $100 (only the address in its instructions is changed), and $100 stays on "every" below
; for good: whatever way it takes to set its routine, and however often. tools/mkhooks.py has the places in the files. The entries are 4 bytes each.
	.68000
	.org	$DFD000
HOTKEY	equ	$DFC100			; hotkey.s; +2: the same without the look at the interrupt
	bra.w	every			; 0
	bra.w	nothing			; 1  what $F4 is at the start
	bra.w	penguins		; 2
	bra.w	bubsy			; 3
	bra.w	fever			; 4
	bra.w	iwar			; 5
	bra.w	missile			; 6
	bra.w	theme			; 7
	bra.w	zool			; 8
	bra.w	zoop			; 9
	bra.w	burnout			; 10
	bra.w	karts			; 11
	bra.w	dino			; 12
	bra.w	late			; 13
	bra.w	raiden			; 14
	bra.w	hyper			; 15
every:	move.l	$F4.w,-(sp)
	jmp	HOTKEY
nothing: rte
; For Dino Dudes: first its routine, then the hotkey. It writes the picture list's address at once, and a moment later the object processor
; starts and follows a half written one into nowhere
late:	pea	.after(pc)		; the rte of the routine comes back to .after
	move.w	#$2700,-(sp)
	move.l	$F4.w,-(sp)
	rts
.after:	jsr	HOTKEY+2
	rte
; Packed games: their last jump into the unpacked program comes here. What it replaced is done first, then the program in memory is changed.
penguins: jsr	$802022
	bsr.w	change
	dc.l	$299CE,0
	jmp	$4000.w
bubsy:	bsr.w	change
	dc.l	$41BA,$42EA,$4E64,$26288,0
	move.w	d0,sr
	jmp	$4000.w
dino:	bsr.w	change
	dc.l	$4034,$4224,$7096,0
	move.l	#$DFD034,$100.w
	move.w	d0,sr
	jmp	$4000.w
fever:	lea	$9AC988,a4
	bsr.w	change
	dc.l	$4354,0
	jmp	$4000.w
iwar:	bsr.w	change
	dc.l	$A8D8,$A9AA,$AB0A,0
	move.w	d0,sr
	jmp	$7000.w
missile: move.l	$F02114,d0
	and.l	#1,d0
	bne.s	missile
	bsr.w	change
	dc.l	$99E2,0
	jmp	$6000.w
raiden:	st	$2C6(a4)		; after its title
	bsr.w	change
	dc.l	$1A36C,$22D98,0
	jmp	$3000.w
theme:	addq.w	#8,sp
	bsr.w	change
	dc.l	$4D66,0
	jmp	$4000.w
zool:	lea	$3A300,a0
	bsr.w	change
	dc.l	$49D2A,$4A310,0
	jmp	(a0)
zoop:	moveq	#-1,d0
.wait:	dbra	d0,.wait
	bsr.w	change
	dc.l	$40C6,0
	jmp	$4000.w
burnout: bsr.w	search			; a new part of the game was unpacked to $8000
	jmp	$8000
; Atari Karts has no interrupts of the 68000, Tom reads the pad: the 68000 waits here nearly all the time for a word of his in (a0). While it waits, the hotkey
; is looked at once in every field: when the line counter begins again
karts:	moveq	#0,d1
.wait:	tst.l	(a0)
	bne.s	.come
	move.w	$F00006,d0
	andi.w	#$7FF,d0
	cmp.w	d1,d0
	bcc.s	.same
	jsr	HOTKEY+2
.same:	move.w	d0,d1
	bra.s	.wait
.come:	moveq	#9,d0
	jmp	$804294
; Hyper Force has unpacked all its programs, each has its own two places
hyper:	bsr.w	change
	dc.l	$84A72,$84AAA,$E2BB2,$E2BEA,$F25F2,$F262A,$1C6D32,$1C6D6A,0
	lea	$80228A,a0
	jmp	$8021F6
; The places in the program in memory that have the $100 of an instruction follow the call: they become $F4. $100 itself is set
change:	move.l	a6,-(sp)
	move.l	4(sp),a6		; the list
	movem.l	d0/a0,-(sp)
	bsr.s	vector
.next:	move.l	(a6)+,d0
	beq.s	.done
	move.l	d0,a0
	cmpi.w	#$100,(a0)
	bne.s	.next
	move.w	#$F4,(a0)
	bra.s	.next
.done:	movem.l	(sp)+,d0/a0
	move.l	a6,4(sp)
	move.l	(sp)+,a6
	rts
vector:	move.l	d0,-(sp)
	move	sr,-(sp)
	ori	#$700,sr
	move.l	$100.w,d0
	cmpi.l	#$DFD000,d0
	beq.s	.set
	move.l	d0,$F4.w		; the start of the game had its own
	move.l	#$DFD000,$100.w
.set:	move	(sp)+,sr
	move.l	(sp)+,d0
	rts
; The same for a program that is another one each time: all instructions that move something to $100 or from there
search:	movem.l	d0-d2/a0-a1,-(sp)
	bsr.s	vector
	lea	$8000,a0
	lea	$B800,a1
	move.w	#$100,d2
.next:	cmpa.l	a1,a0
	bcc.s	.done
	move.w	(a0)+,d0
	move.w	d0,d1
	andi.w	#$FD00,d1
	cmpi.w	#$2100,d1		; $21.. or $23..
	bne.s	.next
	cmpi.w	#$21FC,d0		; move.l #x,$100.w
	beq.s	.third
	cmpi.w	#$23FC,d0		; move.l #x,$100.l
	beq.s	.fourth
	cmpi.w	#$21F8,d0		; move.l $100.w,x.w   move.l x.w,$100.w
	beq.s	.both
	cmpi.w	#$21DF,d0		; move.l (sp)+,$100.w
	beq.s	.first
	move.w	d0,d1
	andi.w	#$FFF0,d1
	cmpi.w	#$21C0,d1		; move.l d0,$100.w ...
	bne.s	.next
.first:	cmp.w	(a0),d2
	bne.s	.next
	move.w	#$F4,(a0)
	bra.s	.next
.both:	cmp.w	(a0),d2
	bne.s	.second
	move.w	#$F4,(a0)
.second: cmp.w	2(a0),d2
	bne.s	.next
	move.w	#$F4,2(a0)
	bra.s	.next
.third:	cmp.w	4(a0),d2
	bne.s	.next
	tst.b	(a0)			; an address, not something else that looks so
	bne.s	.next
	move.w	#$F4,4(a0)
	bra.s	.next
.fourth: cmp.w	6(a0),d2
	bne.s	.next
	tst.w	4(a0)
	bne.s	.next
	move.w	#$F4,6(a0)
	bra.s	.next
.done:	movem.l	(sp)+,d0-d2/a0-a1
	rts
