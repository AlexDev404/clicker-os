/* | bufStart                                      | bufEnd
 * |------------|------------|------------|--------|--+
 * |            |            |            |        |  |
 * +------------|------------|------------|--------|--|
 *              lexStart     lexEnd       pos         | END
 * advance() lit un caractere en entree 
 * pushback() fait comme si on l'avait pas lu
 * moveStart() position courante=debut lexeme courant
 * moveEnd() positione la fin du lexeme
 * iOpen()  ouvre un fichier d'entree... 
 * pushBack(n) recule de n positions (on ne doit pas aller a gauche
 *             du lexeme courant
 * lexTerm() permet d'affichier lexeme courant avec printf 
 * lexUnTerm() restaure lexEnd
 */
char *lexStart,*pos,*lexEnd;
int iOpen(char *fName);
int advance();
void moveStart();
void moveEnd();
void pushBack(int n);
int iEof();

extern int lineNo;
extern int incrementLineNo;

#define ECHO {lexTerm();printf("%s",lexStart);lexUnTerm();}
#define IDENTMAXLEN 64
