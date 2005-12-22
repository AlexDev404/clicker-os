;;; multiboot.asm
;;; initial release:	 mega-tokyo.community (BareBones)
	
global _loader           ; making entry point visible to linker
extern _prepare          ; mid-level initialization
Cextern start			; (mini)kernel startup
Cglobal multiboot_magic
Cglobal multiboot_struct
global _stack_bottom
	
; setting up the Multiboot header - see GRUB docs for details
MODULEALIGN equ  1<<0                   ; align loaded modules on page boundaries

; If bit 1 in the flags word is set, then information on available memory via 
; at least the mem_* fields of the Multiboot information structure (see Boot 
; information format) must be included. If the boot loader is capable of passing
;  a memory map (the mmap_* fields) and one exists, then it may be included as
; well. 
MEMINFO     equ  1<<1                   ; provide memory map


; If bit 2 in the flags word is set, information about the video mode table 
; (see Boot information format) must be available to the kernel.
VIDEOINFO   equ  1<<2		;  provide video modes info


; If bit 16 in the flags word is set, then the fields at offsets 8-24 in the 
; Multiboot header are valid, and the boot loader should use them instead 
; of the fields in the actual executable header to calculate where to load
; the OS image. This information does not need to be provided if the kernel
; image is in ELF format, but it must be provided if the images is in a.out 
; format or in some other format. Compliant boot loaders must be able to load 
; images that either are in ELF format or contain the load address information
; embedded in the Multiboot header; they may also directly support other 
; executable formats, such as particular a.out variants, but are not required to.
	
ADDRESSOVERRIDE equ  1<<16          ;  read address fields.


	
	
FLAGS       equ  MODULEALIGN | MEMINFO
MAGIC       equ    0x1BADB002           ; 'magic number' lets bootloader find the header
CHECKSUM    equ -(MAGIC + FLAGS)        ; checksum required
section kickdata
MultiBootHeader:
   dd MAGIC
   dd FLAGS
   dd CHECKSUM

%if FLAGS & ADDRESSOVERRIDE
   dd	0			; header_addr
   dd	__start_text_section	; load_addr
   dd	__end_data_section	; load_end_addr
   dd	__bss_end_section	; bss_end_addr
   dd   _loader			; entry_addr
%endif
%if FLAGS & (1<<2)
TEXT_MODE equ 1
GFX_MODE equ 0
   dd   TEXT_MODE		; recommended video mode_type
   dd   80			;  recommended # of columns
   dd   25			;  recommended # of lines
   dd	0			;  recommended bpp if gfx mode.
%endif

	
; reserve initial kernel stack space
;; @option(kicker) STACKSIZE "size (in bytes) of the kicker initializer thread.
extern __stack_bottom
section .text
_loader:
   mov esp, __stack_bottom-16         ; set up the stack
   mov [multiboot_magic],eax	      ; pass Multiboot magic number
   mov [multiboot_struct],ebx         ; pass Multiboot info structure

   call  _llinit                        ; call kernel proper
   call  start

   hlt                    ; halt machine should kernel return

section .bss
multiboot_magic:	resd 1
multiboot_struct:	resd 1 	