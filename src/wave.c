#include "wave.h"

// functions for internal use

typedef enum {
    BIG_ENDIAN,LITTLE_ENDIAN
} Endianess;

/*
* Check machine's cpu endianess
*/
static Endianess getCpuEndian(){
    
    uint32_t data = 0x12345678;
    uint8_t* dataPtr = (uint8_t*)&data;
    
    if(*dataPtr == 0x12)
        return BIG_ENDIAN;

    return LITTLE_ENDIAN;

}

/*
* It converts big to little and little to big endian.
*/
 static uint8_t* convertEndianess(uint8_t* dataPtr,uint32_t size){
    if(dataPtr == NULL)
        return NULL;
    
    uint8_t* startPtr = dataPtr;
    uint8_t* endPtr = startPtr + size - 1;
    while(startPtr < endPtr){
        uint8_t temp = *startPtr;
        *startPtr = *endPtr;
        *endPtr = temp;
        startPtr++;
        endPtr--;
    }

    return dataPtr;

}


static uint32_t getChunkId(uint8_t* chunkPtr){ // original wave file it will be in big endian form
    uint32_t chunkId = *((uint32_t*)chunkPtr);
    if(getCpuEndian() == BIG_ENDIAN)
        return chunkId;

    return *(uint32_t*)convertEndianess((uint8_t*)&chunkId,4); 
}

static uint32_t getChunkSize(uint8_t* chunkPtr){ // original wave file it will be in little endian form
    uint32_t chunkSize = *((uint32_t*)chunkPtr + 1);
    if(getCpuEndian() == LITTLE_ENDIAN)
        return chunkSize;
    return *(uint32_t*)convertEndianess((uint8_t*)&chunkSize,4);
}

static uint8_t* getChunk(uint8_t* chunkPtr){ 
    return (uint8_t*)(((uint32_t*)chunkPtr) + 2);
}

static uint8_t isValidContainer(uint8_t* waveHeadPtr){ // checks Riff and wave format
    uint32_t chunkId = getChunkId(waveHeadPtr);
    // In wave file, format will be in big endian form.
    uint32_t format = *(uint32_t*)(waveHeadPtr + 8);
    if(getCpuEndian() == LITTLE_ENDIAN) 
        convertEndianess((uint8_t*)&format,4);

    if(chunkId == 0x52494646 && format == 0x57415645)
        return TRUE;
    return FALSE;

}

static uint8_t* getFmtSubChunk(uint8_t* waveHeadPtr){
    if(isValidContainer(waveHeadPtr) == FALSE){
        return NULL;
    }

    uint32_t size = getChunkSize(waveHeadPtr) + 8;
    uint8_t* chunkPtr = getChunk(waveHeadPtr) + 4;

    while(((intptr_t)chunkPtr-(intptr_t)waveHeadPtr) < size){
        uint32_t chunkId = getChunkId(chunkPtr);
        if(chunkId == 0x666d7420) // checking subchunk "fmt "
            return chunkPtr;
        uint32_t chunkSize = getChunkSize(chunkPtr);
        chunkPtr += (chunkSize + 8);
    }

    return NULL;

}

static uint8_t* getDataSubChunk(uint8_t* waveHeadPtr){
    if(isValidContainer(waveHeadPtr) == FALSE){
        return NULL;
    }

    uint32_t size = getChunkSize(waveHeadPtr) + 8;
    uint8_t* chunkPtr = getChunk(waveHeadPtr) + 4;

    while(((intptr_t)chunkPtr-(intptr_t)waveHeadPtr) < size){
        uint32_t chunkId = getChunkId(chunkPtr);
        if(chunkId == 0x64617461) // checking subchunk "data"
            return chunkPtr;
        uint32_t chunkSize = getChunkSize(chunkPtr);
        chunkPtr += (chunkSize + 8);
    }

    return NULL;
}



// Api functions for external use
 
/*
* current possible audio formats : PCM and ERROR
*/
Status getAudioFormats(uint8_t* waveHeadPtr,uint16_t* outAudioFormat){
    if(isValidContainer(waveHeadPtr) == FALSE)
        return ERROR;

    uint8_t* fmtChunkPtr = getFmtSubChunk(waveHeadPtr);
    if(fmtChunkPtr == NULL)
        return ERROR;
    
    uint16_t audioFormat = *(uint16_t*)(fmtChunkPtr + 8); // in wave file, audio format will be in little endian form.
    if(getCpuEndian() == BIG_ENDIAN)
        convertEndianess((uint8_t*)&audioFormat,2);
    *outAudioFormat = audioFormat;
    return OK;
}

Status getSampleRate(uint8_t* waveHeadPtr,uint32_t* outSampleRate){
    if(isValidContainer(waveHeadPtr) == FALSE)
        return ERROR;

    uint8_t* fmtChunkPtr = getFmtSubChunk(waveHeadPtr);
    if(fmtChunkPtr == NULL)
        return ERROR;

    uint32_t sampleRate = *(uint32_t*)(fmtChunkPtr + 12); // in wave file, sample rate will be in little endian form.
    if(getCpuEndian() == BIG_ENDIAN)
        convertEndianess((uint8_t*)&sampleRate,4);
    *outSampleRate = sampleRate;
    return OK;
}

Status getByteRate(uint8_t* waveHeadPtr,uint32_t* outByteRate){
     if(isValidContainer(waveHeadPtr) == FALSE)
        return ERROR;

    uint8_t* fmtChunkPtr = getFmtSubChunk(waveHeadPtr);
    if(fmtChunkPtr == NULL)
        return ERROR;

    uint32_t byteRate = *(uint32_t*)(fmtChunkPtr + 16); // in wave file, byte rate will be in little endian form.
    if(getCpuEndian() == BIG_ENDIAN)
        convertEndianess((uint8_t*)&byteRate,4);
    *outByteRate = byteRate;
    return OK;
}

Status getBlockAligned(uint8_t* waveHeadPtr,uint16_t* outBlockAlign){
    if(isValidContainer(waveHeadPtr) == FALSE)
        return ERROR;

    uint8_t* fmtChunkPtr = getFmtSubChunk(waveHeadPtr);
    if(fmtChunkPtr == NULL)
        return ERROR;

    uint16_t blockAlign = *(uint16_t*)(fmtChunkPtr + 20); // in wave file, block align will be in little endian form.
    if(getCpuEndian() == BIG_ENDIAN)
        convertEndianess((uint8_t*)&blockAlign,2);
    *outBlockAlign = blockAlign;
    return OK;
}

Status getBitsPerSample(uint8_t* waveHeadPtr,uint16_t* outBitsPerSample){
    if(isValidContainer(waveHeadPtr) == FALSE)
        return ERROR;

    uint8_t* fmtChunkPtr = getFmtSubChunk(waveHeadPtr);
    if(fmtChunkPtr == NULL)
        return ERROR;

    uint16_t bitsPerSample = *(uint16_t*)(fmtChunkPtr + 22); // in wave file, bits per sample will be in little endian form.
    if(getCpuEndian() == BIG_ENDIAN)
        convertEndianess((uint8_t*)&bitsPerSample,2);
    *outBitsPerSample = bitsPerSample;
    return OK;
}

Status getAudioDataSize(uint8_t* waveHeadPtr,uint32_t* outDataSize){
    if(isValidContainer(waveHeadPtr) == FALSE)
        return ERROR;

    uint8_t* dataChunkPtr = getDataSubChunk(waveHeadPtr);
    if(dataChunkPtr == NULL)
        return ERROR;
    
    uint32_t dataSize = getChunkSize(dataChunkPtr);
    *outDataSize = dataSize;
    return OK;
}

Status getAudioChannel(uint8_t* waveHeadPtr,uint16_t* outChannel){
     if(isValidContainer(waveHeadPtr) == FALSE)
        return ERROR;

    uint8_t* fmtChunkPtr = getFmtSubChunk(waveHeadPtr);
    if(fmtChunkPtr == NULL)
        return ERROR;

    uint16_t channel = *(uint16_t*)(fmtChunkPtr + 10); // in wave file, channel will be in little endian form.
    if(getCpuEndian() == BIG_ENDIAN)
        convertEndianess((uint8_t*)&channel,2);
    *outChannel = channel;
    return OK;
}

uint8_t* getAudioData(uint8_t* waveHeadPtr,uint8_t* status){
    if(isValidContainer(waveHeadPtr) == FALSE){
        *status = ERROR;
        return NULL;
    }

    uint8_t* dataChunkPtr = getDataSubChunk(waveHeadPtr);
    if(dataChunkPtr == NULL){
        *status = ERROR;
        return NULL;
    }
    uint8_t* audioDataPtr = getChunk(dataChunkPtr);
    if(audioDataPtr == NULL){
        *status = ERROR;
        return NULL;
    }

    *status = OK;
    return audioDataPtr;
}