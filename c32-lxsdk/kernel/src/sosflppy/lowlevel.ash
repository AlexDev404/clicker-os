%ifndef __LOWLEVEL__
%define __LOWLEVEL__
%macro message 1
	push es
	mov ax,ds
	mov es,ax
	mov bp,%1
	call BiosDisplay
	pop es
%endmacro
%endif
