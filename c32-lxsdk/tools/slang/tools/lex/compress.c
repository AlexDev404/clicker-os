#include <stdio.h>
#include "../out/raw.h"

/* ======================================================================= */
/* compresse l'automate DFA genere par lex. Il faut compiler ce programme  */
/* apres generation de la table (dans out/raw.h) Ce n'est pas elegant, mais*/
/* ca epargne quelques heures (precieuses) de temps.                       */
/* Voici ce qui est genere: une constante DFASTATES: nb etats              */
/* l'automate compresse (DFADta[]) sous la forme d'un tableau de couples   */
/* offset valeur. (en fait seule les transitions sont gardees              */
/* ----------------------------------------------------------------------- */
/* KRIS, ppp team - 27/02/2000                                             */
/* ======================================================================= */
int main(int argc,char *argv[])
{
  int i=0,j,curState,nbTrans=0,nbStates;
  short *offset;

  nbStates=sizeof(yy_nxt)/sizeof(short)/128;
  offset=(short *)malloc(sizeof(short)*(nbStates+1));



  printf("#define DFASTATES %i\n\n",nbStates);
  
  printf("struct scanDFA {\n");
  printf("  unsigned char offs;\n");
  printf("  ushort state;\n");
  printf("};\n\n");


  printf("struct scanDFA DFADta[]={\n");

  while (i<nbStates) {    
    offset[i]=nbTrans;
    j=0;curState=abs(yy_nxt[i][0])+1; /* pour forcer une transition */
    while (j<128) {
      /* chgt etat accepteur ou passage etat non accepteur->accepteur  */
      if ((curState>0 && yy_nxt[i][j]!=curState) || 
	  (curState==0 && yy_nxt[i][j]>0)) {

	curState=yy_nxt[i][j];
	if (curState<0) curState=0;
	
	nbTrans++;  /* incremente le nombre total de transitions.... */
	/* une belle mise en page.... */ 
	if (nbTrans && j) printf(", ");else if (!j) printf("   ");
	printf("{%i, %i}",j,curState);
      }
      j++;
    }
    if (i+1<nbStates) printf(",\n"); else printf("};\n");
  
    i++;
  }
  offset[i]=nbTrans;


  printf("\nshort yy_accept[]={");
  for (i=0;i<nbStates;i++) {
    printf("%i",yy_accept[i]);
    if (i+1<nbStates) printf(", ");else printf("};\n");
  }
  /*  printf("\nOffset de l'emplacement des chgt d'etat: \n");
      i=0;
      while (i<nbStates) {
      printf("%i ",offset[i]);
      i++;
      }
      printf("\n");
      printf("nouvelle taille table: %ibytes\n",(nbStates+1)*sizeof(short)+
      nbTrans*(sizeof(char)+sizeof(short)));
      printf("ancienne taille table: %ibytes\n",sizeof(yy_nxt));
  */
  exit(0);
}

