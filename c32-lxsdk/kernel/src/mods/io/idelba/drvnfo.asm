[org 0]

header:
	db bus-data, feature-data, 3
	resb 1
data:
bus:
	db 'ata',0
feature:
	db 0x40 | 8, 'ataLBA',0
	db 0x80 | 8, 'devDISK',0