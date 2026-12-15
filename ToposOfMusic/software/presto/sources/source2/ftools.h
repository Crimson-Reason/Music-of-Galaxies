/*
** ftools.h - Headerfile zu ftools.c, ersetzt stdio.h
**
** $Header: /home/mwa/Atari/Presto/RCS/ftools.h,v 14.13 92/09/06 19:46:02 mwa Exp $
**
** $Log:	ftools.h,v $
 * Revision 14.13  92/09/06  19:46:02  mwa
 * *** empty log message ***
 * 
 * Revision 14.12  92/06/23  00:36:11  marcel
 * NeXTified, so that it can be compiled on a NeXT
 * 
 * Revision 14.11  92/06/09  02:43:10  marcel
 * First revision with RCS IDs
 * 
*/

#ifndef FTOOLS_H
#define FTOOLS_H

#if defined(Atari) && defined(FTOOLS)

#include <stddef.h>
/* stdio.h+ */
#include <stdarg.h>

typedef unsigned long   size_t;
typedef unsigned long   fpos_t;
/* stdio.h- */

typedef struct{
  Aint fileno;
  Aint error;
  Aint eof;
} FILE;

#ifdef FTOOLS_C
FILE	_ftools_the_only_file;
#else
extern FILE	_ftools_the_only_file;
#endif

FILE *	fopen(const char *filename, const char *type);
int	fclose(FILE *stream);
int	rewind(FILE *stream);
int	fseek(FILE *stream, size_t offset, Aint mode);
size_t	fread(void *ptr, size_t size, size_t nitems, FILE *stream);
size_t	fwrite(void *ptr, size_t size, size_t nitems, FILE *stream);
int	fileno(FILE *stream);
int	feof(FILE *stream);
int	ferror(FILE *stream);
int	fgetc(FILE *stream);
int	fputc(Aint ch, FILE *stream);
#define getc(stream) fgetc(stream)
#define putc(ch, stream) fputc(ch, stream)


/* stdio.h+ */
#define NULL        ( ( void * ) 0L )
#define OPEN_MAX        32
#define FOPEN_MAX       32
#define FILENAME_MAX    119
#define PATH_MAX        119
#define BUFSIZ          1024
#define EOF             (-1)

#define O_RDONLY    0x00
#define O_WRONLY    0x01
#define O_RDWR      0x02
#define O_APPEND    0x08
#define O_CREAT     0x20
#define O_TRUNC     0x40
#define O_EXCL      0x80

#define SEEK_SET    0
#define SEEK_CUR    1
#define SEEK_END    2

#define TMP_MAX	    100
#define L_tmpnam    13

Aint     printf( const char *format, ... );
Aint     sprintf( char *string, const char *format, ... );

/****** Handle level FileIo routines ***********************************/

Aint     open( const char *filename, Aint access, ... );
Aint     close( Aint handle );
Aint     creat( const char *filename, ... );
size_t  read( Aint handle, void *buf, size_t nbyte );
size_t  write( Aint handle, void *buf, size_t nbyte );
size_t  lseek( Aint handle, size_t offset, Aint mode );
Aint     remove( const char *filename );
Aint     unlink( const char *filename );
Aint     rename( const char *oldname, const char *newname );

/* stdio.h- */

#else	/* Atari && FTOOLS */

#include <stdio.h>

#endif	/* Atari && FTOOLS */

#endif FTOOLS_H
