
# D.EXE and DOOM.EXE makefile

# --------------------------------------------------------------------------
#
#      4r  use 80486 timings and register argument passing
#       c  compile only
#      d1  include line number debugging information
#      d2  include full sybolic debugging information
#      ei  force enums to be of type int
#       j  change char default from unsigned to signed
#      oa  relax aliasing checking
#      od  do not optimize
#  oe[=#]  expand functions inline, # = quads (default 20)
#      oi  use the inline library functions
#      om  generate inline 80x87 code for math functions
#      ot  optimize for time
#      ox  maximum optimization
#       s  remove stack overflow checks
#     zp1  align structures on bytes
#      zq  use quiet mode
#  /i=dir  add include directories
#
# --------------------------------------------------------------------------

#CCOPTS = $(EXTERNOPT) /omaxet /zp1 /4s /ei /j /zq /i=dmx
CCOPTS = /d2 /odam /zp1 /4s /ei /j /zq /i=dmx

LOCOBJS = &
 i_ibm_a.obj &
 linear.obj &

d.exe : $(LOCOBJS) i_ibm.obj
 wlink @doomnew.wlk
 copy d.exe stripd.exe
 wstrip stripd.exe
 4gwbind 4gwpro.exe stripd.exe doomnew.exe -V 
 copy /y doomnew.exe D:\PROJ\doom\doom
 copy /y CHANGES.TXT D:\proj\doom\doom
 copy /y TODO.TXT D:\proj\doom\doom
# sb /R /O doomnew.exe #Uncomment this to use DOS32/a

i_ibm.obj:
 wcc386 /zp1 /4s /zq /ei /j i_ibm.c

.c.obj :
 wcc386 $(CCOPTS) $[*

.asm.obj :
 tasm /mx $[*

clean : .SYMBOLIC
 del *.obj
 del *.dsg
 del *.cfg
 del *.wad
 del *.deh
 del *.dsg
 del dndebug.txt
 del out.txt
 del d.exe
 del stripd.exe
 del doom.exe
 del doomnew.exe
 del doomwatt.exe
 
final : .SYMBOLIC
 wlink @doomnew.lnk
 copy d.exe stripd.exe
 wstrip stripd.exe
 4gwbind 4gwpro.exe stripd.exe doomnew.exe -V 
 copy /y doomnew.exe D:\PROJ\doom\doom
 copy /y CHANGES.TXT D:\proj\doom\doom
 copy /y TODO.TXT D:\proj\doom\doom
 sb /R /O doomnew.exe
