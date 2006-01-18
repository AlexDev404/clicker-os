; Clicker S.O.S. system -- -*- asm -*-
%include "gdt.ash"

%ifdef __LOADER_ASM__		
global dummy,codeos,dataos,zeroos,v86tsk,coderl,datarl,tssker,mailos,trashs
;; global gdtr,idtr,ldtr		
%endif


%ifdef __LOADER_ASM__

FLAGS32	equ IA_PRESENT+IA_GRANULARITY+IA_BIG
FLAGS16 equ IA_PRESENT

;; =================================================================
;; GLOBAL DESCRIPTORS TABLE:
;; WARNING, the descriptors of the GDT will have to be aligned with
;; segments at runtime!
;; -----------------------------------------------------------------
;; The available descriptors are
;; * one huge code and huge data pair starting with the KernelImage
;; * one huge data mapping real addresses (useful for video :-)
;; * 16-bits code & datas for realmode come back
;; * a tss for kernel and a trash tss (for switching)
;; =================================================================
dummy:	make_IAdesc 0,0,IA_PRESENT                              ;no align
codeos:	make_IAdesc 0,0xFFFFFF,IA_CODESEG+IAC_READABLE+FLAGS32 ; align on Kernel
dataos:	make_IAdesc 0,0xFFFFFF,IA_DATASEG+IAD_WRITABLE+FLAGS32 ; align on kernel
zeroos:	make_IAdesc 0,0xFFFFFF,IA_DATASEG+IAD_WRITABLE+FLAGS32 ; no align
stakos:	make_IAdesc 0,0,IA_DATASEG+IAD_WRITABLE+FLAGS32
coderl:	make_IAdesc 0,0xFFFF,IA_CODESEG+IAC_READABLE+FLAGS16 ; align on CODE_16
datarl:	make_IAdesc 0,0xFFFF,IA_DATASEG+IAD_WRITABLE+FLAGS16 ; align on SOSDATA
tssker:	mk_IAdesc tsskersize,0,0,0x89,0x00,0
trashs:	mk_IAdesc inteltss_size,0,0,0x89,0,0

;tssker:	mk_IAdesc tsskersize,ostss,0,0x89,0x00,0    ; align on BSS!
;trashs:	mk_IAdesc inteltss_size,trashtss,0,0x89,0x00,0 ; align on BSS!
hosts:	make_IAdesc 0,0,0
	make_IAdesc 0,0,0
	make_IAdesc 0,0,0
	make_IAdesc 0,0,0
	make_IAdesc 0,0,0
%endif

;;==================================================================
;; GDTRELOCATING bits
;; this bitstream defines which segment should be used to relocate
;; the entries of gdt.
;; Note that only the entries from 0x08 to 0x40 will be so relocated
;; The basevector contains 8 bibits (00:+SOSDATA,01:+CODE_16,
;; 10:	+kernel,  11:	no relocations)
;; moreover, you got a initvector of 8 bits that tells if the given
;; value has to be corrected (i.e. for BSS datas)
;;==================================================================
;; basevector = 0000.0001.1111.1010  | initvector = 11000000
;; note that, because of internal structure for relocating fct,
;; _sosbase, _code16a, _kernelbase and _lomembase shouldn't be moved.
;;==================================================================
basevector equ 0x01FA
initvector equ 0xC0

_flat_ equ 54414C46h    ;"string" FLAT
_dpmi_ equ 494D5044h
_vcpi_ equ 49504356h
_xms__ equ 20534D58h

	




