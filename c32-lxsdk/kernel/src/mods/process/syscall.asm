;; -*- asm -*-
%include "global.ash"
%include "gdt.ash"	
section .text


%ifdef __NO_UNDERSCORE__
extern kresCallHandler
global processSyscall	
processSyscall:			
%else	
extern _kresCallHandler
global _processSyscall
%define kresCallHandler _kresCallHandler
_processSyscall:
%endif	
	pushad
	mov ebp,esp
	push ds
	push es
	push gs
	push fs

	mov dx,ds
	mov fs,dx

	mov cx,S_dataos		; set segment
	mov bx,S_zeroos
	mov ds,cx
	mov es,cx
	mov gs,bx

	push ebp
	call kresCallHandler
	add esp,4
	mov [ebp+0x1c],eax

	pop fs
	pop gs
	pop es
	pop ds

	popad
	clc
	iretd
