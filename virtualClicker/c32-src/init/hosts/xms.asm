;====-*- asm -*-===================================================
;== This is the XMS-HOST initialiser.                            ==
;==								 ==
;== Last revision: 19 july 1998: LomemBase bug corrected.	 ==
;==================================================================
	;; SEGMENT BSS			HANDLEX resw 1xmscall resw 2

SEGMENT code_16
	;; BITS 16
;	assume CS:code_16,DS:CODE32

uninitxms:
;;=================================================================
;; This should sounds strange to place uninit here, but, if we got
;; a stack overflow, it should be nice that 
	mov dx,dat(HANDLEX)
	XMS 0dh			; unlock that handle
	XMS 0ah			; free xms block
;	call hardware_restore
	mov ax,4C00h
	int 21h                 ; exit back to host

	
initxms:
;==================================================================
;== Initialisation: Allocate high memory
;== Low free memory and program pointers set by caller
;== assumes ds=SOSDATA
;== sets    es=0x0000
;==================================================================
;------> Output a initialisation message. <-------------------------
	mov ah,09h
	mov dx,xmsg0 wrt SOSDATA
	int 21h
	xor ax,ax
	mov es,ax
	cli
;------> Get maximal amount of free XMS memory <-------------------
	push si
	WITHXMS
	XMS 08		; Read maximal size (?)
	push ax			;  push maxsize
	mov dx,ax
	XMS 09		; Get the biggest memory block in XMS
	cmp ax,1
	je short xinit@01
	pop ax			; remove maxsize
	mov dx,xmsg3 wrt SOSDATA
	pop si
	jmp error		; whoops :-(
;*/----> Lock that memory block and register it as userfree memory--
xinit@01:
	mov dat(HANDLEX),dx
	XMS 0ch			; Lock eXtended Memory Bloc
	cmp ax,1
	je xinit@02
	pop ax
	XMS 0ah			;error ! free allocated memory
	mov dx,xmsg3 wrt SOSDATA
	pop si
	jmp error
xinit@02:
	movzx eax,dx		; eax = dx*65536+bx = himem address
	shl eax,16
	mov ax,bx		;     = base for high free memory
	mov dat(_himembase),eax
	xor edx,edx
	pop dx			; get maxsize back (given in KO)
	shl edx,10		; edx = size of high free memory
	add eax,edx
	mov dat(_himemtop),eax
;*/----> Open A20 address line <-------------------------------------------/*
	XMS 03
	pop si
	ENDWITHXMS
	cmp ax,1
	mov ax,dat(_himemtop)	; low word of eax has been destroyed
	je finit@1		; by the XMS call, hiword didn't
	mov dx,xmsg4 wrt SOSDATA
	jmp error


