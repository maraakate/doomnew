#include <pc.h>
#include <dpmi.h>
#include <dos.h>
#include <stdio.h>
#include <stdarg.h>

#include "i_net.h"
#include "d_net.h"
#include "i_system.h"
#include "doomstat.h"
#include "z_zone.h"
#include "v_video.h"
#include "d_event.h"
#include "doomdef.h"
#include "doomdata.h"
#include "R_local.h"
#include "sounds.h"
#include "i_sound.h"
#include "w_wad.h"

/*
=============================================================================

							CONSTANTS

=============================================================================
*/

#define SC_INDEX                0x3C4
#define SC_RESET                0
#define SC_CLOCK                1
#define SC_MAPMASK              2
#define SC_CHARMAP              3
#define SC_MEMMODE              4

#define CRTC_INDEX              0x3D4
#define CRTC_H_TOTAL    0
#define CRTC_H_DISPEND  1
#define CRTC_H_BLANK    2
#define CRTC_H_ENDBLANK 3
#define CRTC_H_RETRACE  4
#define CRTC_H_ENDRETRACE 5
#define CRTC_V_TOTAL    6
#define CRTC_OVERFLOW   7
#define CRTC_ROWSCAN    8
#define CRTC_MAXSCANLINE 9
#define CRTC_CURSORSTART 10
#define CRTC_CURSOREND  11
#define CRTC_STARTHIGH  12
#define CRTC_STARTLOW   13
#define CRTC_CURSORHIGH 14
#define CRTC_CURSORLOW  15
#define CRTC_V_RETRACE  16
#define CRTC_V_ENDRETRACE 17
#define CRTC_V_DISPEND  18
#define CRTC_OFFSET             19
#define CRTC_UNDERLINE  20
#define CRTC_V_BLANK    21
#define CRTC_V_ENDBLANK 22
#define CRTC_MODE               23
#define CRTC_LINECOMPARE 24


#define GC_INDEX                0x3CE
#define GC_SETRESET             0
#define GC_ENABLESETRESET 1
#define GC_COLORCOMPARE 2
#define GC_DATAROTATE   3
#define GC_READMAP              4
#define GC_MODE                 5
#define GC_MISCELLANEOUS 6
#define GC_COLORDONTCARE 7
#define GC_BITMASK              8

#define ATR_INDEX               0x3c0
#define ATR_MODE                16
#define ATR_OVERSCAN    17
#define ATR_COLORPLANEENABLE 18
#define ATR_PELPAN              19
#define ATR_COLORSELECT 20

#define STATUS_REGISTER_1    0x3da

#define PEL_WRITE_ADR   0x3c8
#define PEL_READ_ADR    0x3c7
#define PEL_DATA                0x3c9
#define PEL_MASK                0x3c6

static byte *disk_image = NULL; // FS: From Chocolate Doom
static byte *saved_background; // FS: From Chocolate Doom
#define LOADING_DISK_W 16
#define LOADING_DISK_H 16


int grmode;
boolean novideo; // if true, stay in text mode for debugging

void I_NetCmd (void){}
void I_StartTic (void){}
void I_StartFrame (void){}
void I_InitDiskFlash (void){}

#define MAX_PRINTMSG 16384
void Con_DPrintf (char *string, ...) // FS: For some verbose debugging when I need it
{
	va_list		args;
	static char	buffer[MAX_PRINTMSG];
	extern int	dndebug;
	FILE		*f;

	if(!dndebug) // FS: Not using this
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

void I_WaitVBL(int vbls)
{
	int stat;

	if(novideo)
	{
		return;
	}
	while(vbls--)
	{
		do
		{
			stat = inp(STATUS_REGISTER_1);
			if(stat&8)
			{
				break;
			}
		} while(1);
		do
		{
			stat = inp(STATUS_REGISTER_1);
			if((stat&8) == 0)
			{
				break;
			}
		} while(1);
	}
}

void I_SetPalette(byte *palette)
{
	int i;

	if(novideo)
	{
		return;
	}
	I_WaitVBL(1);
	outportb(PEL_WRITE_ADR, 0);
	for(i = 0; i < 768; i++)
	{
		outportb(PEL_DATA, (gammatable[usegamma][*palette++])>>2);
	}
}

byte *pcscreen, *destscreen, *destview;


/*
==============
=
= I_Update
=
==============
*/

void I_Update (void)
{
//
// blit screen to video
//
	dosmemput(screens[0],SCREENWIDTH*SCREENHEIGHT,0xA0000);
}

//--------------------------------------------------------------------------
//
// PROC I_InitGraphics
//
//--------------------------------------------------------------------------

void I_InitGraphics(void)
{
	__dpmi_regs regs;

	regs.x.ax = 0x13;
	__dpmi_int(0x10, &regs);

	pcscreen = destscreen = (byte *)0xa0000;
	I_SetPalette((byte *)W_CacheLumpName(DEH_String("PLAYPAL"), PU_CACHE));
	I_InitDiskFlash();
}

//--------------------------------------------------------------------------
//
// PROC I_ShutdownGraphics
//
//--------------------------------------------------------------------------

void I_ShutdownGraphics(void)
{
	__dpmi_regs regs;
	extern spritedef_t*	sprites;
	
	Con_DPrintf("I_ShutdownGraphics()\n"); // FS: DEBUG
	Z_Free(saved_background);
	Z_Free(disk_image);
	Z_Free(flattranslation);
	Z_Free(sprites);
	
	if(*(byte *)0x449 == 0x13) // don't reset mode if it didn't get set
	{
		regs.x.ax = 3;
		__dpmi_int(0x10, &regs);
	}
}

//--------------------------------------------------------------------------
//
// PROC I_ReadScreen
//
// Reads the screen currently displayed into a linear buffer.
//
//--------------------------------------------------------------------------

void I_ReadScreen(byte *scr)
{
	dosmemput(screens[0],SCREENWIDTH*SCREENHEIGHT,0xA0000);
}

#define DOOMCOM_ID              0x12345678l

extern  doomcom_t               *doomcom;

/*
====================
=
= I_InitNetwork
=
====================
*/


void I_InitNetwork (void)
{
	int             i;

	i = M_CheckParm ("-net");
	if (!i)
	{
	//
	// single player game
	//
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
//DEBUG
doomcom->skill = startskill;
doomcom->episode = startepisode;
doomcom->map = startmap;
doomcom->deathmatch = deathmatch;
}
