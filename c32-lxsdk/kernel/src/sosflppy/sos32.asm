;=-*- asm -*-========================================================
; This file holds S.O.S. interface with 32 bits mode
; Module: SOS
; initial release: 24/1/2000
; Last change:	PYPE - 29-09-00, movecodes for SOS_print.
;		PYPE - 30-09-00, SOS_show returns DefaultConsole if
;				 invalid console number is given.
;		PYPE - 05-03-01, allows to have more than 'FILE's
;====================================================================

global HexTable,DefaultConsole,diskImage,map
global locate, put, _crash, _map, _print, _show, _exit, _ver
global switchconsole, movecode, waitkey, clearconsole, backward, printcode
global Set8259A


SECTION SOS32
%include "sosapi.ash"
;; ===============================================================
;; HERE COMES FIRST SOME TOOLS/INITDATAS
;; ===============================================================

SOS_CONSOLE_WRAP equ 0x00000fff
	
SOSAPIDATAS:
HexTable db '0123456789ABCDEF'	; Hex table (for PUT)
DefaultConsole:
istruc SOSconsole
	at SOSconsole.base,	dd 0x000B80a0 ; !RELOCATE ME!
	at SOSconsole.limit,	dd 0x000B8fa0 ; !RELOCATE ME!
	at SOSconsole.currpos,	dd 0
	at SOSconsole.pitch,	db 160
	at SOSconsole.nbrows,	db 24
	at SOSconsole.color,	db 0x07
iend
currentConsole dd 0
diskImage dd 0			; base address for SFS image
	

locate:
;-------------------------------------------------------------------
; internal -- returns a pointer to SOSAPIDATAS in edx
; of course, this pointer is for the kernel-segments ;-)
	mov edx,SOSAPIDATAS wrt SOSDATA	; RELOCATED in DATAINIT
	ret

pp_offset: dd 0
commands_params: db 0,1,2,2,0,0,0,0
		 db 0,0,0,0,0,0,4,0
_paranoia_print:
	pushad
	push es
	sub esi,5
	mov ax,gs
	mov es,ax
	mov edi,0xb9000
	mov ebx,[pp_offset]
	mov ch,80
.loop:
	xor eax,eax
	lodsb
	cmp cl,0
	jb .testzero
	dec cl
	jmp .skiptestzero
.testzero:
	or al,al
	je .exit
.skiptestzero:
	cmp al,16
	jb .no_command
	mov cl,[commands_params+eax]
.no_command
	push ebx
	push ecx
	call putb
	pop ecx
	pop ebx
	add ebx,4
	dec ch
	jne .loop
.exit:
	mov byte [gs:edi+ebx],' '
	add ebx,2
	cmp ebx,160
	jb .ok
	xor ebx,ebx
.ok:
	mov [pp_offset],ebx

	pop es
	popad
	ret


;°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°
;° Hex Display of accumulator.                      		 °
;° es:edi=display position (for first character)                 °
;° ebx = offset in display area                                  °
;° eax,ecx,edx & ebx will be modified.				 °
;°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°
put:    add edi,ebx		;putb: hex display of AL content
	movzx ecx,cl
.put:   xor ebx,ebx		;putw: hex display of AX content
	mov bl,al		;putd: hex display of EAX content
	and bl,0Fh
.reloc:	mov bh,[ebx+HexTable wrt SOSDATA]
	mov [es:edi],bh		;ebx    = position (offset)
	shr eax,4		;DS     = dataos ou alias
	dec edi
	dec edi                 ;eax, ecx, edx et ebx modified
	loop .put
	pop edi
	ret

putb:   push edi
	mov cl,2
	inc edi
	inc edi
	jmp short put
putw:   push edi
	mov cl,4
	lea edi,[edi+8]
	jmp short put
putd:   push edi
	mov cl,8
	lea edi,[edi+16]
	jmp short put
	
%push function
%ifndef __DEBUG__
%define __DEBUG__
%define %$DEBUG_FORCED_
%endif

_crash:
;[item:CRH]---------------------------------------------------------
;     The system gonna crash -- emergency exit.
;-------------------------------------------------------------------
.3:     cli
%ifndef __NOKEY__
	in al,0x60               ; wait for a key release.
	cmp al,128
	jb .3
%endif
	mov ah,0		; first the low byte of the address
	mov al,0x0c
	mov dx,0x03D4		; CRTC port
	out dx,ax
	mov ah,0
	inc al
	out dx,ax		; then the high one

	%push with
	SAVEOFF
	marker D_RED		; RED marker
	%pop
%ifndef __NOKEY__
crsh@2: in al,0x60		; wait for a key pressed
	cmp al,128
	ja short crsh@2
%endif

	xor eax,eax		; ! AVOID 16bit regs use !
	mov ax,S_dataos		; reinitializing segment selectors
	mov ds,ax		; (hope they're ok :-) DS=DATAOS
	mov ss,ax		; ensure good task ;)

	mov al,0x18		;
	mov es,ax		; es=ZEROOS (for simpler display)
	mov gs,ax
	mov fs,ax


	mov edi,0x000B8000	; prepare for screen display
	push edi		; hope we got at least 1 of stack
	mov eax,0x07200720	; (and clear the screen)
	mov ecx,80*25/2
	rep stosd
	pop edi
	xor ecx,ecx
crsh@0: mov eax,ebx		;Just show me the error code...
	pos ebx,0,0
	call putd		; (we'll need it for that call, anyway)
	xor ecx,ecx		; displays stack content
	inc ecx
;	add ebp,byte 0x2C
crsh@1: push ecx
	mov eax,[ebp]
	pos ebx,0,ecx
	call putd
	add ebp,byte 4
	pop ecx
	inc ecx
	cmp cl,20
	jb short crsh@1

	xor ecx,ecx		; display a second stack column
;%ifdef __DEBUG_MUCH_MORE__
crsh@4: push ecx
	mov eax,[ebp]
	pos ebx,20,ecx
	call putd
	add ebp,byte 4
	pop ecx
	inc ecx
	cmp cl,20
	jb short crsh@4


	xor ecx,ecx		; and now a third one ...
crsh@5: push ecx
	mov eax,[ebp]
	pos ebx,40,ecx
	call putd
	add ebp,byte 4
	pop ecx
	inc ecx
	cmp cl,20
	jb short crsh@5
;%endif
	;; we should do a jmp _exit ;-)
	marker D_BLACK
	mov ax,ds
	mov es,ax

	jmp short _exit

%ifdef %$DEBUG_FORCED_
%undef __DEBUG__
%endif
%pop

_exit:
;[item:XIT]---------------------------------------------------------
;     exit back to the host's system (return code = eax)
;-------------------------------------------------------------------
	marker 00,20,50	; niceblue -> _exit reached.
	mov ax,S_dataos
	mov ss,ax	; reuse the "normal" stack.
	xor eax,eax
	call _show

%push function
%ifndef __DEBUG__
%define __DEBUG__
%define %$DEBUG_FORCED_
%endif
	marker D_BLACK
%ifdef %$DEBUG_FORCED_
%undef __DEBUG__
%endif
%pop

	clts            ;program using FPU in RealMode will hang otherwise
%ifdef __VCPI_SUPPORT__
	cmp host,_VCPI_
	je exit2vcpi
%endif
	jmp exit2flat		; JMP generates a RELATIVE address
	;; (so we don't have to worry about relocations ;-)

_ver:
;[item:VER]---------------------------------------------------------
;     returns the version of Small Operating System in ax
;	(ah=major, al=minor)
;-------------------------------------------------------------------
	mov ax,SOS_VERSION_MINOR+256*SOS_VERSION_MAJOR
	ret

%push function
%ifndef __DEBUG__
%define __DEBUG__
%define %$DEBUG_FORCED_
%endif

_map:
;[item:MAP]---------------------------------------------------------
;     maps a file into memory
;	input:	ds:edx=requested filename
;	output:	eax=mapping position (if exists) | 0 (if error)
;		ecx=size of the file (0 if error)
;-------------------------------------------------------------------
	push ebp
	mov ebp,esp
	pushad
	mov ebx,[edx]		; ebx,ecx = nom cherché.
	mov ecx,[edx+4]
;	showint edx,60,10
;	showint [edx],80,10
;	showint [edx+4],100,10
	marker D_GREEN
;----(1)-- access to the root --------------------------------------
	call locate
;	showint edx,40,14
	mov edi,[edx+SOSAPIglobals.diskImage]
	or edi,edi
	je near .notfound
; 	jmp .notfound	.skip_notfound:
;	showint edi,60,14
	mov edx,edi
	add edx,[edi+SFSheader.entry]
	add edx,SFSheader_size
;	showint [edi+SFSheader.magic],20,14
;	showint edx,80,14
;----(2)-- looking for the requested name --------------------------
.loop:
	with edx,SFSdirentry

;	showint [member(0).magic],60,12
	;; 	cmp dword[member(0).magic],'FILE'
	;; 	jne .notfound
	cmp dword[member(0).magic],'NONE'
	je .notfound
;	showint [member(0).name],80,12
	cmp [member(0).name],ebx
	jne .next
;	showint [member(4).name],100,12
	cmp [member(4).name],ecx
	je .found
.next:
	endwith
	add edx,SFSdirentry_size
	jmp short .loop

.found:
	marker D_CEYLAN
	with edx,SFSdirentry
	mov eax,[member(0).pos]
	mov ecx,[member(0).size]
	add eax,edi
	mov [ebp-8],ecx
	mov [ebp-4],eax
	popad
	pop ebp
	ret

.notfound:
	marker D_MAGENTA
	popad
	xor eax,eax
	xor ecx,ecx
	pop ebp
	ret
%ifdef %$DEBUG_FORCED_
%undef __DEBUG__
%endif
%pop

_show:
;[item:SHW]---------------------------------------------------------
;     show console #(eax)
;	this just change offset in VideoRam ;-)
;	we assume VGA display and FULL eax is #console
;	#console ranges from 0 to 3 - higher number won't change it.
;	returns the position of the "current console" pointer in eax.
;-------------------------------------------------------------------
	push ebp
	mov ebp,esp
	cmp eax,4
	jae .out
	pushad
	shl eax,11		; console offset in VRAM (*0x2000)
	mov ebx,eax
	mov ah,bh		; first the low byte of the address
	mov al,0x0c
	mov dx,0x03D4		; CRTC port
	out dx,ax
	mov ah,bl
	inc al
	out dx,ax		; then the high one
	popad
	pop ebp
	ret

.out:
	push edx
	call locate
	lea eax,[edx+SOSAPIglobals.console]
	pop edx
	pop ebp
	ret


_print:
;[item:PRN]---------------------------------------------------------
; Display some text on the console.
; Assumes ds=es=dataos selector.
; ds:esi=string to be printed
;-------------------------------------------------------------------
	push ebp
	mov ebp,esp
	pushad
	pushfd
	cli
	xor eax,eax
	cld
	call locate		; get access to the API globals
	cmp [edx+SOSAPIglobals.currcon],byte 0
	jz .usedefault
	mov edx,[edx+SOSAPIglobals.currcon]
	jmp short .consolechosen
.usedefault:
	lea edx,[edx+SOSAPIglobals.console]
.consolechosen:
	with edx,SOSconsole
	load edi,.base		; gets the current console base
	add edi,[edx+SOSconsole.currpos]
	load ah,.color		; gets the current console colour
.prnloop:
	lodsb
	or al,al		; is it the end of the text ?
	je .end
	cmp al,0x20		; is it a "normal" character ?
	jae .normal
	call printcode		; a code(chars <0x20 are codes!)
	jnc .prnloop
.normal:
	stosw
	check dword,.limit,edi	; if we got over the limit, go back
	ja .prnloop		; to the base !
	load edi,.base		; else, we just go on...
	jmp short .prnloop
.end:	sub edi,[edx+SOSconsole.base]
	and edi,SOS_CONSOLE_WRAP ; ensure we don't overwrite other console.
	store edi,.currpos	; stores the position we reached
	store ah,.color		; and the colour we got
	endwith
	popfd
	popad
	pop ebp
	ret

;[sub:switchconsole]----------------------------------------------------
; Command code SWITCHCON:
; change the active console. If parameter is NULL, use the default
; console.
;-----------------------------------------------------------------------

switchconsole:
	lodsd
	mov edx,eax		; new console pointer.
	or edx,edx
	jne .switch
	call locate
	cmp [edx+SOSAPIglobals.currcon],byte 0
	jz .usedefault
	mov edx,[edx+SOSAPIglobals.currcon]
	jmp short .switch
.usedefault:
	lea edx,[edx+SOSAPIglobals.console]
.switch:
	with edx,SOSconsole
;	cmp edx,0x100000
;	jb .ok
;	call _paranoia_print
;.ok:
	load edi,.base
	add edi,[member(0).currpos]
	load ah,.color
	clc
	ret
	endwith

;[sub:movecode]---------------------------------------------------------
; The movecodes are 4 ASCII characters that will make the "cursor" move
; the four directions (up, left, right and down) This may be useful to
; draw columns without having to gotoxy (which mul) everytime.
;-----------------------------------------------------------------------
movecode:
	cmp al,SOSCODE_DN
	je .down
	jb .up
	cmp al,SOSCODE_RG
	je .right
.left:	
	sub edi,2
.exit:	
	clc
	ret
.right:	
	add edi,2
	jmp short .exit
.up:
	push eax
	xor eax,eax
	mov al,[edx+SOSconsole.pitch]
	sub edi,eax
	pop eax
	jmp short .exit
.down:
	push eax
	xor eax,eax
	mov al,[edx+SOSconsole.pitch]
	add edi,eax
	pop eax
	jmp short .exit
	
	
;[sub:waitkey]----------------------------------------------------------
; Command code WAITKEY:
; waits for a key to be pressed. if "scroll lock" has been pressed,
; the sos.crash method will be called.
;-----------------------------------------------------------------------

waitkey:
%ifndef __NOKEY__
	push eax
.nokey:	in al,0x60		; step one: wait until no more
	cmp al,128		; make code is sent
	jb .nokey
.key:	in al,0x60		; step two: wait until one make
	cmp al,128		; code is sent.
	ja .key
	cmp al,70
	je near _crash
	cmp al,55
	je near _exit
	pop eax
%else
;%error "__NOKEY__ defined in waitkey function !"
%endif
	clc
	ret
	
clearconsole:	
	with edx,SOSconsole
	load edi,.base
	push eax
	push ecx
	push edi
	load ecx,.limit
	sub ecx,edi		; ecx = size
	xor al,al
	load ah,.color		; ax = attributes
	shr ecx,1		; ecx = nb characters
	rep stosw
	pop edi
	pop ecx
	pop eax
	clc
	ret
	endwith

backward:
	sub edi,2
	clc
	ret


printcode:
;[sub:_print]------------------------------------------------------
; Process the special codes of SOS.print().
; \1 c:		process c as a normal character, not as a code
; \2 c:		sets the current colour to c (low nybble=foreground)
; \3 x y:	goto position (x,y) on the screen (if valid)
; \12:		clears the console.
; \13:		go to next line or wrap back to first line
; Carry is set if output AX value is to be printed.
;------------------------------------------------------------------
	with edx,SOSconsole
;;-----> 1. Detect the current code <------------------------------
	cmp al,SOSCODE_WAITKEY
	je waitkey
	jb .not_a_move_code
	cmp al,SOSCODE_LF
	jbe movecode
.not_a_move_code:	
	cmp al,SOSCODE_CLEARCON
	je clearconsole
	cmp al,SOSCODE_SWITCHCON
	je near switchconsole
	cmp al,SOSCODE_FORCEASCII
	je .ascii
	cmp al,SOSCODE_SETCOLOR
	je .colour
	cmp al,SOSCODE_GOTOXY
	je .gotoxy
	cmp al,SOSCODE_RETURN
	je .return
	cmp al,UNIXCODE_BACKSPACE
	je backward
	cmp al,UNIXCODE_RETURN
	je .return
	ret
.ascii:				; FORCE ASCII PRINT
	lodsb			; get next character in AL
	stc			; and force its printing
	ret
.colour:			; SET CURRENT COLOUR
	lodsb			; get next character in AL
	mov ah,al		; and sets it as current colour(AH)
	clc
	ret
.gotoxy:			; SET CURRENT POSITION
	push eax
	push ecx
	load edi,.base
	xor eax,eax
	lodsb			; get the ROW
	load cl,.pitch		; (normal pitch is 160)
	mul cl			; ax = row * pitch
	add edi,eax
	xor eax,eax
	lodsb			; get the COLUMN
	shl eax,1		; to bytes/character!
	add edi,eax
	pop ecx
	pop eax
	clc
	ret
.return:			; CARRIAGE-RETURN
	push eax
	push ecx
	mov eax,edi		; eax = current position
	load edi,.base		; get start of console
	sub eax,edi		; eax = offset in console (<64Ko)
	load cl,.pitch
	div cl  		; al = current row number.
	inc al
	cmp al,[edx+SOSconsole.nbrows]	; is it still okay ??
	jb .goon
	xor al,al
.goon:	mul cl			; ax = new offset in console
				;; eax=((pos / pitch) + 1) * pitch
	add edi,eax

	pop ecx
	pop eax

	push eax		; clear that line
	push ecx
	push edi
	xor al,al
	shl eax,16
	mov ah,[edx+SOSconsole.color]
	movzx ecx,byte [edx+SOSconsole.pitch]
	shr ecx,2
	rep stosd
	pop edi
	pop ecx
	pop eax

	clc
	ret
	endwith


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



;; --------------------------------------------------------------
;; 	CODE32 ends

