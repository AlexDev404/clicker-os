[org 0]

; rules:
; header = <busname offset in data part> <features offset in data part>
;	   <number of features> <reserved byte>
;
; busname = 0-terminated string
;
; feature = <mode:2 | length:6> <0-terminated string> [extra value]


header:
	db bus-data, feature-data, 2
	resb 1
data:
bus:
	db 'pci',0
feature:
	db 0x80 | 16, 'pci-vendor-10EC',0
	db 0x80 | 16, 'pci-device-8029',0
