;==-*- asm -*-=======================================================
;== This file contains macros and constants for debugging purpose 
;====================================================================
%define D_BLACK		00,00,00
%define D_BLUE		00,00,32
%define D_GREEN		00,32,00
%define D_CEYLAN	00,32,32
%define D_RED		32,00,00
%define D_MAGENTA	32,00,32
%define D_BROWN		32,32,00
%define D_LGREY		32,32,32
%define D_GREY		20,20,20
%define D_LBLUE		20,20,63
%define D_LGREEN	20,63,20
%define D_LCEYLAN	20,63,63
%define D_LRED		63,20,20
%define D_LMAGENTA	63,20,63
%define D_YELLOW	63,63,20
%define D_WHITE		63,63,63

%macro NODEBUG 0
%ifdef __DEBUG__
%undef __DEBUG__
%endif
%endmacro

%macro NODEBUGATALL 0
%ifdef __DEBUG__
%undef __DEBUG__
%endif
%ifdef __DEBUG_MAJOR__
%undef __DEBUG_MAJOR__
%endif
%endmacro


;-------------------------------------------------------------------
; minor debug point (only present if __DEBUG__) 
%macro debug 0
%ifdef __DEBUG__
	int 3
%endif
%endmacro

;------------------------------------------------------------------
; major debug point (present if __DEBUG__ or __MAJOR_DEBUG__)
; followed by a "NOP" so you can easily identify major breakpoints
; (if both minor and major breakpoints are present)
%macro dbug0 0
%ifdef __DEBUG__
	int 3
	nop
%elif __DEBUG_MAJOR__
	int 3
%endif
%endmacro

%macro premarker 0
%ifndef __NEVER_MARKER__
%ifdef __DEBUG__
	save ax,dx
	restore ax,dx
%elif __DEBUG_MAJOR__
	save ax,dx
	restore ax,dx
%endif
%endif
%endmacro

;-----------------------------------------------------------------
; change the overscan color of the screen. that's the most basic
; debug feature i can provide
%macro marker 3
%ifndef __NEVER_MARKER__
%ifdef __DEBUG__
	save eax,edx
	mov dx,0x3c8
	mov al,0
	out dx,al
	inc edx
	mov al,%1
	out dx,al
	mov al,%2
	out dx	,al
	mov al,%3
	out dx,al
	restore eax,edx
%else
  %ifdef __DEBUG_MAJOR__
	save eax,edx
	mov dx,0x3c8
	mov al,0
	out dx,al
	inc edx
	mov al,%1
	out dx,al
	mov al,%2
	out dx	,al
	mov al,%3
	out dx,al	
	restore eax,edx
  %endif
%endif
%endif
%endmacro


;;----------------------------------------------------------------
;; show the current value of %1 on main screen from pos(%2,%3)
;; no other side-effect
;; assumes gs=zero_sel
%macro showint 3
%ifdef __DEBUG__
	pushad
	mov eax,%1
%ifctx dump
%else
	push es
	push eax
	mov ax,gs
	mov es,ax
	mov edi,0x000BA000
	pop eax
%endif

	pos ebx,%2,%3
	call putd
%ifctx dump
%else
	pop es
%endif
	popad
%endif
	;DEBUG
%endmacro

%macro dmpregs 1
%ifdef __DEBUG__
%push dump
	pushad
	push es
	mov ax,gs
	mov es,ax
	push edi
	mov edi,0x000ba000
	showint %1,70,0
	mov ebp,eax
	showint ebp,70,1
	showint ebx,70,2
	showint ecx,70,3
	showint edx,70,4
	showint esi,70,5
	pop ebp
	showint ebp,70,6
	mov bp,ds
	showint ebp,70,7
	marker 0x1F
	call waitkey
	marker BLUE
	pop es
	popad
%pop
%endif ;DEBUG
%endmacro

;-----------------------------------------------------------------
; compute a "gotoxy" offset for a given register
; usage: POS <reg32>,<x*2>,<y>
; puts in <reg32> an offset to get at (<x>,<y>)
; OPTIMISED FOR SIZE (smart-macro)
%macro pos 3
  %ifnum %3
    %ifnum %2			; both x & y are immediates ;-)
      %if (%3 = 0) && (%2 = 0)
	xor %1,%1
      %else
	mov %1,(160*%3)+%2
      %endif
    %else			; only y is immediate :-)
	mov %1,160*%3
	add %1,%2
    %endif
  %else
	mov %1,160		; only x is immediate :-/
	imul %1,%3
    %ifnum %2
      %if (%2 = 0)
      %elif (%2 < 128)
	add %1,byte %2
      %else
	add %1,%2
      %endif
    %else
	add %1,%2		; no immediates :-(
    %endif
  %endif
%endmacro


%macro poke 3
%ifdef __DEBUG__	
	mov %3 [gs:0x000B8000+%2],%1
%endif
%endmacro

%macro poke 2
%ifdef __DEBUG__
	mov [gs:0x000B8000+%2],%1
%endif
%endmacro

%macro sign 1+
%ifdef __DEBUG__
section .data
%%message: db %1,0

section .text
	SOS_print _Sapi,%%message
%endif ;DEBUG
%endmacro
