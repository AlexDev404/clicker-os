;;; low level initialization and stuff.
;;; initial release:	pype (from SOS32.asm)

%define OMIT_KINIT_HEADER
%define OMIT_RELOCATION_TABLE
%define __LOADER_ASM__
%include "enhance.ash"
%include "cpu.inc"
%include "sosdata.asm"
%include "sosapi.asm"

section .text
%include "multiboot.asm"
section .text			
_llinit:
	in al,21h		; read old mask for masterPIC
	mov [OLDIM21],al	; %ifdef __MASK_IRQ_0_AND_1__
	mov al,0xf8		; just let IRQ0-2 unmasked.
	out 0x21,al		; %endif
	in al,0A1h		; read old mask for slavePIC
	mov [OLDIMA1],al
	mov al,0xff
	out 0xa1,al
	mov bx,2820h
	call Set8259A

	lgdt [gdtr]
	
	mov eax,_sosbase
	mov edx,_SOSexit

	ret

	
	
;;; SOSAPI expect this symbol to be defined. Since GRUB won't let us
;;; 'return', just hang the machine.
exit2flat:
	cli
	hlt

	
Set8259A:
;[PROC]============================================================
;==            Set 8255A interrupts vectors
;==     Input: Bl= interrupt vector for IRQ0
;==            Bh= interrupt vector for IRQ8
;==================================================================
	push eax
	push edx

	mov al,11h
	out 20h,al      ;ICW1:=__init__		;master
	out 0A0h,al     ;ICW1:=__init__		;slave
	call __wait
	mov al,bl
	out 21h,al      ;ICW2:=irq0slot
	mov al,bh
	out 0A1h,al     ;ICW2:=irq8slot
	call __wait
	mov al,4	;bit 2 set => master recieves on irq 2 
	out 21h,al      ;ICW3:=IRQ2 (Attach)
	mov al,2	;valeur=2 => slave sends to irq 2
	out 0A1h,al     ;ICW3:=IRQ2 (Attach)
	call __wait
;	mov al,1
	mov al,0xd
	out 21h,al      ;ICW4:=IntelEnvironnement
	mov al,9
	out 0A1h,al     ;ICW4:=IntelEnvironnement
	call __wait
	pop edx
	pop eax
	ret

%define __IN_WAIT__
	
__wait:
%ifdef __IN_WAIT__
	in al,21h       ;just a tiny delay to let the bus resting
	in al,0A1h      ;Should be enough on any architecture
%else
	push ecx
	mov ecx,4096
.here:	loop .here
	pop ecx
%endif
	ret



section .bss
OLDIM21:	resb 1
OLDIMA1:	resb 1
	