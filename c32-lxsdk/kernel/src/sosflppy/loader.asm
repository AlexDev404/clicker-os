; Hey, emacs, this is -*- asm -*-
;/******************************************************************
;/
;/ ****     ****   ****  ******  ****** ******
;/  **     **  ** **  **  **  **  **     **  **
;/  **     ** *** **  **  **  **  **     **  starting & initialising
;/  **     *** ** ******  **  **  ****   *****       
;/  **  ** **  ** **  **  **  **  **     **  **
;/ ******   ****  **  ** ******  ****** **** **
;/       Last Revision:	2 february 2000 - load the kernel file.
;/******************************************************************
;;; This is version 0.2 of the Small Operating System
;;; The purpose is to start a file (kernel) in Protected mode so
;;; that this kernel doesn't have to worry about multiple mode or 
;;;  such weirdness...
;;; 
;;; By the by, the S.O.S. will also give the kernel a few basic-
;;; purpose functions dependant of the architecture (such as picking
;;; a file in the Small File System (SFS) or output streams on one
;;;  of supported console.
;;;
;;; In fact, SOS is a kind of BIOS-extension that make the boot
;;; process more convivial to a 32bit COFF kernel
;;;*****************************************************************

global EXCSTACK,kernel
VIRTUALSTACKSIZE	equ 0x0100 ; v86 got a 512bytes stack
REALSTACKSIZE		equ 0x0100 ; so does the real-mode
EXCEPTSTACKSIZE		equ 0x0100 ; exception got a 1K stack
SYSTACK			equ 0x1000 ; so does kernel

%include "global.ash"		; get global macros/structures
%include "sos.ash"		; get sos api defs
%include "loader.ash"		; get specific macros/structures

%define __PARANOIA__
		
;;==================================================================
;; DEFINING SEGMENTS
;;==================================================================

;; SOS INITIALISED DATAS & DATASTRUCTURES
SEGMENT SOSDATA align=16 public class=data
datastart:	
;; SOS INITIALISATION/RESTORATION CODE
SEGMENT code_16 align=16 public use16 class=code
codestart:	
;; SOS 32bits API FUNCTIONS
SEGMENT SOS32 align=16 public use32 class=code
sos32start:	
;; SOS UNINITIALISED DATAS
SEGMENT SOSBSS align=16 public class=bss
bsstart:	
;; STACKS,etc
SEGMENT CODEEND align=16 stack class=stack
stackstart:	

NODEBUGATALL
%define __LOADER_ASM__


;==================================================================
;==    32-bit & OS datas...
;==================================================================
%include "sosdata.asm"
%include "sos32.asm"
NODEBUGATALL
SEGMENT code_16
;;BITS 16
;; 	assume CS:code_16,DS:code_16,SS:code_16	
;; --------- LOCAL DATAS -----------------------------
OldInt1Bh 	dd 0			; old CTRL-BREAK code
dosidt:	  	mk_IAtblreg (256*4-1),0 ; the "MSDOS idtr"
msgdetect 	db 'S.O.S. v '
		db '0'+SOS_VERSION_MAJOR
		db '.','0'+SOS_VERSION_MINOR,'$'
unknownhost 	db 'Unknown host',7,'$'
msgnovga 	db 'VGA required',7,'$'
cfgerror	db 'Bad Config File',7,'$'
loaderror	db 'Load Error',7,'$'
sizeError	db 'Kernel too big (>64Ko)',7,'$'
cfgfile		db 'kernell.cfg',0

loadmsg1	db 'Loading kernel ...$'
loadmsg2	db 'Loading image ...$'	
		
NULLINT: hlt			; back from a v86 interrupt

%include "lowlevel.asm"
	
ReadConfig:	
;==================================================================
;== ReadConfig
;== Open and reads the configuration-file (i.e. kernel.cfg)
;== When we're done, the header will be stored into kinit_header
;== We will use the de-facto lost memory 0x07c0:0000 (boot) to
;== temporary store the block before we extract infos and store
;== them in proper place.
;=================================================================
;; 		Assume ds:code_16
;---> 1. Read out the sector in buffer memory <------------------
	push word 1		; logical #0 was boot, #1 is kernel.cfg
	push word 0x07c0
	push word 0
	call ReadSector
        add sp,6
	
;---> 2. copy the header from the buffer to its right place <----
	mov cx,kinit_header_size
	push ds
	push es
	mov ax,ds
	mov es,ax
	mov ax,0x7c0
	mov ds,ax
	mov si,0
        mov di,Config wrt SOSDATA
	rep movsb
	pop es
	pop ds
	

;---> 3. Check version for config file <------------------------
        mov bx,Config wrt SOSDATA

	with bx,kinit_header
	check dword,.id,0x67664343       ;check magic
	jne Cfg@Error
	check word,.Cfv,256*SOS_VERSION_MAJOR+SOS_VERSION_MINOR
		      ;check file version
	jne Cfg@Error			
%ifdef __IN_KERNELL__
	cmp member(0).Knv,vKernell	;Check the version of the loaded
	ja  Cfg@Error			;kernel is enough for the config file
%endif
;---> 4. Transfer flags. <-----------------------------------------
%ifdef __PAGING__
	test member(0).Flags,2
	setne [PG_Flag]
%endif
	endwith
 
	
	ret
;---> !!ERROR!! <--------------------------------------------------
Cfg@Error:
;; 	Assume ds:code_16
	mov ax,cs
	mov ds,ax
        mov dx,cfgerror
	jmp error



CheckVga:	
;==================================================================
;     CheckVga: checks we got a VGA display
;==================================================================
	mov ax,1A00h    ;Function "info on mode-checkvga"
	xor bx,bx       ;bx is the target register
	int 10h         ;call to vga bios
	cmp al,1Ah      ;is the bios vga ??
	jne short NoVga
	cmp bl,7        ;and the screen ??
	jb  short NoVga
	cmp bl,12
	ja  short NoVga
	mov ax,0x0003		; Set VGA 80x25 text mode
	int 0x10
%ifdef __T__
	mov dx,0x3c0		; if we are on a VGA display, ensure
	mov al,31h		; that OVERSCAN color control will be
	out dx,al		; synchronised
	inc dx
	in al,dx		;-)
	dec dx
%endif
	ret
	
NoVga:  mov dx,msgnovga
	jmp error       ;*/


CheckProcessor:	
;===================================================================
;     CHECKPROCESSOR: check the processor is a 80386 or better
;	if not, an error exit occurs.
;===================================================================
	pushf           ;       +
	xor ah,ah
	push ax         ;        +
	popf            ; FLAG+.NT:=0; FLAGS.IOPL:=0
	pushf
	pop ax          ; AX:=FLAGS
	and ah,0F0h     ; if (FLAG.NT==1 and FLAG.IOPL==3 and FLAG.??==1)
	cmp ah,0F0h
	je short No386
	mov ah,0F0h
	push ax         ;        +
	popf            ;       +
	pushf           ;        +
	pop ax          ;       +
	and ah,0F0h
	je short No386
	popf
	ret
No386:  jmp error       ;*/


DetectHost:	
;==================================================================
;/     DetectHost:     Looks what king of system started us.
;/      i.e. which host do we use (XMS,VCPI,...)
;; codes: AL= 'R'-> raw mode
;;	  AL= 'X'-> xms mode  (will not be supported in boot mode)
;;	  AL= 'V'-> vcpi mode (not yet implemented)
;;	  AL= 'D'-> dpmi mode (will never be supported)
;==================================================================
;----> DETECTION DU MODE VIRTUEL <-------------------------------------------
	smsw ax         ;lit le mot d'‚tat machine
	test al,1       ;CR0.PE==1 ?
	jne short vmdetected
;----> MODE REEL DETECTE <--------------------------------------------------
%ifdef __XMS_SUPPORT__
	xmsdetect:
	MUX 4300h       ; detect some XMS manager
	cmp al,128
	jne flatdetect

	MUX 4310h       ; demander l'adresse du gestionnaire XMS
	mov [xmscall wrt SOSDATA],bx
	mov [(xmscall+2) wrt SOSDATA],es
	mov al,'X'		; we got XMS host
	ret
%endif
flatdetect:
	mov al,'R'		; we got RAW host
	ret
;----> MODE VIRTUEL DETECTE <-----------------------------------------------
vmdetected:
	jmp detectvcpi



datainit:
;;==================================================================
;; Initialize load-dependent variables
;; assumes ES=PSP (hasn't change since init)
;; assumes ostss is the first one and the location for tss are
;; near each other.
	push es
;;-----[1]- Initialize linear pointers -----------------------------
;; fills the SOSptr structure with the position of the loaded code.
	mov di,_sosbase wrt SOSDATA
	with di,SOSptr
	mov eax,code_16
	shl eax,4
	store eax,.code16a	;code16a = SOS16 linear address
	mov ebx,CODEEND		; kernel-load linear address
	shl ebx,4
	add ebx,kernel
	store ebx,.kernelbase	; -> ebx
	mov dat(_lomembase),ebx	; for now, also base of free memory
	mov eax,SOSDATA
	shl eax,4
	store eax,.sosbase
	add [gdtr+IAtblreg.base],eax ; aligner GDTR !!
;	movzx eax,word[es:2]	; extract end of memory allocated
; 	shl eax,4
	mov eax,0xa0000
	store eax,.lomemtop
	endwith
;;-----[1b]- some data (the console) are absolutes ----------------
;; Those datas are relocated to be offset in the Kernel segments.
	sub dat(DefaultConsole),ebx
	sub dat(DefaultConsole+4),ebx
;;-----[2]- Initialize kernel task --------------------------------
	
	push ds
	pop es
	mov di,ostss wrt SOSDATA ; wipes all stupid datas
	push di
	mov cx,(no_more_tss - ostss)/2 ; wipe ostss and friends
	xor ax,ax
	rep stosw
;;----- Set KernelTss in a clean state.----------------------------
	pop di
	mov dword[ESP0+di],EXCSTACK-kernel
	mov byte[EFLG+di],2
        mov word[_SS0+di],S_dataos
;;-----[END]--------------------------------------------------------
	pop es
	ret

	
DefineGdt:	
;===================================================================
;==     DefineGdt:      Relocate BASE pointers of GDT
;==
;===================================================================
;;;---> 1. Initialising <-------------------------------------------
	xor eax,eax
	mov esi,_sosbase wrt SOSDATA
	xchg [si+SOSptr.lomembase],eax
	push eax		; preserve old value for lomembase
	xor ebx,ebx
	mov di,codeos		; si=GDT (except 1st entry)
	mov dx,basevector
	mov cx,initvector+0x0800; ensure termination.
	
.loop:	mov bl,3		; select the base segment to add
	and bl,dl		; from the lowest bibit of basevector
	mov eax,[esi+ebx*4]
	test cl,1		; check if the given value has to be
	je .correct		; corrected or not
	add eax,bsstart wrt SOSDATA
.correct:
	add [di+IAdesc.baslo],ax ; note that we couldnt go further
	bswap eax		  ; than 16Mo! (so we needn't to 
	adc [di+IAdesc.basme],ah ; change basehi ;-)
	
	add di,BYTE 8		; NeXTSTeP
	shr dx,2
	shr cl,1
	dec ch
	jne .loop

	pop dword[_lomembase wrt SOSDATA]		
        ret

check_adjust:		
	mov cx,ds
	mov ax,dx
	shr ax,4
	add ax,cx
	test dx,0x000f
	je .noadjust
	inc ax
.noadjust:
	xor dx,dx		

	mov ds,ax		; ready to copy datas from file to ds:dx
	mov bp,ax
	ret
	
SFSload:
;; =================================================================
;; Loads a "SFS"-like file.
;; note that ALLOC should ALWAYS be a multiple of 16 !
;; si = pointer to the SFSheader(where should it go),
;; dx is load position 
;; bx = first logical sector
;; cx returns the allocated size.
;; =================================================================
	push es
	push bx
	push dx
	mov dx,si

	read2buffer bx
;        buffer2mem SFSheader_size,0,dx
	pusha
        mov cx,SFSheader_size
        mov di,dx
        mov si,0

	call _buff2mem
	popa


	pop dx
	push ds
	push si
	with si,SFSheader

	load edi,.lsize		; edi = amount remaining for loading
	load esi,.alloc
	sub esi,edi		; esi = amount remaining for wiping.

	call check_adjust
	
		
;; --> read the datas remaining in the buffer .
	xor eax,eax
	mov ah,2
	sub ax,SFSheader_size
	cmp edi,eax
	ja .flushall
	mov eax,edi		; all the bytes we need are in the buffer.
.flushall:	
	
	buffer2mem ax,SFSheader_size,dx
	sub edi, eax
	jne .goon
	jmp .wipeready
.goon:	
	add dx,ax		; we're sure we won't overflow.

	call check_adjust

;----> datas loading <--------------------	
	xor ecx,ecx
	inc bx
.loadloop:
	mov cx,512
	cmp edi,ecx
	jb .loadlast
	sub edi,ecx

	read2buffer bx
	buffer2mem 512,0,dx
	inc bx
	
	jc .error
	add bp,0x20
	mov ds,bp
	jmp short .loadloop
.loadlast:
	mov cx,di
	jcxz .wipeready
	read2buffer bx
	buffer2mem cx,0,dx
	
	shr di,4


;----> bss wiping <-----------------------
.wipeready:
	mov ax,ds
	add ax,di
	mov es,ax
	mov dx,ax
	xor di,di
	xor ax,ax


.wipeloop:
	mov ebx,0x10000
	cmp esi,ebx
	jb .wipelast
	mov cx,0x8000
	rep stosw
	sub esi,ebx
	add dx,0x1000
	mov es,dx
	jmp .wipeloop

.wipelast:
	mov ecx,esi
	jcxz .wipedone
	shr ecx,1
	rep stosw

.wipedone:
	pop si
	pop ds			; retrieve "natural" segment.
	load ecx,.alloc
	endwith
	pop bx
	pop es
	ret
.error:
	push ss
	pop ds
	mov dx,sizeError wrt SOSDATA
	jmp error

LoadFiles:
;; =================================================================
;; Load the Kernel image and the FileSystem image. those filenames
;; are given in the kernel file.
;; This assumes the KCFG file has been read already and DS=SOSDATA
;; =================================================================
	mov di,Config wrt SOSDATA
	with di,kinit_header
	load ax,.Flags		; is there a disk image to load ?
	test ax,KFLG_DISKIMG
	mov ax,0
	jz .skipopen

	mov ax,[di+kinit_header.diskimg]    ; get the sector number 
.skipopen:	
	push ax			; we'll use that handle later
	mov ax,[di+kinit_header.kername]    ; open the kernel
.kernel:
	endwith
        pusha
	message loadmsg1 wrt SOSDATA	
        popa
;; ---> Reading header (mainly the A.OUT header) <------------------
	xor ecx,ecx
	mov bx,ax			; handle -> bx
	mov si,kernhead wrt SOSDATA	; header -> kernelhead (BSS)
	mov dx,kernel wrt SOSDATA	; raw data -> kernel
	call SFSload		; DATAS & TEXT LOAD
;; ---> Computes Kernel size and Set Entry point <------------------
	with si,SFSheader
	xor eax,eax		; clears high-32 bits of eax
	load eax,.entry
	mov dat(entry),eax	; modify entrypoint
	mov dat(diskImage),ecx	; sets diskimage position
	add dat(_lomembase),ecx	; adjust free mem base
	endwith

	
;; ---> Load the diskimage (dummy place it just after) -------------
;; * loading the kernel sets diskImage=sizeof(kernel).
	message loadmsg2 wrt SOSDATA
	
	pop bx			; get the .image handle back
	push ds
	xor si,si		; DiskImage is loaded just after the
	mov ax,ds		; Kernel, aligned on 16 bytes bound.
	add ecx,kernel wrt SOSDATA
	shr ecx,4		; The filestructure is kept:
	add cx,ax		; 0-F:	SFS header
	mov ds,cx		; 10-??:raw datas.
	mov dx,SFSheader_size
	or bx,bx		; should we try to load it ?
	jz .nodisk
	call SFSload
	jmp short .exit
.nodisk:
	mov dword dat(diskImage),0	; diskimage is NIL when no diskimage.
.exit:	
	pop ds
	add ecx,SFSheader_size
	add dat(_lomembase),ecx
	ret
;=============================================================================
;==   Hardware Restore  -- reinit the stuffs the kernel could forget.
;=============================================================================

hardware_restore:
	cli
	mov al,0x36	; restores the 18.2 Hz freq. for IRQ0...
	out 0x43,al
	mov al,0xff
	out 0x40,al
	mov al,0xff
	out 0x40,al
	sti
	ret


;=============================================================================
;==     START16:        Initiating tests before moving to PMODE.
;==
;=============================================================================
..start:	

;------> INITIALIZES SEGMENTS REGISTERS <---------------------------------
	cli
	mov sp,stack16e wrt SOSDATA ; ALL DATAS ARE RELATIVES TO
	mov ax,SOSDATA		; SOSDATA SEGMENT !!
	mov ds,ax
	mov ss,ax
	sti
	mov bx,reloctable
	;; PERFORMS SOME RUNTIME RELOCS
	mov eax,kernel wrt SOSDATA
	mov dx,nbreloc
relocloop:
	mov si,[bx]		; get adress of pointer to relocate
	mov cx,[bx+2]		; and the number of item to align
relocinner:
	sub [si],eax		; perform relocation
	add si,BYTE 4
	loop relocinner
	add bx,BYTE 4		; next item
	dec dx
	jne relocloop
	;; PERFORMS 16BITS relocation	sub dat(finit@1.reloc0),ax
;----> Check the system state <-------------------------
	call CheckVga		; check vga display
	mov dx,fmsg1 wrt SOSDATA
	call CheckProcessor	; check 386 or better
	mov dx,fmsg2 wrt SOSDATA
;----> Checks the CPU hardware <-------------------------
	call datainit		; initialize pointers
	message msgdetect wrt SOSDATA
	call DetectHost
	push ax			; keep the host's signature
	mov [host wrt SOSDATA],al
	call ReadConfig		; read the config file
	call LoadFiles		; read kernel & diskimage
	call DefineGdt		; sets the GDT
	pop ax
	mov di,Config wrt SOSDATA
	with di,kinit_header
	load bx,.Flags		; is there a disk image to load ?
	test bx,KFLG_OLDCRT
	jne .skip_premarker
	endwith
%ifdef __DEBUG_MAJOR__
	premarker
%endif
.skip_premarker:
	marker GREEN
	
%ifdef __XMS_SUPPORT__
	cmp al,'X'          ; Check Host's signature
	jne .01
	jmp initxms
.01:
%endif
%ifdef __VCPI_SUPPORT__
	cmp al,'V'
	je initvcpi
%endif
	cmp al,'R'
	jne .02
	jmp initflat
.02:
;-----< DISPLAYS A ERROR MESSAGE >------------------------------------------
	mov dx,unknownhost wrt SOSDATA
error:  message dx
	hlt
	
%ifdef __XMS_SUPPORT__
%include "hosts/xms.asm"
%endif
%include "hosts/flat.asm"
%include "hosts/vcpi.asm"

SEGMENT CODEEND
oldIrqm21:	
	 resb 1
oldIrqmA1:	
	 resb 1
		
	resw REALSTACKSIZE	; real mode stack (256 words)
stack16e:            
	resw VIRTUALSTACKSIZE	; virtual mode stack
vstack:
retoff:	resw 1			; trick to end a virtual call:	
retseg:	resw 1			; return addres & flags on base
retflg:	resw 1			; of stack

	;; 	CODEEND segment para public 'XYZXYZXYZ' use32 
	alignb 4
exstk:	
	resd EXCEPTSTACKSIZE	; exceptions stack (kernel mode)
EXCSTACK:			; (EXCSTACK=top of exstack)
stack32:	
	 resd SYSTACK		; kernel stack (kernel mode)
endstack:	
	resd 1
	resd 1			; ss:0xfffffff4 = sysGlocals
	resd 1			; ss:0xfffffff8 = errno
	resd 1			; ss:0xfffffffc = stack offset (here 0)
alignb 4096
kernel:				; you'll start with the kernel here
OLDIM21			equ oldIrqm21 - kernel
OLDIMA1			equ oldIrqmA1 - kernel

