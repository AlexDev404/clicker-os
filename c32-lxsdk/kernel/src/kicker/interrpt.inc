;***-*- asm -*-*************************************************************
;** intable holds informations describing offsets of int handlers for the **
;** main interrupts (irq, exceptions... )                                 **
;** we assume all that symbols are defined somewhere else in the kernel.  **
;***************************************************************************

;extern _processIrqList
Cglobal irqHandlers
Cglobal excHandlers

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

	


