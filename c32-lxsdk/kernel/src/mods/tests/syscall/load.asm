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

%define PROC_EXIT 0
%define PROC_OPEN 0x00010000
%define PROC_EXEC 0x00050000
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

	mov edi,eax ; edi will keep the CON resourceID.
	cmp edi,0xffffffff
	je _error

	mov ecx,_end_of_message-message ; KPARAM2 == string to be displayed
	mov ebx,message ; KPARAM1 == string to display
	mov eax,CON_PRINT
	add eax,edi
	int 0x31

	mov eax,CON_CREATEPORT
	add eax,edi
	int 0x31
	mov esi, eax    ; we created a port and we have it's 

	push edi
        mov eax,PROC_EXEC
        mov ebx,child
        mov ecx, _end_of_child - child
        int 0x31

	int 0x34	; read on the created port.
	
	pop edi
	mov ecx, _end_of_donemsg - donemsg
	mov ebx, donemsg
	mov eax, CON_PRINT
	add eax, edi
	int 0x31

	mov eax,PROC_EXEC
	mov ebx, server
	mov ecx, _end_of_server - server
	int 0x31
	
_loop:
	mov eax, PROC_EXIT
	int 0x31
	jmp _loop

_error:
	jmp _error

message db 'Loading...',0
_end_of_message
donemsg db 'Loaded ^_^',0
_end_of_donemsg
child   db 'testprg',0
_end_of_child
server  db 'video',0
_end_of_server
