;**-*- asm -*-****************************************************
;** Description of macros, import/export for the CLICKER kernel **
;**-------------------------------------------------------------**
;** Initial release: PYPE 12/8/00	                        **
;*****************************************************************

%include "gdt.ash"
%define __USE_EVENTS__
	
;=================================================================
; EXPORTS
;=================================================================

%ifdef __KERNEL_ASM__
; -- SOS imported symbols ----------------------------------------
Cglobal Sapi
Cglobal Sptr
Cglobal code32a
Cglobal lomembase
Cglobal lomemtop
Cglobal himembase
Cglobal himemtop
Cglobal maxhimem

; -- descriptor tables vars --------------------------------------
Cglobal idtbase
Cglobal idtr
Cglobal gdtbase
Cglobal gdtr

; -- miscellaneous -----------------------------------------------
global DbCd
Cglobal HexTable
global pgFlag

;=================================================================
; IMPORTS
;=================================================================

%else
; -- SOS imported symbols ----------------------------------------
Cextern Sapi
Cextern	Sptr
Cextern code32a
Cextern lomembase
Cextern lomemtop
Cextern himembase
Cextern himemtop
Cextern maxhimem

; -- descriptor tables vars --------------------------------------
Cextern idtbase
Cextern idtr
Cextern gdtbase
Cextern gdtr

; -- miscellaneous -----------------------------------------------
extern DbCd
Cextern HexTable
extern pgFlag
%endif

;=================================================================
; MACROS
;=================================================================

;--- core_SysAlloc size,errortrap,target -------------------------
; Allocate some memory in the system-free memory
; %1 = number of bytes to allocate
; %2 = branch on error
; %3 = temporary register (gets the allocated memory)
%macro core_SysAlloc 3
	mov %3,[lomembase]
	push %3
	add %3,%1
	cmp %3,[lomemtop]
	ja %2
	mov [lomembase],%3
	pop %3
%endmacro


%macro errorMessage 2
Err%1:
	SOS_color LRED,BLACK
	db %2,0x0d,0x00
%endmacro

%macro error 1
	SOS_print _Sapi,Err%1
	SOS_exit _Sapi
%endmacro


;===============================================
; EXCEPTIONS MANAGEMENT
;===============================================

struc erShot
._es:	resd 1
._ds:	resd 1
._fs:	resd 1
._gs:	resd 1
._ss:	resd 1

._edi:	resd 1
._esi:	resd 1
._ebp:	resd 1
._esp:	resd 1
._ebx:	resd 1
._edx:	resd 1
._ecx:	resd 1
._eax:	resd 1

.number:	resd 1
.errcode:	resd 1

._eip:	resd 1
._cs:	resd 1
._flags:	resd 1
endstruc

struc erUlShot
	resb erShot_size
._esp:	resd 1
._ss:	resd 1
endstruc

struc erVmShot
	resb erUlShot_size
._es:	resd 1
._ds:	resd 1
._fs:	resd 1
._gs:	resd 1
endstruc


;=============================================
;= System Objects Definition
;=============================================

struc sysObject
.name:	resb 4
.version: resb 2
.class:	  resw 1
.more:	  resd 2
endstruc

%macro mkSysObj 4-6 0,0
	db %1
	db %2,%3
	dw %4
	dd %5,%6
%endmacro

%define SO_NONE 0
%define SO_DATA 1
%define SO_OBJECT 2
%define SO_CLASS 3
	
%macro sysAddService 1
%endmacro