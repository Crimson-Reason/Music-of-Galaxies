/*
** Konventionelle Musiknotation fuer Presto 1.5
**
** Vereinfachte Notendarstellung
**
** Die Begriffe DOWN und UP sind jeweils unterschiedlich gewaehlt:
** - km_isupwards() sagt, ob der Kopf oben ist
** - D und U bei den Noten zeigt an, in welche Richtung der Hals zeigt
**
** (c) 1993 Marcel Waldvogel
*/

#include "system.h"
#include <aes.h>
#include <vdi.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "timemap.h"
#include "mdz71.h"
#include "musik.h"
#include "kmn.h"
#include "global.h"
#include "proto.h"

#define MX(a,b)	((a) != 0 ? (a) : (b))

/* Variablen */
static Aint h[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
static Aint b[12] = {0,-1, 0,-1, 0, 0,-1, 0,-1, 0,-1, 0};
static Aint km_b[71], km_h[71], km_setb[71];
static Aint km_yarr[71 + 4];	/* Es wird ueber 71 hinaus gelesen */

/* G hat Wert 0 */
/* Index 0 sind die Bes, 1 die Kreuze */
static const Aint signs[2][6] = {{2,5,1,4,0,3}, {6,3,7,4,1,5}};
static Aint km_scale = 0;

static char *scale_list[] = {
    " F# maj  D# min ", " B maj   G# min ", " E maj   C# min ",
    " A maj   F# min ", " D maj   B min  ", " G maj   E min  ",
    " C maj   A min  ",
    " F maj   D min  ", " Bb maj  G min  ", " Eb maj  C min  ",
    " Ab maj  F min  ", " Db maj  Bb min ", " Gb maj  Eb min ",
    NULL
};


/* Gesharete Variablen */
bool km_overflow, km_printing;
Aint km_x0, km_y0, km_x1;


/* Funktionen */

void km_setkoord(bool up)
{
  GRECT g;
  
  GLOB notes[ROOT].ob_x = 640 - 3 - GLOB notes[ROOT].ob_width;
  if (up)
    GLOB notes[ROOT].ob_y = GLOB desk.g_y + 3;
  else
    GLOB notes[ROOT].ob_y = 400 - 3 - GLOB notes[ROOT].ob_height;

  objc_xywh(GLOB notes, ROOT, &g);
  km_x0 = g.g_x;
  km_x1 = g.g_x + g.g_w - 1;
  km_y0 = g.g_y + DY;
  objc_draw(GLOB notes, ROOT, MAX_DEPTH, GRECT(GLOB desk));
}

Aint km_taktnum(Aint time, TAKT_EVENT *tae)
{
  Aint num;
  
  num = 0;
  
  while (tae != NULL)
  {
    if (tae->aufloesung == 0 || tae->zaehler == 0 || tae->nenner == 0)
    {
      /* Annahme: +Inf/Vierteltakt, Aufloesung 4 */
      num++;
    }
    else
    {
      /* Aufrunden auf naechsthoeheren Takt */
      num += (time - tae->time)
           / (tae->aufloesung * tae->zaehler) + 1;
    }
    time = tae->time;
    tae = tae->prev;
  }
  return num;
}

void km_taktinfo(Aint time, TAKTPOS *tp)
{
  TAKT_EVENT *tae;
  
  tp->time = time;
  tae = get_takt(tp->time);
  tp->tae = tae;
  tp->takt = km_taktnum(tp->time, tae);
  if (tae->aufloesung == 0 || tae->zaehler == 0 || tae->nenner == 0)
  {
    /* Annahme: +Inf/Vierteltakt, Aufloesung 4 */
    tp->offset = (tp->time - tae->time) * 16; /* x*16 <==> x*256/4/4 */
    if (tae->next != NULL)
      tp->width = (tae->next->time - tae->time) * 16;
    else
      tp->width = (11360 - tae->time) * 16;
  }
  else
  {
    tp->offset = ((tp->time - tae->time) % (tae->aufloesung * tae->zaehler))
               * 256 / (tae->nenner * tae->aufloesung);
    tp->width  = 256 * tae->zaehler / tae->nenner;
  }
}


static Aint km_time0(TAKTPOS *tp)
{
  Aint time;
  
  /* Bestimme die Einsatzzeit, die zum Offset 0 des aktuellen Takts gehoert */
  time = tp->tae->time
       + (tp->takt - km_taktnum(tp->tae->time, tp->tae))
          * tp->tae->aufloesung * tp->tae->zaehler;
  km_taktinfo(time, tp);
  return time;
}


void km_nexttakt(const TAKTPOS *tp, TAKTPOS *next)
{
  *next = *tp;
  if (next->tae->aufloesung != 0 && next->tae->zaehler != 0 && next->tae->nenner != 0)
  {
    next->takt++;
    km_time0(next);
  }
  else
  {
    /* Bei Nullertakt zum naechsten Taktartwechsel weitergehen.
    ** Falls kein weiterer existiert, wird ans Ende gesprungen
    */
    if (next->tae->next != NULL)
      km_taktinfo(next->tae->next->time, next);
    else
      km_taktinfo(11360, next);
  }
}


void km_set_popup(OBJECT *tree, Aint obj)
{
  tree[obj].ob_spec.free_string = scale_list[km_scale + 6];
}

Aint km_popup(OBJECT *tree, Aint obj)
{
  Aint retval;
  
  retval = popup(tree, obj, scale_list, km_scale + 6);
  if (retval >= 0)
  {
    km_scale = retval - 6;
    km_set_popup(tree, obj);
    objc_draw(tree, obj, MAX_DEPTH, GRECT(desk));
  }
  return retval;
}


void km_chb(Aint hoehe, Aint wert)
{
  Aint h;
  
  h = km_h[hoehe - 1];
  km_setb[hoehe - 1] = wert;
  /* Sind die nebenliegenden auf derselben Notenlinie? */
  if (hoehe > 1 && km_h[hoehe - 2] == h)
    km_setb[hoehe - 2] = wert;
  if (hoehe < 71 && km_h[hoehe] == h)
    km_setb[hoehe] = wert;
}

void km_ch6b(Aint h, Aint wert)
{
  Aint i;

  h = (h + 4) % 7;	/* +4 == -3 [mod 7] */
  for (i = 0; i < 71; i++)
    if (km_h[i] == h)
      km_setb[i] = wert;  
}

void km_chbreset(void)
{
  memset(km_setb, 0, sizeof(km_setb));
}

void km_rescale(void)
{
  Aint i;
  static const Aint h0[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
  static const Aint b0[12] = {0,-1, 0,-1, 0, 0,-1, 0,-1, 0,-1, 0};

  /* Initialisieren */
  memcpy(h, h0, sizeof(h));
  memcpy(b, b0, sizeof(b));
  if (km_scale > 0)
  {
    /* Die Kreuze in Bes der oberen Reihe wandeln */
    for (i = 0; i < 12; i++)
    {
      if (b[i] == -1)
      {
        b[i] += 2;
        h[i]++;
      }
    }
  }
  /* Setze bes und Hoehen auf Notenhoehen */
  /* Zwei Schleifen, da km_chb() km_h bereits benoetigt */
  for (i = 0; i < 71; i++)
  {
    km_b[i] = b[(i + 3) % 12];
    km_h[i] = h[(i + 3) % 12];
  }

  km_chbreset();
  if (km_scale <= 0)	/* Bei Null sollen es Kreuze bleiben */
  {
    /* Zusaetzliche Kreuze */
    for (i = 0; i < -km_scale; i++)
      km_ch6b(signs[1][i], -1);
  }
  else
  {
    /* Zusaetzliche Bes */
    for (i = 0; i < km_scale; i++)
      km_ch6b(signs[0][i], 1);
  }
}


bool km_isviolin(Aint hoehe)
{
  return hoehe >= SPLIT;
}


Aint km_y(Aint hoehe, Aint *be)
{
  if (km_isviolin(hoehe))
  {
    if (be != NULL)
      *be = km_b[hoehe-1];
    return  YV + 31 * H_2 - H_2 * km_h[hoehe-1] - 7 * H_2 * ((hoehe + 2) / 12);
  }
  else
  {
    if (be != NULL)
      *be = km_b[hoehe-1];
    return  YB + 19 * H_2 - H_2 * km_h[hoehe-1] - 7 * H_2 * ((hoehe + 2) / 12);
  }
}

static bool km_online(Aint hoehe)
{
  /* Beide sind z.Z. gleich, gluecklicher Zufall */
  if (km_isviolin(hoehe))
    return ((km_h[hoehe-1] - 7 * ((hoehe + 2) / 12)) & 1);
  else
    return ((km_h[hoehe-1] - 7 * ((hoehe + 2) / 12)) & 1);
}

bool km_upwards(Aint hoehe)
{
  Aint y, be;
  
  y = km_y(hoehe, &be);
  if (km_isviolin(hoehe))
    return y >= YV + 2 * H;
  else
    return y >= YB + 2 * H;
}


void km_noteinfo(Aint len, Aint *index, Aint *punkte)
{
  Aint half;
  Aint now;
  
  *punkte = 0;
  /* Laenge ist in 256steln */
  if (len >= 256)
  {
    *index = 0;
  }
  else
  {
    /* Beginne mit 1/128 (Dauer=2) und suche groesstmoegliche 2erpotenz */
    for (*index = 7, now = 2; 2*now <= len; now *= 2, (*index)--)
      ;
    /* Zaehle noch die Anzahl moeglicher Punkte */
    half = now / 2;
    while (half > 0 && half + now <= len)
    {
      (*punkte)++;
      now += half;
      half /= 2;
    }
  }
}


void km_auxlines(Aint x, Aint y, Aint w, Aint hoehe)
{
  if (km_isviolin(hoehe))
  {
    if (y < YV - H_2)
      ki_auxline(x, YV, w, -((YV - y) / H));
    if (y > YV + 4 * H + H_2)
      ki_auxline(x, YV, w, (y - 4 * H - YV) / H);
  }
  else
  {
    if (y < YB - H_2)
      ki_auxline(x, YB, w, -((YB - y) / H));
    if (y > YB + 4 * H + H_2)
      ki_auxline(x, YB, w, (y - 4 * H - YB) / H);
  }
}

void km_note(Aint x, Aint hoehe, Aint len, Aint *newx, const NOTE_EVENT *noe,
             Aint y, bool bau, bool beu, bool thisbeu)
{
  /* len sind 256stel */
  Aint w = 0, i, time;
  Aint index, punkte, absy;
  bool isup;

  /* Don't draw the sentinel note */
  if (len == 0)
    return;

  isup = km_upwards(hoehe);

  /* Hat es in dieser Reihe irgendwelche Endboegen? Ja, einruecken */
  if (beu)
    x += np[BEU].w - TAKTR + 1;

  if (y < 0)
    absy = -y;
  else
    absy = y;

  km_noteinfo(len, &index, &punkte);

  /* Soll die Note ihre Faehnchen verlieren? */
  if (index > N4U/2)	/* Ueberhaupt Faehnchen? */
  {
    time = noe->time;
    if (isup)
    {
      while (noe != NULL && noe->time == time)
      {
        /* Ignoriere invertierte Notenkoepfe */
        if (noe->hoehe + 5 >= hoehe && noe->hoehe < hoehe
         && km_yarr[noe->hoehe - 1] > 0 && km_upwards(noe->hoehe))
          index = N4U/2;	/* Erbe Faehnchen */
        noe = noe->next;
      }
    }
    else
    {
      while (noe != NULL && noe->time == time)
      {
        /* Ignoriere invertierte Notenkoepfe */
        if (noe->hoehe <= hoehe + 5 && noe->hoehe > hoehe
         && km_yarr[noe->hoehe - 1] > 0 && !km_upwards(noe->hoehe))
          index = N4U/2;	/* Erbe Faehnchen */
        noe = noe->next;
      }
    }
  }

  if (y < 0)
  {
    y = absy;
    if (index >= N4U / 2)
      index = I4U / 2;
    else
      if (index >= N2U / 2)
        index = I2U / 2;
      else
        index = I1U / 2;

    /* Berechne neue X-Koordinate fuer diesen Stummel */
    /* Die ganzen Note wird nicht vollstaendig versetzt, damit erkennbar
    ** ist, dass sie zusammengehoeren, deshalb diese hardcodierte Breite.
    ** Der Bogen geht aber evt. noch ab der alten Stelle.
    */
    if (thisbeu && isup)
      ki_draw(BEU, x - np[BEU].w, y + H_2 * km_online(hoehe));
    if (!isup)
      x += np[I2U].w - 1;
    else
      x -= np[I2U].w - 1;
    if (thisbeu && !isup)
      ki_draw(BED, x - np[BED].w, y - H_2 * km_online(hoehe));
  }
  else
  {
    if (thisbeu)
    {
      if (isup)
        ki_draw(BEU, x - np[BEU].w, y + H_2 * km_online(hoehe));
      else
        ki_draw(BED, x - np[BED].w, y - H_2 * km_online(hoehe));
    }
  }
  km_auxlines(x - AUXL, y, np[index * 2 + 1].w + AUXL + AUXR, hoehe);
  ki_draw(index * 2 + isup, x, y);

  /* Berechne Breite und setze Punkte */
  w = np[index * 2 + 1].w + 2;
  for (i = 0; i < punkte; i++)
  {
    ki_draw(D1, x + w, y);
    w += np[D1].w + DD;
  }
  if (bau)
  {
    if (isup)
      ki_draw(BAU, x + np[index * 2 + 1].w, y + H_2 * km_online(hoehe));
    else
      ki_draw(BAD, x + np[index * 2 + 1].w, y - H_2 * km_online(hoehe));
    if (w < np[index * 2 + 1].w + np[BAU + !isup].w)
      w = np[index * 2 + 1].w + np[BAU + !isup].w;
  }
  if (w < np[index * 2 + isup].w)
    w = np[index * 2 + isup].w;
  if (x + w > *newx)
    *newx = x + w;
}


Aint km_show_heading(Aint x, Aint y)
{
  Aint i;

  if (km_scale < 0)
  {
    for (i = 0; i < -km_scale; i++)
    {
      ki_draw(SHASH, x, y - signs[1][i] * H_2);
      x += np[SHASH].w + DSW;
    }
  }
  else
  {
    for (i = 0; i < km_scale; i++)
    {
      ki_draw(SBE, x, y - signs[0][i] * H_2);
      x += np[SBE].w + DSW;
    }
  }
  return x;
}


static void km_pause(Aint x, Aint y, Aint len, Aint *newx)
{
  y += 2*H;
  if (len >= 256)
  {
    ki_draw(P1, x, y);
    x += np[P1].w + DP;
  }
  else
  {
    if (len >= 128)
    {
      ki_draw(P2, x, y);
      x += np[P2].w + DP;
      len -= 128;
    }
    if (len >= 64)
    {
      ki_draw(P4, x, y);
      x += np[P4].w + DP;
      len -= 64;
    }
    if (len >= 32)
    {
      ki_draw(P8, x, y);
      x += np[P8].w + DP;
      len -= 32;
    }
    if (len >= 16)
    {
      ki_draw(P16, x, y);
      x += np[P16].w + DP;
      len -= 16;
    }
    if (len >= 8)
    {
      ki_draw(P32, x, y);
      x += np[P32].w + DP;
      len -= 8;
    }
    if (len >= 4)
    {
      ki_draw(P16, x, y);
      x += np[P16].w + DP;
      len -= 4;
    }
    if (len >= 2)
    {
      ki_draw(P128, x, y);
      x += np[P128].w + DP;
      len -= 2;
    }
  }
  *newx = x;
}


void km_show(void)
{
  km_do_show(GLOB oper.noe_beg, 1, 71, GLOB oper.time - 1, NULL, FALSE);
}

Aint km_do_show(NOTE_EVENT *noe_beg, Aint a, Aint e, Aint offset,
                Aint *lastxsuccess, bool resume)
{
  const NOTE_EVENT *noe, *restart;
  static const NOTE_EVENT sentinel = {11360};
  static Aint ubb[71];
  Aint ueberbleibsel[71];
  Aint curtime, tmp, dauer;
  Aint maxx, newmaxx, y;
  Aint be[71], maxbe, akkbe, be1, be2, currbe;
  Aint bbackup[71];
  Aint lastsuccess;
  char s[8];
#ifdef __PUREC__
#if sizeof(bbackup) != sizeof(km_setb)
#error Sizes do not match
#endif
#endif
  Aint i, j, w;
  Aint upx, lox, newupx, newlox;
  TAKTPOS upper, lower, new, temp, next, curr;
  bool hasup, haslo, taktseen, needabort;
  bool isup, lcollision;
  bool bau, beu;

  km_overflow = FALSE;
  needabort = FALSE;
  lastsuccess = a;
  if (!km_printing)
    v_hide_c(GLOB vdi_hand);
  /* Sicherheitshalber nochmals berechnen (besonders fuers Debugging,
   * wo km_scale zwischendurch geaendert werden kann)
   */
  km_rescale();
  memcpy(bbackup, km_setb, sizeof(km_setb));	/* Merken fuer Taktanfaenge */
  
  /* Hole aktuelle Info zur Position 1 */
  km_taktinfo(offset + a, &upper);
  lower = upper;

  ki_whole_system(X0, Y0, X1-X0);
  newmaxx = maxx = X0 + np[SYS].w + DS;
  sprintf(s, "%d", upper.tae->zaehler);
  ki_text(maxx, YV + 2*H, s, &newmaxx);
  ki_text(maxx, YB + 2*H, s, &newmaxx);
  sprintf(s, "%d", upper.tae->nenner);
  ki_text(maxx, YV + 4*H, s, &newmaxx);
  ki_text(maxx, YB + 4*H, s, &newmaxx);
  
  /* Beide Be-/Kreuzhaufen malen */
  km_show_heading(newmaxx, YV + 3 * H);
  if (km_scale <= 0)
    w = np[SHASH].w;
  else
    w = np[SBE].w;

  newmaxx = km_show_heading(newmaxx, YB + 4 * H);
  newupx = newlox = newmaxx;
  if (resume)
    memcpy(ueberbleibsel, ubb, sizeof(ueberbleibsel));
  else
    memset(ueberbleibsel, 0, sizeof(ueberbleibsel));

  /* Get the address of the first bar we have to draw */
  km_taktinfo(offset + a, &next);
  km_nexttakt(&next, &next);
  
  noe = noe_beg;
  /* Ueberspringe alles vor der ersten auszugebenden Einsatzzeit */
  while (noe != NULL && noe->time < a)
    noe = noe->next;
  /* Append a very late note as a sentinel */
  if (noe == NULL)
    noe = &sentinel;
  while (noe != NULL && !km_overflow && !needabort)
  {
    curtime = noe->time;
    /* An jedem Takt einen Zwischenhalt einfuegen */
    if (curtime + offset > next.time)
    {
      /* Emergency exit (WUERG) */
      if (curtime >= next.time - offset)
        needabort = TRUE;
      curtime = next.time - offset;
      maxx = newmaxx;
      upx = newupx;
      lox = newlox;
    }
    else
    {
      maxx = newmaxx + DW;
      upx = newupx + DW;
      lox = newlox + DW;
    }
    /* We did it? */
    if (curtime > e)
      break;

    memset(be, 0, sizeof(be));
    restart = noe;
    akkbe = maxbe = 0;
    hasup = haslo = FALSE;
    km_taktinfo(curtime + offset, &new);
    curr = new;

    /***********************************************/
    /* Nullter Durchlauf: schauen, wo es Noten hat */
    /***********************************************/
    while (noe != NULL && noe->time == curtime)
    {
      if (noe->dauer == 0 || GLOB score.enabled[noe->sound - 1])
      {
        /* ...und schauen, ob es unten und oben mindestens eine Note hat */
        if (km_isviolin(noe->hoehe))
          hasup = TRUE;
        else
          haslo = TRUE;
      }
      noe = noe->next;
    }

    /**********************************************************/
    /* Zwischendurch allfaellige Pausen und Taktstriche malen */
    /**********************************************************/
    taktseen = FALSE;
    if (new.offset == 0 && restart->time != a && !km_overflow)
    {
      newupx = upx;
      newlox = lox;
      if (new.takt > upper.takt)
      {
        km_pause(upx, YV, upper.width - upper.offset, &newupx);
        upper.offset = 0;
        upper.takt++;
      }
      if (new.takt > lower.takt)
      {
        km_pause(lox, YB, upper.width - lower.offset, &newlox);
        lower.offset = 0;
        lower.takt++;
      }
      if (newlox > newupx)
        lox = upx = newlox + TAKTL;
      else
        lox = upx = newupx + TAKTL;
      ki_takt(lox, YV);
      ki_takt(upx, YB);
      if (!km_overflow)
      {
        temp = lower;
        lastsuccess = km_time0(&temp);
        if (lastxsuccess != NULL)
          *lastxsuccess = lox - TAKTL + 1;
        memcpy(ubb, ueberbleibsel, sizeof(ueberbleibsel));
      }
      maxx = lox = upx = lox + TAKTR;
#pragma warn -aus	/* Variable is assigned a value which is never used */
      taktseen = TRUE;	/* PC kennt sich da mit Schleifen nicht gut aus... */
#pragma warn .aus
      /* In diesem Takt gesetzte Aufloesungen, Bes und Kreuze vergessen */
      memcpy(km_setb, bbackup, sizeof(km_b));
    }

    if (taktseen)
    {
      upper = new;
      km_time0(&upper);
      lower = upper;
      km_nexttakt(&upper, &next);
    }

    /**************************/
    /* Generelle Pausen malen */
    /**************************/
    if (hasup && upper.time < new.time)
    {
      km_pause(upx, YV, new.offset - upper.offset, &newupx);
      upx = newupx;
      if (upx > maxx)
        maxx = upx;
    }
    if (haslo && lower.time < new.time)
    {
      km_pause(lox, YB, new.offset - lower.offset, &newlox);
      lox = newlox;
      if (lox > maxx)
        maxx = lox;
    }

    /* Allfaellige Noten auf Gleichstand bringen */    
    if (hasup)
      upx = maxx;
    if (haslo)
      lox = maxx;
    
    /**************************************************/
    /* Erster Durchlauf: Anzahl be/kreuz bestimmen... */
    /**************************************************/
    noe = restart;
    while (noe != NULL && noe->time == curtime)
    {
      if (noe->dauer == 0 || GLOB score.enabled[noe->sound - 1])
      {
        km_y(noe->hoehe, &be[noe->hoehe - 1]);
        /* Allfaellige schon gesetzte Bes/Kreuze vergessen */
        be[noe->hoehe - 1] -= km_setb[noe->hoehe - 1];
        if (be[noe->hoehe - 1] < 0)
          be[noe->hoehe - 1] = -be[noe->hoehe - 1];
        if (be[noe->hoehe - 1] != 0)
        {
          if (be[noe->hoehe - 1] > maxbe)
            maxbe = be[noe->hoehe - 1];
          for (i = (noe->hoehe > 1 + 2 ? noe->hoehe - 2 : 1); 
               i < (noe->hoehe < 71 - 2 ? noe->hoehe + 2 : 71); i++)
          {
            if (i != noe->hoehe && be[i - 1] > akkbe)
              akkbe = be[i - 1];
          }
        }
      }
      noe = noe->next;
    }
    
    /*************************************/
    /* Zweiter Durchlauf: be/kreuz malen */
    /*************************************/
    be1 = be2 = 0;
    for (i = 1; i <= 71; i++)
    {
      if (be[i - 1] != 0)
      {
        y = km_y(i, &tmp);
        currbe = tmp - km_setb[i - 1];
        /* Aenderung merken */
        km_chb(i, tmp);
        if (be1 != 0 || be2 != 0)
        {
          /* weiter vorstellen */
          if (currbe < 0)
          {
            currbe = -currbe;
            for (j = 0; j < currbe; j++)
            {
              if (km_scale <= 0)
                ki_draw(SHASH, maxx + (akkbe - j - 1) * w, y);
              else
                ki_draw(SNULL, maxx + (akkbe - j - 1) * w, y);
            }
          }
          else
          {
            for (j = 0; j < currbe; j++)
            {
              if (km_scale <= 0)
                ki_draw(SNULL, maxx + (akkbe - j - 1) * w, y);
              else
                ki_draw(SBE, maxx + (akkbe - j - 1) * w, y);
            }
          }
        }
        else
        {
          /* Direkt vor die Noten */
          if (currbe < 0)
          {
            currbe = -currbe;
            for (j = 0; j < currbe; j++)
            {
              if (km_scale <= 0)
                ki_draw(SHASH, maxx + (akkbe + maxbe - j - 1) * w, y);
              else
                ki_draw(SNULL, maxx + (akkbe + maxbe - j - 1) * w, y);
            }
          }
          else
          {
            for (j = 0; j < currbe; j++)
            {
              if (km_scale <= 0)
                ki_draw(SNULL, maxx + (akkbe + maxbe - j - 1) * w, y);
              else
                ki_draw(SBE, maxx + (akkbe + maxbe - j - 1) * w, y);
            }
          }
        }
      }
      be2 = be1;
      be1 = be[i - 1];
    }
    if (haslo)
      lox += w * (akkbe + maxbe);
    if (hasup)
      upx += w * (akkbe + maxbe);
    
    /******************************************************/
    /* Dritter Durchlauf: Notenkopfueberlagerungen finden */
    /******************************************************/
    memset(km_yarr, 0, sizeof(km_yarr));
    lcollision = FALSE;
    noe = restart;
    while (noe != NULL && noe->time == curtime)
    {
      if (noe->dauer == 0 || GLOB score.enabled[noe->sound - 1])
        km_yarr[noe->hoehe - 1] = km_y(noe->hoehe, NULL);
      noe = noe->next;
    }
    /* Taktanfang? Ueberbleibsel noch mitnehmen */
    if (curr.offset == 0)
    {
      for (i = 0; i < 71; i++)
      {
        if (ueberbleibsel[i] != 0)
          km_yarr[i] = km_y(i + 1, NULL);
      }
    }
    for (i = 0; i < 71; i++)
    {
      tmp = km_yarr[i];
      if (tmp > 0)
      {
        for (j = 1; j < 4; j++)
        {
          /* Fallen sie zusammen? */
          if (km_yarr[i + j] <= tmp && km_yarr[i + j] > tmp - H)
          {
            isup = km_upwards(i + 1);
            /* Beide in die gleiche Richtung? */
            if (isup == km_upwards(i + j + 1))
            {
              /* Die hoehere Note kehren, da es sonst noch mehr Probleme gibt */
              km_yarr[i + j] = -km_yarr[i + j];
              if (isup)
              {
                /* Hier verschieben sich die ganzen Noten noch */
                lcollision = TRUE;
              }
            }
          }
        }
      }
    }
    
    if (lcollision)
    {
      if (hasup)
        upx += np[I4U].w;
      if (haslo)
        lox += np[I4U].w;
    }

    newlox = lox;
    newupx = upx;

    /**********************************/
    /* Vierter Durchlauf: Noten malen */
    /**********************************/
    beu = FALSE;
    /* Zuerst die aus dem Ueberbleibsel */
    if (curr.offset == 0)
    {
      for (i = 0; i < 71; i++)
      {
        if (ueberbleibsel[i] != 0)
        {
          beu = TRUE;
          km_taktinfo(curtime + ueberbleibsel[i] + offset, &new);
          dauer = ueberbleibsel[i];
          if (new.time > next.time)
          {
            /* In den naechsten Takt splitten */
            ueberbleibsel[i] = curtime + ueberbleibsel[i] + offset
                               - next.time;
            dauer = noe->dauer - ueberbleibsel[i];
            new = next;
            bau = TRUE;
          }
          else
          {
            ueberbleibsel[i] = 0;
            bau = FALSE;
          }

          if (km_isviolin(i + 1))
          {
            km_note(upx, i + 1, dauer * 256
                    / MX(curr.tae->nenner * curr.tae->aufloesung, 16), &newupx, restart,
                    km_y(i + 1, NULL), bau, beu, TRUE);
            if (new.time > upper.time)
              upper = new;
          }
          else
          {
            km_note(lox, i + 1, dauer * 256
                    / MX(curr.tae->nenner * curr.tae->aufloesung, 16), &newlox, restart,
                    km_y(i + 1, NULL), bau, beu, TRUE);
            if (new.time > lower.time)
              lower = new;
          }
        }
      }
    }
    
    /* Jetzt die neuen Noten */
    noe = restart;
    while (noe != NULL && noe->time == curtime)
    {
      if (noe->dauer == 0 || GLOB score.enabled[noe->sound - 1])
      {
        km_taktinfo(noe->time + noe->dauer + offset, &new);
        dauer = noe->dauer;
        if (new.time > next.time)
        {
          /* In den naechsten Takt splitten */
          ueberbleibsel[noe->hoehe - 1] = noe->time + noe->dauer + offset
                                          - next.time;
          dauer = noe->dauer - ueberbleibsel[noe->hoehe - 1];
          new = next;
          bau = TRUE;
        }
        else
          bau = FALSE;

        if (km_isviolin(noe->hoehe))
        {
          km_note(upx, noe->hoehe, dauer * 256
                  / MX(curr.tae->nenner * curr.tae->aufloesung, 16), &newupx, restart,
                  km_yarr[noe->hoehe - 1], bau, beu, FALSE);
          if (new.time > upper.time)
            upper = new;
        }
        else
        {
          km_note(lox, noe->hoehe, dauer * 256
                  / MX(curr.tae->nenner * curr.tae->aufloesung, 16), &newlox, restart,
                  km_yarr[noe->hoehe - 1], bau, beu, FALSE);
          if (new.time > lower.time)
            lower = new;
        }
      }
      noe = noe->next;
    }
    if (newlox > newupx)
      newmaxx = newlox;
    else
      newmaxx = newupx;

    /* Append a very late note as a sentinel */
    if (noe == NULL)
      noe = &sentinel;
  }
  if (!km_printing)
    v_show_c(GLOB vdi_hand, 1);

  /* Sind wir fertig geworden, aber nicht an einem Taktende? */
  if (!km_overflow && curtime > e && lastsuccess != e)
  {
    lastsuccess = e;
    if (lastxsuccess != NULL)
      *lastxsuccess = newmaxx - TAKTL + 1 - DW;
  }

  return lastsuccess;
}

