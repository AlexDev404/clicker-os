/**********************************************************
 ** structures utilisées par le module d'analyse lexicale *
 **-------------------------------------------------------*
 ** Initial Release : Kris                                *
 ** Last Change : Pype -- 23-05-00 : Standalone module    *
 *********************************************************/
#ifdef __OLD_LEXICAL_ANALYSER__
struct scanDFA {
  unsigned char offs;
  ushort state;
};
#endif
/* --------------------------------------------------- */
/* initialise l'analyseur lexical. Cree un vecteur     */
/* contenant offset de depart de chaque etat           */
/* --------------------------------------------------- */
void initLex();

/* --------------------------------------------------- */
/* transition de l'etat from vers l'etat suggere par to*/
/* l'intervalle de recherche etant generallement petit,*/
/* on n'utilise pas de recherche dichotomique          */
/* --------------------------------------------------- */
ushort getNext(ushort from,char to);

/* --------------------------------------------------- */
/* extrait un lexeme du fichier en entree....          */
/* on utilise l'automate deterministe genere par LEX   */
/* compresse par l'outil cree                          */
/* yy_nxt contient les donnees de l'automate           */
/* yy_accept contient la liste des etats accepteur     */
/* --------------------------------------------------- */
int scan();


/* --    renvoit nombre entier associe au lexeme    -- */
int lexNumber();

/* --         idem mais renvoit un double           -- */
double lexDoubleNumber();

/* --       renvoit chaine associe au lexeme         -- */
/* rem: on alloue un nouvel espace memoire pour cont la */
/* chaine de caractere                                  */
char *getLex();

/* --    routine de gestion des identificateurs    -- */
int traiteIdent();

#define TSTMCRO return intleave(traiteIdent());
#define NUMBER printf("un nombre: %i \n",lexNumber()); 
                
  
