; made by tools/mkart.py
	.data
	.phrase
	.globl _tiles_pix
	.globl tiles_pix
_tiles_pix:
tiles_pix:
	.incbin "build/tiles.bin"
	.phrase
	.globl _lens_pix
	.globl lens_pix
_lens_pix:
lens_pix:
	.incbin "build/lens.bin"
	.phrase
	.globl _small_pix
	.globl small_pix
_small_pix:
small_pix:
	.incbin "build/small.bin"
	.phrase
	.globl _logo_pix
	.globl logo_pix
_logo_pix:
logo_pix:
	.incbin "build/logo.bin"
	.phrase
	.globl _winds_pix
	.globl winds_pix
_winds_pix:
winds_pix:
	.incbin "build/winds.bin"
	.phrase
	.globl _pointer_pix
	.globl pointer_pix
_pointer_pix:
pointer_pix:
	.incbin "build/pointer.bin"
	.phrase
	.globl _scene_pix
	.globl scene_pix
_scene_pix:
scene_pix:
	.incbin "build/scene.bin"
	.phrase
	.globl _hours_pix
	.globl hours_pix
_hours_pix:
hours_pix:
	.incbin "build/hours.bin"
