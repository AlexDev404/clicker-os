global hdr
extern _begin, _end, _start, _codeend, _dataend

hdr:
   .sfs:
        .magic: db 'PROG'
        .lsize: dd 0
        .alloc: dd 0
        .entry: dd init_table

   .version:
        .major: db 1
        .minor: db 0
                resw 1

   .base : dd 8192 * 1024


init_table:
init_table_0:
   .type:       dd PROG_MEMOBJ
   .class:      db 'PROG'
   .params:     dd prog_init_params
   .target:     dd -1

init_table_1:
   .type:       dd PROG_LOAD
   .start:      dd _begin
   .size:       dd _dataend - _begin
   .target:     dd 0

init_table_2:
   .type:       dd PROG_THREAD
   .template_name: dd tname
   .entry_point: dd _start
   .namelen: db tname_end - tname,0,0,0
    
init_table_3:
   .type:       dd PROG_END
                dd 0,0,0
};

prog_init_params={
   csize: _codeend - _begin,
   wsize: 4096*1024,
   asize: 16384*1024,
   psize: _end - _begin,
   base: 8192*1024,
};


tname:  db 'program',0
tname_end:
