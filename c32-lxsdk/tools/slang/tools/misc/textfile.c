/*** Miscellaneous ** misc.c *******************************************
 ** Fournir les opérations de base sur les fichiers texte             **
 **-------------------------------------------------------------------**
 ** Initial Release: Pype - 21/11/99                                  **
 ** Last Update:     Pype - 9/4/2000 - Allows %include files          **
 **********************************************************************/

//#define __NAMES_ONLY__

#include "global.h"
#include "textfile.h"
#ifdef __NAMES_ONLY__
extern char nameHint[];
extern ushort theNewId;
#endif

char *inputname="";
char *outputname="untitled";

flist *tkFile=NULL;
//======================================================================
// TK stuffs: lire des TOKEN hors du fichier texte                 
//======================================================================

// Ouvrir un fichier pour les primitives TOKEN. Un seul fichier peut
// être traîté à la fois. Lors de la fermeture d'un fichier, on 
// retourne à l'utilisation du fichier précédent.
FILE *tkOpen(char *base,char *ext)
{
  flist *flitem;
  
  enter(DBMISC,"tkOpen");
  sign("* allocating memory\n");
  flitem = (flist *) calloc(sizeof(flist),1);
  flitem->name = (char *) calloc(1,strlen(base)+strlen(ext)+1);
  sign("* copying name\n");
  MKFILENAME(flitem->name,base,ext);
  sign("* opening file %s\n",flitem->name);
  flitem->desc=fopen(flitem->name,"r");
  if(!flitem->desc) error("opening tkFile");
  sign("* misc. intializing\n");
  flitem->next=tkFile;
  flitem->lineno=1;
  flitem->nested=0;
  sign("* linking\n");
  tkFile=flitem;
  leave();
  return flitem->desc;
} 

void tkClose(void)
{
  flist *tail;
  enter(DBMISC,"tkClose");
  sign("* UnLinking\n");
  tail=tkFile;
  tkFile=tkFile->next;
  sign("* closing file\n");
  fclose(tail->desc);
  sign("* releasing memory\n");
  cfree(tail->name);
  cfree(tail);
  sign("current file is now %s",tkFile->name);
  anykey();
  leave();
}

// Preprocesseur. Extrait la ligne courante et l'analyse.
void tkPreProcess(void)
{
  char c;                    // nom de la méta-commande
  int i;                     

  enter (DBMISC,"TKpreprocess");
  c=fgetc(tkFile->desc);           // lire le premier caractère
  switch(c) {
  case 'i':
  case 'I': {
    char name[LINEMAXLEN];
    char ext[LINEMAXLEN];
    
    ext[0]='.';
    sign("include command on line %i",tkFile->lineno);
    tkFind ('"');
    tkExtract(name,'.',LINEMAXLEN);
    tkExtract(ext+1,'"',LINEMAXLEN);
    tkFind(ENDOFLINE);
    tkOpen(name,ext);
    tkFile->nested=1;
    break;
  }
  default:
    tkError("unknown meta-command %c",c);
    break;
  }
  leave();
}
  

// Token Extractor: copier les caractères du fichier jusqu'à trouver le
//   caractère END ou jusqu'à atteindre le nombre MAXimum de caractère
//   si le caractère END est trouvé, il n'est pas inscrit, mais on met
//   à sa place un caractère de fin de chaîne.
void tkExtract(char *tgt,char end,int max)
{
  char c;
  int i=0;

  enter(DBMISC,"TKextract");
  sign("extract to %c ==> ",end);
  if (!tkFile) error ("attemp to extract without a file!");
  c=fgetc(tkFile->desc);           // lire le premier caractère
  while (c!=end && i<max-1) {
    if (c==ENDOFLINE) tkFile->lineno++;
    *tgt=c;
    tgt++;
    i++;
    sign("%c",c);
    if (feof(tkFile->desc)) {
      tkError("Unexpected end of file (%c expected)\n",end);
    }
    else c=fgetc(tkFile->desc);
  }
  *tgt='\0';      // marquer la fin de la chaîne
  if (i==max-1) sign("#cut#\n");
  else sign("\n");
  leave();
}
 
// Token Finder: parcourir le fichier jusqu'à trouver un symbole spécifié. 
void tkFind(char begin)
{
  char c;
  enter (DBMISC,"TKfind");
  sign("looking for %c",begin);
  if (!tkFile) error ("attemp to extract without a file!");
  while (!feof(tkFile->desc) && (c=fgetc(tkFile->desc))!=begin)
    if(c==ENDOFLINE)tkFile->lineno++;
  if (begin!=ENDOFLINE && feof(tkFile->desc)) {
    tkError("Unexpected end of file (%c expected)\n",begin);
  }
  leave();
}
 
//========================================================================
// Token Seeker: parcourir le fichier jusqu'à trouver un symbole spécifié. 
// la fin du fichier n'est pas une erreur. (renvoie la valeur de feof.
// Si on rencontre un '#' en cours de recherche, cela signifie qu'il s'agit
// d'un commentaire et le reste de la ligne est ignoré.
int tkSeek(char begin)
{
  char c;
  enter (DBMISC,"TKseek");
  if (!tkFile) error ("attemp to extract without a file!");
  while (!feof(tkFile->desc) && (c=fgetc(tkFile->desc))!=begin) {
    if(c==ENDOFLINE)tkFile->lineno++;
    if(c==COMMENTCH){
      sign("comment...\n");
      tkFind(ENDOFLINE);
      tkFile->lineno++;
    }
    if(c==PREPROCCH) tkPreProcess(); // <--
  }
  if (tkFile->nested && feof(tkFile->desc)) {
    sign("end of nested file.\n");
    tkClose(); // <--
    leave();
    return tkSeek(begin);
  }
  leave();
  return feof(tkFile->desc);
}

char tkGet(void)
{
  char c;
  enter (DBMISC,"TKget");
  //  if (feof(tkFile->desc)) tkError("Unexpected End Of File (%s)",
  //			  tkFile->name);
  c=fgetc(tkFile->desc);
  sign("got %c",c);
  leave();
  return c;
}

void htmlCell(FILE *f,char *text)
{
  fprintf(f,"<TD>%s</TD>\n",text);
} 

void htmlHeadCell(FILE *f,char *text)
{
#ifdef __FULLTABLE__
   fprintf(f,"<TD>%s</TD>\n",text);
#else
   if (strlen(text)<=4)
     fprintf(f,"<TD><b>%s</b></TD>\n",text);
   else {
     char txt[5]={0,0,0,0,0};
     strncpy(txt,text,4);
     fprintf(f,"<td><b>%s</b></td>\n",txt);
   }
#endif
} 
void htmlRow(FILE *f,int new)
{
  if (new) fprintf(f,"<TR>");
  else fprintf(f,"</TR>\n");
}

char *Sr2Html[]={"-","S","R","!"};

// Show the SR table :-)
void htmlWriteTable(FILE *f,char *text)
{
  int i,j;
  fprintf(f,"<HTML> <BODY>");
  fprintf(f,"%s",text);
  fprintf(f,"<TABLE BORDER=2>");
  //--- écrire les en-tête de colonnes. ------------------------------
  htmlRow(f,1);htmlCell(f,"STK/INP");
  for(i=0;i<NbSymbol;i++) 
#ifdef __NAMES_ONLY__
    if (nameHint[i]||i+SYMBOL==theNewId)
#endif
      htmlHeadCell(f,TOKENAME(SYMBOL+i));
#ifdef __FULLTABLE__
   for(i=1;i<NbClass;i++) htmlCell(f,TOKENAME(i));
#endif
  htmlRow(f,0);
  //--- écrire les lignes de la table --------------------------------
  for(i=1;i<NbClass;i++) {
    htmlRow(f,1);
    htmlCell(f,TOKENAME(i));
    for(j=SYMBOL;j<SYMBOL+NbSymbol;j++) 
#ifdef __NAMES_ONLY__
      if (nameHint[j-SYMBOL]||j==theNewId)
#endif
      htmlCell(f,Sr2Html[SrTable[i][j]]);
#ifdef __FULLTABLE__
   for(j=1;j<NbClass;j++) htmlCell(f,Sr2Html[SrTable[i][j]]);
#endif
    htmlRow(f,0);
  }
  
  for(i=SYMBOL;i<SYMBOL+NbSymbol;i++) {
    htmlRow(f,1);
    htmlCell(f,TOKENAME(i));
    for(j=SYMBOL;j<SYMBOL+NbSymbol;j++) 
#ifdef __NAMES_ONLY__
      if (nameHint[j-SYMBOL]||j==theNewId)
#endif
	htmlCell(f,Sr2Html[SrTable[i][j]]);
#ifdef __FULLTABLE__
    for(j=1;j<NbClass;j++) htmlCell(f,Sr2Html[SrTable[i][j]]);
#endif
    htmlRow(f,0);
  }
  fprintf(f,"</TABLE>");
  fprintf(f,"Generated by PPP Team CompilerKit");
  fprintf(f,"</BODY></HTML>");
  fclose(f);
}


