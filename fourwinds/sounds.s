; made by tools/mksnd.py
	.data
	.phrase
	.globl _snd_clack
	.globl snd_clack
_snd_clack:
snd_clack:
	.incbin "build/clack.snd"
	.phrase
	.globl _snd_pluck
	.globl snd_pluck
_snd_pluck:
snd_pluck:
	.incbin "build/pluck.snd"
	.phrase
	.globl _snd_rattle
	.globl snd_rattle
_snd_rattle:
snd_rattle:
	.incbin "build/rattle.snd"
	.phrase
	.globl _snd_tick
	.globl snd_tick
_snd_tick:
snd_tick:
	.incbin "build/tick.snd"
