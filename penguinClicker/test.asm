global _start
_start:
	mov cx,ss
	lsl eax,ecx
here:
	jmp here