global main
main:
	mov eax,[ss:0xfffffffc]
	mov ax,0x08
	mov es,ax
	mov ax,0x0B
	mov ds,ax
	mov ax,[ds:0]
	mov bx,[es:0]
	ret