;==-*- asm -*-=====================================================
;=                                                                 
;= **   **                              **   **                    
;=  *  *                                 **   **                   
;=  * *     ****  ** ***  ** ***   ****  **   **                   
;=  **     **  **  **  **  **  ** **  ** **   **    Maintenance des
;=  * *    *****   **      **  ** *****  **   **          taches et 
;=  *  *   **      **      **  ** **     **   **              API  
;= **   **  ****  ****    ***  **  ****  **   **        
;=      Last revision: 17 july 1998                     
;==================================================================
;= Last change:	17.03.01 : pype-support glocals.
;==================================================================
%define __DEBUG__
%include "global.ash"
%define  __KERNEL_ASM__

%include "kernel.ash"
;; %include "head/einstein.ash"	
;%include "struct.ash"
%include "sos.ash"

extern _prepare

;; ================================================================
;; Here come all general-used vars used inside the micro-kernel.
;; ================================================================

section .bss

	;; Cglobal Sptr
	
SystemRegisters:		
Sapi	uninit SOSapi		;  SOS api tables.
	;; Cglobal Sapi			
		
Sptr	resd 1			; == SOSptr.sosbase
	resd 1			; == SOSptr.code16a
code32a	resd 1			; == SOSptr.kernelbase
lomembase	resd 1
lomemtop	resd 1
himembase	resd 1
himemtop	resd 1
maxhimem	resd 1
		resd (SOSptr_size-($-_Sptr))
idtbase	resd 1			; Interrupt Table position 
idtr:	uninit IAtblreg		; copy of IDTR register

gdtbase resd 1			; Global Descriptors table position
gdtr:	uninit IAtblreg

DbCd:	resd 1
ConfigFlags:  resd 1

Cextern kernelGlocals
Cextern systemGlocals
	;; Cglobal systemGlocals
	;; Cglobal systemGlocalsEnd
	;; kernelGlocals:
	;; _errno:	      resd 1
	;; _tag:	      resd 1
	
;; systemGlocals:
;; 	_thread:      resd 1
;; _space:	      resd 1
;; _dspbuf:      resd 1
;; _dbtop:       resd 1
;;	systemGlocalsEnd:
	
section .rodata
align 16
HexTable db '0123456789ABCDEF'	; Hex table (for PUT)


section .text
align 16
BITS32


;  --->> STARTPOINT FOR THE KERNEL <<------------------------------
Cglobal start
start:


kernelinit:
;; ================================================================
;; Initialize System Registers, etc.
;	push edx
	SOS_copytables Sapi,Sptr
	call [Sapi+SOSapi.ver]
	cmp ah,'G'
	jne ..@badversion
	cmp al,SOS_VERSION_MINOR
	je .versionok
..@badversion:
	SOS_crash Sapi
.versionok:

	marker D_BLUE

	sign 'Initialising Kernel',0x0d
	sign 'anykey',SOSCODE_WAITKEY

;;; prepare the glocals environment, display buffers, and the like
;;; note that SOS was setting the initial kernel stack _below_ the kernel proper,
;;; and thus 0xffff fffc was the very first item on that stack (containing the
;;; glocals structure). We no longer have such weird design so we can no longer
;;; have expand-down stack for kernel initialization: expand-up with exact limit
;;; will be required for glocals to work here...
extern __stack_bottom
	mov eax, __stack_bottom
	mov [byte ss:eax-4],eax
	mov dword [byte ss:eax-8],kernelGlocals
	mov dword [byte ss:eax-0xC],systemGlocals
Cextern kinit_glocal_tag
	call kinit_glocal_tag
	mov dword [eax],'GLOC'
Cextern kinit_dsp_buffer
Cextern dsp_buffer
	call kinit_dsp_buffer
	mov dword [eax],dsp_buffer

Cextern toswitch
	str ax
	mov word [toswitch+4],ax ; have to initialize it or ...


	call _prepare
	sti
	sign 'transferring control to C kernel',SOSCODE_WAITKEY
	
Cextern kinit
	call kinit
	
	ret