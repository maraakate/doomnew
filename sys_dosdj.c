/* I_DJGPP.C -- MS-DOS Sub-system for DJGPP */

#include <stdarg.h>
#include <sys/time.h>

#include "i_system.h"
#include "i_video.h"
#include "doomstat.h"
#include "m_misc.h"
#include "d_main.h"
#include "dosisms.h"
#include "g_game.h"

/* FS: Stubs */
void I_NetCmd (void){}
void I_StartFrame (void){}
void I_InitSound(void) {}
void I_ShutdownSound(void) {}
void I_ShutdownMusic(void) {}

/* FS: Prototypes */
void I_ShutdownKeyboard (void);
void I_ReadMouse (void);


#define MAX_PRINTMSG 16384
void Con_DPrintf (char *string, ...) /* FS: For some verbose debugging when I need it */
{
	va_list		args;
	static char	buffer[MAX_PRINTMSG];
	extern int	dndebug;
	FILE		*f;

	if(!dndebug) /* FS: Not using this */
		return;

	va_start(args, string);
	f = fopen("dndebug.txt", "a+");

	if(f)
	{
		vsprintf(buffer,string,args);
		fputs(buffer, f);
		fclose(f);
	}
	va_end(args);
}

int	mb_used = 6;
extern boolean demorecording;

/* FS: Timer */
int curtime;

/* FS: Mouse */
static boolean	mouse_avail;
static boolean	mouseactive;
static int		mouse_buttons;

/* FS: Network */
#define DOOMCOM_ID              0x12345678l
extern  doomcom_t               *doomcom;

/* FS: Keyboard */
#define KBDQUESIZE 32
byte keyboardque[KBDQUESIZE];
int kbdtail, kbdhead;

#define KEY_LSHIFT      0xfe

#define KEY_INS         (0x80+0x52)
#define KEY_DEL         (0x80+0x53)
#define KEY_PGUP        (0x80+0x49)
#define KEY_PGDN        (0x80+0x51)
#define KEY_HOME        (0x80+0x47)
#define KEY_END         (0x80+0x4f)

#define SC_RSHIFT       0x36
#define SC_LSHIFT       0x2a

byte        scantokey[128] =
{
//  0           1       2       3       4       5       6       7
//  8           9       A       B       C       D       E       F
	0  ,    27,     '1',    '2',    '3',    '4',    '5',    '6',
	'7',    '8',    '9',    '0',    '-',    '=',    KEY_BACKSPACE, 9, // 0
	'q',    'w',    'e',    'r',    't',    'y',    'u',    'i',
	'o',    'p',    '[',    ']',    13 ,    KEY_RCTRL,'a',  's',      // 1
	'd',    'f',    'g',    'h',    'j',    'k',    'l',    ';',
	39 ,    '`',    KEY_LSHIFT,92,  'z',    'x',    'c',    'v',      // 2
	'b',    'n',    'm',    ',',    '.',    '/',    KEY_RSHIFT,'*',
	KEY_RALT,' ',   0  ,    KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5,   // 3
	KEY_F6, KEY_F7, KEY_F8, KEY_F9, KEY_F10,0  ,    0  , KEY_HOME,
	KEY_UPARROW,KEY_PGUP,'-',KEY_LEFTARROW,'5',KEY_RIGHTARROW,'+',KEY_END, //4
	KEY_DOWNARROW,KEY_PGDN,KEY_INS,KEY_DEL,0,0,             0,              KEY_F11,
	KEY_F12,0  ,    0  ,    0  ,    0  ,    0  ,    0  ,    0,        // 5
	0  ,    0  ,    0  ,    0  ,    0  ,    0  ,    0  ,    0,
	0  ,    0  ,    0  ,    0  ,    0  ,    0  ,    0  ,    0,        // 6
	0  ,    0  ,    0  ,    0  ,    0  ,    0  ,    0  ,    0,
	0  ,    0  ,    0  ,    0  ,    0  ,    0  ,    0  ,    0         // 7
};

/* ========================================================================== */

void
I_Tactile
( int	on,
  int	off,
  int	total )
{
  /* UNUSED. */
  on = off = total = 0;
}

ticcmd_t emptycmd;
ticcmd_t *I_BaseTiccmd (void)
{
    return &emptycmd;
}


/* Returns time in 1/70th second tics. */
int I_GetTime (void)
{
#if 0 /* FS: Old linux time */
    struct timeval	tp;
    struct timezone	tzp;
    int			newtics;
    static int		basetime=0;
  
    gettimeofday(&tp, &tzp);
    if (!basetime)
		basetime = tp.tv_sec;
    newtics = (tp.tv_sec-basetime)*TICRATE + tp.tv_usec*TICRATE/1000000;
    return newtics;
#else
	curtime = (int)(uclock()) / (int)(UCLOCKS_PER_SEC/TICRATE);
	return curtime;
#endif
}

byte* I_ZoneBase (int*	size)
{
    *size = mb_used*1024*1024;
    return (byte *) malloc (*size);
}

int  I_GetHeapSize (void)
{
    return mb_used*1024*1024;
}

byte*	I_AllocLow(int length)
{
    byte*	mem;
        
    mem = (byte *)malloc (length);
    memset (mem,0,length);
    return mem;
}

void I_Error (char *error, ...)
{
    va_list	argptr;

    // Message first.
    va_start (argptr,error);
    fprintf (stderr, "Error: ");
    vfprintf (stderr,error,argptr);
    fprintf (stderr, "\n");
    va_end (argptr);

    fflush( stderr );

    // Shutdown. Here might be other errors.
    if (demorecording)
		G_CheckDemoStatus();

    D_QuitNetGame ();
    I_ShutdownGraphics();
    
    exit(-1);
}

void I_Quit (void)
{
    D_QuitNetGame ();
    I_ShutdownSound();
    I_ShutdownMusic();
    M_SaveDefaults ();
    I_ShutdownGraphics();
	I_ShutdownKeyboard();
    exit(0);
}

int lastpress;
static void TrapKey(void)
{
	keyboardque[kbdhead&(KBDQUESIZE-1)] = lastpress = dos_inportb(0x60);
	kbdhead++;

	/* acknowledge the interrupt */
	dos_outportb(0x20,0x20);
}

/* =========================================================================== */
#define SC_UPARROW              0x48
#define SC_DOWNARROW    0x50
#define SC_LEFTARROW            0x4b
#define SC_RIGHTARROW   0x4d

/*
 * called by D_DoomLoop
 * called before processing each tic in a frame
 * can call D_PostEvent
 * asyncronous interrupt functions should maintain private ques that are
 * read by the syncronous functions to be converted into events
 */
void   I_StartTic (void)
{
	int		k;
	event_t	ev;

	I_ReadMouse ();

	/* keyboard events */
	while (kbdtail < kbdhead)
	{
		k = keyboardque[kbdtail&(KBDQUESIZE-1)];
		kbdtail++;

		/* extended keyboard shift key bullshit */
		if ( (k&0x7f)==SC_LSHIFT || (k&0x7f)==SC_RSHIFT )
		{
			if ( keyboardque[(kbdtail-2)&(KBDQUESIZE-1)]==0xe0 )
				continue;
			k &= 0x80;
			k |= SC_RSHIFT;
		}

		if (k==0xe0)
			continue; /* special / pause keys */
		if (keyboardque[(kbdtail-2)&(KBDQUESIZE-1)] == 0xe1)
			continue; /* pause key bullshit */

		if (k==0xc5 && keyboardque[(kbdtail-2)&(KBDQUESIZE-1)] == 0x9d)
		{
			ev.type = ev_keydown;
			ev.data1 = KEY_PAUSE;
			D_PostEvent (&ev);
			continue;
		}

		if (k&0x80)
			ev.type = ev_keyup;
		else
			ev.type = ev_keydown;
		k &= 0x7f;
		switch (k)
		{
		case SC_UPARROW:
			ev.data1 = KEY_UPARROW;
			break;
		case SC_DOWNARROW:
			ev.data1 = KEY_DOWNARROW;
			break;
		case SC_LEFTARROW:
			ev.data1 = KEY_LEFTARROW;
			break;
		case SC_RIGHTARROW:
			ev.data1 = KEY_RIGHTARROW;
			break;
		default:
			ev.data1 = scantokey[k];
			break;
		}
		D_PostEvent (&ev);
	}

}



/* ============================================================================ */
void I_StartupMouse (void)
{
	if (M_CheckParm ("nomouse"))
		return;

	/* check for mouse */
	regs.x.ax = 0;
	dos_int86(0x33);
	mouse_avail = regs.x.ax;
	if (!mouse_avail)
	{
		DEH_printf ("No mouse found\n");
		return;
	}

	mouse_buttons = regs.x.bx;
	if (mouse_buttons > 3)
		mouse_buttons = 3;
	DEH_printf("%d-button mouse available\n", mouse_buttons);
	mouseactive = true;
}

void I_ReadMouse (void)
{
	event_t ev;

	/* mouse events */
	if (!mouse_avail)
		return;

	ev.type = ev_mouse;

	memset (&regs,0,sizeof(regs));
	regs.x.ax = 3;			/* read buttons / position */
	dos_int86 (0x33);
	ev.data1 = regs.x.bx;

	regs.x.ax = 11;			/* read counters */
	dos_int86 (0x33);
	ev.data2 = (short)regs.x.cx;
	ev.data3 = -(short)regs.x.dx;

	D_PostEvent (&ev);
}

void I_Init (void)
{
	novideo = M_CheckParm ("novideo"); 

	DEH_printf("I_StartupMouse\n",1);
	I_StartupMouse();
	DEH_printf("I_StartupKeyboard\n",1);
	dos_registerintr(9, TrapKey);
}

void I_ShutdownKeyboard (void)
{
	dos_restoreintr(9);
}

/* ============================================================================ */
void I_InitNetwork (void)
{
	int i;

	i = M_CheckParm ("-net");
	if (!i)
	{
		/* single player game */
		doomcom = malloc (sizeof (*doomcom) );
		if (!doomcom) I_Error("malloc() in I_InitNetwork() failed"); 
		memset (doomcom, 0, sizeof(*doomcom) );
		netgame = false;
		doomcom->id = DOOMCOM_ID;
		doomcom->numplayers = doomcom->numnodes = 1;
		doomcom->deathmatch = false;
		doomcom->consoleplayer = 0;
		doomcom->ticdup = 1;
		doomcom->extratics = 0;
		return;
	}

	netgame = true;
	doomcom = (doomcom_t *)atoi(myargv[i+1]);

	doomcom->skill = startskill;
	doomcom->episode = startepisode;
	doomcom->map = startmap;
	doomcom->deathmatch = deathmatch;
}

