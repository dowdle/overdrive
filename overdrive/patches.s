; the patch files that are inside OverDrive (patch.h)
	.data
	.phrase
	.globl	_patch_easy
	.globl	patch_easy
_patch_easy:
patch_easy:
	.incbin	"patches/avp-easy-1.0.ips"
	.globl	_patch_easy_end
	.globl	patch_easy_end
_patch_easy_end:
patch_easy_end:
	.even
