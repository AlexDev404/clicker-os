; Clicker S.O.S. system -- -*- asm -*-

TSSSIZE equ 128
S_codeos equ 0x08
S_dataos equ 0x10
S_zeroos equ 0x18
S_v86tss equ 0x20
S_coderl equ 0x28
S_datarl equ 0x30
S_tssker equ 0x38
S_trash  equ 0x40
S_host	 equ 0x58

%ifdef __PROCESS__
	tsskersize equ fulltss_size + vregisters_size
%else
	tsskersize equ inteltss_size
%endif
%define GDT_NBDESCR 14

	




