#include "doomtype.h"
#include "sounds.h"

int snd_MusicVolume, snd_SfxVolume, snd_Channels;
int	snd_DesiredMusicDevice, snd_DesiredSfxDevice;
int snd_SBport, snd_SBirq, snd_SBdma, snd_Mport;

void S_Start(void){}
void S_StartSong(int song, boolean loop){}
void S_StartSound(void){}
void S_ChangeMusic(int song, boolean loop){}
void S_StartMusic(int m_id){}
void S_StartSoundAtVolume(mobj_t *origin, int sound_id, int volume){}
boolean S_StopSoundID (int sound_id, int priority){return false;}
void S_StopSound(mobj_t *origin){}
void S_SoundLink(mobj_t *oldactor, mobj_t *newactor){}
void S_PauseSound(void){}
void S_UpdateSounds(mobj_t *listener){}
void S_Init(void){}
void S_GetChannelInfo(SoundInfo_t *s){}
void S_SetMaxVolume(boolean fullprocess){}
void S_SetMusicVolume(void){}
void S_ShutDown(void){}
void S_ResumeSound(void){}
void S_SetSfxVolume(int volume){}
