;***-*- asm -*-*************************************************************
;** intable holds informations describing offsets of int handlers for the **
;** main interrupts (irq, exceptions... )                                 **
;** we assume all that symbols are defined somewhere else in the kernel.  **
;***************************************************************************

;extern _processIrqList
Cglobal irqHandlers
Cglobal excHandlers

;---------------------------------------------------------------------------
; should be obsolete - see interrpt.c
;---------------------------------------------------------------------------
bitfield IRQ,_ACTIVE,_BLOCK

struc irq_handler
.code:	resd 1
.data:	resd 1
.flags:	resd 1
.next:	resd 1
endstruc

;---------------------------------------------------------------------------
; macro for IRQ-type interrupt.
; The _processIrqList() function may assume that all GENERAL registers are 
; saved as well as the data segment DS and GS.
;	DS=DATAOS	SS=DATAOS	GS=ZEROOS	CS=CODEOS
;---------------------------------------------------------------------------
%macro irq 2
%1:
	push ebp
	mov ebp,esp
	pushad		; save context
	mov al,%2
	jmp processIrq
%endmacro

%macro irqslave 2
%1:
	push ebp
	mov ebp,esp
	pushad		; save context
	mov al,%2
	jmp processIrqa0
%endmacro

%macro exception 2
%1:
	push dword %2
	jmp processException
%endmacro

%macro exception_nocode 2
%1:
	push dword 0
	push dword %2
	jmp processException
%endmacro

section .bss	
_excHandlers:	
	resd 0x20
_irqHandlers:
	resd 0x10
	

section .data
;--------- Interrupt offsets Table ----------------------
; system exceptions
intable dd exc0,exc1,exc2,exc3,exc4,exc5,exc6,exc7,exc8,exc9,exca,excb,excc
	dd excd,exce
; unexpected interrupts
%rep 17
	dd int_unexp
%endrep
; hardware interrupts
	dd TIMER,KEYBOARD,irq2,irq3,irq4,irq5,irq6,irq7,irq8,irq9,irqa
	dd irqb,irqc,irqd,irqe,irqf
; System Programming Interface
%ifdef __VIRTUAL__
	dd callv86sys
%else
	dd int_ntsup
%endif
%ifdef __EXTERNAL_SPI__
%rep 5
	dd int_ntsup
%endrep
%else	
	dd _processSyscall,spi_MemObj,spi_FileSys,spi_Process
	dd spi_Ress
%endif	
%rep 10
	dd int_ntsup
%endrep
; Application Programming Interface
;%rep 16
;	dw int_ntsup
;%endrep
