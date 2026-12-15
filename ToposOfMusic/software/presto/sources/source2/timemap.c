/*
 * timemap.c: Tempoeditierung
 *
 * $Log:	timemap.c,v $
 * Revision 14.11  92/06/09  03:22:37  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/timemap.c,v 14.11 92/06/09 03:22:37 marcel Exp $";
#endif

#define	TIMEMAP_C	/* F\"ur portab.h */

#include "system.h"

#include "presto.h"
#include "update.h"
#include "timemap.h"
#include "musik.h"
#include "mdz71.h"

#include "portab.h"
#include <vdi.h>
#include <linea.h>
#include "ftools.h"
#include <math.h>
#include "proto.h"

#include "global.h"
#include "menukeys.h"


unsigned char maus_status()
{
  return Vdiesc->mouse_bt;
}

void left_release()
{
  Aint dum, gedrueckt;
  
  do{
    evnt_button(1, 0x1, 0x0, &dum, &dum, &dum, &dum);
    vq_mouse(GLOB vdi_hand, &gedrueckt, &dum, &dum);
  }while (gedrueckt & 1);
}

void both_release()
{
  Aint dum, gedrueckt;

  do{
    evnt_button(1, 0x3, 0x0, &dum, &dum, &dum, &dum);
    vq_mouse(GLOB vdi_hand, &gedrueckt, &dum, &dum);
  }while (gedrueckt & 3);
}

void pline(Aint x1, Aint y1, Aint x2, Aint y2)
{
  Aint xy[4];
  xy[0] = x1;
  xy[1] = y1;
  xy[2] = x2;
  xy[3] = y2;
  v_pline(GLOB vdi_hand, 2, xy);
}


static void my_mouse(bool yes)
{
  static MFORM mform =
  {
    0, 0,
    1,
    WHITE,
    BLACK,
    {
      0xC000, 0xFFFF, 0xFFFF, 0xFFFF, 
      0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 
      0xC00E, 0xFFFF, 0xFFFF, 0xFFFF, 
      0x000E, 0x000C, 0x0000, 0x0000
    },
    {
      0x8000, 0x8000, 0xB225, 0xAA55, 
      0xB272, 0xA252, 0xA352, 0x8000, 
      0x8004, 0x8006, 0xFFFF, 0x0006, 
      0x0004, 0x0000, 0x0000, 0x0000
    }
  };
    
  if (yes)
    graf_mouse(USER_DEF, &mform);
  else
    graf_mouse(ARROW, NULL);
}

void t_xcross(Aint x)
{
  Aint xy[4];

  xy[0] = xy[2] = x;
  xy[1] = 399 - SCORE_Y - 71;
  xy[3] = 399 - SCORE_Y - 1;
  v_pline(GLOB vdi_hand, 2, xy);
  xy[1] = T_YMIN + 1;
  xy[3] = T_YMAX - 1;
  v_pline(GLOB vdi_hand, 2, xy);
}


void t_ycross(Aint y)
{
  Aint xy[4];

  /* Snap for Text/Comment mode */
  if (GLOB xscore.contstate.major == 1)
    y = tx_vertpos(BTIMMAPG, tx_index(y)) + 1;

  xy[1] = xy[3] = y;
  xy[0] = T_XMIN + 1;
  xy[2] = T_XMAX - 1;
  v_pline(GLOB vdi_hand, 2, xy);
}


void t_cross(Aint x, Aint y)
{
  vswr_mode(GLOB vdi_hand, MD_XOR);
  t_xcross(x);
  t_ycross(y);
  vswr_mode(GLOB vdi_hand, MD_REPLACE);
}


void t_move_cross(Aint x, Aint y, Aint *oldx, Aint *oldy)
{
  Aint tempo;

  vswr_mode(GLOB vdi_hand, MD_XOR);
  if (x != *oldx)
  {
    t_xcross(x);
    if (*oldx >= 0) /* Alte Position nur loeschen, wenn dort etwas ist */
      t_xcross(*oldx);
    *oldx = x;
    show_time(MAPX, scale_time() - 1 - T_XMIN + x);
  }
  if (y != *oldy)
  {
    t_ycross(y);
    if (*oldy >= 0)
      t_ycross(*oldy);
    *oldy = y; /* Auf alle Faelle setzen (wegen snapping) */

    switch (GLOB cd_scale[GLOB xscore.contstate.major])
    {
    case GLOG:	tempo = (Aint)(exp(((double)(T_YMAX - y + 98) / 20.0)
    				 * 0.69314718) + 0.5);
    		break;
    case GNONE:	tempo = tx_index(y) + 1;
    		break;
    case GCENT:	tempo = cd_uny(y) - 8192;
    		break;
    case GBIN:
    case GABS:	tempo = cd_uny(y);
    		break;
    }
    show_time(MAPH, tempo);
  }
  vswr_mode(GLOB vdi_hand, MD_REPLACE);
}

void tmap_edit(void)
{
  Aint x, y, boxx, boxy;
  Aint oldx, oldy, button, gedrueckt, dum, key, shift, clicks;
  Aint tempo, zeit, timealt, clip_xmin, clip_xmax, event;
  Aint pxyarray[6], obj;
  bool redraw;
  TWOPOINTS clip;

  v_hide_c(GLOB vdi_hand);
  cd_on();
  mt_show_active(scale_time());
  menu_bar(GLOB menutree, 0);
  mt_reenable_nodraw();
  objc_draw(GLOB btimmapg, ROOT, MAX_DEPTH, GRECT(GLOB desk));
  show_time(MAPX, 0x8000); /* Text loeschen */
  show_time(MAPH, 0x8000);
  oldx = oldy = -1;
  b_update(BTIMMAPG, scale_time());
  button = 0;
  do{
#if 0 /* Geht nicht */
    if (oldx < 0)
    {
      /* Durchlaufenlassen */
      event = 0;
      vq_mouse(GLOB vdi_hand, &gedrueckt, &x, &y);
    }
    else
    {
      Aint xx, yy, gg;
      /* Warte auf eine Aktion des Benutzers (M1=Bewegen der Maus) */
      event = evnt_multi(MU_BUTTON|MU_KEYBD|MU_M1, 1, 1, 1,
                    1, x, y, 1, 1,
                    0,0,0,0,0,
                    NULL, 0, 0,
                    &xx, &yy, &gg, &dum, &key, &dum);
      /* Dies wird zwischendurch versaut... */
      if (event & MU_BUTTON)
        gedrueckt = gg;
      if (event & (MU_BUTTON | MU_M1))
      {
        x = xx;
        y = yy;
      }
    }
#else
    vq_mouse(GLOB vdi_hand, &gedrueckt, &x, &y);
    if (x == oldx && y == oldy)
    {
      event = evnt_multi(MU_KEYBD|MU_TIMER, 0, 0, 0,
                       0,0,0,0,0,
                       0,0,0,0,0,
                       NULL, 0, 0,
                       &dum, &dum, &dum, &dum, &key, &dum);
    }
    else
      event = 0;
#endif
    if (event & MU_KEYBD)
    {
      key = key_code(key);
      if (key == (RETURN | KEY_SCAN) || key == (ENTER | KEY_SCAN))
        button = 1;
      if (mt_switch_map(key))
      {
        t_cross(oldx, oldy); /* Hide */
        b_update(BTIMMAPG, scale_time());
        t_cross(oldx, oldy); /* Show */
      }
    }
    if ((x >= T_XMAX) || (x <= T_XMIN) || (y >= T_YMAX-1) || (y <= T_YMIN+1))
    {
      if (oldx >= 0)
      {
        t_cross(oldx, oldy);
        oldx = oldy = -1;
      }
      if ((x <  GLOB btimmapg[ROOT].ob_x )
          || (x > (GLOB btimmapg[ROOT].ob_x + GLOB btimmapg[ROOT].ob_width ))
          || (y <  GLOB btimmapg[ROOT].ob_y )
          || (y > (GLOB btimmapg[ROOT].ob_y + GLOB btimmapg[ROOT].ob_height )))
      {
        v_show_c(GLOB vdi_hand, 1);
        do{
          event = evnt_multi(MU_BUTTON | MU_M1 | MU_KEYBD, 2,1,1,
          		     0, GLOB btimmapg[ROOT].ob_x, GLOB btimmapg[ROOT].ob_y,
        		        GLOB btimmapg[ROOT].ob_width, GLOB btimmapg[ROOT].ob_height,
          		     0,0,0,0,0,
          		     NULL, 0,0,
          		     &x, &y, &gedrueckt, &shift, &key, &clicks);
          if (event & MU_KEYBD)
          {
            key = key_code(key);
            if (key == (RETURN | KEY_SCAN) || key == (ENTER | KEY_SCAN))
              button = 1;
            if (mt_switch_map(key))
              b_update(BTIMMAPG, scale_time());
          }
          if (event & MU_BUTTON)
          {
            switch (obj = objc_find(GLOB graphinp, ROOT, MAX_DEPTH, x, y))
            {
            case BOX2:   /* Score unten, linke Maustaste noch gedr\"uckt */
		         slidebox(PFEIL2, &GLOB sprit2_x);
		         GLOB graphinp[BSCORE].ob_x = GLOB graphinp[BOX2].ob_x = GLOB sprit2_x - PFEIL2_OFFSET;
		         break;
            case GMAJOR: if (cd_popup_major(FALSE))
            		 {
            		   mt_reenable();
            		   b_update(BTIMMAPG, scale_time());
            		 }
            		 break;
            case GMINOR: if (cd_popup_minor())
            		   b_update(BTIMMAPG, scale_time());
            		 break;
            case BICN1:
            case BICN2:
            case BICN3:
            case BICN4:
            case BICN5:
            case BICN6:
            case BICN7:
            case BICN8:
            case BICN9:
            case BICN10:
            case BICN11:
            case BICN12:
            case BICN13:
            case BICN14:
            case BICN15:
            case BICN16:
            		 cd_off();
            		 if (clicks == 2)
            		 {
            		   GLOB score.sound = b_inst2snd(obj);
            		   GLOB score.enabled[GLOB score.sound - 1] = TRUE;
            		   objc_change(GLOB graphinp, obj, 0, GRECT(GLOB desk), CHECKED, TRUE);
            		   /* Neu zeichnen */
		           v_hide_c(GLOB vdi_hand);
		           b_update(BTIMMAPG, scale_time());
		           v_show_c(GLOB vdi_hand, 1);
            		 }
            		 else
            		 {
		           if (b_check(obj, shift))
		           {
		             v_hide_c(GLOB vdi_hand);
		             b_update(BTIMESCA, 0);
		             b_update(BSCORE, scale_time());
		             p_update(scale_time());
		             b_update(BTIMMAPG, scale_time());
		             v_show_c(GLOB vdi_hand, 1);
		           }
		         }
		         cd_on();
		         break;
            }
          }
        }while (!((event & MU_M1) ||button));
        v_hide_c(GLOB vdi_hand);
      }
      else
      {
        if (x < T_XMAX && x > T_XMIN)
        {
          both_release();
          my_mouse(TRUE);
          v_show_c(GLOB vdi_hand, 1);
          do{
            event = evnt_multi(MU_BUTTON|MU_M1|MU_M2|MU_KEYBD, 1, 1, 1,
                    0, T_XMIN+1, T_YMIN, T_XMAX-T_XMIN-1, T_YMAX-T_YMIN-3,
                    1, T_XMIN+1, GLOB btimmapg[ROOT].ob_y, T_XMAX-T_XMIN-1, GLOB btimmapg[ROOT].ob_height,
                    NULL, 0, 0,
                    &x, &y, &gedrueckt, &dum, &key, &dum);
          
            if (event & MU_BUTTON)
            {
              /*
              ** BTIMMAPG ist wie BSCORE, nur dass kein Alert "Play?"
              ** quittiert werden muss.
              */
              v_hide_c(GLOB vdi_hand);
              b_play(BTIMMAPG, mouse_time(x), scale_time() + 567 - mouse_time(x), 1, 0);
              my_mouse(TRUE);
              v_show_c(GLOB vdi_hand, 1);
            }
            if (event & MU_KEYBD)
            {
              key = key_code(key);
              if (key == (RETURN | KEY_SCAN) || key == (ENTER | KEY_SCAN))
                button = 1;
              if (mt_switch_map(key))
              {
                t_cross(oldx, oldy); /* Hide */
                b_update(BTIMMAPG, scale_time());
                t_cross(oldx, oldy); /* Show */
              }
            }
          } while (!((event & MU_M1) || (event & MU_M2) || button));
          v_hide_c(GLOB vdi_hand);
          my_mouse(FALSE);
        }
        else
        {
          v_show_c(GLOB vdi_hand, 1);
          do{
            event = evnt_multi(MU_BUTTON|MU_M1|MU_M2|MU_KEYBD, 1, 1, 1,
                    1, GLOB btimmapg[ROOT].ob_x, GLOB btimmapg[ROOT].ob_y,
                    GLOB btimmapg[ROOT].ob_width, GLOB btimmapg[ROOT].ob_height,
                    0, T_XMIN+1, GLOB desk.g_y, T_XMAX-T_XMIN-1, GLOB desk.g_h,
                    NULL, 0, 0,
                    &x, &y, &gedrueckt, &dum, &key, &dum);
          
            if (event & MU_KEYBD)
            {
              key = key_code(key);
              if (key == (RETURN | KEY_SCAN) || key == (ENTER | KEY_SCAN))
                button = 1;
              if (mt_switch_map(key))
              {
                t_cross(oldx, oldy); /* Hide */
                b_update(BTIMMAPG, scale_time());
                t_cross(oldx, oldy); /* Show */
              }
            }
            if (event & MU_BUTTON)
            {
              objc_offset(GLOB btimmapg, TMAPOK, &boxx, &boxy);
              if ((x > boxx) && (x < (boxx + GLOB btimmapg[TMAPOK].ob_width ))
              &&  (y > boxy) && (y < (boxy + GLOB btimmapg[TMAPOK].ob_height)))
                button = 1;
              else
              {
                objc_offset(GLOB btimmapg, BVIEW, &boxx, &boxy);
                if ((x > boxx) && (x < (boxx + GLOB btimmapg[BVIEW].ob_width ))
                &&  (y > boxy) && (y < (boxy + GLOB btimmapg[BVIEW].ob_height)))
                {
                  mt_hierarchy(score_time());
                  mt_show_name();
                }
              }
            }
          } while (!((event & MU_M1) || (event & MU_M2) || button));
          v_hide_c(GLOB vdi_hand);
        }
      }
    }
    else /* Innerhalb */
    {
      t_move_cross(x, y, &oldx, &oldy);
      if ((gedrueckt & 0x03) != 0 && GLOB xscore.contstate.major != 0)
      {
        if (GLOB xscore.contstate.major == 1)
          redraw = tx_click(x, y, gedrueckt);
        else
          redraw = cd_click(x, y, gedrueckt);
        if (redraw)
        {
          t_cross(oldx, oldy);
          b_update(BTIMMAPG, scale_time());
          t_cross(oldx, oldy);
        }
      }
      else
      {
        /* Echte Tempokurve editieren */
        if (gedrueckt & 0x01)
	{
	  zeit = scale_time(); /* Genau getroffen? */
	  tempo = mt_test(GLOB xscore.sub_pos, zeit, x - T_XMIN, &clip);
	  if (tempo == 0)
	  {
	    x++;
	    if (x <= 568 + T_XMIN) /* Nein, links von einem Punkt? */
	      tempo = mt_test(GLOB xscore.sub_pos, zeit, x - T_XMIN, &clip);
	    if (tempo == 0)
	    {
	      x -= 2;
	      if (x > T_XMIN) /* Nein, rechts von einem Punkt? */
		tempo = mt_test(GLOB xscore.sub_pos, zeit, x - T_XMIN, &clip);
	    }
	  }
	  if (tempo == 0)
	  {
	    t_cross(oldx, oldy); /* Verstecken */
	    if (mt_find_curve(zeit, x - T_XMIN, T_YMAX - y - 1, &clip))
	    {
	      mt_show_name();
	      /* Neue, passendere Tempokurve gefunden */
	      /* Alles noetige ist schon passiert, das Neuzeichnen kommt noch */
	    }
	    else
	      mt_edit(GLOB xscore.sub_pos, 0, scale_time() - 1 + oldx - T_XMIN, T_YMAX - oldy - 1);
	    b_update(BTIMMAPG, scale_time()); /* Neuzeichnen */
	    t_cross(oldx, oldy); /* und wieder zeigen */
	    left_release();
	  }
	  else
	    if (tempo >= T_YMAX - y - 3 && tempo <= T_YMAX - y + 1)
	    {
	      clip.x1 += T_XMIN;
	      clip.x2 += T_XMIN;
	      clip.y1 = T_YMAX - clip.y1 - 1;
	      clip.y2 = T_YMAX - clip.y2 - 1;
	      zeit += x - T_XMIN - 1;
	      timealt = scale_time() - 1 + x - T_XMIN;
	      if ((mt_may_move(GLOB xscore.sub_pos, timealt) & MT_HORIZONTAL) == 0)
		clip_xmin = clip_xmax = x;
	      else
		if (clip.x1 <= clip.x1)
		{
		  clip_xmin = clip.x1 + 1;
		  clip_xmax = clip.x2 - 1;
		}
		else
		{
		  clip_xmin = clip.x2 + 1;
		  clip_xmax = clip.x1 - 1;
		}
	      y = T_YMAX - tempo - 1;
	      t_cross(oldx, oldy); /* Verstecken */
	      cls(x - 1, y - 1, 3, 3); /* Altes "Pixel" l\"oschen */
  
	      pxyarray[0] = clip.x1;
	      pxyarray[1] = clip.y1;
	      pxyarray[2] = x;
	      pxyarray[3] = y;
	      pxyarray[4] = clip.x2;
	      pxyarray[5] = clip.y2;
	      vswr_mode(GLOB vdi_hand, MD_REPLACE); /* Alte Linien l\"oschen */
	      vsl_color(GLOB vdi_hand, 0);
	      v_pline(GLOB vdi_hand, 3, pxyarray);
	      vsl_color(GLOB vdi_hand, 1);
	      t_cross(oldx, oldy); /* Wieder zeigen */
	      pxyarray[2] = oldx; /* Neue an der Mauspostition zeichnen */
	      pxyarray[3] = oldy;
	      vswr_mode(GLOB vdi_hand, MD_XOR); /* Neue im XOR-Modus zeichenn */
	      v_pline(GLOB vdi_hand, 3, pxyarray);
	      do{
		vq_mouse(GLOB vdi_hand, &gedrueckt, &x, &y);
		if (x > clip_xmax) /* x clippen */
		  x = clip_xmax;
		else
		  if (x < clip_xmin)
		    x = clip_xmin;
		if (y > T_YMAX - 2) /* y clippen */
		  y = T_YMAX - 2;
		else
		  if (y < T_YMIN + 2)
		    y = T_YMIN + 2;
		if (oldx != x || oldy != y)
		{
		  vswr_mode(GLOB vdi_hand, MD_XOR);
		  /* pxyarray: 0, 1, 4, 5 schon gesetzt. */
		  pxyarray[2] = oldx;
		  pxyarray[3] = oldy;
		  v_pline(GLOB vdi_hand, 3, pxyarray); /* Altes l\"oschen */
		  pxyarray[2] = x;
		  pxyarray[3] = y;
		  v_pline(GLOB vdi_hand, 3, pxyarray); /* Neu Zeichnen */
		  t_move_cross(x, y, &oldx, &oldy);
		}
	      }while (gedrueckt & 0x01);
	      t_cross(x, y); /* Verstecken */
	      mt_edit(GLOB xscore.sub_pos, timealt, scale_time() - 1 + x - T_XMIN, T_YMAX - y - 1);
	      b_update(BTIMMAPG, scale_time());
	      t_cross(x, y); /* Wieder zeigen */
	    }
	    else
	    {
	      if (mt_find_curve(zeit, x - T_XMIN, T_YMAX - y - 1, &clip))
	      {
	        mt_show_name();
		t_cross(oldx, oldy); /* Verstecken */
		/* Neue, passendere Tempokurve gefunden */
		b_update(BTIMMAPG, scale_time()); /* Neuzeichnen */
		t_cross(oldx, oldy); /* und wieder zeigen */
	      }
	      left_release();
	    }
	}
	else
	{
	  if (gedrueckt & 0x02)
	  {
	    zeit = scale_time();
	    tempo = mt_test(GLOB xscore.sub_pos, zeit, x - T_XMIN, &clip);
	    zeit += x - T_XMIN - 1;
	    clip.x1 += T_XMIN;
	    clip.x2 += T_XMIN;
	    clip.y1 = T_YMAX - clip.y1 - 1;
	    clip.y2 = T_YMAX - clip.y2 - 1;
	    if (clip.x1 <= clip.x2)
	    {
	      clip_xmin = clip.x1 + 1;
	      clip_xmax = clip.x2 - 1;
	    }
	    else
	    {
	      clip_xmin = clip.x2 + 1;
	      clip_xmax = clip.x1 - 1;
	    }
	    if (tempo && (zeit != 1) && (zeit != 11360)
	     && mt_may_move(GLOB xscore.sub_pos, zeit) == MT_ALL)
	    /* ersten und letzten St\"utzpunkt nicht l\"oschen! */
	    {
	      t_cross(x, y); /* Verstecken */
	      mt_edit(GLOB xscore.sub_pos, scale_time() - 1 + x - T_XMIN, 0, T_YMAX - y - 1);
	      b_update(BTIMMAPG, scale_time());
	      t_cross(x, y); /* Zeigen */
	      both_release();
	    }
	  }
        }
      }
    }
  }while (!button);
  show_time(MAPX, 0x8000); /* Texte l\"oschen */
  show_time(MAPH, 0x8000);
  cd_off();
  v_show_c(GLOB vdi_hand, 1);
  menu_bar(GLOB menutree, 1);
}

