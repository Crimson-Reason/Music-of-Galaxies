/*
** Enthaelt Indices auf jeweils eine Funktion pro Modul
**
** (c) 1993 Marcel Waldvogel
*/

#include "system.h"
#include <stdlib.h>
#include <stdio.h>
#include <ext.h>
#include "musik.h"	/* Einige Funktionen sind nur dann definiert */
#include <aes.h>	/* Einige Funktionen sind nur dann definiert */
#include "proto.h"


static void (*funcs[36])(void) =
{
#pragma warn -sus
  /* Viele Funktionen erwarten nicht void oder liefern nicht void zurueck,
  ** aber das kann uns egal sein, da wir sie nie aufrufen, sondern nur
  ** ihre Adresse benoetigen
  */
  ad_show, tx_init, check_all,
  cd_on, formular, dm_init,
  clear_oper, smpte_reset_state, metro_menu,
  hndl_menu, orchester, dyn_numslide,
  ki_takt, my_wind_reset, km_rescale,
  kp_print, term, mtos_hoehe,
  key_init, delete, kill_undo,
  writevarlen, init_regs, clear_inprogress,
  sort_reg, bit_set, p_copy,
  o_get3popupstr, reg_time, key_take,
  nomem, trafo_dial, mt_split,
  o_update, key_mask, o_delete,
#pragma warn .sus
};

typedef struct{
  void (*func)(void);
  char id;
} SORT;


static Aint prot_sort(SORT *s1, SORT *s2)
{
  if (s2->func > s1->func)
    return -1;
  else
    if (s2->func < s1->func)
      return 1;
    else
      return 0;
}

void get_protector_info(char name[37])
{
  SORT arr[36];
  Aint i;
  
  /* In eigenen Array umschaufeln */
  for (i = 0; i < 36; i++)
  {
    arr[i].func = funcs[i];
    if (i < 10)
      arr[i].id = '0' + i;
    else
      arr[i].id = 'a' - 10 + i;
  }
  qsort(arr, 36, sizeof(SORT), prot_sort);
  for (i = 0; i < 36; i++)
    name[i] = arr[i].id;
  name[36] = '\0';
}

void protector(void)
{
  Aint i;
  /* The message below is only dummy and will be overwritten */
  /*                         0123456789abcdefgh   ijklmnopqrstuvwxyz */
  static char name[] = "[1][|You will run out of |memory soon. Save! ][   OK   ]";
  char buf[37];

  get_protector_info(buf);
  for (i = 0; i < 18; i++)
    name[i + 5] = buf[i];
  name[18 + 5] = ' ';
  for (i = 18; i < 36; i++)
    name[i + 3 + 5] = buf[i];
  form_alert(1, name);
}
