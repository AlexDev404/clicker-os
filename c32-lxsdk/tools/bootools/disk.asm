;; Produces the disk image 
section .data
[org 0]
%include "../../kernel/src/head/asm/sos.ash"
start:
;; Head0 Track0 Sector1 : bootsector
incbin "bootsect.bin"

;; Head0 Track0 Sector2 : kernel.cfg
init_file:
magic db 'CCfg'
version db SOS_VERSION_MINOR, SOS_VERSION_MAJOR,
kernelver db 1,1
flags dd KFLG_PAGING|KFLG_OLDCRT|KFLG_DISKIMG
gdtsize dw 0x60
idtsize dw 0x40
sysmem dd 0x10000
usermem dd 0x100000
memmap db 2,0
paging db 1,0
console dd 0xb8000
nbcon dw 4
resw 7
kernelname:
	dd (kernel-start) / 512
	resd 2
imagename:
	dd (ramdisk-start) / 512
	resd 2
align 512

;; rest of track 0 is unused
resb 34*512

;; Head0 Track1 Sector1 : SOS
sos:
incbin "sos.bin"
align 512
sos_end:

kernel:
incbin "kernel.kof"
align 512
kernel_end:

ramdisk:
incbin "ramdisk.sfs"
align 512
ramdisk_end: