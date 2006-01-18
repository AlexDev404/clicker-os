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

msg		db 'exception occured.',0
msg2		db 'irq occured.',0
Cglobal last_eip
last_eip:	dd 0

section .text
Cglobal stack_switch
Cglobal task_switch
Cglobal resume_switch
Cglobal processIrqEnd
Cglobal processIrq
Cglobal processIrqa0
Cglobal processException

Cglobal user_callback
Cglobal excHandlers
Cglobal irqHandlers
	
Cextern eNested

section .bss	
_excHandlers:	
	resd 0x20
_irqHandlers:
	resd 0x10

section .text	
%ifdef __USING_EVENTS__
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
%endif
	
	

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
	mov eax,cr0
	or eax,8     		;; set 'Task Switched' bit
	mov cr0,eax
	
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
	mov bx, S_zeroos                ; by default, %GS has no value.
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
	mov bx, S_zeroos                ; %GS has no default value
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
	mov bx, S_zeroos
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
	mov bx, S_zeroos
	mov ds,ax
	mov gs,bx
	mov es,ax
	marker D_LMAGENTA
;	SOS_crash _Sapi
	fcall _processExcList,ebp
	marker D_LBLUE
	mpop gs,fs,ds,es
.usernvirtual:
	;; if we have modified user-level ss:esp, let's reflect the change.
	mov eax,[ebp+erShot._esp]
	mov ebx,[ebp+erShot._ss]
	mov [ebp+erUlShot._esp],eax
	mov [ebp+erUlShot._ss],ebx
	add esp,4		;  remove added SS from the stack.
	jmp .common

.virtual:
%ifdef __VIRTUAL__
	mpush dword[ebp+erVmShot._gs],dword[ebp+erVmShot._fs]
	mpush dword[ebp+erVmShot._ds],dword[ebp+erVmShot._es]

	mov ax,S_dataos
	mov bx, S_zeroos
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
	mov bx, S_zeroos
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



;/,A1111111111111111111111111111111111111111111111111111111111111111111111111111(B
;/ Some system-interruptions (most of 'm are just returns...)
;/,A1111111111111111111111111111111111111111111111111111111111111111111111111111(B


; "far" call, including call of another TASK
; protocole: void _farCall(offset, segment).
Cglobal farCall
farCall:
	push ebp
	mov ebp,esp
	call far [ebp+8]
	pop ebp
	ret

; "far" jump, mostly to allow task switching
; protocole: void _farJmp(offset, segment).
Cglobal farJmp
farJmp:
	push ebp
	mov ebp,esp
	jmp far [ebp+8]
	pop ebp
	ret
