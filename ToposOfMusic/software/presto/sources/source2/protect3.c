/*
** Zeigt die Logindialogbox an und bearbeitet sie.
**
** ACHTUNG:
** Die static-Routinen zur Berechnung der Passwoerter sind nochmals
** identisch in protect4.c!
**
** (c) 1993 Marcel Waldvogel
*/

#ifdef SCHUTZ

#include "system.h"
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <aes.h>
#include <ext.h>
#include "presto.h"
#include "mdz71.h"
#include "global.h"
#include "proto.h"

#define LOSTFUNC file_storage

/**************************************************************/
/* Ab hier werden ca. 200 Bytes im Executable ueberschrieben! */
/* Diese Bytes duerfen nicht reloziert werden!                */
/**************************************************************/
/* dummy, darin wird die Info gespeichert */char file_storage[256] =
"98wrdgkxbnkjihsuez45zdjxmnxcjisdt34sjdgxcsfsfjskeut368kdfk397vbkj475385cdnsdfagsdfds"
"98wrdgkxbnkjihsuez45zdjxmnxcjisdt34sjdgxcsfsfjskeut368kdfk397vbkj475385cdnsdfagsdfds";
/* (Hoffentlich) Ende des ueberschriebenen Speicherblocks */

#if 0 /* Orignalversion (icn heisst Inverse Code Name) */
char icn0[32] = /* "oaieu" */{
/* @  A  B  C  D  E  F  G  H  I  J  K  L  M  N  O */
  -1, 1,-1,-1,-1, 3,-1,-1,-1, 2,-1,-1,-1,-1,-1, 0,
/* P  Q  R  S  T  U  V  W  X  Y  Z  [  \  ]  ^  _ */
  -1,-1,-1,-1,-1, 4,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
};
char icn1[] = /* "vdsxm fznwj ghplt cbykr" */{
/* @  A  B  C  D  E  F  G  H  I  J  K  L  M  N  O */
  -1,-1,16,15, 1,-1, 5,10,11,-1, 9,18,13, 4, 7,-1,
/* P  Q  R  S  T  U  V  W  X  Y  Z  [  \  ]  ^  _ */
  12,-1,19, 2,14,-1, 0, 8, 3,17, 6,-1,-1,-1,-1,-1,
};char icn2[] = /* "auieo" */{
/* @  A  B  C  D  E  F  G  H  I  J  K  L  M  N  O */
  -1, 0,-1,-1,-1, 3,-1,-1,-1, 2,-1,-1,-1,-1,-1, 4,
/* P  Q  R  S  T  U  V  W  X  Y  Z  [  \  ]  ^  _ */
  -1,-1,-1,-1,-1, 1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
};char icn3[] = /* "pvfgy mdktb hnszl cxrwq" */{
/* @  A  B  C  D  E  F  G  H  I  J  K  L  M  N  O */
  -1,-1, 9,16, 6,-1, 2, 3,10,-1,-1, 7,15, 5,11,-1,
/* P  Q  R  S  T  U  V  W  X  Y  Z  [  \  ]  ^  _ */
   0,19,-1,12, 8,-1, 1,18,17, 4,13,-1,-1,-1,-1,-1,
};
#else /* -1 durch Zufallsnummern ersetzt */

char icn0[32] = /* "oaieu" */{
/* @  A  B  C  D  E  F  G  H  I  J  K  L  M  N  O */
   0, 1,21,15,14, 3,15, 7,22, 2, 2,11,13,31,18, 0,
/* P  Q  R  S  T  U  V  W  X  Y  Z  [  \  ]  ^  _ */
  16,24,27,13,23, 4,22, 1,12,27,31,23,19, 3, 1,31,
};
char icn1[] = /* "vdsxm fznwj ghplt cbykr" */{
/* @  A  B  C  D  E  F  G  H  I  J  K  L  M  N  O */
  18,24,16,15, 1,11, 5,10,11,25, 9,18,13, 4, 7,27,
/* P  Q  R  S  T  U  V  W  X  Y  Z  [  \  ]  ^  _ */
  12,27,19, 2,14, 4, 0, 8, 3,17, 6,26,30,24, 9, 7,
};char icn2[] = /* "auieo" */{
/* @  A  B  C  D  E  F  G  H  I  J  K  L  M  N  O */
  18, 0,24,11,25, 3,27,27, 4, 2,26,30,24, 9, 7, 4,
/* P  Q  R  S  T  U  V  W  X  Y  Z  [  \  ]  ^  _ */
  18,25,11,31, 8, 1,17,16, 8, 0,18, 2, 2, 9,19 ,31,
};char icn3[] = /* "pvfgy mdktb hnszl cxrwq" */{
/* @  A  B  C  D  E  F  G  H  I  J  K  L  M  N  O */
  21, 8, 9,16, 6, 9, 2, 3,10,26, 6, 7,15, 5,11, 6,
/* P  Q  R  S  T  U  V  W  X  Y  Z  [  \  ]  ^  _ */
   0,19, 8,12, 8,13, 1,18,17, 4,13,19,10,18, 6, 0,
};
#endif


void identify(void)
{
  Aint x, y, w, h, i;
  OBJECT *tree = (OBJECT*)LOSTFUNC;
  
  if (tree[ROOT].ob_next == -1)	/* Beginn des Dialoges? */
  {
    if (tree[1].ob_spec.index < 1024) /* Einfach grobe Annahme */
    {
      /* Noch nicht reloziert? Dann mache es jetzt! */
      for (i = 1; i < 4; i++)
        tree[i].ob_spec.index += (long)tree;
    }
    form_center((OBJECT *)LOSTFUNC, &x, &y, &w, &h);
    objc_draw((OBJECT *)LOSTFUNC, ROOT, MAX_DEPTH, x, y, w, h);
  }
  /* Dummy, nur damit das Ding referenziert wird! */
  strcpy(LOSTFUNC, LOSTFUNC);
}


static long mirror(long x)
{
  return ((x >> 31) &        0x1L) | ((x >> 29) &        0x2L)
       | ((x >> 27) &        0x4L) | ((x >> 25) &        0x8L)
       | ((x >> 23) &       0x10L) | ((x >> 21) &       0x20L)
       | ((x >> 19) &       0x40L) | ((x >> 17) &       0x80L)
       | ((x >> 15) &      0x100L) | ((x >> 13) &      0x200L)
       | ((x >> 11) &      0x400L) | ((x >>  9) &      0x800L)
       | ((x >>  7) &     0x1000L) | ((x >>  5) &     0x2000L)
       | ((x >>  3) &     0x4000L) | ((x >>  1) &     0x8000L)
       | ((x <<  1) &    0x10000L) | ((x <<  3) &    0x20000L)
       | ((x <<  5) &    0x40000L) | ((x <<  7) &    0x80000L)
       | ((x <<  9) &   0x100000L) | ((x << 11) &   0x200000L)
       | ((x << 13) &   0x400000L) | ((x << 15) &   0x800000L)
       | ((x << 17) &  0x1000000L) | ((x << 19) &  0x2000000L)
       | ((x << 21) &  0x4000000L) | ((x << 23) &  0x8000000L)
       | ((x << 25) & 0x10000000L) | ((x << 27) & 0x20000000L)
       | ((x << 29) & 0x40000000L) | ((x << 31) & 0x80000000L);}

static long hextoseed(unsigned char *s)
{
  /* It is not really hex input... The name comes from Presto.ts */
  long val1, val2;
  long ch;
  
  val1 = 314159265L;
  val2 = 271828182L;
  while (*s != (unsigned char)-1)
  {
    ch = *s & 0x0f;
    val1 = mirror(val1) % 998877L + ch * 235L - val1 ^ val2;
    val2 = ((val2 << 1) | ((val2 >> 31) & 1)) ^ ch;
    s++;
  }
  return mirror(val1) ^ val2;
}

static long stringtoseed(unsigned char *s)
{
  char buf[100], *d;
  
  d = buf;
  while (*s != '\0')
  {
    *d++ = *s >> 4;
    *d++ = *s & 0x0f;
    s++;
  }
  *d++ = -1;
  return hextoseed(buf);
}

static bool password(char *serial, char *name, char *location, char *password)
{
  long c1, c2, c3, c4, temp;
  long pw[2];
  char order[37];
  Aint i, j;

  strcpy(order, serial);  
  order[7] = -1;
  c1 = hextoseed(order);
  get_protector_info(order);
  c2 = stringtoseed(order);
  c3 = stringtoseed(name);
  c4 = stringtoseed(location);
  /*
  ** Die _lmul-Routine von PureC rechnet bei Ueberlauf falsch
  ** oder zumindest anders als Tcl...
  */
  temp = ((c1 & 0x7fffL) * (c2 & 0x7fffL)) ^ c3;
  
  memset(pw, 0, sizeof(pw));	/* identisch zu pw[0] = pw[1] = 0; */
  for (i = 0; i < 2; i++)
  {
    for (j = 4; j >= 0; j -= 4)
    {
      pw[i] += icn3[password[j] & 0x1f] + 20 * (icn2[password[j + 1] & 0x1f]
        + 5 * (icn1[password[j + 2] & 0x1f] + 20 * (icn0[password[j + 3] & 0x1f])));
      if (j != 0)
        pw[i] *= 10000;
    }
    
    /* Teste Ergebnis */
    if (pw[i] != ((i == 0 ?
      (c1 + mirror(c2) + mirror(c3) + c4) ^ c2 ^ c3 :	/* i = 0 */
      mirror(temp) + temp - c4				/* i = 1 */
      ) & 0x7fffffffL) % 100000000L)
    {
      return FALSE;
    }
    password += 9;
  }
  return TRUE;
}

static bool store_tree(FILE *out, char *morestring)
{
  /* 4 Objekte und 3 Strings bis maximal etwa 40 Zeichen */
  char *ptr;
  OBJECT *id;
  Aint i;
  bool ok;
  
  id = (OBJECT *)LOSTFUNC;
  memcpy(LOSTFUNC, identifydial, 4*sizeof(OBJECT));
  ptr = LOSTFUNC + 4*sizeof(OBJECT);
  for (i = 1; i < 4; i++)
  {
    /* Strings direkt dahinter kopieren */
    strcpy(ptr, id[i].ob_spec.free_string);
    id[i].ob_spec.free_string = ptr;
    ptr += strlen(ptr) + 1;
  }
  strcpy(ptr, morestring);
  ptr += strlen(ptr) + 1;

  if (id[1].ob_spec.index >= 1024) /* Einfach grobe Annahme */
  {
    /* Noch reloziert? Dann Relozierung vergessen! */
    for (i = 1; i < 4; i++)
      id[i].ob_spec.index -= (long)id;
  }

  ok = fwrite(LOSTFUNC, sizeof(char), ptr - LOSTFUNC, out) == ptr - LOSTFUNC;
  
  if (id[1].ob_spec.index < 1024) /* Einfach grobe Annahme */
  {
    /* Neu relozieren */
    for (i = 1; i < 4; i++)
      id[i].ob_spec.index += (long)id;
  }
  return ok;
}


bool login(void)
{
  FILE *me;

  /* Bereits registriert */
  if (((OBJECT *)LOSTFUNC)->ob_next == -1)	/* Beginn des Dialoges? */
    return TRUE;
  
  sprintf(PTEXT(GLOB logindial, LICENSE), "%ld", GLOB serial);
  PTEXT(GLOB logindial, FULLNAME)[0] = '\0';
  PTEXT(GLOB logindial, LOCATION)[0] = '\0';
  PTEXT(GLOB logindial, PASSWORD)[0] = '\0';
  if (formular(GLOB logindial) != LOK)
    return FALSE;
  /* Hat jemand unberechtigterweise herumgenaeggelt? */
  if (PTEXT(GLOB logindial, LICENSE)[0] == '0')
    exit(0);

  me = fopen("presto.prg", "r+b");
  if (me == NULL)
  {
    form_alert(1, "[1][|Registration impossible! ][Cancel]");
    return FALSE;
  }

  /* Angaben ueberpruefen */
  if (!password(PTEXT(GLOB logindial, LICENSE), PTEXT(GLOB logindial, FULLNAME),
                PTEXT(GLOB logindial, LOCATION), PTEXT(GLOB logindial, PASSWORD)))
  {
    fclose(me);
    return FALSE;
  }

  /* Alles i.O., Daten eintragen */
  strcpy(GLOB identifydial[INAME].ob_spec.free_string, PTEXT(GLOB logindial, FULLNAME));
  strcpy(GLOB identifydial[IORT].ob_spec.free_string, PTEXT(GLOB logindial, LOCATION));

  
  /* Hat jemand unberechtigterweise herumgenaeggelt? */
  if (PTEXT(GLOB logindial, LICENSE)[0] == '\0')
    exit(0);	/* Diese Exits hinterlassen einen installierten Interrupt */
    /* Das fuehrt dann bei Gelegenheit zu einem Absturz, aber das ist nur */
    /* bei Hackern der Fall, dass dies ueberhaupt eintritt */

  fseek(me, (char *)LOSTFUNC-(char *)_text + 28, SEEK_SET);
  if (!store_tree(me, PTEXT(GLOB logindial, PASSWORD)))
  {
    fclose(me);
    return FALSE;
  }

  /* Alles zurueckschreiben und Datei schliessen */
  if (fclose(me) != 0)
    return FALSE;
  return TRUE;
}

#else
#include "system.h"
#include "global.h"
bool login(void)
{
  return TRUE;
}

void identify(void)
{
}
#endif
