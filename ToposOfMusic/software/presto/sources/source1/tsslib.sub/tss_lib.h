/*
 * LIB.H - Prototypen der Module in TSS.LIB        9. Juni 1990
 */


#if !defined(__TSS__)      /* Thomas Schallar's privater Header */

typedef enum {
   _TRUE= -1,
   _FALSE= 0
} boolean;

#endif



extern char HexTable[];
extern char FormatBuffer[];

#ifdef Atari
void trap2(Aint code)             0x4E42;

#define appl_yield()                trap2(201)
#endif

long        InstallCookieJar(void);
Aint         GetCookie(long Cookie, long *Value);
Aint         AddCookie(long Cookie, long Value);
Aint         M_AddCookie(long Cookie, long Value);

void        Append(void *destination, void *source, Aint count);
void        Copy(void *destination, void *source, Aint count);
long        Length(char *string);
Aint         compare(char *a, char *b, Aint length);
boolean     equal(char *a, char *b, Aint count);
Aint         Format(char *destination, char *formatstring, ...);
char  *     FormatString(char *formatstring, ...);

Aint cdecl   DmaRequest(Aint unit, Aint drive, Aint comand, unsigned long block, Aint count, Aint control, void *adress, Aint mode, Aint timeout);

Aint         FileCopy(char *destination, char *source);
Aint         load_file(char *filename, char **adress, long *length);
Aint         save_file(char *filename, char *adress, long length);
Aint         SetPath(char *path);

void        Reset(boolean WarmStart);
unsigned long  Systime(void);

void        RingBell(void);
void        RingGong(void);

Aint         ScaleSigned(signed value, signed multiply, signed divide);
Aint         ScaleUnsigned(unsigned value, unsigned multiply, unsigned divide);

Aint         TOS_Version(void);



#if defined(__TOS)

Aint         Execute(char *filename, COMMAND *parameter, char *environment);

#endif



#if defined(__AES__)

extern Aint cdecl(*UserBlock[256])(PARMBLK *Pblk);


boolean     intersection(Aint xx, Aint yy, Aint ww, Aint hh, Aint *x, Aint *y, Aint *w, Aint *h);

void        ClipDraw(Aint handle, OBJECT *tree, Aint start, Aint depth, Aint x, Aint y, Aint w, Aint h);

void        drag_icon(Aint x, Aint y, Aint w, Aint h, Aint clipx, Aint clipy, Aint clipw, Aint cliph, Aint *dropx, Aint *dropy, ICONBLK *icon);

boolean     selector(char *desired_path, char *desired_adress, char *filename);
Aint         show_alert(Aint default_button, Aint alert_index, ...);

Aint         PackObjectTree(OBJECT *tree);
Aint         CountObjects(OBJECT *tree);
void        ObjectCopy(OBJECT *destination, OBJECT *source, Aint count);
Aint         TreeCopy(OBJECT *destination, OBJECT *source);

#endif



#if defined(__VDI__)

extern Aint char_width,char_height;
extern Aint box_width,box_height;

extern Aint VDI_handle;
extern Aint work_out[57];
extern Aint contrl[12];
extern Aint intin[128];
extern Aint ptsin[128];
extern Aint intout[128];
extern Aint ptsout[128];
extern Aint work_in[];

extern const MFDB screen;
extern MFDB memory;

#endif

Aint         init_xdial(boolean pre_allocate);
void        form_xdial(Aint mode, Aint x, Aint y, Aint w, Aint h);
Aint         exit_xdial(void);

void        FlyDial(OBJECT *tree, Aint *x, Aint *y, Aint w, Aint h);
void        ReCenter(OBJECT *tree, Aint *x, Aint *y, Aint w, Aint h);

void        InitUserBlocks(void);
USERBLK  *  CompileObjectTree(OBJECT *Tree, boolean convert_coordinates);
void        UnCompileObjectTree(OBJECT *Tree);

void        ZapWindows(void);

