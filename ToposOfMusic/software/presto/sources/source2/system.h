/*
 * In diesem Headerfile sind alle Unzulaenglichkeiten
 * zusammengefasst, die eigentlich in ein Makefile gehoeren
 * wuerden (bei Aint funktioniert aber der Zeilenzaehler dann nicht
 * mehr richtig) oder sonst von irgendeinem Programm verhauen
 * werden.
 *
 * ******** I HATE ATARI! ***********
 */

#undef Aint
#define Aint int
#define Atari

/* Kludge fÅr PRESTO.H */
#ifndef MBUTTON	/* Interface vergisst die Namen jeweils wieder */
#define MBUTTON  IMAGE1 /* 0 */
#define BUTTONS  IMAGE2 /* 1 */
#define PBUTTONS IMAGE3 /* 2 */
#define HBUTTONS IMAGE4 /* 3 */
#endif

#ifndef KLUDGE_C
#define wind_update(x)	my_wind_update(x)
#ifdef FREE
#define free(x)		my_free(x)
#define malloc(x)	my_malloc(x)
#else
#define my_malloced(x)	/**/
#endif
#endif
