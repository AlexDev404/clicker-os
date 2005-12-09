extern _start
global it, message, pointer
section .text

it:
        mov ecx,_start
        ret


section .data
pointer dd message

message	db 'Oh! what marvelous datas we do have here!',0
