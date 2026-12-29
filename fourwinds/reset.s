; int mark_place(void): keeps the stack and the registers, returns 0.  void go_back(void): returns there once more, with 1
	.text
	.globl _mark_place
	.globl mark_place
	.globl _go_back
	.globl go_back
_mark_place:
mark_place:
	move.l	(sp),place
	movem.l	d2-d7/a2-a7,place+4
	moveq	#0,d0
	rts
_go_back:
go_back:
	movem.l	place+4,d2-d7/a2-a7
	move.l	place,(sp)
	moveq	#1,d0
	rts
	.bss
	.long
place:	.ds.l	13
