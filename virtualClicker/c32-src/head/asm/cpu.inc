;**-*- asm -*-*******************************************************
;** Architecture-dependant structures          			   **
;********************************************************************
;** Writer: 	Pype - 25/11/99				           **
;** Last change:Pype - new descriptor table        	    	   **
;** Last debug: Pype - corrected IA_CODESEG & IA_DATASEG           **
;********************************************************************

;; constants for TYPE field of descriptors
IA_TYPEMASK	equ 0x1F	
IA_CODESEG	equ 0x18	; code segment descriptor
IA_DATASEG	equ 0x10	; data segment descriptor
IA_LDT		equ 0x02	; Local Descript.Table descriptor
IA_TSKGATE	equ 0x05	; Task Gate (to 386 TSS)
IA_TSS		equ 0x09	; Non-busy TSS descriptor
IA_CALLGATE	equ 0x0C	; Call Gate
IA_INTGATE	equ 0x0E	; Interrupt Gate
IA_TRAPGATE	equ 0x0F	; Trap Gate

IAD_EXPDOWN	equ 0x04	; data-expand-down bit
IAD_WRITABLE	equ 0x02	; data-writable bit
IAD_ACCESSED	equ 0x01	; set by hardware
	
IAC_CONFORM	equ 0x04	; Conforming Segment
IAC_READABLE	equ 0x02	; Readable Segment
IAC_ACCESSED	equ 0x01

;; constants for DPL field of descriptors & present bit
IA_DPL3		equ 0x60
IA_DPL2		equ 0x40
IA_DPL1		equ 0x20
IA_DPL0		equ 0x00

IA_PRESENT	equ 0x80	; object present in memory

;; constants for flags
IA_GRANULARITY  equ 0x8000	; 1:limit in 4K units
IA_BIG		equ 0x4000	; 1:32-bits entity (code&stack)
IA_FLAGMASK	equ 0xF000	


IA_SELDPL	equ 3
IA_SELTABLE	equ 4

IA_CF	equ 1
IA_PF	equ 4
IA_AF	equ 16
IA_ZF	equ 64
IA_SF 	equ 128
IA_TF	equ 256
IA_IF	equ 512
IA_DF	equ 1024
IA_OF	equ 2048

IA_IOPL equ 4096|8192
IA_NT	equ 1<<0x0e
IA_RF	equ 1<<0x10
IA_VM	equ 1<<0x11
	
;====================================================================
;== DESCRIPTOR                                     
;== segment descriptor structure (Intel)                             
;====================================================================
struc IAdesc 
.limlo:   resw 1
.baslo:   resw 1
.basme:   resb 1
.type :   resb 1
.limhi:   resb 1
.bashi:   resb 1
endstruc

;---------------------------------------------------------------
;<instance>: mk_IAdescriptor limlo,baslo,basme,type,limhi,bashi
%macro mk_IAdesc 6
   istruc IAdesc
	at IAdesc.limlo, dw %1
	at IAdesc.baslo, dw %2
	at IAdesc.basme, db %3
	at IAdesc.type , db %4
	at IAdesc.limhi, db %5
	at IAdesc.bashi, db %6
   iend
%endmacro

; ---------------------------------------------------------------
; <instance> :make_IAdesc base,limit,options
%macro make_IAdesc 3
  istruc IAdesc
   at IAdesc.limlo, dw (%2 & 0xFFFF)	; low word for LIMIT 
   at IAdesc.baslo, dw (%1 & 0xFFFF)	; low word for BASE
   at IAdesc.basme, db ((%1 >> 16) & 0xFF)	; 3rd byte of BASE
   at IAdesc.type,  db (%3 & 0xFF)		; low byte of TYPE 
	;; flags + limit
   at IAdesc.limhi, db (((%2 >> 16) & 0x0F) + ((%3 >> 8) & 0xF0))
   at IAdesc.bashi, db (%1 >> 24)
 iend
%endmacro
	
;====================================================================
;== TBLREG
;== system table registers (Ldtr, gdtr, idtr  --  Intel)             
;====================================================================
struc IAtblreg
.limit:   resw 1
.base :   resd 1
endstruc

;----------------------------------------------------------------
;<ident>: mk_IAtblreg limit,base
%macro mk_IAtblreg 2
  istruc IAtblreg
	at IAtblreg.limit, dw %1
	at IAtblreg.base , dd %2
  iend
%endmacro

;%ifdef __VIRTUAL__
%include "vregiste.ash"
;%endif

;====================================================================
;== INTELTSS
;== strict-intel (386) TaskState Segment
;== Before using, you'd need to wipe all datas (with zeroes)
;== and then set correct value into the SS0:ESP0 registers.
;== Fields have absolute-names so that they can be reused easily
;== with derived structures
;====================================================================
ITSIZE equ 26*4
	
struc inteltss
	;; SYSTEM REGISTERS
BACK:	    resw 2		;backward link
ESP0:	    resd 1		; level0 stack (mapped on EXCSTACK)
_SS0:	    resw 2  ; level0 stack segment
ESP1:	    resd 1
_SS1:	    resw 2
ESP2:	    resd 1
_SS2:	    resw 2
_CR3:	    resd 1
_EIP:	    resd 1
EFLG:	    resd 1		; should be initialized to 0x0002
	;; GENERAL REGISTERS
_EAX:	    resd 1            
_ECX:	    resd 1
_EDX:	    resd 1
_EBX:	    resd 1
_ESP:	    resd 1
_EBP:	    resd 1
_ESI:	    resd 1
_EDI:	    resd 1
	;; SEGMENTS REGISTERS
_ES:	    resw 2
_CS:	    resw 2
_SS:	    resw 2
_DS:	    resw 2
_FS:	    resw 2
_GS:	    resw 2
_LDT:	    resw 2
_TRAP:	    resw 1
_IOB:	    resw 1		;base for IOtable
endstruc


	
%ifdef __PROCESS__
%include "process.ash"
%endif
