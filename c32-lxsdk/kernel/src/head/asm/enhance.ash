;;=-*- asm -*-====================================================
;; Nash Enhancement. contains some macros to make nasm's usage 
;; easier
;; Last change :	 Cextern & Cglobal
;;================================================================
%ifndef __ENHANCE_ASH__
%push __NONE__
%define __ENHANCE_ASH__
%endif

;;; helpful macro for portable assembly code. Will generate underscores
;;; or not in the symbols used across the C/ASM barrier ...
;;; A symbol declared Cglobal will be exported either as _sym or sym
;;; according to platform preferences. In the ASM code, both _sym and
;;; sym are available and exchangeable by the mean of macros (i.e.
;;; either _sym -> sym or sym->_sym).

;;; One of the goals of such a change is to remove every asm("...") 
;;; declarations from the C source code ...
%macro Cextern 1
%ifndef %1_global
%define %1_global
%ifndef __NO_UNDERSCORE__
extern _%1
%define %1 _%1
%else
extern %1
%define _%1 %1
%endif
%endif
%endmacro

%macro Cglobal 1
%ifndef %1_global
%define %1_global
%ifndef __NO_UNDERSCORE__
global _%1
%define %1 _%1
%else
global %1
%define _%1 %1
%endif
%endif
%endmacro

	
%macro THISIS 2
%ifdef __%1_%2__
	%error "WARNING, REDEFINITION OF BLOCK" %1
%else
	%define __%1_%2__
%endif
%endmacro	

;;------ Save/Restore registers ----------------------------------
;; allows NASM to conditionnal save/restore registers into macros
;; SAVEON	: forces regs saving (default for new block)
;; SAVEOFF	: disables regs saving for this block (and only)
;; SAVE		: saves somes registers if regsaving is enabled
;; RESTORE	: restores saved registers (if rsaving is enabled)
;;----------------------------------------------------------------

%macro SAVEON 0
%ifctx with
  %ifdef %$NO_REG_SAVING
    %undef %$NO_REG_SAVING
  %endif
%endif
%endmacro

%macro SAVEOFF 0
%ifctx with
  %define %$NO_REG_SAVING
%endif
%endmacro

%macro save 1-*
%ifctx with
  %ifndef %$NO_REG_SAVING
    %rep %0
	push %1
        %rotate 1
    %endrep
  %endif
%else
  %rep %0
	push %1
	%rotate 1
  %endrep
%endif
%endmacro

%macro restore 1-*
%ifctx with
  %ifndef %$NO_REG_SAVING
    %rep %0
      %rotate -1
      pop %1
    %endrep
  %endif
%else
  %rep %0
	%rotate -1
	pop %1
  %endrep
%endif
%endmacro


;;------ Access to structures ------------------------------------
;; allows nasm to "remember" which structure we use
;; WITH <reg>,<name>: tell nasm <reg> points to a structure <name>
;; ENDWITH          : tell nasm nearest WITH is over
;; LOAD <reg>,<mmbr>: loads <reg> with the <mmbr> field of <name>
;; STORE <reg>,<mbr>: stores <reg> into the <mbr> field of <name>
;; CHECK <size>,<mbr>,<value>
;;----------------------------------------------------------------
%macro with 2
	%push with
	%define %$withreg %1
	%define %$withname %2
%endmacro

%macro endwith 0
	%ifctx with
	%pop
	%else
	%error ENDWITH without WITH !
	%endif
%endmacro

%macro load 2
	%ifctx with
	mov %1,[(%$withreg)+%$withname%2]
	%else
	%error LOAD can only be used within a WITH block
	%endif
%endmacro

%macro store 2
	%ifctx with
	mov [(%$withreg)+%$withname%2],%1
	%else
	%error STORE can only be used within a WITH block
	%endif
%endmacro

%macro check 3
        %ifctx with
	cmp %1[%$withreg + %$withname%2],%3
	%else
        %error CHECK can only be used within a WITH block
        %endif
%endmacro

%macro check 2
	%ifctx with
	cmp [%$withreg + %$withname%1],%2
	%else
	%error "CHECK outside of a WITH block"
	%endif
%endmacro

;;----- Easy use of structures -------------------------------------
;; this allows nasm to provides a user-friendly set of operations
;; on structures
;; member(memb)	: generates a memory reference to <name>.<memb>
;; sizeof(sname): is the size of structure (sname)
;; uninit sname : just reserve the space for a instance of sname 
;;------------------------------------------------------------------

%define member(x) (x)+(%$withreg)+%$withname
%define sizeof(sname) ((sname)_size)
%macro uninit 1
        resb %1_size
%endmacro


%macro bitfield 1-*
%push bitfield
%define %$name %1
%define %$value 1
%rep (%0 - 1)
	%rotate 1
	%define %$name%1 %$value
	%assign %$value (%$value * 2)
%endrep
%pop
%endmacro

%macro mpush 1-*
%rep %0
	push %1
%rotate 1
%endrep
%endmacro

%macro mpop 1-*
%rep %0
%rotate -1
	pop %1
%endrep
%endmacro

%macro fcall 1-*
%rep (%0 - 1)
%rotate -1
	push %1
%endrep
%rotate -1
	call %1
	add esp,(%0 - 1)*4
%endmacro


%macro method 1-*
  %ifctx with

    %rep (%0 - 1)
      %rotate -1
	push %1
    %endrep
    %rotate -1
    call [%$withreg + %$withname%1]
    add esp,(%0 - 1)*4

  %else
    %error "METHOD outside of a WITH block"
  %endif

%endmacro

	
;;-------------------------------------------------------------
;; Macros définissant les fonctions 

%ifdef __FUNCTION_ENHANCEMENT__	
%define DEFAULT_STACK_FRAME 8	
		;;  usage: FUNCTION <functioname>
%macro function 1
%1:
%push function
%define %$varpos 0
%define %$argpos DEFAULT_STACK_FRAME
%endmacro

%macro const 2
%ifnctx function
	%error "CONST out of a FUNCTION block!"
%endif
%define %$%1 %2
%endmacro

%macro var 1
%ifnctx function
	%error "VAR out of a FUNCTION block!"
%endif
%define %$%1 [ebp-%$varpos]
%assign %$varpos (%$varpos + 4)
%endmacro

%macro arg 1
%ifnctx function
	%error "ARG out of a FUNCTION block!"
%endif
%define %$%1 [ebp+%$argpos]
%assign %$argpos (%$argpos + 4)	
%endmacro
	
%macro begin
%ifnctx function
	%error "BEGIN out of a FUNCTION block!"
%endif
	push ebp
	mov ebp,esp
%if (%$varpos > 0)
	sub esp,%$varpos
%endif
%endmacro

%macro endfunction
%ifnctx function
	%error "ENDFUNCTION out of a FUNCTION block!"
%endif
%pop
%endmacro
%endif

%macro aln 2
	mov %1,%2
	sub %1,[code32a]
%endmacro