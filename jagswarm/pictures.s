; pictures, linked with the 68000 program
	.data
	.phrase
	.globl _bugs_sprites
	.globl bugs_sprites
_bugs_sprites:
bugs_sprites:
	.incbin "build/bugs_sprites.bin"
	.phrase
	.globl _bugs_beam
	.globl bugs_beam
_bugs_beam:
bugs_beam:
	.incbin "build/bugs_beam.bin"
	.phrase
	.globl _logo_pix
	.globl logo_pix
_logo_pix:
logo_pix:
	.incbin "build/logo.bin"
	.phrase
	.globl _bugs_big
	.globl bugs_big
_bugs_big:
bugs_big:
	.incbin "build/bugs_big.bin"
	.phrase
	.globl _bugs_boss
	.globl bugs_boss
_bugs_boss:
bugs_boss:
	.incbin "build/bugs_boss.bin"
