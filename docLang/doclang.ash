; hum, emacs, this is -*- asm -*-, you know...

%define $SRS_NOPE   0	;rien de déjà déclaré (entrée dans SEMROUT)
%define $SRS_RULE   1	;description des éléments à récupérer
%define $SRS_BODY   2	;présence de code supplémentaire (apres BODY)
%define $SRS_LINK   4	;au moins une commande LINK a ete vue.
;; %define $DOT .

;;; declares the <<uses>> relationship from a component
;;; in-component:	uses <item1>, <item2> ...
%macro uses 1-*
%ifnctx COMPONENT
%error "ERROR:	 USES outside of a COMPONENT"
%endif

%rep %0
	%$component -> %1 [label="<<uses>>" style=dashed]$
	%rotate 1
%endrep
%endmacro


;;; declares the <<uses>> relationship from a component
;;; in-component:	uses <item1>, <item2> ...
%macro implements 1-*
%ifnctx COMPONENT
%error "ERROR:	 IMPLEMENT outside of a COMPONENT"
%endif

%rep %0
	%1 -> %$component [label="<<implements>>" style=dashed color=blue dir=back]$
	%rotate 1
%endrep
%endmacro


;;; declares the <<uses>> relationship from a component
;;; in-component:	uses <item1>, <item2> ...
%macro extends 1
%ifnctx COMPONENT
%ifnctx INTERFACE
%error "ERROR:	 EXTENDS outside of a COMPONENT or an INTERFACE"
%endif
%endif
	%$component -> %1 [label="<<extends>>" color=blue]$
%endmacro

%define component(_name) COMPONENT _name
%define interface(_name) INTERFACE _name
	
%macro def 0
/*
%endmacro
%macro fed 0
*/
%endmacro

	
%macro COMPONENT 1
%ifnctx module
%error "ERROR:	COMPONENT outside of a MODULE group"
%endif
%ifctx COMPONENT
%error "ERROR:	COMPONENT within another COMPONENT"
%endif
%ifctx INTERFACE
%error "ERROR:	COMPONENT within an INTERFACE"
%endif

%push COMPONENT
%define %$component %1
%define %$model fontname="Arial" shape=box
%endmacro

%macro INTERFACE 1
%ifnctx module
%error "ERROR:	INTERFACE outside of a MODULE group"
%endif
%push INTERFACE
%define %$component %1
%define %$model fontname="Ariali" shape=box
%endmacro

	
%macro api 1-*
%ifnctx COMPONENT
%ifnctx INTERFACE
%error "ERROR:	 API outside of a COMPONENT or an INTERFACE"
%endif
%endif
%define %$api 1

%$component [label= #%$component \n_________\n
		
%rep %0
%ifndef %$external
	%1() \l
%else
	%1\l
%endif
	%rotate 1
%endrep
	# %$model URL=#%$$module ^ %$component ^ descr.html#]$
	
%endmacro

%macro end 0
%ifnctx COMPONENT
%ifnctx INTERFACE
%error "ERROR:	 END outside of a COMPONENT or an INTERFACE"
%endif
%endif
	
%ifndef %$api
%$component [%$model label= #%$component # URL=#%$$module ^ %$component ^ descr.html#]$
%endif
%pop
%endmacro

%macro endm 0
%pop
}
%endmacro


%macro external 0
%ifnctx COMPONENT
	%error "ERROR:	EXTERNAL outside of a COMPONENT"
%endif
%define %$model  style=filled color=yellow shape=box
%define %$external 1
%endmacro
	
%define module(_name,...) MODULE _name

%macro MODULE 1
digraph %1 {
	size="5,5"$
	ranksep=0.1$
%push module
%define %$module %1
%endmacro
		
