;; ================================================================
;; SMALLTSS
;; minimal informations about a process:
;; * name (PROG)                 "UNTITLED00000000"
;; * supervisor (SPOF,SUPS,SUPT)
;;     SPOF,SUPS=far pointer to supervisor trap
;; OR  SUPT=task gate for supervisor gate (0 to use trap instead)
;; * shared ressources           default=0        
;;=================================================================
STSIZE equ ITSIZE + 7*4  

struc smaltss 
.it:  uninit inteltss	; inherited structure.
PROG:	resb 16		; process name
SHar:	resd 1		; shared ressources (FPU...) control
	;; PROCESS CONTROL REGISTERS                 
	SPOF    resd 1		; supervisor trap offset
	SUPS    resw 1          ; supervisor trap segment
	SUPT    resw 1            ; supervisor tss
endstruc

; VALUE FOR "SHAR" REGISTER:
;; 	bits 0-1: task type: 
;	00=Intel | 01=Small | 10=System | 11=Full
;	  bits 4-7	: virtual registers present
;	  bits 8-B	: FPU state present
;	  bits C-F	: MMX state present
;	  bits 18-1B	: IOMAP present
;	  bits 1C-1F	: IntMap preset
                                                         
;;=================================================================
;; SYSTSS:
;; this is a "standalone" task with no process-links
;; (cannot be scheduled or dispatched)
;;=================================================================
YTSIZE equ STSIZE + 7*4
                                                         
struc systss 
	;; INHERITED STRUCTURE
sts:	uninit smaltss 
	;; PROCESS CONTROL REGISTERS
EPOFF:	   resd 1		; entry point
EPSEG:	   resw 2		; entry point segment
STAT:	   resd 1		; program status
ENDOFF:	   resd 1		; normal process exit
GCODE:	   resw 2 		; main code segment
	;; EXCEPTIONS MANAGEMENT REGISTERS
ETFLG:	   resd 1		; mask for Error Trap
ETPTR:	   resd 1		;Error Trap Routine (inside GCODE)
endstruc
	;;================================================================
	;; FULLTSS
	;; Complete Process Structure.
	;; Allows a linked list of process
FTSIZE equ YTSIZE + 24                        

struc fulltss
	;; INHERITED
yt:	uninit systss 
	;; IDENTIFICATION REGISTERS
	PrTss 	resw 1		; link to next & previous TSS in a list
	NxTss 	resw 1		
	TSLOCK	resd 1		; call me if you wanna lock me !
				;(GCODE!)
	MlBASE	resd 1		; MAIL segment base address
	RsBASE	resd 1		; ressources segment base address
	;; EXCEPTIONS MANAGEMENT
	ShrIn	resd 1		; shared ressources initializer 
	ShrOut	resd 1		; shared ressources restorer
endstruc
