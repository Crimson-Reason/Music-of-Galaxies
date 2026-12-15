/*
 * mtrafo.c: Trafoketten
 *
 * $Log:        mtrafo.c,v $
 * Revision 14.11  92/06/09  03:22:27  marcel
 * First revision with RCS IDs
 *
 */

#ifndef NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/mtrafo.c,v 14.11 92/06/09 03:22:27 marcel Exp $";
#endif

#include "system.h"

#include <aes.h>
#include <string.h>
#include "ftools.h"

#include "mdz71.h"
#include "presto.h"
#include "musik.h"

#include "global.h"
#include "proto.h"


static Aint mod_71_0(Aint x)
/************************/
{
  /* Liefert x modulo 71, mit Zentrum bei 0: [-35..35] */
  x %= 71;

  /* Modulo-Operator ist bloed! */
  if (x < 0)
    x += 71;

  if (x > 35)
    x -= 71;

  return x;
}

static Aint really_mod_71(Aint x)
/*******************************/
{
  /* Liefert x modulo 71 */
  x %= 71;

  /* Modulo-Operator ist bloed! */
  if (x < 0)
    x += 71;

  return x;
}


void trafo_dial(void)
/*******************/
{
  Aint i, idx;

  /* Strings in die Dialogbox eintragen */
  idx = 1;
  for (i = TKTR1; i <= TKTR4; i += TKTR2 - TKTR1, idx++)
    strcpy(PTEXT(ketten, i), trafos[idx].name + 1);
  for (i = TKTR5; i <= TKTR8; i += TKTR6 - TKTR5, idx++)
    strcpy(PTEXT(ketten, i), trafos[idx].name + 1);

  idx = 0;
  for (i = TKK1; i <= TKK4; i += TKK2 - TKK1, idx++)
  {
    strcpy(PTEXT(ketten, i), kombi[idx].formel);
    strcpy(PTEXT(ketten, i + TKKO1 - TKK1), kombi[idx].name + 1);
  }

  if (formular(ketten) != TKOK)
    return;

  /* Strings aus der Dialogbox auslesen */
  idx = 1;
  for (i = TKTR1; i <= TKTR4; i += TKTR2 - TKTR1, idx++)
    strcpy(trafos[idx].name + 1, PTEXT(ketten, i));
  for (i = TKTR5; i <= TKTR8; i += TKTR6 - TKTR5, idx++)
    strcpy(trafos[idx].name + 1, PTEXT(ketten, i));

  idx = 0;
  for (i = TKK1; i <= TKK4; i += TKK2 - TKK1, idx++)
  {
    strcpy(kombi[idx].formel, PTEXT(ketten, i));
    strcpy(kombi[idx].name + 1, PTEXT(ketten, i + TKKO1 - TKK1));
  }
}


bool invmat(VEKTOR *vektor, MATRIX *matrix)
/*****************************************/
{
  Aint hilf, det, invdet;

  /*
  ** berechne Determinante
  */
  det = really_mod_71(matrix->a * matrix->d - matrix->b * matrix->c);

  if (det == 0)
    return FALSE;

  /*
  ** berechne 1/det mit Tabelle
  */
  invdet = inv_71[det];

  /*
  ** modifiziere "matrix" und "vektor"
  */
#ifdef BACKWARDS_ERROR_COMPATIBILITY
  if ((flag == 1) || (flag == 2))
#endif
  {
   hilf = vektor->t0;
   /* Modulus wird zweimal gebildet, da sich sonst Integer\"uberl\"aufe
   ** ergeben w\"urden
   */
   vektor->t0 =
     mod_71_0(invdet *
       mod_71_0(vektor->t1 * matrix->c - vektor->t0 * matrix->d));
   vektor->t1 =
     mod_71_0(invdet *
       mod_71_0(hilf * matrix->b - vektor->t1 * matrix->a));
  }

  hilf       = matrix->a;
  matrix->a  = mod_71_0(invdet * (     matrix->d));
  matrix->b  = mod_71_0(invdet * (71 - matrix->b));
  matrix->c  = mod_71_0(invdet * (71 - matrix->c));
  matrix->d  = mod_71_0(invdet * (     hilf));
  return TRUE;
}


void mulmat(VEKTOR *dv, MATRIX *dm, VEKTOR *sv, MATRIX *sm)
/*********************************************************/
/* d = d * s; */
{
  VEKTOR v;
  MATRIX m;

  v.t0 = mod_71_0(1 * sv->t0 + dv->t0 * sm->a + dv->t1 * sm->c);
  v.t1 = mod_71_0(1 * sv->t1 + dv->t0 * sm->b + dv->t1 * sm->d);
  m.a  = mod_71_0(0 * sv->t0 + dm->a  * sm->a + dm->b  * sm->c);
  m.b  = mod_71_0(0 * sv->t1 + dm->a  * sm->b + dm->b  * sm->d);
  m.c  = mod_71_0(0 * sv->t0 + dm->c  * sm->a + dm->d  * sm->c);
  m.d  = mod_71_0(0 * sv->t1 + dm->c  * sm->b + dm->d  * sm->d);

  *dv = v;
  *dm = m;
}


void set_kombi(Aint k)
/*******************/
{
  char *c = kombi[k].formel;
  VEKTOR v, tempv;
  MATRIX m, tempm;
  bool invers = FALSE, noinv = FALSE, err = FALSE;

  /* Einheitsmatrix */
  v.t0 = 0;
  v.t1 = 0;
  m.a  = 1;
  m.b  = 0;
  m.c  = 0;
  m.d  = 1;

  while (*c != '\0')
  {
    switch (*c)
    {
    case '-': if (invers)
                err = TRUE;
              else
                invers = TRUE;
              break;
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7':
    case '8': tempv = trafos[*c - '0'].v;
              tempm = trafos[*c - '0'].m;
              if (invers)
              {
                if (!invmat(&tempv, &tempm))
                  noinv = TRUE;
                invers = FALSE;
              }
              mulmat(&v, &m, &tempv, &tempm);
              break;
    }
    c++;
  }

  if (noinv)
#ifdef GERMAN
    form_alert(1, "[1][|Bildung der Inversen |nicht m\224glich!][Abbruch]");
#else
    form_alert(1, "[1][|There is no inverse |Matrix!][Cancel]");
#endif
  else
    if (err)
#ifdef GERMAN
      form_alert(1, "[1][|Ung\201tliges Symbol!|Bitte nur 1 bis 8 und - |in der Kombination!][Abbruch]");
#else
      form_alert(1, "[1][|Invalid Symbol!| Only 1 to 8 and - |in the combination!][Cancel]");
#endif
    else
    {
      vektor = v;
      matrix = m;
    }
}


void set_trafo(Aint t)
/*******************/
{
  if (t < 0)
    set_kombi(t + 4);
  else
  {
    matrix = trafos[t].m;
    vektor = trafos[t].v;
  }
}

Aint update_trafo_popup(OBJECT *tree, Aint obj, Aint skip, Aint offset,
                       OBJECT *other_tree, Aint other_obj)
{
  Aint retval;

  retval = trafo_popup(tree, obj, skip, offset);
  other_tree[other_obj].ob_spec = tree[obj].ob_spec;
  return retval;
}


Aint trafo_popup(OBJECT *tree, Aint obj, Aint skip, Aint offset)
/**********************************************************/
{
  Aint retval;

  static char *p[] =
    { kombi[0].name, kombi[1].name, kombi[2].name, kombi[3].name,
      trafos[0].name,
      trafos[1].name, trafos[2].name, trafos[3].name, trafos[4].name,
      trafos[5].name, trafos[6].name, trafos[7].name, trafos[8].name,
      NULL
    };

  retval = popup(tree, obj, p + skip, offset);
  if (retval >= 0)
  {
    tree[obj].ob_spec.free_string = p[skip + retval] + 1;
    objc_draw(tree, obj, MAX_DEPTH, GRECT(GLOB desk));
  }
  return retval;
}

void save_trafo(void)
{
#ifndef DEMO
  Aint button, i, ok;
  char ch_name[128], alert[200];
  FILE *fp_out;

  if (_GemParBlk.global[0] >= 0x140)
#ifdef GERMAN
    ok = fsel_exinput(GLOB tpath, GLOB tname, &button, "TRAFO SICHERN");
#else
    ok = fsel_exinput(GLOB tpath, GLOB tname, &button, "SAVE TRANSFORM");
#endif
  else
    ok = fsel_input(GLOB tpath, GLOB tname, &button);
  if (!ok)
  {
    button = TRUE;
    strcpy(GLOB tname, "__SAVE__.TRA");
  }
  if (button && ok && GLOB tname[0] != '\0')
  {
    force_ext(GLOB tpath, ".TRA");
    force_ext(GLOB tname, ".TRA");
    strcpy(ch_name, GLOB tpath);
    i = 0;
    while (ch_name[i] != '\0')
      i++;
    while (ch_name[i] != '\\')
      i--;
    ch_name[++i] = '\0';
    strcat(ch_name, GLOB tname);
       graf_mouse(HOURGLASS, NULL);

   /*
   ** Test, ob Datei mit diesem Namen schon existiert
   */
   if ((fp_out = fopen(ch_name, "rb")) != NULL)
   {
     fclose(fp_out);

     graf_mouse(ARROW, NULL);
     sprintf(alert,
#ifdef GERMAN
          "[1][|Die Datei %s|ist schon vorhanden!|\232berschreiben?][OK|Abbruch]", tname);
#else
          "[1][|File %s|already exists!|Overwrite?][OK|Cancel]", tname);
#endif
     if (form_alert (1, alert) == 2)
        return;

     graf_mouse(HOURGLASS, NULL);
   }

   if ((fp_out = fopen(ch_name, "wb+")) == NULL)
   {
     graf_mouse(ARROW, NULL);
#ifdef GERMAN
     form_alert(1, "[2][|Fehler beim \231ffnen|der Datei!|(Schreibschutz?)][Abbruch]");
#else
     form_alert(1, "[2][|Error creating the file! |(Write protected?)][Cancel]");
#endif
     return;
   }
   if (!fwrite(M_TRAFO, sizeof(M_TRAFO), 1, fp_out)
    || !fwrite(GLOB trafos, sizeof(trafos), 1, fp_out)
    || !fwrite(GLOB kombi, sizeof(kombi), 1, fp_out))
    {
      graf_mouse(ARROW, NULL);
#ifdef GERMAN
      form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
      form_alert(1, "[1][|Disk full!][Cancel]");
#endif
    }
    fclose(fp_out);
    graf_mouse(ARROW, NULL);
  }
#endif /*DEMO*/
}

void load_trafo(void)
{
  Aint button, i, ok;
  char ch_name[128];
  FILE *fp_out;
  char buf[sizeof(M_TRAFO)];

  if (_GemParBlk.global[0] >= 0x140)
#ifdef GERMAN
    ok = fsel_exinput(GLOB tpath, GLOB tname, &button, "TRAFO LADEN");
#else
    ok = fsel_exinput(GLOB tpath, GLOB tname, &button, "LOAD TRANSFORM");
#endif
  else
    ok = fsel_input(GLOB tpath, GLOB tname, &button);
  if (button && ok && GLOB tname[0] != '\0')
  {
    force_ext(GLOB tpath, ".TRA");
    force_ext(GLOB tname, ".TRA");
    strcpy(ch_name, GLOB tpath);
    i = 0;
    while (ch_name[i] != '\0')
      i++;
    while (ch_name[i] != '\\')
      i--;
    ch_name[++i] = '\0';
    strcat(ch_name, GLOB tname);
       graf_mouse(HOURGLASS, NULL);

   if ((fp_out = fopen(ch_name, "rb")) == NULL)
   {
     graf_mouse(ARROW, NULL);
#ifdef GERMAN
     form_alert(1, "[2][|Fehler beim \231ffnen|der Datei!][Abbruch]");
#else
     form_alert(1, "[2][|Error opening the file!][Cancel]");
#endif
     return;
   }
   if (!fread(buf, sizeof(M_TRAFO), 1, fp_out)
    || memcmp(buf, M_TRAFO, sizeof(M_TRAFO))
    || !fread(GLOB trafos, sizeof(trafos), 1, fp_out)
    || !fread(GLOB kombi, sizeof(kombi), 1, fp_out))
    {
      graf_mouse(ARROW, NULL);
#ifdef GERMAN
      form_alert(1, "[1][|Falsches Format!][Abbruch]");
#else
      form_alert(1, "[1][|Bad format!][Cancel]");
#endif
    }
    fclose(fp_out);
    graf_mouse(ARROW, NULL);
  }
}

