;=-*- asm -*- =========================================
; Holds main definition for the whole project.
;====================================================== 
%define __THIS_IS_A_COMMENT__
%macro REM 0
	%ifndef __THIS_IS_A_COMMENT__
%endmacro

%macro ENDREM 0
	%endif
%endmacro

%include "enhance.ash"
%define __DEBUG_MAJOR__
%include "debug.ash"
%define __PROCESS__             ; comment it if u just need INTELTSS
%include "cpu.inc"

