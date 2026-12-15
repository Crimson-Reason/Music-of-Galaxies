/*
 * $Id: fly_dial.c,v 14.12 92/07/18 21:38:50 marcel Exp $
 *
 * $Log:	fly_dial.c,v $
 * Revision 14.12  92/07/18  21:38:50  marcel
 * Eigener
 * 
 * Revision 14.11  92/06/28  14:37:22  marcel
 * NeXTified
 * 
 */
#include "..\system.h"

#include <aes.h>
#include <vdi.h>
#include <tos.h>
#include "tss.h"

#include "tss_lib.h"

/*
 * Da beim heftigen Verschieben der Dialoge
 * (ABS(delta_{x,y}) > tree[ROOT].ob_{width,height})
 * Abst\"urze auftraten, wurde die Routine entsprechend
 * ge\"andert... (mw)
 */

extern Aint BlitterSpeed;

void FlyDial (OBJECT *tree, Aint *x, Aint *y, Aint w, Aint h)
{
  Aint x_offset,y_offset;
  Aint mouse_x,mouse_y;
  Aint mouse_button;
  Aint key_state;
  Aint soll_x,soll_y;
  Aint max_x,max_y;
  Aint delta_x,delta_y;
  Aint deskx,desky,deskw,deskh;
  Aint clip[4];
  MFDB dial;
  VDIBOX box[3];
  VDIBOX rect[2];
  VDIBOX new;


  wind_get (ROOT,WF_WORKXYWH,&deskx,&desky,&deskw,&deskh);

  clip[0] = clip[1] = clip[2] = clip[3] = 0;
  vs_clip(VDI_handle, FALSE, clip); /*mw*/

  if ((long)memory.fd_addr >= 0) goto impossible; /* wrong xdial mode */

  if (BlitterSpeed < MIN_BLITTER_SPEED) goto impossible; /* not fast enuff */

  dial= memory;
  dial.fd_addr= (char*)Malloc((dial.fd_w/8) * (long)dial.fd_h * dial.fd_nplanes);
  if ((long)dial.fd_addr <= 0) goto impossible;	/* too few memory */

  memory.fd_addr= (char*)(-(long)memory.fd_addr);

  max_x= deskx + deskw - w;
  max_y= desky + deskh - h;

  soll_x= *x;
  soll_y= *y;

  box[2].top.x= 0;
  box[2].top.y= 0;
  box[1].bot.x= (box[1].top.x= soll_x) + (box[2].bot.x= w - 1);
  box[1].bot.y= (box[1].top.y= soll_y) + (box[2].bot.y= h - 1);
  box[0]= box[2];

  wind_update (BEG_MCTRL);
  graf_mouse (FLAT_HAND,0);

  v_hide_c (VDI_handle);
  vro_cpyfm (VDI_handle,S_ONLY,(Aint*)(box+1),&screen,&dial);
  v_show_c (VDI_handle,1);

  graf_mkstate (&mouse_x,&mouse_y,&mouse_button,&key_state);

  x_offset= mouse_x - box[1].top.x;
  y_offset= mouse_y - box[1].top.y;

  loop
  {
    do
    {			/* busy wait! */
      graf_mkstate (&soll_x,&soll_y,&mouse_button,&key_state);

      if ((mouse_button & 1) == 0) {
	graf_mouse (ARROW,0);
	wind_update (END_MCTRL);

	Mfree (dial.fd_addr);
	memory.fd_addr= (char*)(-(long)memory.fd_addr);

	tree->ob_x+= box[1].top.x - *x;
	tree->ob_y+= box[1].top.y - *y;
	*x= box[1].top.x;
	*y= box[1].top.y;

	return;
      }
    }while (soll_x == mouse_x  &&  soll_y == mouse_y);

    new.top.x= (mouse_x= soll_x) - x_offset;
    new.top.y= (mouse_y= soll_y) - y_offset;

    if (new.top.x < deskx) new.top.x= deskx;
    else if (new.top.x > max_x) new.top.x= max_x;

    if (new.top.y < desky) new.top.y= desky;
    else if (new.top.y > max_y) new.top.y= max_y;

    delta_x= new.top.x - box[1].top.x;
    delta_y= new.top.y - box[1].top.y;


    if (delta_x != 0  ||  delta_y != 0)
    {
      new.bot.x= new.top.x + w - 1;
      new.bot.y= new.top.y + h - 1;

      v_hide_c (VDI_handle);

      /* redraw background */
      if (delta_x >= w || delta_x <= -w || delta_y >= w || delta_y <= -w)
      {
	/* Moved more than the size of the dialog; just redraw all */

	rect[0]= box[0];	/* Redraw behind the dialog box */
	rect[1]= box[1];
	vro_cpyfm (VDI_handle,S_ONLY,(Aint*)rect,&memory,&screen);

	rect[0]= new;		/* Get new screen contents */
	rect[1]= box[0];
	vro_cpyfm (VDI_handle,S_ONLY,(Aint*)rect,&screen,&memory);
      }
      else
      {
	if (delta_x != 0)
	{
	  rect[0]= box[0];
	  rect[1]= box[1];

	  if (new.top.x < box[1].top.x) { /* <-- */
	    rect[1].top.x= new.bot.x - 1;
	    rect[0].top.x= rect[1].top.x - box[1].top.x;
	  }
	  else
	  {		/* --> */
	    rect[1].bot.x= new.top.x + 1;
	    rect[0].bot.x= rect[1].bot.x - box[1].top.x;
	  }

	  vro_cpyfm (VDI_handle,S_ONLY,(Aint*)rect,&memory,&screen);
	}

	if (delta_y != 0)
	{
	  rect[0]= box[0];
	  rect[1]= box[1];

	  if (new.top.y < box[1].top.y)
	  { /* ^^^ */
	    rect[1].top.y= new.bot.y - 1;
	    rect[0].top.y= rect[1].top.y - box[1].top.y;
	  }
	  else
	  {		/* vvv */
	    rect[1].bot.y= new.top.y + 1;
	    rect[0].bot.y= rect[1].bot.y - box[1].top.y;
	  }

	  vro_cpyfm (VDI_handle,S_ONLY,(Aint*)rect,&memory,&screen);
	}
	/* align */

	rect[0].top.x= max(box[1].top.x,new.top.x) - box[1].top.x;
	rect[0].top.y= max(box[1].top.y,new.top.y) - box[1].top.y;
	rect[0].bot.x= min(box[1].bot.x,new.bot.x) - box[1].top.x;
	rect[0].bot.y= min(box[1].bot.y,new.bot.y) - box[1].top.y;

	rect[1].top.x= rect[0].top.x - delta_x;
	rect[1].top.y= rect[0].top.y - delta_y;
	rect[1].bot.x= rect[0].bot.x - delta_x;
	rect[1].bot.y= rect[0].bot.y - delta_y;

	vro_cpyfm (VDI_handle,S_ONLY,(Aint*)rect,&memory,&memory);

	/* refill memory */

	if (delta_x != 0)
	{
	  rect[0]= new;
	  rect[1]= box[0];

	  if (new.top.x < box[1].top.x)
	  { /* <-- */
	    rect[0].bot.x= box[1].top.x - 1;
	    rect[1].bot.x= rect[0].bot.x - new.top.x;
	  }
	  else
	  {		/* --> */
	    rect[0].top.x= box[1].bot.x + 1;
	    rect[1].top.x= rect[0].top.x - new.top.x;
	  }
	  vro_cpyfm (VDI_handle,S_ONLY,(Aint*)rect,&screen,&memory);
	}

	if (delta_y != 0)
	{
	  rect[0]= new;
	  rect[1]= box[0];

	  if (new.top.y < box[1].top.y)
	  { /* ^^^ */
	    rect[0].bot.y= box[1].top.y - 1;
	    rect[1].bot.y= rect[0].bot.y - new.top.y;
	  }
	  else
	  {		/* vvv */
	    rect[0].top.y= box[1].bot.y + 1;
	    rect[1].top.y= rect[0].top.y - new.top.y;
	  }
	  vro_cpyfm (VDI_handle,S_ONLY,(Aint*)rect,&screen,&memory);
	}
      }				/* endif only-a-little-bit-moved */

      /* redraw dialog */
      box[1]= new;
      vro_cpyfm (VDI_handle,S_ONLY,(Aint*)box,&dial,&screen);

      v_show_c (VDI_handle,1);
    }
  }

 impossible:
  graf_dragbox (w,h,*x,*y,deskx,desky,deskw,deskh,&soll_x,&soll_y);
  if (soll_x == *x  &&  soll_y == *y) return;

  form_xdial (FMD_FINISH,*x,*y,w,h);

  tree->ob_x+= soll_x - *x;
  tree->ob_y+= soll_y - *y;
  *x= soll_x;
  *y= soll_y;

  form_xdial (FMD_START,*x,*y,w,h);
  objc_draw (tree,ROOT,MAX_DEPTH,*x,*y,w,h);

  return;
}


void ReCenter(OBJECT *tree, Aint *x, Aint *y, Aint w, Aint h)
{
  Aint xx;
  Aint yy;

  xx= *x;
  yy= *y;
  form_center (tree,x,y,&w,&h);

  if (xx == *x  &&  yy == *y) return;

  form_xdial (FMD_FINISH,xx,yy,w,h);
  graf_movebox (w,h,xx,yy,*x,*y);
  form_xdial (FMD_START,*x,*y,w,h);
  objc_draw (tree,ROOT,MAX_DEPTH,*x,*y,w,h);
}

