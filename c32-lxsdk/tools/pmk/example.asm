global _start
section .text

_start:
	nop
	jmp _start

section .data
	db 'Oh! what marvelous datas we do have here!',0