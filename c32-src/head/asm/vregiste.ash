;==================================================================
;== VREGISTERS
;== sous-structure d'un TSS': registres virtuels.
;==================================================================
struc vregisters 
.vax:                      ; label word  	;0
  	.val: resb 1
  	.vah: resb 1
.vcx:                      ; label word  	;2
	.vcl: resb 1
	.vch: resb 1
.vdx:                      ; label word  	;4
	.vdl: resb 1
	.vdh: resb 1
.vbx:                      ; label word  	;6
	.vbl: resb 1
	.vbh: resb 1

	.vsp: resw 1     ;8
	.vbp: resw 1     ;10
	.vsi: resw 1     ;12
	.vdi: resw 1     ;14

	.ves: resw 1     ;16
	.vint: resb 2    ;18
	.vss: resw 1     ;20
	.vds: resw 1     ;22
	.vflg: resw 2    ;24
endstruc
