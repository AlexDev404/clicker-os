%include "global.ash"
%include "sos.ash"

SECTION .data
banner: SOS_clear		; clear the console
	SOS_gotoxy 0,0		; goto top of the screen
	SOS_color WHITE,BLUE	; set white on dark blue
	db '··-ŽŽ-Ž S.O.S. system - text for map() testing.  -Ž-ŽHave a lot of fun-Ž-Ž·  ·  '
	SOS_gotoxy 0,1		; goto next line
	SOS_color WHITE,BLACK	; grey on black (normal)
	db ' Congratulation!'
	SOS_color LGREY,BLACK
	db ' If you re reading these lines,',0x0D
	db ' this means the '
	SOS_color CEYLAN,BLACK
	db 'map()'
	SOS_color LGREY,BLACK
	db 'system call was succesful!',0x0D,0x0D
	SOS_gotoxy 10,10
	db 'Now, i ll just leave you',0x0D
	db 'And whish you a nice DOS ;)'
	db 0
