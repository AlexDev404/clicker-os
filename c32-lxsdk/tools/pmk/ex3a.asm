global _start
extern it,message,pointer
section .text

_start:
	nop
        call it
	mov edx,message
	mov eax,[pointer]
	cmp eax,edx
	jmp _start
