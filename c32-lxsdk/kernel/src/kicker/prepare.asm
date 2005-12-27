; -*- asm -*- =================================================================
;			CONFIGURATION & STARTUP  
;------------------------------------------------------------------------------
; This component ensures the initialisation of remaining low-level component
; through the _prepare function               
;------------------------------------------------------------------------------
; Initial Release :	 Tasm version
; Last Debug :	Pype -- 03.10.00:in mmfree, used adresses inst. of content for
;				 mmOldp and mmPtr (that's quite bad)
; in .mmfree, the freed section was not aligned on a paragraph boundary.
;   it might cause a heap jam when allocating a zone left less than 16 bytes
;
; Last Change : __OLD_MEMMAP__ flag: the memmap is no more ASM component.
;==============================================================================

;--INCLUDES--------------------------------------------------------------------
%include "global.ash"
%include "sos.ash"
%include "kernel.ash"
;; %include "head/einstein.ash"
extern __start_image
global _prepare
;extern CreateIdt		; 	,_displayInit

section kickdata
;------------------------------------------------------------------------------
; messages
;------------------------------------------------------------------------------
banner:
	SOS_clear
	SOS_gotoxy 0,0
	SOS_color WHITE,BLACK
	db '---==-= Clicker Kernel booting by S.O.S. system ---=--PPP Team 2001--===-=-  -  '
	SOS_color LGREY,BLACK
	SOS_gotoxy 0,1
	db 251,' Protected mode correctly initialized',0x0d
	SOS_anykey
	db 0

INITER7 db 2,79,'MM: Wrong Version',2,7,0
INITER8 db 2,79,'N.E.M. 4 paging',2,7,0
INITER9 db 2,79,'PG: Wrong Version',2,7,0
INITERA db 2,79,'SysHeap Failure',2,7,0

errorMessage sysmem,'Not enough system memory'
errorMessage usermem,'Not enough user memory'
INITOK1		db 251,' Idt initialized',0Dh,0
errorMessage	idtsize,'bad IDT size'
errorMessage	idtmem,'not enough memory for IDT'

INITOK2 db 251,' Gdt initialized',0Dh,0
errorMessage gdtsize,'bad GDT size'
errorMessage gdtmem,'more mem 4 GDT'

;--------- Interrupt offsets Table ----------------------
; system exceptions
intable dd exc0,exc1,exc2,exc3,exc4,exc5,exc6,exc7,exc8,exc9,exca,excb,excc
	dd excd,exce
; unexpected interrupts
%rep 17
	dd int_unexp
%endrep
; hardware interrupts from 0x20 to 0x2f
	dd TIMER,KEYBOARD,irq2,irq3,irq4,irq5,irq6,irq7,irq8,irq9,irqa
	dd irqb,irqc,irqd,irqe,irqf

	dd int_ntsup
	dd int_ntsup
	dd int_ntsup
%rep 13
	dd int_ntsup
%endrep


	
section .text

ConfigGDT:
;=============================================================================
;== ConfigGdt                                                               ==
;== modify the General Descriptor Table according to the request written    ==
;== in the file KERNELL.CFG						    ==
;==-------------------------------------------------------------------------==
;== this assumes the KERNELL.CFG has been checked and that GDT hasn't been  ==
;== moved yet                   					    ==
;== Expects ds:esi = the config file.                                       ==
;=============================================================================
	pushad
	sign 'ConfigGdt:'
;----> 1. Tests <-----------------------------------------------------------
	;; 	with esi,kinit_header
	;; 	movzx eax,word [member(0).tGdt]
Cextern kinit_gdtSize		
	mov eax,[kinit_gdtSize]
	cmp eax,10 		;we at least need 0x0a descriptors
	jb .error0
	cmp eax,8192		;and we cant store more than 64K
	jae .error0
	shl eax,3		;8 octets per entry -> eax = byte size
;----> 2. Allocates some SYSTEM memory for the new table <------------------
	sign 'allocating...'
	cmp eax,GDT_NBDESCR	; check wether the current table is tall enough
	jbe .dontchange		; (would be stupid to move it, then)
	core_SysAlloc eax,.error1,ebx
	jmp .zeroes
	;; 	endwith
;----> R. error while transferring GDT <-----------------------------------
.error0:
	error gdtsize
.error1:
	error gdtmem
;-----> 6b. Sets the system register if no change is needed <--------------
.dontchange:
	sign 'nochange.'
	sgdt [gdtr]
	mov eax,[gdtr+IAtblreg.base]
	sub eax,[code32a]
	mov [gdtbase],eax
	jmp .exit
;----> 4. Zeroes the allocated memory <------------------------------------
.zeroes:
	sign 'wiping...'
	mov ecx,eax		; size
	mov edi,ebx		; position
	push eax		; ---------> on stack
	push edi
	xor eax,eax
	shr ecx,2
	rep stosd		; wiping . . .
;----> 5. Copy the existing descriptors (assume S_HOST haven't been used)<----
	sign 'copying...'
	mov ecx,S_host/4
	mov esi,[_Sptr]
	sub esi,[code32a]
	pop edi
	push edi
	rep movsd
;----> 6. Change the "system registers" and the GDTR. <--------------------
	sign 'changing...'
	pop ebx			; gets the target position back
	mov [gdtbase],ebx
	add ebx,[code32a]
	mov [gdtr+IAtblreg.base],ebx
	pop eax			; gets the size back
	dec eax
	mov [gdtr+IAtblreg.limit],ax
	lgdt [gdtr]
	jmp .exit
;----> 7. Make paranoiacs feel better <------------------------------------
.exit:
	SOS_print _Sapi,INITOK2
	popad
	ret

_prepare:
;=============================================================================
;=  _Start
;=  Initialize system, prepare tables, etc.
;=============================================================================

	mov dword [DbCd],'Init'		;Debug Code "INITialisation"

;---> 1. Print the BOOT banner. <---------------------------------------------
	SOS_print _Sapi,banner

	SOS_env _Sapi,esi

;---> 2. Test the available amount of memory for Kernel <---------------------
		;; 	with esi,kinit_header
	sign 0x0d,'Checking memory...',SOSCODE_WAITKEY
	mov eax,[lomemtop]
	sub eax,[lomembase]
Cextern kinit_LoMemory
Cextern kinit_HiMemory
	cmp eax,[kinit_LoMemory]
	jae .sysmemOk
	error sysmem
.sysmemOk:
	mov eax,[himemtop]
	sub eax,[himembase]
	cmp eax,[kinit_HiMemory]
	jae .usermemOk
	error usermem
;-----> 3. Initialize System Objects <-----------------------------------
.usermemOk:
	sign 'ok.',0x0d
	sign 'GDT:',SOSCODE_WAITKEY
	call ConfigGDT		;configure GDT

	sign 'Creating IDT...',SOSCODE_WAITKEY
	call CreateIdt

	mov dword [DbCd],'iMem'	;Debug Code:	Memory initialisation
	sign 'IDT code ready.',SOSCODE_WAITKEY
	ret


Cglobal setBreakPoints
setBreakPoints:
	push ebp
	mov ebp,esp
	mov eax,[ebp+8]
	add eax,[code32a]
	mov dr0,eax
	mov eax,[ebp+12]
	add eax,[code32a]
	mov dr1,eax
	mov eax,0x00dD0105 ;// check for dword writing.
;; 	mov eax,0x000d0101
	mov dr7,eax
	pop ebp
	ret

%include "interrpt.inc"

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
	;; 	with esi,kinit_header
	;; 	movzx eax,word [member(0).tIdt]
Cextern kinit_idtSize
	mov eax,[kinit_idtSize]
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
	mov edx,[kinit_idtSize]
;; 		movzx edx,word [member(0).tIdt]
;;; 		endwith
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
	pushf
	add ebx,__start_image	; WARNING: assume handlers are within first 64K
	popf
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
	sign 'Idt initialized',SOSCODE_WAITKEY
	popad
	ret

%ifndef __KERNEL_PRESENT__
section .bss	
_excHandlers:	
	resd 0x20
_irqHandlers:
	resd 0x10
%endif
	

section SOS32
%ifdef __KERNEL_PRESENT__
extern processIrq, processIrqa0, processException
extern _excHandlers, _irqHandlers
%else
processIrq:
	SOS_crash Sapi
processIrqa0:
	SOS_crash Sapi
processException:
	SOS_crash Sapi
%endif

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