;*-*- asm -*-****************************************************************
;* This is the VCPI-HOST initialiser.                                       *
;*                               this file is OBSOLETE                      *
;***************************************************************************/

SEGMENT code_16    
;	assume CS:code_16,DS:code_16	;/*
%ifdef __VCPI_SUPPORT__
vmsg0   db 'Taking control of V.C.P.I. system',10,13,'$'
vmsg1	db 'fatal error: cannot init VCPI system...',10,13,07,'$'
vmsg3   db 'fatal error: no extended memory...',10,13,07,'$'

pagetable resd 1
emmname db 'EMMXXXX0',0                         ;nom de "device" pour l'emm
onepage resd 1                                  ;handle de la page allou‚e */



VCPI macro fonction
	mov ah,0DEh
	mov al,fonction
	int 67h
endm
CHEK macro etiquette
	or ah,ah
	jne etiquette
endm
%endif

detectvcpi:
;=================================================================
;/    VERIFIER SI LE PILOTE EMS EST PRESENT
;=================================================================
%ifdef __VCPI_SUPPORT__
	lea dx,emmname
	mov ax,3D00h
	int 21h
	jc short novcpi

	mov bx,ax
	mov ax,4400h
	int 21h
	jc short novcpi
	test dx,80h     ;// si le handle est un fichier, c'est pas bon.
	je short novcpi

	mov ax,4407h    ;// v‚rifier l'‚tat de sortie
	int 21h
	push ax         ;// sauve le code de retour de l'appel IOCTL

	mov ah,3Eh      ;// fermer le "fichier"

	pop ax
	cmp al,0FFh
	jne novcpi ;// est-ce que le IOCTL est prˆt??

	mov bx,1        ;// allouer une page d'EMS
	mov ah,43h
	int 67h
	or ah,ah
	jne novcpi
	mov onepage,dx

	VCPI 00h        ;// tester la pr‚sence du VCPI
	CHEK novcpi

	mov eax,_VCPI_
	ret
%endif
novcpi: mov dx,unknownhost wrt SOSDATA
	jmp error
%ifdef __VCPI_SUPPORT__
vcpierror:
	mov dx,offset vmsg1
	jmp error
%endif

%ifdef __VCPI_SUPPORT__
VCPI_Allocate_himem proc near
;/±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±
;/  Allouer le maximum de memoire VCPI et definir la PAGE TABLE
;/								mode reel
;/±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±
	ASSUME DS:code32
;*/----> 1. Lire la taille de la memoire <-----------------------------------/*
	mov ax,code32
        mov ds,ax
	VCPI 2		;lire l'adresse la plus ‚lev‚e possible
	CHEK vcpierror
	mov _maxhimem,edx
	shr edx,12
;*/----> 2. Preparer la table de pages <-------------------------------------/*
	mov ax,codeend
	mov es,ax
	mov di,offset sysmail
			;on va mettre temporairement la table des pages dans
			;le mail de l'utilisateur
;*/
endp

initvcpi:

;/±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±
;/
;/ Prise de controle d un systeme V.C.P.I.
;/
;/±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±/*

;*/---> Afficher le message de reconnaissance <------------------------------/*
	mov ax,code_16
	mov ds,ax
	mov dx,offset vmsg0
	mov ah,9
	int 21h
	mov ax,4C00h
	int 21h
	mov ax,code32
	mov ds,ax	;*/
	ASSUME DS:CODE32;/*
;*/---> Initialisation des pointeurs <---------------------------------------/*
	mov eax,code32
	shl eax,4
	mov _code32a,eax	;code32a initialis‚
	mov eax,code_16
	shl eax,4
	mov _code16a,eax	;code16a initialis‚
	mov ebx,CODEEND
	shl ebx,4
	mov _codeend,ebx
	sub ebx,eax
	add ostss.ESP0,ebx      ;stocke rlp CODEEND dans la tache systeme
	add ebx,SYSTACK
	mov _lomembase,ebx      ;d‚but de la m‚moire systŠme initialis‚e
	sub _lomemtop,eax

	call VCPI_Allocate_himem


code_16 ends


CODE32 segment para public use32
	assume CS:CODE32,DS:CODE32
exit2vcpi:
CODE32 ends
%endif
