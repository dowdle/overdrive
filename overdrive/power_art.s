; made by tools/mkpower.py
	.data
	.phrase
	.globl _pw_cube
	.globl pw_cube
_pw_cube:
pw_cube:
	.incbin "build/pw_cube.bin"
	.phrase
	.globl _pw_let
	.globl pw_let
_pw_let:
pw_let:
	.incbin "build/pw_let.bin"
	.phrase
	.globl _pw_word
	.globl pw_word
_pw_word:
pw_word:
	.incbin "build/pw_word.bin"
