;; -*- asm -*-
;; This is bootsector for SOS starting.
;;	The read loop is a bit too simple (it tries to load the whole
;;	block at once instead of trying each sector separately. This
;;	might be a trouble if errors are frequent (on floppies)

	
bits 16
org 0x7c00

start:			jmp Boot	; should be 3 bytes ;)

;; Informations table, reserved fields are to be set by mksfs.
	
signature:		db 'SFSboot',0
sectors_per_track:	db 0 ; setup by mksfs
heads:			db 0 ; number of heads on the disk
drive_number:		db 0 ; drive number (bios compliant)
reserved:		dw 0 ; number of sectors reserved for boot system
vMaj:			db 0
vMin:			db 1
			dw 0

SOS_cylinder		db 0
SOS_head		db 0
SOS_sector		db 0
SOS_size		db 0

cfg_cylinder		db 0
cfg_head		db 0
cfg_sector		db 0
cfg_size		db 0

start_ptr		dw 0	; what's the initial ip value?
			dw 0x800 ;  and the initial cs value ...
	
BootCode:

BootDisk	db 0	; the unit we REALLY booted from
MaxHead		db 0	
Maxsector	db 0
Maxcylinder	db 0	; and some infos we got from it ...

row		db 20	;
readcount	db 3
LoadMsg: db 'Loading SOS',0
FailMsg: db ' Failure =(',0
OkayMsg: db ' Load ok =)',0
Display:
;; Displays a 12 bytes string on the screen. A row counter is incremented.
;; Takes its string from es:bp as required by the bios.
;; spills ax-dx
	mov ax,0x1300	; write a string without attributes
	mov bx,0x0007	; page=0, attributes is lgrey/black.
	mov dl,1	; first colum (forced)
	mov dh,[row]
	inc byte [row]
	mov cx,12
	int 0x10
	
	ret

Boot:

	cli
.init:
	xor ax,ax	; force ds=ss=0 (we could be at 07c0:0 !)
	mov ds,ax
	mov ss,ax
	mov es,ax
	mov sp,0x7c00	; stack grows downward from the boot sector.
.detect:
	mov [BootDisk],dl ; a trick from v2os ;)
	mov ah,8
	int 0x13	; get infos about the bootdrive
	mov [Maxsector], cx ; stores maxcylinder & maxsector.
	mov [MaxHead],dh
	sti
	
	mov ah,0
	int 0x13	; reset the bootdrive.
.display:
	mov bp,LoadMsg
	call Display

.readloop
	mov dl,[BootDisk]	;reading the SOS
	mov dh,[SOS_head]
	mov cl,[SOS_sector]
	mov ch,[SOS_cylinder]
	mov al,[SOS_size]
	mov ah,02
	mov bx,0x800		; SOS target address.
	int 0x13		; read it !

	jnc .loaded

	mov ah,0
	int 0x13
	
	dec byte [readcount]
	jne .readloop

	mov bp,FailMsg
	call Display
	hlt

.loaded:
	mov bp,OkayMsg
	call Display
; initializing SOS ...
	mov bx,start_ptr
	jmp far [bx]		; and launches the loaded system.
	