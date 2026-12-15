/*
** Zeigt den "Geheimstring" an
**
** Diese Funktion wird ausgeloest, wenn man im Drummapdialog auf
** einer Out-Zahl steht und bei gedruecktem Ctrl-Alt-RShift mit
** der Maus auf ein anderes editierbares Feld drueckt.
**
** (c) 1993 Marcel Waldvogel
*/

#ifdef SCHUTZ

#include "system.h"
#include <aes.h>
#include "proto.h"


void show_protector_info(void)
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

#else
void show_protector_info(void)
{
}
#endif
