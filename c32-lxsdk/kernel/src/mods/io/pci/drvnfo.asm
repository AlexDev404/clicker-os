[org 0]

header:
	db bus-data, feature-data, 2
	resb 1
data:
bus:
	db 'bus',0
feature:
	db 0x40 | 10, 'BOOTLOAD',0,0x10
	db 0xc0 | 8, 'atascan',0
