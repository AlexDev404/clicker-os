;****-*- asm -*-**********************************************************
; Structures, exports, constants... defined for using Memory Management **
; Note that those infos are designed to be used INSIDE the memorymanager**
; (the "Einstein" module), and not to be exported to the rest of the    **
; system                                                                **
;-----------------------------------------------------------------------**
;  Initial Release:	PYPE -- 29/08/00:	MemMap			**
;  Last Change:		PYPE -- 06/09/00:	LostZone added		**
;*************************************************************************

; core-Modules readiness

%define __LOST_READY__


; Public definitions
;;; OBSOLETE :	 extern _segGetType,_segGetBase,_segGetSize 



%ifdef __EINSTEIN_ASM__
global getbase,getsize
%else
extern getbase,getsize
%endif
	
%ifdef __MEMMAP_ASM__
Global mmInit,mmSeekPage,mmMarkPage
Global _mmPtr,mmSize,_MemMap,mmOldp
Global mmSeekInfos,MMTable
%else
extern mmInit,mmSeekPage,mmMarkPage
extern _mmPtr,mmSize,_MemMap,mmOldp
extern mmSeekInfos,MMTable
%endif

%ifdef __LOSTZ2_ASM__
global _lzSystem,lzClass,lzInit,LostZn
%else
extern lzClass,lzInit,LostZn
%endif



;==============================================================
; MEMory MAP
;==============================================================
;Constants used inside of the page map. 
UsrUsed equ 0
UsrFree equ 1
SysUsed equ 2
SysFree equ 3

UUmask  equ 0x00000000
UFmask  equ 0x55555555
SUmask  equ 0xaaaaaaaa
SFmask	equ 0xffffffff

mmRefreshing equ 1
mmRefreshNeed equ 2	

;; Structure for system object "MemMap"

struc mmStruct
	resb sysObject_size	; definition of the system object

;;-- Methods ---------------------------------------------------
.mkarea:resd 1		; mark an area of pages.
.seek:	resd 1		; seek for a given type of page.
.mkpage:resd 1		; mark a single page.
.fresh:	resd 1		; refresh internal infos.

;;-- Internal infos --------------------------------------------
.ptr:	resd 1			; base physical position of the map.
.size:	resd 1			; size (in bytes) of the map.
.oldp:	resd 1			; for backward compatibility
.flag:	resd 1			; lock when refreshing.
	
;;-- Seek Hints ------------------------------------------------
.nbpg:	resd 4			; total avl. pages in each class.
.low:	resd 4			; lowest page in each class
.high:	resd 4			; highest page in each class
.last:	resd 4			; last page found in each class


endstruc

;; Structure of a zone descriptor

struc lzZone
.magic:	resd 1
.size:	resd 1
.next:	resd 1
.prev:	resd 1
endstruc
	
;; Structure for system object "LostZone"


	
struc lzStruct
	resb sysObject_size
;; -------> public members <-------------------------------------------------
.first:
.firstmagic:	resd 1		; list head (some extra infos in "prev")
.firstsize:	resd 1		; cell size (always zero)
.list:		resd 1		; the usefull list.
.segment:	resw 1		; segment of the datas
.nbBoxes:	resw 1		; number of boxes (64Ko) to manage.
;; -------> methods <--------------------------------------------------------
.add:		resd 1		; "free" method
.get:		resd 1		; "alloc" method
.refresh:	resd 1		; "refresh infos" method
;; -------> private members <------------------------------------------------
.base:		resd 1		; start of controlled memory in the segment
.task:		resd 1		; "hide" magic (dunno why here)
.fuse:		resd 1		; zone-merging function
.entries:			; start with bloc entries...
endstruc

struc space
.avlPointers	resd 4
.pdbr:		resd 1
.use:		resd 1
.lpdbr:		resd 1
.lfirst:	resd 1
.llast:		resd 1
endstruc