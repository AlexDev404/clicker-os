;²-*- asm -*-²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²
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
;²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²

;--INCLUDES--------------------------------------------------------------------
%include "global.ash"
%include "sos.ash"
%include "head/kernel.ash"
%include "head/einstein.ash"

global _prepare
extern CreateIdt		; 	,_displayInit

section .data
;------------------------------------------------------------------------------
; messages
;------------------------------------------------------------------------------
banner:
	SOS_clear
	SOS_gotoxy 0,0
	SOS_color WHITE,BLACK
	db 'úú-ÄÄ-Ä Clicker Kernel booting by S.O.S. system úÄÄ-ÄúPPP Team 2001úÄÄÄÄ-Äú  ú  '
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


INITOK2 db 251,' Gdt initialized',0Dh,0
errorMessage gdtsize,'bad GDT size'
errorMessage gdtmem,'more mem 4 GDT'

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
	with esi,kinit_header
	movzx eax,word [member(0).tGdt]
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
	endwith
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
;±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±
;±±  _Start
;±±  Initialize system, prepare tables, etc.
;±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±

	mov dword [DbCd],'Init'		;Debug Code "INITialisation"

;---> 1. Print the BOOT banner. <---------------------------------------------
	SOS_print _Sapi,banner

	SOS_env _Sapi,esi

;---> 2. Test the available amount of memory for Kernel <---------------------
	with esi,kinit_header
	sign 0x0d,'Checking memory...',SOSCODE_WAITKEY
	mov eax,[lomemtop]
	sub eax,[lomembase]
	cmp eax,[member(0).mSys]
	jae .sysmemOk
	error sysmem
.sysmemOk:
	mov eax,[himemtop]
	sub eax,[himembase]
	cmp eax,[member(0).mUser]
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