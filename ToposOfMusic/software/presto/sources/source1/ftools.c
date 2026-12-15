/*
 * ftools - Routinen zum Ersatz von fopen()/fread()/fwrite()/rewind()/...
 * die in TC nicht besonders zuverl"assig funktionieren
 * (und PRESTO mit PC kompiliert gibt v"olligen Schrott)
 *
 * BUGS
 *
 * - Bei fopen() werden nur "rb" und "wb+" unterst"utzt
 * - errno wird nie gesetzt
 * - Wenn die genannte Menge nicht vollst"andig gelesen/geschrieben werden
 *   kann, liefern fread()/fwrite() 0 zur"uck, nicht den tats"achlich
 *   geschriebenen Wert.
 * - feof() und ferror() werden nie zur"uckgesetzt
 * 
 * $Log:	ftools.c,v $
 * Revision 14.11  92/06/09  03:21:58  marcel
 * First revision with RCS IDs
 * 
*/

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/mwa/Atari/Presto/RCS/ftools.c,v 14.11 92/06/09 03:21:58 marcel Exp $";
#endif

#ifdef FTOOLS
#define FTOOLS_C

#include "system.h"

#include "mdz71.h"	/* check*() macros */
#include "global.h"	/* TRUE/FALSE */
#include "ftools.h"
#include <tos.h>
#include <string.h>
#ifndef NDEBUG
#include <aes.h>	/* fuer check*() */
#endif


FILE *	fopen(const char *filename, const char *type)
{
  _ftools_the_only_file.error = _ftools_the_only_file.eof = FALSE;

  if (strcmp(type, "rb") == 0)
  {
    _ftools_the_only_file.fileno = Fopen(filename, FO_READ);
  }
  else
  {
    if (strcmp(type, "wb+") == 0)
    {
      _ftools_the_only_file.fileno = Fcreate(filename, 0);
    }
    else
    {
      /* check() itself returns this Function with 0 if the type is bad */
      check(TRUE, "fopen: bad type '%s'", type);
      return NULL;
    }
  }
  if (_ftools_the_only_file.fileno < 0)
    return NULL;
  else
    return &_ftools_the_only_file;
}


int	fclose(FILE *stream)
{
  return Fclose(stream->fileno);
}


int	fseek(FILE *stream, size_t offset, int mode)
{
  if (Fseek(offset, stream->fileno, mode) < 0)
    return EOF;
  else
    return 0;
}


int	rewind(FILE *stream)
{
  return fseek(stream, 0, SEEK_SET);
}



size_t	fread(void *ptr, size_t size, size_t nitems, FILE *stream)
{
  size_t tot_size, retval;
  
  if (stream->error || stream->eof)
    return 0;

  tot_size = (size_t)size * (size_t)nitems;
  retval = Fread(stream->fileno, tot_size, ptr);
  if (retval != tot_size)
  {
    if (retval < 0)
      stream->error = TRUE;
    else
      stream->eof = TRUE;
    return 0;
  }
  else
    return nitems;
}


size_t	fwrite(void *ptr, size_t size, size_t nitems, FILE *stream)
{
  size_t tot_size, retval;
  
  if (stream->error)
    return 0;

  tot_size = (size_t)size * (size_t)nitems;
  retval = Fwrite(stream->fileno, tot_size, ptr);
  if (retval != tot_size)
  {
    stream->error = TRUE;
    return 0;
  }
  else
    return nitems;
}


int	fgetc(FILE *stream)
{
  unsigned char ch;

  if (fread(&ch, 1, 1, stream) == 1)
    return ch;
  else
    return EOF;
}


int	fputc(int ch, FILE *stream)
{
  unsigned char c;
  
  c = (unsigned char) ch;
  if (fwrite(&c, 1, 1, stream) == 1)
    return c;
  else
    return EOF;
}


int	fileno(FILE *stream)
{
  return stream->fileno;
}


int	ferror(FILE *stream)
{
  return stream->error;
}


int	feof(FILE *stream)
{
  if (stream->eof)
    return stream->eof;

  if (Fseek(1, stream->fileno, SEEK_CUR) > 0)
    Fseek(-1, stream->fileno, SEEK_CUR);
  else
    stream->eof = TRUE;
  
  return stream->eof;
}

#endif /* FTOOLS */
