/*
 * $Id: treecomp.c,v 14.12 92/07/18 21:38:52 marcel Exp $
 *
 * $Log:	treecomp.c,v $
 * Revision 14.12  92/07/18  21:38:52  marcel
 * Eigener
 * 
 * Revision 14.11  92/06/28  14:37:24  marcel
 * NeXTified
 * 
 */
#include <system.h>
#include <proto.h>

#include <aes.h>
#include <vdi.h>
#include <tos.h>
#include "tss.h"
#include "treecomp.h"
#include <stddef.h>
#include <string.h>

#include "tss_lib.h"

/*#include <global.h>*/
extern BITBLK *mbutton, *buttons, *pbuttons, *hbuttons;


#ifndef DRAW_AS_CIRCLES
Aint RadioOff16[16] =	{0, 960, 3120, 4104, 8196, 8196, 16386, 16386,
			16386, 16386, 8196, 8196, 4104, 3120, 960, 0};
Aint RadioOn16[16] =	{0, 960, 3120, 4104, 9156, 10212, 20466, 20466,
			20466, 20466, 10212, 9156, 4104, 3120, 960, 0};
Aint RadioOff8[8] =	{4080, 12300, 16386, 16386, 16386, 12300, 4080, 0};
Aint RadioOn8[8] =	{4080, 12300, 18402, 20466, 18402, 12300, 4080, 0};

static Aint colors[2] =     {BLACK, WHITE};
#endif


Aint cdecl (*UserBlock[256]) (PARMBLK *Pblk);

#ifdef MAX_SPECIAL_OBJS
USERBLK ub_buf[MAX_SPECIAL_OBJS]; /* mw */
#ifdef COMPILE_ONLY_ONCE
Aint ub_buf_used = 0;
#endif
#endif

Aint cdecl NoObject (PARMBLK *Pblk) 
{
  return Pblk->pb_currstate;
}



Aint cdecl BoxTextButton(PARMBLK *Pblk) 
{
  char *label;
  VDIBOX rect;
  Aint xy[10];

  rect.top.x = Pblk->pb_xc;
  rect.top.y = Pblk->pb_yc;
  rect.bot.x = Pblk->pb_xc + Pblk->pb_wc - 1;
  rect.bot.y = Pblk->pb_yc + Pblk->pb_hc - 1;
  vs_clip (VDI_handle, SET, (Aint*)&rect);

  vswr_mode (VDI_handle, MD_REPLACE);
  vsl_color (VDI_handle, BLACK);

  xy[0] = xy[2] = xy[8] = Pblk->pb_x;
  xy[1] = xy[7] = xy[9] = Pblk->pb_y;
  xy[4] = xy[6] =         Pblk->pb_x + Pblk->pb_w - 1;
  xy[3] = xy[5] =         Pblk->pb_y + Pblk->pb_h - 1 - char_height / 2;
  v_pline(VDI_handle, 5, xy);

  label = (char*)Pblk->pb_parm;
  v_gtext(VDI_handle, Pblk->pb_x + char_width,
	  Pblk->pb_y - char_height / 2, label);

  return Pblk->pb_currstate;
}


Aint cdecl TitleText(PARMBLK *Pblk) 
{
  char *label;
  POINT text;
  VDIBOX rect;
  Aint xy[4];

  rect.top.x = Pblk->pb_xc;
  rect.top.y = Pblk->pb_yc;
  rect.bot.x = Pblk->pb_xc + Pblk->pb_wc - 1;
  rect.bot.y = Pblk->pb_yc + Pblk->pb_hc - 1;
  vs_clip (VDI_handle, SET, (Aint*)&rect);

  label = (char*)Pblk->pb_parm;

  rect.top.x = Pblk->pb_x;
  rect.top.y = Pblk->pb_y;
  rect.bot.x = Pblk->pb_x + Pblk->pb_w - 1;
  rect.bot.y = Pblk->pb_y + Pblk->pb_h - 1;

  text.x = Pblk->pb_x;
  text.y = Pblk->pb_y + (Pblk->pb_h - char_height) / 2;

  vswr_mode (VDI_handle, MD_REPLACE);
  vsl_color (VDI_handle, BLACK);

  v_gtext (VDI_handle, text.x, text.y, label);

  xy[0] = Pblk->pb_x;
  xy[2] = Pblk->pb_x + Pblk->pb_w - 1;
  xy[1] = xy[3] = Pblk->pb_y + Pblk->pb_h;
  v_pline(VDI_handle, 2, xy);

  return Pblk->pb_currstate;
}


Aint cdecl SwitchButton(PARMBLK *Pblk) 
{
#ifdef DRAW_AS_CIRCLE
  Aint x, y, xr, yr;
  bfobspec obspec;
#else
  Aint pxy[16];
  MFDB form = {NULL, 0, 0, 1, 0, 1, 0, 0, 0};
#endif
  boolean selected;
  VDIBOX rect;

  /*
    ausgewertet werden:
    
    ob_state:
    SELECTED    - macht ein Kreuz
    
    ob_spec:
    framecol    - Rahmenfarbe
    textcol     - Farbe vom Kreuz
    interiorcol - F\"ullfarbe
    
    
    nicht ausgewertet werden:
    
    ob_state:
    CROSSED     - w\"are dumm...
    
    ob_spec:
    character   - nicht n\"otig
    framesize   - zu viel Arbeit!
    textmode    - kein Text vorhanden
    fillpattern - w\"are unsch\"on
    
    */

  rect.top.x = Pblk->pb_xc;
  rect.top.y = Pblk->pb_yc;
  rect.bot.x = Pblk->pb_xc + Pblk->pb_wc - 1;
  rect.bot.y = Pblk->pb_yc + Pblk->pb_hc - 1;
  vs_clip (VDI_handle, SET, (Aint*)&rect);

  vswr_mode (VDI_handle, MD_REPLACE);
  vsf_interior (VDI_handle, 1);
  vsf_perimeter (VDI_handle, UNSET);
  vsl_type (VDI_handle, 1);
  vsl_ends (VDI_handle, 0, 0);

  selected = Pblk->pb_currstate & SELECTED;

#ifdef DRAW_AS_CIRCLES
  obspec = *(bfobspec*)&Pblk->pb_parm;

  xr = Pblk->pb_w >> 1;
  yr = Pblk->pb_h >> 1;
  x = Pblk->pb_x + xr;
  y = Pblk->pb_y + yr;

  if (Pblk->pb_prevstate == Pblk->pb_currstate) 
  {
    vsf_color (VDI_handle, obspec.interiorcol);
    v_ellipse (VDI_handle, x, y, xr, yr);

    vsl_color (VDI_handle, obspec.framecol);
    vsl_width (VDI_handle, 1);
    v_ellarc (VDI_handle, x, y, xr, yr, 0, 3600);

    if (!selected) goto done;
  }

  vsf_color (VDI_handle, selected? obspec.textcol : obspec.interiorcol);
  v_ellipse (VDI_handle, x, y, xr-3, yr-3);

 done:
#else
  pxy[0] = 0;
  pxy[1] = 0;
  pxy[4] = Pblk->pb_x;
  pxy[5] = Pblk->pb_y;

  if (char_height >= 16)
  {
      form.fd_addr = selected ? RadioOn16 : RadioOff16;
      form.fd_w = 16;
      form.fd_h = 16;
      pxy[2] = pxy[0] + 15;
      pxy[3] = pxy[1] + 15;
      pxy[6] = pxy[4] + 15;
      pxy[7] = pxy[5] + 15;
  }
  else
  {
      form.fd_addr = selected ? RadioOn8 : RadioOff8;
      form.fd_w = 8;
      form.fd_h = 8;
      pxy[2] = pxy[0] + 7;
      pxy[3] = pxy[1] + 7;
      pxy[6] = pxy[4] + 7;
      pxy[7] = pxy[5] + 7;
  }
  vrt_cpyfm(VDI_handle, MD_REPLACE, pxy, &form, &screen, colors);
#endif
  return Pblk->pb_currstate & ~(SELECTED|CROSSED);
}


Aint cdecl CrossedButton(PARMBLK *Pblk)
{
  Aint aux;
  boolean selected;
  VDIBOX rect;
  POINT frame[5];
  bfobspec obspec;

  /*
    ausgewertet werden:
    
    ob_state:
    SELECTED    - macht ein Kreuz
    
    ob_spec:
    framecol    - Rahmenfarbe
    textcol     - Farbe vom Kreuz
    interiorcol - F\"ullfarbe
    
    
    nicht ausgewertet werden:
    
    ob_state:
    CROSSED     - w\"are dumm...
    
    ob_spec:
    character   - nicht n\"otig
    framesize   - zu viel Arbeit!
    textmode    - kein Text vorhanden
    fillpattern - w\"are unsch\"on
    
    */

  rect.top.x = Pblk->pb_xc;
  rect.top.y = Pblk->pb_yc;
  rect.bot.x = Pblk->pb_xc + Pblk->pb_wc - 1;
  rect.bot.y = Pblk->pb_yc + Pblk->pb_hc - 1;
  vs_clip (VDI_handle, SET, (Aint*)&rect);

  rect.top.x = Pblk->pb_x;
  rect.top.y = Pblk->pb_y;
  rect.bot.x = Pblk->pb_x + Pblk->pb_w - 1;
  rect.bot.y = Pblk->pb_y + Pblk->pb_h - 1;

  vswr_mode (VDI_handle, MD_REPLACE);
  vsl_type (VDI_handle, 1);
  vsl_ends (VDI_handle, 0, 0);

  selected = Pblk->pb_currstate & SELECTED;
  obspec = *(bfobspec*)&Pblk->pb_parm;

  if (Pblk->pb_prevstate == Pblk->pb_currstate)
  {
    vsf_interior (VDI_handle, 1);
    vsf_color (VDI_handle, obspec.interiorcol);
    vsf_perimeter (VDI_handle, UNSET);
    v_bar (VDI_handle, (Aint*)&rect);

    frame[0].x = rect.top.x;
    frame[0].y = rect.top.y;
    frame[1].x = rect.bot.x;
    frame[1].y = rect.top.y;
    frame[2].x = rect.bot.x;
    frame[2].y = rect.bot.y;
    frame[3].x = rect.top.x;
    frame[3].y = rect.bot.y;
    frame[4].x = rect.top.x;
    frame[4].y = rect.top.y;
    vsl_color (VDI_handle, obspec.framecol);
    vsl_width (VDI_handle, 1);
    v_pline (VDI_handle, 5, (Aint*)frame);

    if (!selected) goto done;
  }


  vsl_color (VDI_handle, selected? obspec.textcol : obspec.interiorcol);
  vsl_width (VDI_handle, 1);

  rect.top.x++;
  rect.top.y++;
  rect.bot.x--;
  rect.bot.y--;
  v_pline (VDI_handle, 2, (Aint *)&rect);

  aux = rect.top.y;
  rect.top.y = rect.bot.y;
  rect.bot.y = aux;
  v_pline (VDI_handle, 2, (Aint *)&rect);

 done:
  return Pblk->pb_currstate & ~(SELECTED|CROSSED);
}


Aint cdecl RoundButton(PARMBLK *Pblk)
{
  char *label;
  Aint flags;
  Aint width;
  boolean selected;
  POINT text;
  VDIBOX rect;

  rect.top.x = Pblk->pb_xc;
  rect.top.y = Pblk->pb_yc;
  rect.bot.x = Pblk->pb_xc + Pblk->pb_wc - 1;
  rect.bot.y = Pblk->pb_yc + Pblk->pb_hc - 1;
  vs_clip (VDI_handle, SET, (Aint *)&rect);

  flags = Pblk->pb_tree[Pblk->pb_obj].ob_flags;
  width = 1;
  if (flags & EXIT) width++;
  if (flags & DEFAULT) width++;

  label = (char*)Pblk->pb_parm;

  rect.top.x = Pblk->pb_x - width;
  rect.top.y = Pblk->pb_y - width;
  rect.bot.x = Pblk->pb_x + Pblk->pb_w + width - 1;
  rect.bot.y = Pblk->pb_y + Pblk->pb_h + width - 1;

  text.x = Pblk->pb_x + ((Pblk->pb_w - char_width * (Aint)strlen(label)) >> 1);
  text.y = Pblk->pb_y + (Pblk->pb_h - char_height) / 2;

  vswr_mode (VDI_handle, MD_REPLACE);
  vsf_interior (VDI_handle, 1);
  vsf_perimeter (VDI_handle, UNSET);
  vsl_type (VDI_handle, 1);
  vsl_color (VDI_handle, BLACK);
  vsl_width (VDI_handle, width);

  selected = Pblk->pb_currstate & SELECTED;

  if ((Pblk->pb_prevstate ^ Pblk->pb_currstate) & SELECTED)
  {
    if (selected) goto invers;
    goto normal;
  }

  if (Pblk->pb_prevstate != Pblk->pb_currstate) goto done;

  if (selected) goto invers;

 normal:
  vsf_color (VDI_handle, WHITE);
  v_rfbox (VDI_handle, (Aint *)&rect);
  v_rbox (VDI_handle, (Aint *)&rect);
  v_gtext (VDI_handle, text.x, text.y, label);
  goto done;

 invers:
  vsf_color (VDI_handle, BLACK);
  v_rfbox (VDI_handle, (Aint *)&rect);
  v_gtext (VDI_handle, text.x, text.y, label);

 done:
  return Pblk->pb_currstate & ~SELECTED;
}


Aint cdecl TextButton(PARMBLK *Pblk, Aint cdecl ButtonFunc(PARMBLK *)) 
{
  char *label;
  POINT text;
  VDIBOX rect;
  PARMBLK box;

  rect.top.x = Pblk->pb_xc;
  rect.top.y = Pblk->pb_yc;
  rect.bot.x = Pblk->pb_xc + Pblk->pb_wc - 1;
  rect.bot.y = Pblk->pb_yc + Pblk->pb_hc - 1;
  vs_clip (VDI_handle, SET, (Aint *)&rect);

  box = *Pblk;
  box.pb_w = char_height - 2;
  box.pb_h = char_height - 2;
  box.pb_y += 1;
  box.pb_parm = 0x00011100L;

  if (Pblk->pb_currstate == Pblk->pb_prevstate)
  {
    label = (char*)Pblk->pb_parm;

    rect.top.x = Pblk->pb_x;
    rect.top.y = Pblk->pb_y;
    rect.bot.x = Pblk->pb_x + Pblk->pb_w - 1;
    rect.bot.y = Pblk->pb_y + Pblk->pb_h - 1;
   
    Pblk->pb_x += char_height + char_width;
    text.x = Pblk->pb_x;
    text.y = Pblk->pb_y + (Pblk->pb_h - char_height) / 2;
   
    vswr_mode(VDI_handle, MD_REPLACE);
    vsl_color(VDI_handle, BLACK);

    v_gtext(VDI_handle, text.x, text.y, label);
  }

  ButtonFunc(&box);

  return Pblk->pb_currstate & ~SELECTED;
}


Aint cdecl SwitchTextButton(PARMBLK *Pblk)
{
  return TextButton(Pblk, SwitchButton);
}


Aint cdecl CrossedTextButton(PARMBLK *Pblk)
{
  return TextButton(Pblk, CrossedButton);
}


Aint cdecl FlyButton(PARMBLK *Pblk)
{
  Aint xy[6];
  VDIBOX rect;

  rect.top.x = Pblk->pb_xc;
  rect.top.y = Pblk->pb_yc;
  rect.bot.x = Pblk->pb_xc + Pblk->pb_wc - 1;
  rect.bot.y = Pblk->pb_yc + Pblk->pb_hc - 1;
  vs_clip (VDI_handle, SET, (Aint *)&rect);

  vswr_mode(VDI_handle, MD_REPLACE);
  vsl_color(VDI_handle, BLACK);

  /* Restlichen Rahmen Zeichnen */
  xy[0] = Pblk->pb_x;
  xy[1] = Pblk->pb_y;
  xy[2] = Pblk->pb_x;
  xy[3] = Pblk->pb_y + Pblk->pb_h - 1;
  xy[4] = Pblk->pb_x + Pblk->pb_w - 1;
  xy[5] = Pblk->pb_y + Pblk->pb_h - 1;
  v_pline(VDI_handle, 3, xy);

  /* Noch zweite Reihe */
  xy[0]--;
  xy[2]--;
  xy[3]++;
  xy[5]++;
  v_pline(VDI_handle, 3, xy);
  
  xy[0] = Pblk->pb_x - 3;
  xy[1] = Pblk->pb_y - 3;
  xy[2] = Pblk->pb_x + Pblk->pb_w + 2;
  xy[3] = Pblk->pb_y + Pblk->pb_h + 2;
  v_pline(VDI_handle, 2, xy);

  return Pblk->pb_currstate;
}


Aint cdecl GraphicsButton(PARMBLK *Pblk)
{
  Aint   xy[8], x, y, w, h;
  MFDB   m;
  char	 ch;
  VDIBOX rect;
  BITBLK *bb;

  rect.top.x = Pblk->pb_xc;
  rect.top.y = Pblk->pb_yc;
  rect.bot.x = Pblk->pb_xc + Pblk->pb_wc - 1;
  rect.bot.y = Pblk->pb_yc + Pblk->pb_hc - 1;
  vs_clip(VDI_handle, SET, (Aint *)&rect);

  ch = ((TEDINFO *)Pblk->pb_parm)->te_ptext[0];
  switch (ch)
  {
  case 9:	bb = mbutton;
  		break;
  case 'S':
  case 'B':
  case 'G':	bb = pbuttons;
  		break;
  case 's':
  case 'g':	bb = hbuttons;
  		break;
  default:	bb = buttons;
  		break;
  }

  m.fd_addr	= bb->bi_pdata;
  m.fd_w	= bb->bi_wb * 8;
  m.fd_h	= bb->bi_hl;
  m.fd_wdwidth	= bb->bi_wb / 2;
  m.fd_stand	= TRUE;
  m.fd_nplanes	= 1;
  m.fd_r1 = m.fd_r2 = m.fd_r3 = 0;

  /* Defaults */
  x = 0;
  y = 0;
  w = 24;
  h = 21;
  switch (ch)
  {
  case 9:	/* Metronom */
    w = 30;
    h = 35;
    break;
  case 1:	/* ^ */
    break;
  case 2:	/* v */
    x += 2 * w;
    break;
  case 3:	/* > */
    y += h;
    break;
  case 4:	/* < */
    x += 2 * w;
    y += h;
    break;
  case 7:	/* [] */
    y += 2 * h;
    break;
  case 5:	/* O */
    x += 2 * w;
    y += 2 * h;
    break;
  case 'M':	/* Mouse */
    y += 3 * h;
    break;
  case 'K':	/* Keyboard */
    x += 2 * w;
    y += 3 * h;
    break;
  case 'S':	/* Score */
    h = 35;
    y += 2 * h;
    break;
  case 'B':	/* Block */
    h = 35;
    y += h;
    break;
  case 'G':	/* Globale Score */
    h = 35;
    break;
  case 'g':	/* GO */
    w = 64;
    h = 39;
    break;
  case 's':	/* STOP */
    w = 64;
    h = 39;
    y += h;
    break;
  default:	/* Leerer Rahmen */
    xy[0] = Pblk->pb_x;
    xy[1] = Pblk->pb_y + Pblk->pb_h - 1;
    xy[2] = Pblk->pb_x;
    xy[3] = Pblk->pb_y;
    xy[4] = Pblk->pb_x + Pblk->pb_w - 1;
    xy[5] = Pblk->pb_y;
    vsl_color(VDI_handle, WHITE);
    v_pline(VDI_handle, 3, xy);
    xy[0]--; xy[1]++; xy[2]--; xy[3]--; xy[4]++; xy[5]--;
    v_pline(VDI_handle, 3, xy);
    xy[0]--; xy[1]++; xy[2]--; xy[3]--; xy[4]++; xy[5]--;
    v_pline(VDI_handle, 3, xy);

    xy[0] = Pblk->pb_x;
    xy[1] = Pblk->pb_y + Pblk->pb_h - 1;
    xy[2] = Pblk->pb_x + Pblk->pb_w - 1;
    xy[3] = Pblk->pb_y + Pblk->pb_h - 1;
    xy[4] = Pblk->pb_x + Pblk->pb_w - 1;
    xy[5] = Pblk->pb_y;
    vsl_color(VDI_handle, BLACK);
    v_pline(VDI_handle, 3, xy);
    xy[0]--; xy[1]++; xy[2]++; xy[3]++; xy[4]++; xy[5]--;
    v_pline(VDI_handle, 3, xy);
    xy[0]--; xy[1]++; xy[2]++; xy[3]++; xy[4]++; xy[5]--;
    v_pline(VDI_handle, 3, xy);

    return Pblk->pb_currstate;
  }
  
  if (Pblk->pb_currstate & SELECTED)
    x += w;
  
  xy[0] = x;
  xy[1] = y;
  xy[2] = x + w - 1;
  xy[3] = y + h - 1;
  xy[4] = Pblk->pb_x - 3;
  xy[5] = Pblk->pb_y - 3;
  xy[6] = Pblk->pb_x + Pblk->pb_w + 2;
  xy[7] = Pblk->pb_y + Pblk->pb_h + 2;
  vro_cpyfm(VDI_handle, S_ONLY, xy, &m, &screen);

  return Pblk->pb_currstate & ~SELECTED;
}

Aint cdecl ShadowButton(PARMBLK *Pblk) 
{
  char *label;
  Aint dummy;
  POINT text;
  VDIBOX rect;
  Aint xy[10];

  rect.top.x = Pblk->pb_xc;
  rect.top.y = Pblk->pb_yc;
  rect.bot.x = Pblk->pb_xc + Pblk->pb_wc - 1;
  rect.bot.y = Pblk->pb_yc + Pblk->pb_hc - 1;
  vs_clip(VDI_handle, SET, (Aint *)&rect);

  label = ((TEDINFO *)Pblk->pb_parm)->te_ptext;

  rect.top.x = Pblk->pb_x;
  rect.top.y = Pblk->pb_y;
  rect.bot.x = Pblk->pb_x + Pblk->pb_w - 1;
  rect.bot.y = Pblk->pb_y + Pblk->pb_h - 1;

  vswr_mode(VDI_handle, MD_REPLACE);
  vsl_color(VDI_handle, BLACK);

  cls(Pblk->pb_x, Pblk->pb_y, Pblk->pb_w, Pblk->pb_h);

  xy[0] = xy[8] = rect.top.x;
  xy[1] = xy[9] = rect.bot.y;
  xy[2] = rect.top.x;
  xy[3] = rect.top.y;
  xy[4] = rect.bot.x;
  xy[5] = rect.top.y;
  xy[6] = rect.bot.x;
  xy[7] = rect.bot.y;
  v_pline(VDI_handle, 5, xy);
  /* Zwei Pixel nach innen und noch linke obere Ecke bemalen */
  xy[0] += 2;
  xy[1] -= 2;
  xy[2] += 2;
  xy[3] += 2;
  xy[4] -= 2;
  xy[5] += 2;
  v_pline(VDI_handle, 3, xy);
   
  text.x = Pblk->pb_x + (Pblk->pb_w - 6 * (Aint)strlen(label)) / 2;
  text.y = Pblk->pb_y + (Pblk->pb_h - 4 + 2) / 2;
   
  vst_height(VDI_handle, 4, &dummy, &dummy, &dummy, &dummy);
  v_gtext(VDI_handle, text.x, text.y, label);	/* Small font */
  vst_height(VDI_handle, 13, &dummy, &dummy, &dummy, &dummy);

  /* Ich weiss nicht wieso, aber SELECTED muss ich selbst machen! */
  /* Auch DISABLED muesste ich */
  if (Pblk->pb_currstate & SELECTED)
  {
    xy[0] = xy[4] = rect.top.x + 1;
    xy[1] = xy[5] = rect.top.y + 1;
    xy[2] = xy[6] = rect.bot.x - 1;
    xy[3] = xy[7] = rect.bot.y - 1;
    vro_cpyfm(VDI_handle, D_INVERT, xy, &screen, &screen);
  }

  return Pblk->pb_currstate & ~SELECTED;
}

Aint cdecl ChordString(PARMBLK *Pblk)
{
  /*const*/ char *label;
  VDIBOX rect;
  Aint x, dummy;
  char base[10], *bp; /* Sollte reichen */

  rect.top.x = Pblk->pb_xc;
  rect.top.y = Pblk->pb_yc;
  rect.bot.x = Pblk->pb_xc + Pblk->pb_wc - 1;
  rect.bot.y = Pblk->pb_yc + Pblk->pb_hc - 1;
  vs_clip(VDI_handle, SET, (Aint *)&rect);
  vswr_mode(VDI_handle, MD_REPLACE);
  vsl_color(VDI_handle, BLACK);
  cls(Pblk->pb_x, Pblk->pb_y, Pblk->pb_w, Pblk->pb_h);

  label = (char *)Pblk->pb_parm;
  if (strchr(label, '_') == NULL)
    v_gtext(VDI_handle, Pblk->pb_x, Pblk->pb_y, label);
  else
  {
    bp = base;
    x = Pblk->pb_x;
    while (*label != '_')
    {
      *bp++ = *label++;
      x += char_width;
    }
    *bp++ = '\0';
    label++;
    v_gtext(VDI_handle, Pblk->pb_x, Pblk->pb_y, base);

    /* Exponent */
    vst_height(VDI_handle, 4, &dummy, &dummy, &dummy, &dummy);
    v_gtext(VDI_handle, x, Pblk->pb_y, label);	/* Small font */
    vst_height(VDI_handle, 13, &dummy, &dummy, &dummy, &dummy);
  }

  return Pblk->pb_currstate;
}

Aint cdecl SwitchCrossedTextButton(PARMBLK *Pblk)
{
  if (Pblk->pb_tree[Pblk->pb_obj].ob_flags & RBUTTON)
    return SwitchTextButton(Pblk);
  else
    return CrossedTextButton(Pblk);
}


void InitUserBlocks(void)
{
  Aint count;
  Aint cdecl (**current) (PARMBLK *Pblk);

  current = UserBlock;
  for (count = 256; count-- > 0; *current++ = NoObject);

  UserBlock[20] = BoxTextButton; /* G_BOX */
  UserBlock[26] = RoundButton;
  UserBlock[32] = UserBlock[19] = TitleText;
  UserBlock[64] = CrossedButton;
  UserBlock[65] = CrossedTextButton;
  UserBlock[96] = SwitchButton;
  UserBlock[97] = SwitchTextButton;
  UserBlock[128]= UserBlock[17] = FlyButton;
  UserBlock[18] = SwitchCrossedTextButton;
  UserBlock[44] = GraphicsButton;
  UserBlock[45] = ShadowButton;
  UserBlock[47] = ChordString;
}


USERBLK *CompileObjectTree(OBJECT *Tree, boolean convert_coordinates)
{
  Aint index;
  Aint user_blocks;
  Aint extended_type;
  OBJECT *actual;
  USERBLK *Active;
  USERBLK *block;

  Active = 0;

  index = 0;
  user_blocks = 0;
  actual = Tree;
  loop
  {
    if (convert_coordinates) rsrc_obfix (Tree, index);

    if ((actual->ob_type >> 8) & 0x00FF) user_blocks ++;

    if (actual->ob_flags & LASTOB) break;

    index++;
    actual++;
  }

#ifndef MAX_SPECIAL_OBJS
  if (user_blocks ! = 0)
  {
    Active = (USERBLK*)Malloc (user_blocks * (long)sizeof(USERBLK));
    if ((long)Active < = 0) return Active;

    block = Active;
#if 0				/* Only for emacs' indentation rules */
  }
#endif
#else
  if (user_blocks <= MAX_SPECIAL_OBJS)
  {
#ifdef COMPILE_ONLY_ONCE
    block = ub_buf + ub_buf_used;
#else
    block = ub_buf;
#endif
#endif

    actual = Tree;
    loop {
      extended_type = (actual->ob_type >> 8) & 0x00FF;

      if (extended_type != 0) {
	block->ub_code = UserBlock[extended_type];
	block->ub_parm = actual->ob_spec.index;
	actual->ob_spec.userblk = block++;
#ifdef COMPILE_ONLY_ONCE
	ub_buf_used++;
#endif
	actual->ob_type = G_USERDEF | (extended_type << 8);
      }

      if (actual->ob_flags & LASTOB) break;

      actual++;
    }
  }

  return Active;
}

#if defined(MAX_SPECIAL_OBJS) && !defined(COMPILE_ONLY_ONCE)

void UnCompileObjectTree(OBJECT *Tree)
{
  Aint extended_type;
  OBJECT *actual;
  USERBLK *block;


  block = ub_buf;
  actual = Tree;
  loop
  {
    extended_type = (actual->ob_type >> 8) & 0x00FF;

    if (extended_type != 0)
    {
      actual->ob_spec.index = block->ub_parm;
      block++;
    }

    if (actual->ob_flags & LASTOB) break;

    actual++;
  }
}
#endif
