
;====================================================================
; Here are some metrics about the "console". Note that you may 
; arbitrary choose the console's base, limit and nb rows unless
; base + nbrows*pitch = limit.
; pitch will most often be a hardware - fixed constant.
; There are no mechanism to set X-range limits: when a text is 
; bigger than a line, it will wrap to next line, which may have weird
; effect when returning to next line. (mostly, this may make text go
; beyond the LIMIT :-(
;--------------------------------------------------------------------
;       <---- pitch -->
;base	+-------------+
;	|	      |
;	|      X<-------- base + currpos
;	|	      |
;	+-------------+
;limit
;
;======================================================================
; note that you may build subdivided screen with the use of consoles
;----------------------------------------------------------------------
; A special pointer (currcon) selects which console is to be used.
; when NULL, the system just use the DEFAULT CONSOLE (80x25:0xb8000)
; But you can set it to YOUR console if you like.
; Note that you also can OVERRIDE this choice by issuing a "setconsole"
; command in your message.
;----------------------------------------------------------------------
; Warning: console-switching in the middle of a message WON'T save the
; actual position of the "cursor" of the console you leave. (This may
; be convenient for writing message at a given position without inter-
; -fering with the rest of the console.
;======================================================================

struc SOSconsole
.base		resd 1	;this is base address for the console.
.limit		resd 1  ;this is end of console
.currpos 	resd 1	;might be just a word 
.pitch 		resb 1	;offset between line i and line i+1
.nbrows		resb 1 	;total number of rows on the console
.color 		resb 1  ;current colour.
endstruc




struc SOSAPIglobals
.hextable	resb 16			;the 0123456789ABCDEF table
.console	uninit SOSconsole	;the default console
.currcon	resd 1			;unused in v 0.1
.diskImage	resd 1			;position of the diskimage directory
endstruc
