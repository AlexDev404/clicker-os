[org 0]

header:
	db bus-data, feature-data, 2
	resb 1
data:
bus:
	db 'bus',0
feature:
	db 0xc0 | 8, 'chipset',0
	db 0xc0 | 8, '.timing',0