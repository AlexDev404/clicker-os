;==-*- asm -*-=================================================
;== THIS IS JUST A TEST FOR SOS v0.1 IMPLEMENTATIONS         ==
;==============================================================
%include "global.ash"
%include "sos.ash"

SECTION .data
banner: SOS_clear		; clear the console
	SOS_gotoxy 0,0		; goto top of the screen
	SOS_color WHITE,BLUE	; set white on dark blue
	db '··-ŽŽ-Ž This file has been run by S.O.S. system  -Ž-ŽHave a lot of fun-Ž-Ž·  ·  '
	SOS_gotoxy 0,1		; goto next line
;	db 0x0d
	SOS_color LGREY,BLACK	; grey on black (normal)
	db ' Protected mode correctly initialized... ',0x0D,0dh
	db 0
anykey:	SOS_color WHITE,BLACK
	db 0x0d
	db 'Hit Any Key to Continue'
	SOS_anykey
	SOS_color LGREY,BLACK

	db 0

asciitest:
	db 'Showing asciitable:',0x0D
	SOS_ascii 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
	db 0x0D
	SOS_ascii 16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
	db 0

endmessage:
	db 'Press [ESC] to simulate a crash or [ENTER] to exit',0x0D,0

filename:
	db 'text',0,0,0,0

SECTION .bss
Sapi: uninit SOSapi
Sptr: uninit SOSptr


SECTION .text
BITS 32
GLOBAL _start
_start:
; First thing to do should be to COPY structures into my own mem
	SOS_copytables Sapi,Sptr

; Then you should query SOS version and check it.
	SOS_checkver Sapi
	je .ok
	SOS_crash Sapi
.ok:
	save eax,edx
	mov dx,0x3c0
	mov al,0x31
	out dx,al
	inc dx
	in al,dx
	dec dx
	marker BLUE
	restore eax,edx

; Okay, that's the right version of SOS, so let's have some fun ;-)
	SOS_print Sapi,banner
	SOS_print Sapi,anykey
	SOS_print Sapi,asciitest
	SOS_print Sapi,anykey

	marker BLUE

	SOS_map Sapi,filename
	or eax,eax
	je .skipprint
	SOS_print Sapi,eax
.skipprint:
;	SOS_exit Sapi
	cli

.nokey:	in al,0x60
	cmp al,128
	jb .nokey

	SOS_print Sapi,endmessage

.key:	in al,0x60
	cmp al,128
	ja .key
	cmp al,1
	je .crash
	cmp al,28
	jne .key
	SOS_exit Sapi
.crash:
	SOS_crash Sapi
