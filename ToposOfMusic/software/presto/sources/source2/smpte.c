/*
 * Teile der SMPTE-Routinen fuer Presto
 * (auch andere Module fuer SMPTE angepasst)
 *
 * (c) 1992 Marcel Waldvogel
 *
 */

#include "system.h"

#include <aes.h>
#include <tos.h>
#include <stdio.h>
#include <string.h>

#include "mdz71.h"
#include "presto.h"
#include "global.h"
#include "proto.h"


static const char sf24[24] =
  {  0,  8, 16,  25, 33, 41,  50, 58, 66,  75, 83, 91,
   100,108,116, 125,133,141, 150,158,166, 175,183,191  };
static const char sf30[30] =
  {  0,  6, 13,  20, 26, 33,  40, 46, 53,  60, 66, 73,  80, 86, 93,
   100,106,113, 120,126,133, 140,146,153, 160,166,173, 180,186,193  };
static const char qf24[4] = {0, 2, 4, 6};
static const char qf30[4] = {0, 2, 3, 5};

static long start;
static Aint quarter, frame, second, minute, hour;
static Aint format, f29;
static char ptext[9];

void smpte_reset_timer(void)
{
  quarter = frame = second = minute = hour = format = f29 = 0;
  smpte_reset_state();
  clear_midi();
}

unsigned long smpte_frame(Aint frame, Aint quarter)
{
  switch (format)
  {
  case 24:
    return sf24[frame] + qf24[quarter];
  case 25:
    return 8 * frame + 2 * quarter;
  case 29:	/* 29 ist allermeistens identisch mit 30 */
  case 30:
    return sf30[frame] + qf30[quarter];
  default:
    return 0;
  }
}

unsigned Aint smpte_which_frame(unsigned Aint tstel)
{
  /* Ohne Rundung! */
  return umuldivn(format, tstel, 200);
}

long modday(long x)
{
  while (x > 24L * 60 * 60 * 200)
    x -= 24L * 60 * 60 * 200;
  while (x < 0)
    x += 24L * 60 * 60 * 200;
  return x;
}

void smpte_add(Aint digit, Aint value)
{
  if (format == 0)
    return; /* Noch nichts tun, keine gueltige Zeit */

  switch (digit) /* Alles faellt durch! */
  {
  case 0:
    quarter += value;
    value = quarter / 4;	/* Carry? (-1, 0, +1) */
    if (value == 0)		/* Noe, alles ok */
      return;
    quarter = quarter % 4;
  case 1:
    frame += value;
    value = value / format;
    if (value == 0)
      return;
    frame = value % format;
  case 2:
    second += value;
    value = value / 60;
    if (value == 0)
      return;
    second = value % 60;
  case 3:
    minute += value;
    value = value / 60;
    if (value == 0)
      return;
    frame = value % 60;
  case 4:
    hour += value;
    value = value / 24;
    if (value == 0)
      return;
    hour = value % 24;
  }
}

/* the new values */
static Aint nfr, nsec, nmin, nhr, nfmt;
static Aint dir, which, loc, bits;

void smpte_reset_state(void)
{
  nfr = nsec = nmin = nhr = nfmt = dir = which = loc = bits = 0;
}

void smpte_update(void)
{
  f29    = nfmt;
  format = (nfmt == 29) ? 30 : nfmt;
  hour   = nhr;
  minute = nmin;
  second = nsec;
  frame  = nfr;
}

void smpte_get_byte(void)
{
  unsigned char b, l, h;
  static const char fmts[4] = {24, 25, 29, 30};

  b = Bconin(3);
  if (b >= 0xf8)
    return;			/* Ignore other real-time messages */
  
  if (b & 0x80)			/* New message seen */
    loc = 0;

  switch (loc)
  {
  case 0:
    switch (b)
    {
    case 0xf1: loc--; break;	/* Quarter frame */
    case 0xf0: loc++; break;	/* Full message */
    }
    break;

  case -1:			/* 2nd byte of quarter frame */
    l = b & 0x0f;
    h = b >> 4;
    
    /* Calculate direction for the first time */
    if (dir == 0)
      if ((h & 0xf0) == 0x00)
        which = 7;
      else
        if ((h & 0xf0) == 0x70)
          which = 0;

    /* Calculate direction */
    if (((which + 1) & 0x07) == h)
      dir = 1;
    else
      if (((which - 1) & 0x07) == h)
        dir = -1;
      else
        dir = 0;	/* Something wrong, wait for next full message */
    smpte_add(0, dir);	/* Add/Sub a quarter */

    switch (h)
    {
    case 0:	nfr = (nfr & 0xf0) | l; break;
    case 1:	nfr = (nfr & 0x0f) | ((l & 1) << 4); break;
    case 2:	nsec = (nsec & 0xf0) | l; break;
    case 3:	nsec = (nsec & 0x0f) | ((l & 3) << 4); break;
    case 4:	nmin = (nmin & 0xf0) | l; break;
    case 5:	nmin = (nmin & 0x0f) | ((l & 3) << 4); break;
    case 6:	nhr = (nhr & 0xf0) | l; break;
    case 7:	nhr = (nhr & 0x0f) | ((l & 1) << 4);
    		nfmt = fmts[(l & 6) >> 1];
    		break;
    }
    which = h;
    bits |= (1 << h);
    if ((h == 7 && dir == 1) || (h == 0 && dir == -1))
    {
      if (bits == 0xff)
      {
        /* Our time is now fully received */
        smpte_update();
      }
      bits = 0;
    }
    break;

  case 1:			/* Full message */
    if (b == 0x7f)		/* System-common sysex */
      loc++;
    else
      loc = 0;
    break;
  case 2:			/* Ignore channel */
    loc++;
    break;
  case 3:			/* Sub-ID 1 & 2 */
  case 4:
    if (b == 0x01)
      loc++;
    else
      loc = 0;
    break;
  case 5:
    bits = 0;	/* Ok, getting a full message, ignore pending quarters */
    nhr = b & 0x1f;
    nfmt = fmts[b >> 5];
    loc++;
    break;
  case 6:
    nmin = b & 0x3f;
    loc++;
    break;
  case 7:
    nsec = b & 0x3f;
    loc++;
    break;
  case 8:
    nfr = b & 0x1f;
    smpte_update();
    loc = 0;			/* End of stream */
    break;
  }
}

signed long smpte_get_time(void)
{
  long time;

  while (Bconstat(3))
    smpte_get_byte();

#ifndef NDEBUG
  printf("\033H%02d:%02d:%02d:%02d (%02d)", hour, minute, second, frame, format);
#endif
  /* Time not yet valid */
  if (format == 0)
    return -1;
  /* aktuelle Zeit in 200stel-Sekunden */
  time = ((hour * 60L + minute) * 60 + second) * 200 + smpte_frame(frame, quarter);
  time -= start;
  /* Zeit in den Bereich +/- 12 Stunden bringen */
  if (time > 12L * 60 * 60 * 200)
    time -= 24L * 60 * 60 * 200;
  if (time < -12L * 60 * 60 * 200)
    time += 24L * 60 * 60 * 200;
  return time + GLOB realt_offset;
}


Aint smpte_nextdigit(const char **s)
{
  Aint retval;

  if (**s < '0' || **s > '9')
    retval = 0;
  else
    retval = **s - '0';

  if (**s != '\0')
    (*s)++;
  return retval;
}

Aint smpte_int(const char **s)
{
  Aint retval;
  
  retval = 10 * smpte_nextdigit(s);
  retval +=     smpte_nextdigit(s);
  return retval;
}

Aint smpte_maxint(const char **s, Aint max)
{
  Aint retval;
  
  retval = smpte_int(s);
  if ((unsigned) retval > max)
    return max;
  else
    return retval;
}

void smpte_set_format(Aint but, bool draw)
{
  radio_select(smpte, SM24, FALSE, draw);
  radio_select(smpte, SM25, FALSE, draw);
  radio_select(smpte, SM29, FALSE, draw);
  radio_select(smpte, SM30, FALSE, draw);
  radio_select(smpte, but,  TRUE,  draw);
}

Aint smpte_get_format(void)
{
  if (smpte[SM25].ob_state & SELECTED)
    return 25;
  if (smpte[SM29].ob_state & SELECTED)
    return 29;
  if (smpte[SM30].ob_state & SELECTED)
    return 30;
  /* Default ist 24 */
  return 24;
}

Aint smpte_format2but(Aint format)
{
  switch (format)
  {
  case 25: return SM25;
  case 29: return SM29;
  case 30: return SM30;
  default: return SM24;
  }
}

Aint smpte_but2format(Aint but)
{
  switch (but)
  {
  case SM25: return 25;
  case SM29: return 29;
  case SM30: return 30;
  default:   return 24;
  }
}

void smpte_set_beginn(Aint but)
{
  radio_select(smpte, SMBEGINN, FALSE, TRUE);
  radio_select(smpte, SMBLOCK,  FALSE, TRUE);
  radio_select(smpte, but,      TRUE,  TRUE);
}

Aint smpte_get_beginn(void)
{
  if ((smpte[SMBEGINN].ob_state & SELECTED)
   || GLOB anfang == 0)
    return 0;
  else
    return 1;
}

Aint smpte_beginn2but(Aint beginn)
{
  if (beginn)
    return SMBEGINN;
  else
    return SMBLOCK;
}

Aint smpte_but2beginn(Aint but)
{
  if (but == SMBEGINN)
    return 0;
  else
    return 1;
}

void smpte_parse(const char *s)
{
  Aint hour, minute, second, frame;

  hour   = smpte_maxint(&s, 23);
  minute = smpte_maxint(&s, 59);
  second = smpte_maxint(&s, 59);
  frame  = smpte_maxint(&s, smpte_get_format() - 1);
  
  start = ((hour * 60L + minute) * 60 + second) * 200 + smpte_frame(frame, 0);

  if (smpte_get_beginn() != 0)
    start -= mt_stom_time(GLOB anfang, TRUE, -1);
  else
    start -= mt_stom_time(score_time(), TRUE, -1);

  start = modday(start);
}

void smpte_unparse(char *s)
{
  Aint hr, min, sec, fr;
  long t;

  t = start;
  if (smpte_get_beginn() != 0)
    t += mt_stom_time(GLOB anfang, TRUE, -1);
  else
    t += mt_stom_time(score_time(), TRUE, -1);

  /* In den Bereich 00:00:00.00s-23:59:59.995s bringen */
  t = modday(t);

  fr = smpte_which_frame((Aint) (t % 200));
  t /= 200;
  sec = (Aint) (t % 60);
  t /= 60;
  min = (Aint) (t % 60);
  t /= 60;
  hr = (Aint) (t % 24);
  sprintf(s, "%02d%02d%02d%02d", hr, min, sec, fr);
  strcpy(ptext, s);
}

Aint smpte_touchexit(Aint but)
{
  /* Nur parsen, falls der Benutzer etwas geaendert hat, um die
     Rundungsfehler zu minimieren */
  if (strcmp(ptext, smpte[SMTIME].ob_spec.tedinfo->te_ptext) != 0)
    smpte_parse(smpte[SMTIME].ob_spec.tedinfo->te_ptext);
  switch (but)
  {
  case SM24:
  case SM25:
  case SM29:
  case SM30:
    smpte_set_format(but, TRUE);
    f29 = smpte_get_format();
    /* format ist 24, 25 oder 30 */
    format = (f29 == 29) ? 30 : f29;
    break;
  case SMBEGINN:
  case SMBLOCK:
    smpte_set_beginn(but);
    break;
  }
  format = smpte_get_format();

  smpte_unparse(smpte[SMTIME].ob_spec.tedinfo->te_ptext);
  objc_draw(smpte, SMTIME, 1, GRECT(GLOB desk));
  return FALSE;
}

void smpte_dialog(void)
{
  unsigned long oldstart = start;

  set_timemap(TRUE, 1);
  if (GLOB anfang == 0)
  {
    smpte[SMBEGINN].ob_state |= DISABLED;
    smpte[SMBLOCK ].ob_state |= DISABLED;
  }
  else
  {
    smpte[SMBEGINN].ob_state &= ~DISABLED;
    smpte[SMBLOCK ].ob_state &= ~DISABLED;
  }
  smpte_set_format(smpte_format2but(f29), FALSE);
  smpte_unparse(smpte[SMTIME].ob_spec.tedinfo->te_ptext);

  if (do_xdialog(smpte, 0, smpte_touchexit) == SMOK)
  {
    /* Nur parsen, falls der Benutzer etwas geaendert hat, um die
       Rundungsfehler zu minimieren */
    if (strcmp(ptext, smpte[SMTIME].ob_spec.tedinfo->te_ptext) != 0)
    smpte_parse(smpte[SMTIME].ob_spec.tedinfo->te_ptext);
  }
  else
    start = oldstart;
}


