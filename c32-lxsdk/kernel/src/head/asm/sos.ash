;====-*- asm -*-======- sos.ash -==================================
;== Here comes definitions of S.O.S. such as interface structures =
;==================================================================
%define SOS_VERSION_MINOR 2
%define SOS_VERSION_MAJOR 0

BLACK	equ 0
BLUE	equ 1
GREEN	equ 2
CEYLAN	equ 3
RED	equ 4
MAGENTA	equ 5
BROWN	equ 6
LGREY	equ 7
GREY	equ 8
LBLUE	equ 9
LGREEN	equ 10
LCEYLAN	equ 11
LRED	equ 12
LMAGENTA	equ 13
YELLOW	equ 14
WHITE	equ 15
	
;; ================================================================
;; Interfaces: The Kernel get two pointers to such structures which
;; define the available services to SOS. The size and the organisa-
;; -tion of these structures may differ from one version of SOS to
;; another: DO ALWAYS ENSURE YOU GOT THE VERSION YOU WAN'T, both by
;; specifying the version you at least need (in kernel.cfg) and by
;; asking the effective running version with the VER system call.
;; ----------------------------------------------------------------
;; SYSTEM CALLS 0 to 2 may ALWAYS be assumed to be:
;; 00 - exit :  normal exit to SOS.
;; 01 - crash:  emergency exit to SOS.
;; 02 - ver:	SOS version query
;; FUTURE are fields reserved for future extensions and shouldnt be
;;	used in any way. See info/sos.nfo for further infos.
;; ================================================================
struc SOSapi
.exit:	resd 1			; NORMAL EXIT
.crash: resd 1			; EMERGENCY EXIT
.ver:	resd 1			; ASK SOS VERSION
.env:	resd 1			; POINTER TO ENVIRONNEMENT (kernel.cfg)
.map:	resd 1			; MAP A FILE IN MEMORY
.show:	resd 1			; SHOW A CONSOLE
.print:	resd 1			; PRINT OUT SOME TEXT
.FUTURE:resd 1
endstruc

struc SOSptr
.sosbase:	resd 1		; base for SOS 16bits datas (base of GDT)
.code16a:	resd 1		; base for SOS 16bits segments
.kernelbase:	resd 1		; base for KERNEL flat segments.
.lomembase:	resd 1		; start of SYSTEM-AVAILABLE memory
.lomemtop:	resd 1		; end of SYSTEM-AVAILABLE memory
.himembase:	resd 1		; start of USER-AVAILABLE memory
.himemtop:	resd 1		; end of USER-AVAILABLE memory
.maxhimem:	resd 1		; total amount of available PHYSICAL mem
endstruc


;; --------------------------------------------------
;; copy SOS table into kernel'address space.
%macro SOS_copytables 2
	mov esi,eax
	mov edi,%2
	mov ecx,SOSptr_size
	rep movsb
	mov esi,edx
	mov edi,%1
	mov ecx,SOSapi_size
	rep movsb
%endmacro
	
;;----------------------------------------------------
;; Check if we got requested version of SOS.
;; ZERO flag will be set if we got the right version
;; the parameter is the address of SOSapi (or a copy)
%macro SOS_checkver 1
	call [%1+SOSapi.ver]
	cmp ah,SOS_VERSION_MAJOR
	jne ..@badversion
	cmp al,SOS_VERSION_MINOR
..@badversion:
%endmacro

;; ------------------------------------------------------
;; Displays a message on the console.
;; SOS_print api,message offset
%macro SOS_print 2
	save esi
	mov esi,%2
	call [%1+SOSapi.print]
	restore esi
%endmacro

;; -------------------------------------------------------
;; Get the position (and size) of a file. Note that ALL
;; filenames should be 8 bytes (even if shorter).
;; SOS_map api,filename offset
%macro SOS_map 2
	save edx
	mov edx,%2
	call [%1+SOSapi.map]
	restore edx
%endmacro

;; -------------------------------------------------------
;; stores in %2 the pointer to the KERNEL.CFG file
%macro SOS_env 2
	mov %2,[%1+SOSapi.env]
%endmacro
	
%macro SOS_exit 1
	jmp [%1+SOSapi.exit]
%endmacro

%macro SOS_crash 1
	jmp [%1+SOSapi.crash]
%endmacro
	
;; ------------------------------------------------------
;; SOS_print codes. only put here for information purpose
;; they may be used as-is in messages.
%define SOSCODE_SWITCHCON 0x0E	; select another console temporary
%define SOSCODE_CLEARCON 0x0C	; FORM FEED: clear console
%define SOSCODE_RETURN	 0x0D	; CARRIAGE RETURN
%define SOSCODE_WAITKEY	 0x17	; is a symbol with something
				;; looking like a key and a double arrow.
%define SOSCODE_FORCEASCII 0x01
%define SOSCODE_SETCOLOR 0x02
%define SOSCODE_GOTOXY	 0x03

%define SOSCODE_UP 0x18
%define SOSCODE_DN 0x19
%define SOSCODE_RG 0x1A
%define SOSCODE_LF 0x1B
	
%define UNIXCODE_RETURN  0x0A
%define UNIXCODE_BACKSPACE 0x08

%macro SOS_clear 0
	db SOSCODE_CLEARCON
%endmacro
%macro SOS_color 2		; foreground - background
	db SOSCODE_SETCOLOR,%1 + 16 * %2
%endmacro
%macro SOS_gotoxy 2		; x - y
	db SOSCODE_GOTOXY,%2,%1	; row - column order is smarter
%endmacro
%macro SOS_ascii 1-*
%rep %0
	db SOSCODE_FORCEASCII,%1
	%rotate 1
%endrep
%endmacro
%macro SOS_anykey 0
	db SOSCODE_WAITKEY
%endmacro

;==================================================================
;== HEADER
;== Structure of config file "KERNELL.CFG" header
;==================================================================
;field  size    description                     from version... 
;__________________________________________________________________  
struc kinit_header 
.id:   	resd 1	;magic (Ccfg)			0.0		0
.Cfv:	resw 1	;Config file version		0.0		4
.Knv:	resw 1	;SOS version			0.1		6
.Flags: resd 1	;Flags				0.1		8
.tGdt:	resw 1	;Gdt size	                not by SOS	C
.tIdt:	resw 1	;Idt size			NSBSOS		E
.mSys:	resd 1	;minimal system (lo) memory	NSBSOS		10
.mUser:	resd 1	;minimal user (hi) memory	NSBSOS		14
.MMv:	resw 1	;Memory Map version		NS		18
.PGv:	resw 1	;version de la pagination	NS		1A
.con:	resd 1	;position de base de la console	NS		1C
.nbCon:	resw 1  ;nombre de consoles possibles	NS		20
	resw 1 	;nombre de s-dlod … charger	NS		22
.fPrg:	resw 6	;Nø du premier programme	NS		24
	      	;				NS		26
	      	;nombre de volumes		NS		28
	       	;position des volumes		NS		2a
	      	;nombre de programmes		NS		2c
	      	;postion des programmes		NS		2e
.kername:	resb 12	; filename for Kernal   0.1		30
.diskimg:	resb 12	; filename SFS image	0.2		3c
	resd 1	;				NS		48
endstruc

struc SFSheader
.magic:	resd 1			; magic (file class)
.lsize:	resd 1			; load-size (bytes to load)
.alloc:	resd 1			; amount of bytes to allocate
.entry:	resd 1			; logical entrypoint
endstruc

struc SFSdirentry
.magic:	resd 1
.name:	resd 2
.pos:	resd 1
.size:	resd 1
endstruc

KMAGIC		equ 'CCfg'
KFLG_PAGING	equ 0x00000002	; is paging needed ?
KFLG_ZKERNEL	equ 0x00000100	; is Kernel file packed ?
KFLG_DISKIMG	equ 0x00000200	; should we load a Disk Image (SFS)
KFLG_OLDCRT	equ 0x00000010  ; is it a 486-like CRT controler ?