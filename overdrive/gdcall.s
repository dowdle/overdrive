; int gd_call(int function, const void *a0, uint32_t d0, uint32_t d1): one call of the GameDrive's code at GD_ROOM.
; Its table: version, highest function (words), then a jump of 4 bytes for each function from 1. The answer is a signed word.
	.text
	.globl	_gd_call
	.globl	gd_call
_gd_call:
gd_call:
	movem.l	d2-d7/a2-a6,-(sp)
	lea	$2000,a6
	move.l	48(sp),d2
	cmp.w	2(a6),d2
	bhi.s	.none
	lsl.w	#2,d2
	move.l	52(sp),a0
	move.l	56(sp),d0
	move.l	60(sp),d1
	jsr	0(a6,d2.w)
	bra.s	.done
.none:	moveq	#-1,d0
.done:	ext.l	d0
	movem.l	(sp)+,d2-d7/a2-a6
	rts
