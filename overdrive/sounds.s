; made by tools/mksnd.py
	.data
	.phrase
	.globl _snd_chime
	.globl snd_chime
_snd_chime:
snd_chime:
	.incbin "build/chime.snd"
	.phrase
	.globl _snd_pluck
	.globl snd_pluck
_snd_pluck:
snd_pluck:
	.incbin "build/pluck.snd"
	.phrase
	.globl _snd_roar
	.globl snd_roar
_snd_roar:
snd_roar:
	.incbin "build/roar.snd"
	.phrase
	.globl _snd_tick
	.globl snd_tick
_snd_tick:
snd_tick:
	.incbin "build/tick.snd"
