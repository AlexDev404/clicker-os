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

%define struc(x) (%$withreg)+%$withname

struc machin
.a:	resw 1
.b:	resw 1
endstruc

%define A

%if (A) || (B)
with edx,machin
mov ax,[struc(0).a]
mov [struc(0).b],ax
endwith
%endif
