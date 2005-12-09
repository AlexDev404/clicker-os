section .data
global embedded_font
global embedded_trans_table

embedded_font:
incbin "sylvain.cff"
embedded_trans_table:
incbin "sylvain.ttb"
