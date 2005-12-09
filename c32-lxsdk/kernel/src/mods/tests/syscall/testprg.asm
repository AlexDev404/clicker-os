;=========================================================
; This is the third user-level program i test.
; it will loop forever, displaying a 'hello world' message
; unlike previous test, it don't rely on kernel to format
; its message and delivers raw bytes that kernel will
; recover and display ;)
;=========================================================

global _start
section .text
;org 0
;bits 32

%define PROC_EXIT 0x00000000
%define PROC_OPEN 0x00010000
%define PROC_PID  0x00060000
%define CON_PRINT 0x00000000
%define CON_GETTIME 0x00010000
%define CON_CREATEPORT 0x00020000
%define CON_RETRIEVEPORT 0x00030000

_start:

; get a console
	nop

	mov eax,PROC_OPEN
	mov ebx,'uts2'
	int 0x31

	mov esi,eax ; esi will keep the CON resourceID.
	cmp esi,0xffffffff
	je _error

	mov eax, CON_RETRIEVEPORT
	add eax, esi
	int 0x31
	mov edi, eax
	
	mov eax,PROC_PID
	int 0x31

	int 0x32	; send a message (containing pid)
	
	mov edi,eax ; edi will keep the current PID.


	mov eax,CON_GETTIME
	add eax,esi
	int 0x31

	mov ecx,_end_of_message-message ; KPARAM2 == string to be displayed
	mov ebx,message ; KPARAM1 == string to display
	mov eax,CON_PRINT
	add eax,esi
	int 0x31
_loop:
	mov eax,PROC_EXIT
	int 0x31
	jmp _loop
	
_error:
	jmp _error

message db 'Hello World.',0
_end_of_message


; the program maker is so sucking that i prefer padding my program to 256
; bytes and have a constant-sized program for the tests.

;; ALIGN 256
