global _start
section .text

_start:
	nop
	mov edx,message
	mov eax,[pointer]
	cmp eax,edx
	jmp _start

section .data
pointer dd message

message	db 'Oh! what marvelous datas we do have here!',0
