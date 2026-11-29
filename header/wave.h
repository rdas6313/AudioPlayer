#ifndef WAVE_HEAD
#define WAVE_HEAD

#define TRUE 1
#define FALSE 0

#include<stdint.h>
#include<stddef.h>

typedef enum{
    ERROR=0,OK=1
} Status;

typedef enum {
 PCM=1
} AUDIO_FORMAT;

typedef enum {
    MONO=1,STEREO
} CHANNEL;



// Api functions for external use
Status getAudioFormats(uint8_t* waveHeadPtr,uint16_t* outAudioFormat);
Status getSampleRate(uint8_t* waveHeadPtr,uint32_t* outSampleRate);
Status getByteRate(uint8_t* waveHeadPtr,uint32_t* outByteRate);
Status getBlockAligned(uint8_t* waveHeadPtr,uint16_t* outBlockAlign);
Status getBitsPerSample(uint8_t* waveHeadPtr,uint16_t* outBitsPerSample);
Status getAudioDataSize(uint8_t* waveHeadPtr,uint32_t* outDataSize);
Status getAudioChannel(uint8_t* waveHeadPtr,uint16_t* outChannel);
uint8_t* getAudioData(uint8_t* waveHeadPtr,uint8_t* status);


#endif