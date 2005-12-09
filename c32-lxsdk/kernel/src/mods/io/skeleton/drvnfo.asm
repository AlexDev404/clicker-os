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
	db 'skeleton-virtual-bus',0
feature:
	db 0x40 | 7, 'skelBlock',0
	db 0x80 | 8, 'devDISK',0