;=-*- asm -*-=======================================================
; This file holds every global datas used by the S.O.S.          
; Module: SOS
; initial release: 24/1/2000
;===================================================================

global ostss,no_more_tss,_sosbase

SECTION SOSDATA
;[group:GDT]--------------------------------------------------------
; here come all the descriptors table and related stuffs.
;-------------------------------------------------------------------
%include "gdt.inc"

gdtr:   mk_IAtblreg (18*8-1),dummy
idtr: 	mk_IAtblreg 0,0

oldcr0: dd 0

;[group:TSS]--------------------------------------------------------
; virtual task state segment (if __VIRTUAL_TASK__ is defined)
;-------------------------------------------------------------------
%ifdef __VIRTUAL_TASK__
v86tss:	mk_smalltss
%include "intmap.tss"
%include "iomap.tss"
%endif
;[group:MSG]--------------------------------------------------------
; error messages, etc.
;-------------------------------------------------------------------
fmsg0	db 'raw host$'
	
xmsg0   db 'XMS host$'
xmsg3   db 'fatal: xmemory',07,'$'
xmsg4	db 'fatal: A20 gate',07,'$'
;;	assume DS:CODE32,CS:code_16
fmsg1   db '80486 required',07,'$' ;This machine has a not at least a 80386 >:o
fmsg2   db 'cant run in vmode',07,'$' ; Running v86 virtual machine :-(
%ifdef __IN_KERNEL__
fmsg3   db 'fatal: memory...',07,'$'      ;; Not Enough memory !
fmsg5   db 'fatal: 4 lowest Mo',07,'$'    ; more memory needed below 0x00400000
%endif
fmsg4   db 'Termination Succesful$'             ;; terminaison 


;[group:SOS]--------------------------------------------------------
; SOS interface table (initial values, will be updated.)
;-------------------------------------------------------------------
_SOSexit	dd _exit wrt SOSDATA	;normal exit to SOS
_SOScrash	dd _crash wrt SOSDATA	;emergency escape
_SOSver		dd _ver	wrt SOSDATA	;returns SOS version 	
_SOSenv		dd Config wrt SOSDATA	;holds environnement pointer
_SOSmap		dd _map wrt SOSDATA	;maps a file into memory
_SOSshow	dd _show wrt SOSDATA	;show a console
_SOSprint	dd _print wrt SOSDATA	;outs a string to a console
		resd 1		; future extensions


;[group:RELOC]------------------------------------------------------
; this table describes address to be relocated (i.e. that will be
; used with ds=dataos segment.)
;-------------------------------------------------------------------
reloctable:	
	dw _SOSexit,7			; relocate "SOSAPI" table
%ifdef __PAGING__
	dw fstart32.reloc0 wrt SOSDATA,1
%endif
	dw entry wrt SOSDATA,1		; relocate defaultentrypoint 
	dw (put.reloc+2) wrt SOSDATA,1  ; relocate pointer to HEXtbl
	dw (finit@1.reloc0) wrt SOSDATA,1 ; relocate PMODE init
	dw (locate+1) wrt SOSDATA,1	; relocate locator ;-)
	dw (fstrt322.reloc0+1) wrt SOSDATA,1
	dw (fstrt322.reloc1+1) wrt SOSDATA,1
	;; 	dw (DefaultConsole) wrt SOSDATA,2 
nbreloc equ ($-reloctable)/4


	
SEGMENT SOSBSS
;[group:GDT]--------------------------------------------------------
ldtr:   	uninit IAtblreg 	;copy of LDT regigster
	
;[group:TSS]--------------------------------------------------------
%ifdef __PROCESS__
ostss:  	uninit fulltss		;space for main tss
ostvregs:	uninit vregisters	;space for kernel vregs
%else
ostss:          uninit inteltss
%endif
trashtss:	uninit inteltss         ;dumb tss
no_more_tss:			; just to know tss'size
;[group:IRQ]--------------------------------------------------------
; saved information about host's irq system (moved to CODEEND)
;-------------------------------------------------------------------
	;; oldIrqm21:	resb 1	; old mask for master PIC (21)
	;; oldIrqmA1:	resb 1	; old mask for slave PIC (A1)
	
;[group:NFO]--------------------------------------------------------
; information used for initialisation
;-------------------------------------------------------------------
Config:		uninit kinit_header 	;old "header" structure.
host		resd 1		; host-code (use a single byte here :-)
HANDLEX		resw 1
xmscall		resw 2
kernhead	uninit SFSheader ; kernel SFS header
;[group:SOS]--------------------------------------------------------
_sosbase	resd 1	;base address for SOS segments (SOSDATA)
_code16a	resd 1	;(code_16)
_kernelbase	resd 1	;base of KERNEL
_lomembase	resd 1	;base of available conventionnal memory
_lomemtop	resd 1  ;top of available conventionnal memory
_himembase	resd 1	;base of available high memory
_himemtop	resd 1	;top of available high memory
_maxhimem	resd 1	;maximum physical memory inside the system

