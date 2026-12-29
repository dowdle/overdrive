; made by tools/mksound.py
	.data
	.phrase
	.globl _snd_shot
	.globl snd_shot
_snd_shot:
snd_shot:
	.incbin "build/shot.snd"
	.phrase
	.globl _snd_hit
	.globl snd_hit
_snd_hit:
snd_hit:
	.incbin "build/hit.snd"
	.phrase
	.globl _snd_kill
	.globl snd_kill
_snd_kill:
snd_kill:
	.incbin "build/kill.snd"
	.phrase
	.globl _snd_boom
	.globl snd_boom
_snd_boom:
snd_boom:
	.incbin "build/boom.snd"
	.phrase
	.globl _snd_beam
	.globl snd_beam
_snd_beam:
snd_beam:
	.incbin "build/beam.snd"
	.phrase
	.globl _snd_taken
	.globl snd_taken
_snd_taken:
snd_taken:
	.incbin "build/taken.snd"
	.phrase
	.globl _snd_free
	.globl snd_free
_snd_free:
snd_free:
	.incbin "build/free.snd"
	.phrase
	.globl _snd_double
	.globl snd_double
_snd_double:
snd_double:
	.incbin "build/double.snd"
	.phrase
	.globl _snd_dive
	.globl snd_dive
_snd_dive:
snd_dive:
	.incbin "build/dive.snd"
	.phrase
	.globl _snd_wave
	.globl snd_wave
_snd_wave:
snd_wave:
	.incbin "build/wave.snd"
	.phrase
	.globl _snd_life
	.globl snd_life
_snd_life:
snd_life:
	.incbin "build/life.snd"
	.phrase
	.globl _snd_prize
	.globl snd_prize
_snd_prize:
snd_prize:
	.incbin "build/prize.snd"
	.phrase
	.globl _snd_perfect
	.globl snd_perfect
_snd_perfect:
snd_perfect:
	.incbin "build/perfect.snd"
	.phrase
	.globl _snd_power
	.globl snd_power
_snd_power:
snd_power:
	.incbin "build/power.snd"
	.phrase
	.globl _snd_shield
	.globl snd_shield
_snd_shield:
snd_shield:
	.incbin "build/shield.snd"
	.phrase
	.globl _snd_alarm
	.globl snd_alarm
_snd_alarm:
snd_alarm:
	.incbin "build/alarm.snd"
	.phrase
	.globl _snd_over
	.globl snd_over
_snd_over:
snd_over:
	.incbin "build/over.snd"
