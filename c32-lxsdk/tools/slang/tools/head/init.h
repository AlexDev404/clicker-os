

extern clpSet clpLocal;
void init(void);

// etat de l'application:
typedef enum appStatus {
  NORUN=0,         // impossible de lancer le programme
  INPUT=1,         // fichier d'entrée spécifié
  OUTPUT=2,        // fichier de sortie spécifié
  OK=3,            // programme pret.
  HUMAN=4          // générer un fichier "lisible"  
} appStatus;

extern appStatus appStat;
extern char sroutname[];
extern char humanoutname[];
