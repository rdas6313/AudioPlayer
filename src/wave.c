#include "wave.h"

// functions for internal use
static uint32_t getChunkId(uint8_t* chunkPtr){
    return *((uint32_t*)chunkPtr);
}

static uint32_t getChunkSize(uint8_t* chunkPtr){
    return *(((uint32_t*)chunkPtr) + 1);
}

static uint8_t* getChunk(uint8_t* chunkPtr){
    return (uint8_t*)(((uint32_t*)chunkPtr) + 2);
}

static uint8_t* getFmtChunk(uint8_t* waveHeadPtr){
    if(isValidContainer(waveHeadPtr) == FALSE){
        return NULL;
    }

    uint32_t size = getChunkSize(waveHeadPtr) + 8;
    uint8_t* chunkPtr = getChunk(waveHeadPtr) + 4;

    while(chunkPtr < size){
        uint32_t chunkId = getChunkId(chunkPtr);
        if(chunkId == 0x666d7420) // "fmt "
            return chunkPtr;
        uint32_t chunkSize = getChunkSize(chunkPtr);
        chunkPtr += (chunkSize + 8);
    }

    return NULL;

}

static uint8_t* getDataChunk(uint8_t* waveHeadPtr){

}

uint8_t isValidContainer(uint8_t* waveHeadPtr){ // checks Riff and wave format
    uint32_t chunkId = getChunkId(waveHeadPtr);
    uint32_t format = *(uint32_t*)(waveHeadPtr + 8);
    if(chunkId == 0x52494646 && format == 0x57415645)
        return TRUE;
    return FALSE;

}

// Api functions for external use
 

AUDIO_FORMAT getAudioFormats(uint8_t* waveHeadPtr){

}

uint32_t getSampleRate(uint8_t* waveHeadPtr){

}

uint32_t getByteRate(uint8_t* waveHeadPtr){

}

uint16_t getBlockAligned(uint8_t* waveHeadPtr){

}

uint16_t getBitsPerSample(uint8_t* waveHeadPtr){

}

uint32_t getAudioDataSize(uint8_t* waveHeadPtr){

}

uint8_t* getAudioData(uint8_t* waveHeadPtr){

}