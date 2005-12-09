/* ------------------------------------------------- */
/* genere un filtre permettant d'extraire l'automate */
/* contruit par lex                                  */
/* ------------------------------------------------- */
%%
"short yy_nxt"[^;]*;[^\n]*\n  ECHO;
"int yy_accept"[^;]*;[^\n]*\n  ECHO;
\n|.
