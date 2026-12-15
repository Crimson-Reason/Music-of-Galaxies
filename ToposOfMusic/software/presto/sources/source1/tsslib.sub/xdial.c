/*
 * $Id: xdial.c,v 14.12 92/07/18 21:38:53 marcel Exp $
 *
 * $Log:	xdial.c,v $
 * Revision 14.12  92/07/18  21:38:53  marcel
 * Eigener
 * 
 * Revision 14.11  92/06/28  14:37:25  marcel
 * NeXTified
 * 
 */
#include "..\system.h"

#include <aes.h>
#include <vdi.h>
#include <tos.h>
#include "tss.h"


Aint char_width,char_height;
Aint box_width,box_height;

Aint VDI_handle;
Aint work_out[57];
Aint contrl[12];
Aint intin[128];
Aint ptsin[128];
Aint intout[128];
Aint ptsout[128];
Aint work_in[]= { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2 };
Aint BlitterSpeed;

#ifdef MFDB_EXTERN
extern MFDB screen;
#else
MFDB screen;
#endif
MFDB memory;

/*$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
  ###################################################################
  %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
  !!! Wahrscheinlich funktioniert pre_allocate=TRUE nicht richtig !!!
  %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
  ###################################################################
  $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$*/

Aint init_xdial (boolean pre_allocate)
{
  Aint dummy;

  VDI_handle= graf_handle(&char_width,&char_height,&box_width,&box_height);

  v_opnvwk (work_in,&VDI_handle,work_out);
  memory.fd_stand= 0;
  memory.fd_w= work_out[0]+1;
  memory.fd_wdwidth= (work_out[0]+1)/16;
  memory.fd_h= work_out[1]+1;

  vq_extnd(VDI_handle,1,work_out);
  memory.fd_nplanes= work_out[4];
  memory.fd_addr= 0;
  BlitterSpeed = work_out[6];

#ifndef MFDB_EXTERN
  screen.fd_stand= memory.fd_stand;
  screen.fd_w= memory.fd_w;
  screen.fd_wdwidth= memory.fd_wdwidth;
  screen.fd_h= memory.fd_h;
  screen.fd_nplanes= memory.fd_nplanes;
  screen.fd_addr= Logbase();
#endif

  vst_alignment(VDI_handle, 0	/* Linksb\"undig */,
		5		/* Zellenoberkante */, &dummy, &dummy);

  if (pre_allocate) {
    memory.fd_addr= Malloc(memory.fd_wdwidth * 2 * memory.fd_h * memory.fd_nplanes);
    if ((long)memory.fd_addr <= 0) {
      memory.fd_addr= 0;
      return E_FEW_MEMORY;
    }
  }

  return 0;
}


void form_xdial (Aint mode, Aint x, Aint y, Aint w, Aint h)
{
  Aint width;
  Aint quelle;
  Aint ziel;
  VDIBOX box[2];
  Aint clip[4];

  clip[0] = clip[1] = clip[2] = clip[3] = 0;
  vs_clip(VDI_handle, FALSE, clip); /*mw*/

  switch (mode)
  {
  case FMD_GROW:
    graf_growbox (x+w/2,y+h/2,1,1,x,y,w,h);
    break;

  case FMD_SHRINK:
    graf_shrinkbox (x+w/2,y+h/2,1,1,x,y,w,h);
    break;

  default:
    if ((long)memory.fd_addr <= 0)
    {
      width= (w+15) & 0x7FF0;

      if (mode == FMD_START)
      {
	if ((long)memory.fd_addr < 0) Mfree ((char*)(-(long)memory.fd_addr));

	memory.fd_addr= Malloc((width/8) * (long)h * memory.fd_nplanes);

	if ((long)memory.fd_addr <= 0)
	{
	  form_dial (FMD_START,0,0,0,0,x,y,w,h);
	  memory.fd_addr= 0;
	  return;
	}
      }
      else
      {			/* FMD_FINISH */
	if (memory.fd_addr == 0)
	{
	  form_dial (FMD_FINISH,0,0,0,0,x,y,w,h);
	  return;
	}
      }

      memory.fd_w= width;
      memory.fd_wdwidth= width/16;
      memory.fd_h= h;

      quelle= (mode == FMD_START)? 0 : 1;
      box[quelle].top.x= x;
      box[quelle].top.y= y;
      box[quelle].bot.x= x+w-1;
      box[quelle].bot.y= y+h-1;
      ziel= 1-quelle;
      box[ziel].top.x= 0;
      box[ziel].top.y= 0;
      box[ziel].bot.x= w-1;
      box[ziel].bot.y= h-1;

      v_hide_c (VDI_handle);

      if (mode == FMD_START)
      {
	vro_cpyfm (VDI_handle,S_ONLY,(Aint *)box,&screen,&memory);
	memory.fd_addr= (char*)(-(long)memory.fd_addr);
      }
      else
      {			/* FMD_FINISH */
	if ((long)memory.fd_addr < 0) memory.fd_addr= (char*)(-(long)memory.fd_addr);
	vro_cpyfm (VDI_handle,S_ONLY,(Aint *)box,&memory,&screen);
	Mfree (memory.fd_addr);
	memory.fd_addr= 0;
      }

      v_show_c (VDI_handle,1);
    }
    else
    {
      box[0].top.x= box[1].top.x= x;
      box[0].top.y= box[1].top.y= y;
      box[0].bot.x= box[1].bot.x= x+w-1;
      box[0].bot.y= box[1].bot.y= y+h-1;

      v_hide_c (VDI_handle);

      if (mode == FMD_START)
      {
	vro_cpyfm (VDI_handle,S_ONLY,(Aint *)box,&screen,&memory);
      }
      else
      {			/* FMD_FINISH */
	vro_cpyfm (VDI_handle,S_ONLY,(Aint *)box,&memory,&screen);
      }

      v_show_c (VDI_handle,1);
    }
  }
}


Aint exit_xdial (void)
{
  if ((long)memory.fd_addr > 0) Mfree (memory.fd_addr);
  v_clsvwk (VDI_handle);
  return 0;
}
