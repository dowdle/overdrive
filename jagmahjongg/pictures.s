; pictures linked with the 68000 program (gfx.jc has no room for them)
	.data
	.phrase
	.globl _lens_pix
	.globl lens_pix
_lens_pix:
lens_pix:
	.incbin "build/lens.bin"
	.phrase
	.globl _tiles_pix
	.globl tiles_pix
_tiles_pix:
tiles_pix:
	.incbin "build/tiles.bin"
	.phrase
	.globl _banner_pix
	.globl banner_pix
_banner_pix:
banner_pix:
	.incbin "build/banner.bin"
	.phrase
	.globl _stars_pix
	.globl stars_pix
_stars_pix:
stars_pix:
	.incbin "build/stars.bin"
	.phrase
	.globl _t_head_pix
	.globl t_head_pix
_t_head_pix:
t_head_pix:
	.incbin "build/t_head.bin"
	.phrase
	.globl _t_head2_pix
	.globl t_head2_pix
_t_head2_pix:
t_head2_pix:
	.incbin "build/t_head2.bin"
	.phrase
	.globl _t_front_pix
	.globl t_front_pix
_t_front_pix:
t_front_pix:
	.incbin "build/t_front.bin"
	.phrase
	.globl _t_front2_pix
	.globl t_front2_pix
_t_front2_pix:
t_front2_pix:
	.incbin "build/t_front2.bin"
	.phrase
	.globl _t_hind_pix
	.globl t_hind_pix
_t_hind_pix:
t_hind_pix:
	.incbin "build/t_hind.bin"
	.phrase
	.globl _t_hind2_pix
	.globl t_hind2_pix
_t_hind2_pix:
t_hind2_pix:
	.incbin "build/t_hind2.bin"
	.phrase
	.globl _t_tail_pix
	.globl t_tail_pix
_t_tail_pix:
t_tail_pix:
	.incbin "build/t_tail.bin"
	.phrase
	.globl _claude_pix
	.globl claude_pix
_claude_pix:
claude_pix:
	.incbin "build/claude.bin"
	.phrase
	.globl _dowdle_pix
	.globl dowdle_pix
_dowdle_pix:
dowdle_pix:
	.incbin "build/dowdle.bin"
	.globl _cart_pix
	.globl cart_pix
_cart_pix:
cart_pix:
	.incbin "build/cart.bin"
	.phrase
