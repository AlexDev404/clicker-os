;=========================================================
; This is the second user-level program i test.
; it will loop forever, displaying a status message
; with it's PID and the current UPTIME
;=========================================================

global _start
section .text
;org 0
;bits 32

%define PROC_OPEN 0x00010000
%define PROC_PID  0x00060000
%define CON_PRINT 0x00000000
%define CON_GETTIME 0x00010000

_start:
; are we decoding 32 or 16 bits instructions ??
;	mov eax,0x02eb1234	; = mov ax,1234 ; jmp +2
;	int 00		;should only be executed in 32 bits
;	int 03		;will be executed in 16 bits.

; get a console

	nop
        mov eax,0x12345678
        mov ebx,0x12345678
        mov ecx,0x12345678
        mov edx,0x12345678
	nop
	nop
;	int 00

	mov eax,PROC_OPEN
	mov ebx,'utst'
	int 0x31

	mov esi,eax ; esi will keep the CON resourceID.
	cmp esi,0xffffffff
	je _error

	mov eax,PROC_PID
	int 0x31
	mov edi,eax ; edi will keep the current PID.

_loop:
	mov eax,CON_GETTIME
	add eax,esi
	int 0x31

	mov ecx,eax
	mov ebx,edi
	mov eax,CON_PRINT
	add eax,esi
	int 0x31

	jmp _loop

_error:
	jmp _error

message db 'Hello World. I am user program with PID %i and the system is up since %i',0


; the program maker is so sucking that i prefer padding my program to 256
; bytes and have a constant-sized program for the tests.

;; ALIGN 256
