; made by tools/mkart.py
	.data
	.phrase
	.globl _back_pix
	.globl back_pix
_back_pix:
back_pix:
	.incbin "build/back.bin"
	.phrase
	.globl _cards_pix
	.globl cards_pix
_cards_pix:
cards_pix:
	.incbin "build/cards.bin"
	.phrase
	.globl _light_pix
	.globl light_pix
_light_pix:
light_pix:
	.incbin "build/light.bin"
	.phrase
	.globl _pointer_pix
	.globl pointer_pix
_pointer_pix:
pointer_pix:
	.incbin "build/pointer.bin"
