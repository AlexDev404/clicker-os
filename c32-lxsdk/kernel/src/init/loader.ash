;====-*- asm -*-========- loader.ash -=============================
; Structures and macros used by the loader of S.O.S.
;==================================================================

;; ================================================================
;; Kernel image is a COFF format.
;; SOS assumes this format to be fully executable(no reloc. needed)
;; and to contains an a.out header(v0.1 only uses that aout header)
;; The section are assumed to be located from a common startpoint
;; (CS:0) and to be in order .text .data .bss
;; ================================================================

struc coff_header
.magic	resw 1			; magic (architecture)
.nsect	resw 1			; number of sections
.tmstmp resd 1			; time stamp
.symptr resd 1			; pointer to symboltable
.nsyms  resd 1			; number of symbols
.opthdr resw 1			; optionnal (a.out) header size
.flags	resw 1			; some flags
endstruc

I386MAGIC equ 0x014c

struc coff_aout
	.magic	resw 1		; file type
	.ver	resw 1		; version of file
	.txtsiz resd 1		; .text section size
	.datsiz resd 1		; .data section size
	.bsssiz	resd 1		; .bss section size
	.entry	resd 1		; entry point (in .text)
	.txtptr resd 1		; start of text section
	.datptr resd 1		; start of data section
endstruc



;;========================================================
;; SOME MACROS USED BY SOS INSIDE IT'S OWN CODE
;;========================================================
	
;---------------------------------------------------------
; Tells host (MS-DOS) to put a message on the screen.
; !ah,dx are destroyed! -- assumes ds is set to correct 
; segment (or you'll have to explictly set wrt currseg)
%macro putmsg 1
	mov dx,%1
	mov ah,9
	int 21h
%endmacro

%ifdef __XMS_SUPPORT__
%macro WITHXMS 0
	mov si,xmscall wrt SOSDATA
	%define %$withxms
%endmacro

%macro ENDWITHXMS 0
	%undef %$withxms
%endmacro
	
;---------------------------------------------------------
; call an xms function (uses xmscall)
; !ah modified!
; assumes cs=code16 (well 16-bits only function, though)
%macro XMS 1
	mov ah,%1		; set code in ah
%ifndef %$withxms
	push si
	mov si,xmscall wrt SOSDATA	  ; set xmscall's offset inside of si
	call WORD FAR[si]
	pop si
%else
	call WORD FAR[si]
%endif
%endmacro
	
;---------------------------------------------------------
; invoque a function of MS-DOS' multiplexer.
%macro MUX 1
	mov ax,%1
	int 0x2f
%endmacro
%endif

;----------------------------------------------------------
; Smart wait coding a weird offset
%idefine DAT(a) [(a) wrt SOSDATA]
	
 