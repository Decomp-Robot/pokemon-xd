#ifndef GSAPI_SNDDATA_H
#define GSAPI_SNDDATA_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct GSsndWork GSsndWork;

/* Sound-effect table entry. */
typedef struct {
    unsigned char  reverb;          // 0x00 low nibble: reverb preset the sound plays with
    unsigned char  streamGain;
    unsigned char  envSound : 1;    // 0x02 bit 7: played through the environment channel
    unsigned char  stream : 1;      // 0x02 bit 6: streamed from the disc
    unsigned char  soundEffect : 1; // 0x02 bit 5: sound effect, started through sndFXStartEx
    unsigned char  unk4 : 1;        // 0x02 bit 4: unused by the sound API
    unsigned char  open : 1;        // 0x02 bit 3: the engine's work block is bound to this sound
    unsigned char  paused : 1;      // 0x02 bit 2: set by GSsndPause, cleared by GSsndContinue
    unsigned char  unk1 : 1;        // 0x02 bit 1
    unsigned char  unk0 : 1;        // 0x02 bit 0
    unsigned short fxID;            // 0x04 sound-effect id passed to sndFXStartEx
    unsigned short seqID;           // 0x06 sequence index into the BGM table
    GSsndWork* work;               // 0x08 engine playback state while the sound is open
} GSsndSEEntry;

typedef struct {
    unsigned long fileNo;        // 0x00 streaming file the sound is read from
    unsigned long resourceID;    // 0x04 resource read out of the file, 0 when the file is used whole
    unsigned long argument;      // 0x08 argument passed to the file system read
} GSsndFileEntry;

typedef struct {
    unsigned char  unk00;         // 0x00: unused by the sound API
    unsigned char  open;          // 0x01: set once the engine has opened the wave
    unsigned short groupID;       // 0x02 volume group the wave's samples are pushed into
    unsigned long resourceGroup; // 0x04 resource group the pool/project/directory come from
    unsigned long poolResID;     // 0x08 resource id of the wave's sample pool
    unsigned long projectResID;  // 0x0C resource id of the project data
    unsigned long sampDirResID;  // 0x10 resource id of the sample directory
    unsigned long dvdFileID;     // 0x14 DVD file the sample data is read from
} GSsndWaveEntry;

extern unsigned long* snd_rev_data_number;
extern float* snd_rev_data;
extern unsigned long* snd_file_number;
extern GSsndFileEntry* snd_file;
extern unsigned long* snd_data_number;
extern GSsndSEEntry* snd_data;
extern unsigned long* snd_wave_data_number;
extern GSsndWaveEntry* snd_wave_data;

#ifdef __cplusplus
}
#endif

#endif
