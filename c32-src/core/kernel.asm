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

SystemRegisters:		
_Sapi	uninit SOSapi		;  SOS api tables.
	
_Sptr	resd 1			; == SOSptr.sosbase
	resd 1			; == SOSptr.code16a
code32a	resd 1			; == SOSptr.kernelbase
lomembase	resd 1
lomemtop	resd 1
himembase	resd 1
himemtop	resd 1
maxhimem	resd 1
		resd (SOSptr_size-($-_Sptr))
global idtbase
idtbase	resd 1			; Interrupt Table position 
idtr:	uninit IAtblreg		; copy of IDTR register

global gdtbase,gdtr
gdtbase resd 1			; Global Descriptors table position
gdtr:	uninit IAtblreg

DbCd:	resd 1
ConfigFlags:  resd 1

global kernelGlocals,systemGlocals
kernelGlocals:	
_errno:	      resd 1	
_tag:	      resd 1

systemGlocals:
_thread:      resd 1
_space:	      resd 1
_dspbuf:      resd 1
_dbtop:       resd 1

section .data
align 16

HexTable db '0123456789ABCDEF'	; Hex table (for PUT)


section .text
align 16
BITS32


;  --->> STARTPOINT FOR THE KERNEL <<------------------------------
global _start
_start:


kernelinit:
;; ================================================================
;; Initialize System Registers, etc.
;	push edx
	SOS_copytables _Sapi,_Sptr
	SOS_checkver _Sapi
	je .versionok
	SOS_crash _Sapi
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
	mov dword [_tag],'GLOC'
extern _dsp_buffer
	mov dword [_dspbuf],_dsp_buffer

extern _toswitch
	str ax
	mov word [_toswitch+4],ax ; have to initialize it or ...
	call _prepare
	sti

;; -- avoid init cycling
%define __RAW_BADOP__
%ifndef __RAW_BADOP__
; for some unknonw reason, using the smart 'puhs epb; mov ebp,esp' commands
; before issuing bad opcode exception leads to early system crash ...
	mov dword [_start],0xffec8b55 	;;inserts a 'mov ebp,esp'
	mov dword [_start+4],0xffffffff   ;; and then issue a 'bad OP' fault
%else
	mov dword [_start],0xffffffff
%endif

extern _kinit			; the kernel components initializer.
	call _kinit


;extern Debug_MMap
;	call Debug_MMap
;	sign 'Press ESC to exit',SOSCODE_WAITKEY,0x0d
;	SOS_exit

extern _dspTestKey
	push dword 1
.loop:
	call _dspTestKey
	or al,al
	jz .loop
	SOS_exit _Sapi


; turns paging on
; No parameters are needed, just returns the new value of CR0

extern _sysSpace
global _enablePaging
_enablePaging:
	marker LGREEN
	mov eax,[_sysSpace+space.pdbr]
	mov cr3,eax
	mov eax,cr0
	or eax,0x80000000
	mov cr0,eax
	marker BLACK
	ret

; "far" call, including call of another TASK
; protocole: void _farCall(offset, segment).
global _farCall
_farCall:
	push ebp
	mov ebp,esp
	call far [ebp+8]
	pop ebp
	ret

; "far" jump, mostly to allow task switching
; protocole: void _farJmp(offset, segment).
global _farJmp
_farJmp:
	push ebp
	mov ebp,esp
	jmp far [ebp+8]
	pop ebp
	ret
