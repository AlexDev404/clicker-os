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

%include "global.ash"
%define  __KERNEL_ASM__

%include "head/kernel.ash"
%include "head/einstein.ash"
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
	
section .data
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
	SOS_checkver Sapi
	je .versionok
	SOS_crash Sapi
.versionok:

	marker BLUE
	restore eax,edx

;; ------ Align some pointers to be useful ------------------------
	mov eax,[code32a]
	sub [lomembase],eax
	sub [lomemtop],eax
	sub [himembase],eax
	sub [himemtop],eax

	sign 'Initialising Kernel',0x0d
	sign 'anykey',SOSCODE_WAITKEY
	xor eax,eax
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

;; -- avoid init cycling
%define __RAW_BADOP__
%ifndef __RAW_BADOP__
; for some unknonw reason, using the smart 'puhs epb; mov ebp,esp' commands
; before issuing bad opcode exception leads to early system crash ...
	mov dword [start],0xffec8b55 	;;inserts a 'mov ebp,esp'
	mov dword [start+4],0xffffffff   ;; and then issue a 'bad OP' fault
%else
	mov dword [start],0xffffffff
%endif
	sign 'transferring control to C kernel',SOSCODE_WAITKEY

Cextern kinit			; the kernel components initializer.
	call kinit


;extern Debug_MMap
;	call Debug_MMap
;	sign 'Press ESC to exit',SOSCODE_WAITKEY,0x0d
;	SOS_exit

Cextern dspTestKey
	push dword 1
.loop:
	hlt
	call dspTestKey
	or al,al
	jz .loop
	SOS_exit Sapi


; turns paging on
; No parameters are needed, just returns the new value of CR0

Cextern sysSpace
Cglobal enablePaging
enablePaging:
	marker LGREEN
	mov eax,[sysSpace+space.pdbr]
	mov cr3,eax
	mov eax,cr0
	or eax,0x80000000
	mov cr0,eax
	marker BLACK
	ret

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
