;===-*- asm -*-=====================================================
;== This is the FLAT-HOST initialiser.                            ==
;==								  ==
;== Last revision: 25 dec. 1998: Bug fixed: page-boundary aligned ==
;== HIMEM caused illegal alias (last page was present for PAGER n ==
;== absent for MEMMAP, which caused first ask for memory to over- ==
;== -write it)	                                                  ==
;== 6 mar. 2001: restored the "PG" bit clear at exit.             ==
;== 15 jun 2001: all interrupts (but keyboard and timer) masked   ==
;===================================================================
global entry
SEGMENT code_16
	;; BITS 16				; 

%include "lowlevel.ash"
	
initflat:                               
;==================================================================
;== Initialisation: Prepare the jump to Protected mode.
;== Low free memory and program pointers set by caller
;== assumes ds=SOSDATA
;==================================================================
	mov dx,fmsg0		; is in SOSDATA ;-)
	message dx
	cli

	xor eax,eax
	mov es,ax
;------> 1. initialize memory pointers   <-------------------------
;	 in RAW model, we can assume all  high memory is available
        mov dword dat(_himembase),0x100000
	mov ah,88h
	int 15h
	shl eax,10              ;change Kb size into bytesize
	add eax,100000h         ;and computes the last valid address
	mov dat(_himemtop),eax	; WE STORES ABSOLUTES LINEAR ADRESS!
;-----> 1.a. Allows Huges addresses formation <---------------------
	call F_Enable_A20
;-----> 2. disable CTRL-BREAK (so we can use virtual mode) <--------
finit@1:
;	eax==_himemtop >>>> HERE BRANCH END OF XMSINIT BACK <<<
;	es==0x0000
        mov dat(_maxhimem),eax       ;sets max available memory

	mov eax,[es:0x1B*4]		; eax=old int. vector for
	mov dat(OldInt1Bh),eax		; Control-break
	mov word [es:0x1B*4],NULLINT
	mov [es:0x1B*4+2],cs
;-----> 3. Prepare Paging <-----------------------------------------
%ifdef __PAGING__
	call F_Enable_Paging	;return: ecx=CR0 paging mask
	;; after this call, we got ECX (with 1/0 @ PG)
	;; and EDI points to the PDBR (new cr3 value)
	;; These registers should remain until pmode is enabled
%endif
;-----> 4. go to protected mode <---------------------
	lgdt [gdtr]
	mov eax,cr0
	mov [oldcr0],eax
	or al,1                 ; CR0.PE:=ON
	mov cr0,eax
%ifndef __ESSAI__	
	db 0x66,0x67,0xea	; jmp far S_codeos:fstart32 WRT kernel
.reloc0 dd fstart32 WRT SOSDATA ; << RELOCATE !
	dw S_codeos        
%else
	db 0xea
	dw pmode16essai WRT code_16
	dw S_coderl
%endif
;-----------------------------------------------------------
%ifdef __ESSAI__
pmode16essai:
	mov dx,0x03c0
	mov al,0x31
	out dx,al
	mov al,0x12
	out dx,al
	mov eax,cr0
	and al,0xFE
	mov cr0,eax
	db 0xea
	dw realmode wrt code_16
	dw code_16
%endif

xflat16:
;北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北
;北     exit                                         go back to real mode
;北	This resets RealMode interrupt table (base=0,lenght=256 dwords),
;北	restores the real mode and jumps back to REALMODE routine.
;北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北北
;	ASSUME DS:code_16       ;
	mov ax,S_datarl		;ax = retour16-data
	mov ds,ax		; smaller in 16bits ;-)
	mov es,ax
	lidt [dosidt wrt SOSDATA] ; restores msdos interrupts
%ifdef __PARANOIA__
	%push with
	SAVEOFF
	marker 00,00,20	; deep blue overscan -> back 2 real world
	%pop			; dx,ax modified
%endif
	mov eax,cr0
	and eax,07FFFFFFEh      ;CR0.PE:=OFF ; CR0.PG:=OFF
	mov cr0,eax
	db 0EAh
	dw realmode,code_16      ;JMP code_16:REALMODE (no relocation needed)

truc:   ret

realmode:
;=================================================================
;==     exit
;== This restores a clean state before quitting to host.
;== (this code is executed after we came back to real mode)
;=================================================================
%define __PARANOIA__
%define __DEBUG__
%ifdef __PARANOIA__
	%push with
	SAVEOFF
	marker D_LGREY
	%pop
%endif

	xor ax,ax		; clears 386 segment registers
	mov fs,ax
	mov gs,ax

	mov ax,SOSDATA		; resets data segments
	mov ds,ax
	mov es,ax
	mov ss,ax

	mov eax,dat(OldInt1Bh)	; restores CTRL-BREAK
	mov [fs:0x1B*4],eax

	sti			; enable interrupts

	%push with
	SAVEOFF
	marker D_WHITE		; no more border -> real mode reached.
	%pop

	mov ah,2		; sets the cursor position
	mov bh,0
	mov dx,0x1600
	int 0x10

	mov eax,[oldcr0]
	mov cr0,eax

	marker D_BLACK

	mov ah,9		; signal everything okay
	mov dx,fmsg4 wrt SOSDATA
	message dx
	call hardware_restore

%ifdef __XMS_SUPPORT__
	cmp byte dat(host),'X'
	jne .exit
	jmp uninitxms
%endif
.exit:
	hlt



F_Enable_A20:
;==================================================================
;==     init                     Enable HMA access (real mode)
;== assumes interrupts disabled
;==================================================================
	push ax
	push cx

	call A20@wt		;wait 8042 to be ready

	mov al,0D1h             ;message: writing on port 0x60
	out 64h,al		;sent to COMMAND PORT
	call A20@wt

	mov al,0DFh		;enable 32 bits addresses
	out 60h,al
	call A20@wt

	pop cx
	pop ax
	ret

A20@wt:	xor cx,cx		;WAIT 8042 STATE
A20@00:	in al,64h
	test al,2
	loopne A20@00
	jne A20@01
	ret

A20@01:	add sp,6		;cleans up the stack
	mov ax,code_16
	mov ds,ax
	mov dx,dat(xmsg4)	;error message !
	jmp error


SEGMENT SOS32
	BITS 32


fstart32:
;==================================================================
;== Initialisation:                                       (pmode)
;== Make some initialisations to get a CLEAN protected mode
;==================================================================
%ifdef __PARANOIA__
	%push with
	SAVEOFF
	marker D_WHITE		; will modify eax & edx !!
	%pop
%endif
;*/------> 1. define some selectors <------------------------------
	mov ax,S_dataos ; ax=dataos
	mov ds,ax
	mov es,ax
	mov fs,ax       ; ds,es,fs,ss=os-data segment
	mov ss,ax
	mov ax,S_zeroos ; ax=zeroos
	mov gs,ax       ; gs=zero-based segment
;*/------> 2. initialize stack and interrupt IDT <-----------------
 	lidt [idtr]     ; idtr=0-> force shutdown on errors...
	mov esp,endstack-kernel ; endstack (wrt DataOs)
	and esp,0xfffffffc
	mov dword [esp],':-)-'
	%push with
	SAVEOFF
	marker D_GREEN
	%pop
;*/------> 3. Enable paging if needed <----------------------------
%ifdef __PAGING__
%endif
;*/------> 4. Preparing current task <-----------------------------
fstrt322:

	pushfd
	pop eax
	or ah,030h      ; set IOPL to 3
	and ah,~(0x40)	; NestTask=0
	push eax
	popfd
	marker D_BROWN

	;*/------> 5. Initialise IRQ vectorz <-----------------------------
	in al,21h		; read old mask for masterPIC
	mov [OLDIM21],al	; %ifdef __MASK_IRQ_0_AND_1__
;%	or al,3			; IRQ0 n IRQ1 wont be masked
	mov al,0xf8		; just let IRQ0-2 unmasked.
	out 0x21,al		; %endif
	in al,0A1h		; read old mask for slavePIC
	mov [OLDIMA1],al
	mov al,0xff
	out 0xa1,al
	mov bx,2820h
	call Set8259A		; sets 8259A
;*/------> 6. post - initialization et Main() launching <----------

	mov ax,S_tssker
	ltr ax			; actual task=ostss

	marker D_YELLOW		; keep border yellow while in Pmode
.reloc1:mov eax,_sosbase wrt SOSDATA
.reloc0:mov edx,_SOSexit wrt SOSDATA
	db 0EAh
entry:  dd _exit wrt SOSDATA
;; KERNEL entry point (come back to real mode if no kernel loaded)
	dw S_codeos


%ifdef __IN_KERNEL__
%endif
	
exit2flat:
;==================================================================
;==    BACK 2 REAL MODE:	restore IRQ and jump into 16 bits
;==================================================================
%ifdef __PARANOIA__
	marker D_MAGENTA
%endif
	cli
	mov bx,7008h		; resets IRQ vectorz to BIOS def.
	call Set8259A
        mov al,[OLDIM21]	; resets IRQ mask (seems to be
	out 21h,al		; useful, though)
        mov al,[OLDIMA1]
	out 0A1h,al
	xor ebx,ebx		; clears extended registers
	xor ecx,ecx		; moved here because we need no prefixes
	xor edx,edx		; anymore ;-)
	xor esi,esi
	xor edi,edi
	xor ebp,ebp
        mov esp,stack16e wrt SOSDATA    ; restores a clean stack
	;; x2flt:
%ifdef __PARANOIA__
	marker D_LBLUE
%endif
	db 0EAh
	dd xflat16		; nasm will generate offset of xfl16
	dw S_coderl		; IN ITS OWN SEGMENT (hope so ;-)

