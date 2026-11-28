#ifndef WAVE_HEAD
#define WAVE_HEAD

#define TRUE 1
#define FALSE 0

#include<stdint.h>
#include<stddef.h>

typedef enum {
 PCM=1
} AUDIO_FORMAT;

typedef enum {
    MONO=1,STEREO
} CHANNEL;



// Api functions for external use
uint8_t isValidContainer(uint8_t* waveHeadPtr); // checks Riff and wave format
AUDIO_FORMAT getAudioFormats(uint8_t* waveHeadPtr);
uint32_t getSampleRate(uint8_t* waveHeadPtr);
uint32_t getByteRate(uint8_t* waveHeadPtr);
uint16_t getBlockAligned(uint8_t* waveHeadPtr);
uint16_t getBitsPerSample(uint8_t* waveHeadPtr);
uint32_t getAudioDataSize(uint8_t* waveHeadPtr);
uint8_t* getAudioData(uint8_t* waveHeadPtr);


#endif