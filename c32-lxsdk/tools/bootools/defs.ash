%include "toload.ash"
; toload.ash imports definitions of SOS.EXE analyzis.
; - SOS_TARGET : the segment where we will load SOS.
; - SOS_BLOCKS : the amount of blocks to load
; - SOS_CODESEG: the initial CS value
; - SOS_CODEOFF: the initial IP value
; - SOS_STAKSEG: the initial SS value
; - SOS_STAKOFF: the initial SP value


; The following information is correct for a 1.44M floppy.
; Yes, I'm hard coding this.
SECTORS_PER_TRACK equ 18
HEADS equ 2
CYLINDERS equ 80

; SOS model assumes the Small Operating System begins at sector 1
; of track #2, leaving the whole track #1 to store configuration
; information and multi-boot options.

SOS_START_SECTOR equ SECTORS_PER_TRACK*HEADS

; BIOS loads the boot sector at offset 0 in this segment
BOOTSEG equ 0x07C0