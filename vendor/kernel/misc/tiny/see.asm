        mov bx,0800h
	mov ah,bh		; first the low byte of the address
	mov al,0ch
	mov dx,03D4h		; CRTC port
	out dx,ax
	mov ah,bl
	inc al
	out dx,ax		; then the high one
	xor ax,ax
	int 16h
        xor bx,bx
	mov ah,bh		; first the low byte of the address
	mov al,0ch
	mov dx,03D4h		; CRTC port
	out dx,ax
	mov ah,bl
	inc al
	out dx,ax		; then the high one
	int 20h
