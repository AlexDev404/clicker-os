/****** RULEZ.H ********************************************
 ** Transformer les règles de grammaire vers le format    **
 ** requis par le compilateur et vérifier qu'elles seront **
 ** compréhensible par un analyseur à précédence faible.  **
 ***********************************************************/

// structure de donnée désignant une règle prête à être envoy
// -ée sur le fichier de sortie.
// La "clé de hashage" permet d'identifier plus rapidement les
// règles éventuellement identiques: deux règles ne peuvent être
// identiques QUE si leur champ "HASH" contiennent des valeurs =

typedef struct ruleout{
  struct ruleout *next;  // suivant.
  ushort *tokens;        // pointeur sur les composants de la règle
  ushort length;         // longueur de la règle
  ushort hash;           // hashage...
  ushort clss;           // classe syntaxique générée.
  ushort no;             // numero de la regle de position pour la classe.
} ruleout;

