// structure de données conservées dans symtree & kwordtree
typedef struct symData{
  char in[IDMAXLEN];
  char out[IDMAXLEN];
} symData;

void initNames(void);
//------------------------------------------------------------------
// Convertir une chaîne "externe" en une chaîne "interne".
// Les lettres sont passées en caractères majuscules
// les caractères qui ne sont ni des lettres ni des chiffres sont 
// remplacés par des UNDERSCORE.
char *upperCase(char *dst,char *src);

//-------------------------------------------------------------
// Renvoyer le nom "interne" d'un symbole dont on donne le nume
// -ro d'identification.
char *tokenName(ushort tk);

//-------------------------------------------------------------
// Renvoyer le nom "interne" (i.e. tel qu'il apparaît ds le 
// compilateur) correspondant au nom "externe" (i.e. tel qu'il 
// est dans la grammaire) donné.
char *symbolName(char *s);

//-------------------------------------------------------------
// Renvoyer le nom "interne" (i.e. tel qu'il apparaît ds le 
// compilateur) correspondant au nom "externe" (i.e. tel qu'il 
// est dans la grammaire) donné.
char *symbolName(char *s);


//--------------------------------------------------------------
// générer la liste des mots-clés de la grammaire.
// Les mots-clés sont placés dans un arbre (trié par ordre lexi-
// -cographique), puis on construit la liste de ces symboles
// pour le compilateur.
//--------------------------------------------------------------
// NB. En principe, il ne peut pas y avoir de redondance dans la
// liste des mots réservés (en entrée).
void listKeyWords(void);
//--------------------------------------------------------------
// Ecrire le fichier énumérant les symboles de la grammaire.
void WriteEnum(void);

