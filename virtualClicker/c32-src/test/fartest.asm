segment text use32
fptr_off dd 0
fptr_seg dw 0
state dd 0

_start:
        mov [fptr_seg],cs
        jmp far [fptr_off]
        mov edx,fptr_off
        jmp far [edx]
        iretd

        lock or dword [state],0x200

