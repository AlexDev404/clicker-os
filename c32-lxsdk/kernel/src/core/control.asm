;****-*- asm -*-****************************************************
;** Exception & interrupt Control.                                **
;**---------------------------------------------------------------**
;** Services: provides access to IDT, give templates for default  **
;** handlers, etc.                                                **
;**---------------------------------------------------------------**
;** Last Changes: Pype 30.09.00 : disabling exception when not in **
;**     kernel mode (seems to have a bug in it :(		  **
;** Pype -04.10.01: reactivating userlevel exceptions handling ;) **
;** Pype - 11.2.2 : moving syscall handler out of microkernel     **
;** Pype - 1.6.2 : removing obsolete things, adding stack_switch  **
;** Last Debug  : Pype 10.04.01 : slave-irq have another handler. **
;** Pype - 20.10.01 - make int 0x31 available from userlevel.     **
;*******************************************************************

%define __EXTERNAL_SPI__
%include "global.ash"
%include "head/kernel.ash"
%include "sos.ash"

section .data

INITOK1		db 251,' Idt initialized',0Dh,0
errorMessage	idtsize,'bad IDT size'
errorMessage	idtmem,'not enough memory for IDT'

msg		db 'exception occured.',0
msg2		db 'irq occured.',0
Cglobal last_eip
last_eip:	dd 0

%define __INTERRUPTS_EXTERNS__
%include "interrpt.inc"

section .text
global CreateIdt, 
Cglobal stack_switch
Cglobal task_switch
Cglobal resume_switch
Cglobal processIrqEnd

Cglobal user_callback
Cextern eNested

;;; C prototype : (*dword new_esp0, eip,cs,eflgs,esp,ss,ds)
user_callback:
	push ebp
	mov ebp,esp
	pushad
	pushfd
	push fs
	mov edx,[ebp+8]		; get new_esp0_addr
	mov [edx],esp
	push dword [ebp+32]		; gs
	push dword [ebp+32]		; fs
	push dword [ebp+32]		; ds
	push dword [ebp+32]		; es
	push dword [ebp+28]		; ss
	push dword [ebp+24]		; esp
	push dword [ebp+20]		; flags
	push dword [ebp+16]		; cs
	push dword [ebp+12]		; eip
	iretd

event_resume:
	call eNested
	cmp eax,0
	je .noNestedEvent
	add esp,36
	pop fs
	popfd
	popad
	pop ebp
	ret
.noNestedEvent:	
	iret

	
	

;;; C code for effective handling of interrupts/exceptions.
Cextern processIrqList
Cextern processExcList

_task_switch:
	push ebp
	mov ebp, esp
	pushfd
	push fs
	pushad
	mov eax,[ebp+16]
	mov [eax],esp
	mov [eax+4],ss

	jmp far [ebp+8]
_resume_switch:
	popad
	pop fs
	popfd
	pop ebp
	ret


;;--------------------------------------------------------------------------
;; performs a stack-switch for multi-threading.
;; cs:	don't need to be saved: =0x08 for every thread in kernel mode.
;; ds,es,gs:	 don't need to be saved: =0x10/0x18 for every thread.
;; fs:	this holds the selector for user data segment. same for all threads
;;	within a given process, but should better be saved in case a thread
;;	changed it for special purpose
;; eax:	return value, don't need to be saved.
;; edx,ecx: callee-clobbered register: the compiler will assume we overwrote
;;	them after function returns.
;; -------------------------------------------------------------------------
;;; cpu_context* stack_switch(cpu_context *saveto, cpu_context *getfrom)
_stack_switch:
	push ebp
	mov ebp,esp
	pushfd
	push fs
	pushad

	mov eax,[ebp+8]
	mov edx,[ebp+12]
	mov [eax],esp
	mov [eax+4],ss
	lss esp,[edx]

	popad
	pop fs
	popfd
	pop ebp
	ret


processIrq:
	push ds
        push es
	push gs
	mov cx,S_dataos		; set segment
	mov bx,0                ; by default, %GS has no value.
	mov ds,cx
        mov es,cx
	mov gs,bx
	and eax,byte 0x7f
	push eax
	call _processIrqList	; call list processing
	add esp,4
	marker D_BLACK
_processIrqEnd:
	pop gs
	pop es
	pop ds
	popad
	pop ebp
	iretd

processIrqa0:
	push ds
	push es
	push gs
	mov cx,S_dataos		; set segment
	mov bx,0                ; %GS has no default value
	mov ds,cx
	mov es,cx
	mov gs,bx
	and eax,byte 0x7f
	push eax
	marker D_LBLUE
	call _processIrqList	; call list processing
	add esp,4
	jmp _processIrqEnd

;=============================================================================
;== Gets control when an exception occurs. Save the processor state and     ==
;== calls _processExcList().                                                ==
;=============================================================================
processException:
	pushad
	mov ebp,esp
	sub ebp,erShot._edi
	mov edx,[ebp+erShot.number]
	test byte [ebp+erShot._cs],IA_SELDPL
	jnz .userlevel

.kernlevel:
	mpush ss,gs,fs,ds,es
	mov ax,S_dataos
	mov bx,0
	mov ds,ax
	mov gs,bx
	mov es,ax
	marker D_YELLOW
	and edx,0xf
	mov al,[HexTable+edx]
	mov ah,0x09
	mov [gs:158+0xb8000],ax
	fcall _processExcList,ebp
	marker D_LBLUE
	mpop gs,fs,ds,es
	add esp,4		; ss skipped!

.common:
	popad
	add esp,8
	iretd

.userlevel:
	mov eax,[ebp+erUlShot._esp]
	mov ebx,[ebp+erUlShot._ss]
	mov [ebp+erShot._esp],eax
	push ebx

	test dword[ebp+erShot._flags],IA_VM
	jnz .virtual

	mpush gs,fs,ds,es
	mov ax,S_dataos
	mov bx,0
	mov ds,ax
	mov gs,bx
	mov es,ax
	marker D_LMAGENTA
;	SOS_crash _Sapi
	fcall _processExcList,ebp
	marker D_LBLUE
	mpop gs,fs,ds,es
.usernvirtual:
	mov eax,[ebp+erShot._esp]
	mov ebx,[ebp+erShot._ss]
	mov [ebp+erUlShot._esp],eax
	mov [ebp+erUlShot._ss],ebx
	jmp .common

.virtual:
%ifdef __VIRTUAL__
	mpush dword[ebp+erVmShot._gs],dword[ebp+erVmShot._fs]
	mpush dword[ebp+erVmShot._ds],dword[ebp+erVmShot._es]

	mov ax,S_dataos
	mov bx,0
	mov ds,ax
	mov gs,bx
	mov es,ax
	marker D_LGREEN
	fcall _processExcList,ebp
	marker D_LBLUE

	mpop dword[ebp+erVmShot._gs],dword[ebp+erVmShot._fs]
	mpop dword[ebp+erVmShot._ds],dword[ebp+erVmShot._es]
%else
	SOS_crash _Sapi
%endif
	jmp .usernvirtual

	
%ifndef __EXTERNAL_SPI__
extern _kresCallHandler
_processSyscall:
	pushad
	mov ebp,esp
	push ds
	push es
	push gs
	mov cx,S_dataos		; set segment
	mov bx,0
	mov ds,cx
	mov es,cx
	mov gs,bx

	push ebp
	call _kresCallHandler
	add esp,4
	mov [ebp+0x1c],eax

	pop gs
	pop es
	pop ds

	popad
	clc
	iretd
%endif

	
section .text

CreateIdt:
;=============================================================================
;== Creates the Interrupt Descriptors table from the desideratas of config  ==
;== File KERNEL.CFG. This function *must* be called before "MM_Init"        ==
;==-------------------------------------------------------------------------==
;== assumes: es = ds = DATAOS                                               ==
;==          ds:esi  = config file image				    ==
;=============================================================================
	pushad
;----> 1. Tests <-----------------------------------------------------------
	sign 'Creating IDT:'
	with esi,kinit_header
	movzx eax,word [member(0).tIdt]
	cmp eax,0x30		;at least IRQs and EXCEPTIONS
	jb .error0
	cmp eax,256
	jae .error0
	shl eax,3		;eax = byte size
;----> 2. Allocates some "System" memory for the table <---------------------
	sign 'alloc...'
	core_SysAlloc eax,.error1,ebx
	mov [idtbase],ebx
	add ebx,[code32a]
	mov [idtr+IAtblreg.base],ebx
	dec eax
	mov [idtr+IAtblreg.limit],ax
	jmp short .build
;----> R. Error traps <-------------------------------------------------------
.error0:
	error idtsize
.error1:
	error idtmem
;----> 4. Builds IDT <-------------------------------------------------------
.build:
	sign 'build...'
	mov ebp,esp
	sub esp,12
	mov dword [ebp],    0E0000B0h	;zone "no interrupt"
	mov dword [ebp-4], 0EE000010h	;zone "api"
	mov dword [ebp-8], 0CE008010h	;zone "spi" (use CE for DPL2 or EE for DPL3)
	mov dword [ebp-0Ch],8E008030h	;zone "exc&irq"

	movzx edx,word [member(0).tIdt]
	endwith
	mov esi,intable
	mov edi,[idtbase]

				;  +----+-+--+        +----+----+
	mov eax,00080000h       ;  |type|c|nb|--+---->|0000|type|= ebx
.loop:				;  +----+-+--+  |     +----+-+--+
	pop ebx                 ;  		+---->|000000|nb|= ecx
	movzx ecx,bl            ;  		|     +------+--+
	sub edx,ecx             ;  		+---->|c|	 = cf
	jnb .noadjust           ;        	      +-+
	add ecx,edx  	;if ecx(ints to process) > edx(remaining ints)
	xor edx,edx	;=> ecx<-remaining; edx<-0
.noadjust:
	shr ebx,16
	jnc .store	;just copy eax (constant block)

.copy:
	lodsw    	; <- change: coff doesnt support 16 bits reloc.
	stosd
	add esi,2
	mov [edi],ebx
	add edi,4
	loop .copy
	or edx,edx
	jne .loop
	jmp short .setregisters

.store:
	stosd			; cf=0 : we just don't care the value
	mov [edi],ebx		; located in INTABLE (we don't even read it)
	add edi,4		; and we make as much descriptors (similars)
	loop .store		;  as asked.
	or edx,edx
	jne .loop

;----> 5. Defines idtr register <---------------------------------------------
.setregisters:
	sign 'change'
	lidt [idtr]
	mov esp,ebp
	SOS_print _Sapi,INITOK1
Cextern irqSetDefaults
	
	call _irqSetDefaults
	popad
	ret



;/北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北
;/ Some system-interruptions (most of 'm are just returns...)
;/北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北

irq TIMER,0
irq KEYBOARD,1
irq irq2,2
irq irq3,3
irq irq4,4
irq irq5,5
irq irq6,6
irq irq7,7

irqslave irq8,8
irqslave irq9,9
irqslave irqa,10
irqslave irqb,11
irqslave irqc,12
irqslave irqd,13
irqslave irqe,14
irqslave irqf,15


exception_nocode exc0,0		; divide error
exception_nocode exc1,1		; debug trap
exception_nocode exc2,2		;  ??
exception_nocode exc3,3		; breakpoint
exception_nocode exc4,4		; overflow
exception_nocode exc5,5		; bound
exception_nocode exc6,6		; invalid opcode
exception_nocode exc7,7		; no math

exception exc8,8		; double fault
exception_nocode exc9,9		; 80x87 overflow
exception exca,0x0a			; invalid TSS
exception excb,0x0b			; segment not present
exception excc,0x0c			; stackfault
exception excd,0x0d			; general protection
exception exce,0x0e			; page fault
exception excf,0x0f			; ??
	
spi_SysCtrl:
spi_MemObj:
spi_FileSys:
spi_Process:
spi_Ress:
	iretd

int_ntsup:
	xor eax,eax
	dec eax
	stc
	SOS_crash _Sapi
	iret

int_unexp:
	SOS_crash _Sapi
	iretd
