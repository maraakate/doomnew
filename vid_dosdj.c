#include "doomdef.h"
#include "dosisms.h"
#include "i_system.h"
#include "i_video.h"
#include "v_video.h"
#include "w_wad.h"
#include "z_zone.h"

#define STATUS_REGISTER_1	0x3da
#define PEL_WRITE_ADR		0x3c8
#define PEL_DATA			0x3c9

static byte *disk_image = NULL; // FS: From Chocolate Doom
static byte *saved_background = NULL; // FS: From Chocolate Doom
#define LOADING_DISK_W 16
#define LOADING_DISK_H 16

int grmode;
boolean novideo; /* if true, stay in text mode for debugging */
boolean usevrgoggles = false;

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

/* Palette source must use 8 bit RGB elements. */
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

void I_InitVRGoggles (void)
{
	/* Not in DJGPP */
}

void I_ShutdownVRGoggles (boolean exit)
{
	/* Not in DJGPP */
}

void I_Update (void)
{
	/* blit screen to video */
	dosmemput(screens[0],SCREENWIDTH*SCREENHEIGHT,0xA0000);
}

void I_InitGraphics(void)
{
	__dpmi_regs regs;

	regs.x.ax = 0x13;
	__dpmi_int(0x10, &regs);

	I_SetPalette((byte *)W_CacheLumpName(DEH_String("PLAYPAL"), PU_CACHE));
	I_InitDiskFlash();
}

void I_ShutdownGraphics(void)
{
	__dpmi_regs regs;
	byte    screen[80*25*2];
	byte    *d;
	extern spritedef_t*	sprites;

	d = (byte *)W_CacheLumpName(DEH_String("ENDOOM"), PU_CACHE);
	if (d)
		memcpy (screen, d, sizeof(screen));

	Con_DPrintf("I_ShutdownGraphics()\n");

	if(saved_background)
		Z_Free(saved_background);
	if(disk_image)
		Z_Free(disk_image);
	Z_Free(flattranslation);
	Z_Free(sprites);

	// set text mode
	regs.x.ax = 3;
	__dpmi_int(0x10, &regs);

	if (d)
	{
		memcpy ((void *)real2ptr(0xb8000), screen,80*25*2);

	// set text pos
		regs.x.ax = 0x0200;
		regs.h.bh = 0;
		regs.h.dl = 0;
		regs.h.dh = 23;
		dos_int86 (0x10);
	}
	else
		printf ("couldn't load endoom.\n");
}

/* Reads the screen currently displayed into a linear buffer. */
void I_ReadScreen(byte *scr)
{
	memcpy(scr, screens[0], SCREENWIDTH*SCREENHEIGHT);
}

void I_InitDiskFlash (void)
{
    patch_t *disk;
    char *disk_name;
    int y;
    int xoffset = SCREENWIDTH - LOADING_DISK_W;
    int yoffset = SCREENHEIGHT - LOADING_DISK_H;

    if (M_CheckParm("-cdrom") > 0)
        disk_name = DEH_String("STCDROM");
    else
        disk_name = DEH_String("STDISK");

    disk = W_CacheLumpName(disk_name, PU_STATIC);

    /* Draw the disk to the screen */
    V_DrawPatch(SCREENWIDTH - LOADING_DISK_W,
                SCREENHEIGHT - LOADING_DISK_H,
                0, disk);

    disk_image = Z_Malloc(LOADING_DISK_W * LOADING_DISK_H, PU_STATIC, NULL);
    saved_background = Z_Malloc(LOADING_DISK_W * LOADING_DISK_H, PU_STATIC, NULL);

    for (y=0; y<LOADING_DISK_H; ++y) 
    {
        memcpy(disk_image + LOADING_DISK_W * y,
               screens[0] + SCREENWIDTH * (y + yoffset) + xoffset,
               LOADING_DISK_W);
    }

    Z_ChangeTag(disk, PU_CACHE);

}

/* draw disk icon */
void I_BeginRead (void)
{
    byte *screenloc = screens[0]
                    + (SCREENHEIGHT - LOADING_DISK_H) * SCREENWIDTH
                    + (SCREENWIDTH - LOADING_DISK_W);
    int y;

    if (!grmode || disk_image == NULL)
        return;

    /* save background and copy the disk image in */
    for (y=0; y<LOADING_DISK_H; ++y)
    {
        memcpy(saved_background + y * LOADING_DISK_W,
               screenloc,
               LOADING_DISK_W);
        memcpy(screenloc,
               disk_image + y * LOADING_DISK_W,
               LOADING_DISK_W);

        screenloc += SCREENWIDTH;
    }

	I_Update();
}

/* erase disk icon */
void I_EndRead (void)
{
    byte *screenloc = screens[0]
                    + (SCREENHEIGHT - LOADING_DISK_H) * SCREENWIDTH
                    + (SCREENWIDTH - LOADING_DISK_W);
    int y;

    if (!grmode || disk_image == NULL)
        return;

    /* save background and copy the disk image in */
    for (y=0; y<LOADING_DISK_H; ++y)
    {
        memcpy(screenloc,
               saved_background + y * LOADING_DISK_W,
               LOADING_DISK_W);

        screenloc += SCREENWIDTH;
    }
	I_Update();
}
