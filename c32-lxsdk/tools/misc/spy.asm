org 0x100
jmp start

hex : db '0123456789abcdef'

start:
        mov ax,0xb800
        mov es,ax
        mov eax,cr0
        xor ebx,ebx
        xor ecx,ecx
        mov cl,8
.loop:
        mov bl,0x0f
        and bl,al
        shr eax,4
        mov dl,[hex+ebx]
        mov [es:160+ecx*2],dl
        loop .loop

        int 20h
