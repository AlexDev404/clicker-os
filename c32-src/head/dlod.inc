;²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²
;²² S-dlod and related structures               			    ²²
;²²ÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ²²
;²² Included from STRUCT.INC                                                ²²
;²²ÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍÍ²²
;²² Writer: 	Pype - 25/11/99						    ²²
;²² Last change:nope                            			    ²²
;²² Last debug: nope                                               	    ²²
;²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²²

;±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±
;±± OBJETS MEMOIRE
;±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±

dlod struc			;/*
 objId	db 'XXXX'
 prgId	db 'XXXX'
 next	dd ?
 main	dd ?
 CodeSz	dd ?
 DataSz dd ?
 CodeBs	dd ?
 DataBs dd ?
 CodeSg dw ?
 DataSg dw ?
ends				;*/

;*/
;±±±±* A MODIFIER--SDLOD version II*±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±
;±± S-Dlod
;±± structure des 'dlods' des objets systŠmes.
;±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±±/*
sdld struc
  ident db 'XXXXXX'
  v	ver <>
  next	dd ?
  info  dd ?
ends
