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

%ifdef __NO_UNDERSCORE__
extern kpCheck__Q25ksyms6events
extern kpSend__Q25ksyms6events
global sendSyscall	
sendSyscall:			
%else	
extern _kpSend__Q25ksyms6events
extern _kpCheck__Q25ksyms6events
global _sendSyscall	
%define kpSend__Q25ksyms6events _kpSend__Q25ksyms6events
%define kpCheck__Q25ksyms6events _kpCheck__Q25ksyms6events
_sendSyscall:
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

	add ebp,16
	push ebp                ; {edx,ecx,ebx,eax} == message
	push edi		; edi for destination port.
	call kpCheck__Q25ksyms6events
	or eax,eax
	jz .not_allowed
	call kpSend__Q25ksyms6events
.not_allowed	
	add esp,8

	pop fs
	pop gs
	pop es
	pop ds

	popad
	clc
	iretd

%ifdef __NO_UNDERSCORE__
extern kpSubmit__Q25ksyms6events
global submitSyscall	
submitSyscall:			
%else	
extern _kpSubmit__Q25ksyms6events
global _submitSyscall	
%define kpSubmit__Q25ksyms6events _kpSubmit__Q25ksyms6events
_submitSyscall:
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

	add ebp,16
	push ebp                ; {edx,ecx,ebx,eax} == message
	push edi		; edi for destination port.
	call kpCheck__Q25ksyms6events
	or eax,eax
	jz .not_allowed
	call kpSubmit__Q25ksyms6events
	add esp,8
.not_allowed
	
	pop fs
	pop gs
	pop es
	pop ds

	popad
	clc
	iretd

%ifdef __NO_UNDERSCORE__
extern kpReceive__Q25ksyms6events
global receiveSyscall	
receiveSyscall:			
%else	
extern _kpReceive__Q25ksyms6events
global _receiveSyscall	
%define kpReceive__Q25ksyms6events _kpReceive__Q25ksyms6events
_receiveSyscall:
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

	add ebp,16
	push ebp                ; {edx,ecx,ebx,eax} <= message
	push esi		; esi for source port.
	call kpReceive__Q25ksyms6events
	add esp,8
	mov [ebp-16],eax	; edi receives reply port (if any)
	
	pop fs
	pop gs
	pop es
	pop ds

	popad
	clc
	iretd
	