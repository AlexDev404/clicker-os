// affiche une erreur secondaire (i.e. qui n'empèche pas de continuer)
void compError(char *text);
void compMoreError(char *text,...);

symlist *mkSymListItem(symnode *node,symlist *next);

// construire un symbole correspondant à une DECLARATION, c.à.d. de type
// #int, #bool, #str ou #objset. Cet objet n'est pas initialisé.
// on demande le NOM du symbole ainsi que son TYPE.
// la CLASSE est récupérée dans les specifiers.
symnode *declareSymbol(char *name, symtype type);

/* Obtenir le type d'une expression .
   Plusieurs cas sont à envisager selon le style d'expression que
   l'on a eu (directe, sonde, appel de fonction...)
*/
symtype getExprType(tt_node *from);

// descend dans les successeurs d'un noeud jusqu'à trouver un noeud
// littéral ou un nom. On extrait et on renvoie le type correspondant.
symtype getLvalueType(tt_node *from);


extern int input; // from compiler.o, for TRICKS
