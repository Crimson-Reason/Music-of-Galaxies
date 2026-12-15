/*
** Verifiziert den Inhalt der Login-Dialogbox
**
** ACHTUNG:
** Die static-Routinen zur Berechnung der Passwoerter sind nochmals
** identisch in protect3.c!
**
** (c) 1993 Marcel Waldvogel
*/

#ifdef SCHUTZ

#include "system.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <aes.h>
#include "presto.h"
#include "global.h"
#include "proto.h"

#define LOSTFUNC file_storage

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

void checklicense(void)
{
  OBJECT *tree = (OBJECT *)LOSTFUNC;
  char *pw, serialno[8];

  sprintf(serialno, "%7ld", GLOB serial);
  pw = tree[IORT].ob_spec.free_string
     + strlen(tree[IORT].ob_spec.free_string) + 1;
  if (!password(serialno, tree[INAME].ob_spec.free_string, 
                tree[IORT].ob_spec.free_string, pw))
  {
    /* Da hat wieder jemand herumgewuergt, der bestraft werden muss */
    exit(0);
  }
}

#else

void checklicense(void)
{
}

#endif
