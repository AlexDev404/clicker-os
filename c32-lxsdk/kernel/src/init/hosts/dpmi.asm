;/***************************************************************************
;* This is the DPMI-HOST initialiser.                                       *
;*                                                                          *
;***************************************************************************/

CODE16 segment
	assume cs:CODE16,ds:CODE32
dmsg0	db 'dpmi-server detected. Installing DPMI interface',10,13,'$'
dmsg3 	db 'fatal error: no extended memory...',10,13,07,'$'

initdpmi:
CODE16 ends