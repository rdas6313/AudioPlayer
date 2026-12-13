#include "audio_player.h"


AudioData audioData;
uint8_t audioDataBuff[MAX_AUDIO_BUF_SIZE];

int16_t readAudioData(void){
    uint8_t dataStatus = ERROR;
    uint8_t *pcmDataPtr = NULL;

    if (getAudioFormats(audioDataBuff, &audioData.format) != OK)
        return -1;
    if (getSampleRate(audioDataBuff, &audioData.sampleRate) != OK)
        return -1;
    if (getByteRate(audioDataBuff, &audioData.byteRate) != OK)
        return -1;
    if (getBlockAligned(audioDataBuff, &audioData.blockAlign) != OK)
        return -1;
    if (getBitsPerSample(audioDataBuff, &audioData.bitsPerSample) != OK)
        return -1;
    if (getAudioChannel(audioDataBuff, &audioData.channels) != OK)
        return -1;
    if (getAudioDataSize(audioDataBuff, &audioData.size) != OK)
        return -1;

    if (audioData.size > AUDIO_MAX_SIZE){
        printf("Audio data size bigger than buffer");
        return -1;
    }

    pcmDataPtr = getAudioData(audioDataBuff, &dataStatus);
    if (dataStatus != OK || pcmDataPtr == NULL)
        return -1;

    if ((size_t)(pcmDataPtr - audioDataBuff) > MAX_AUDIO_BUF_SIZE ||
        (size_t)audioData.size > (MAX_AUDIO_BUF_SIZE - (size_t)(pcmDataPtr - audioDataBuff)))
        return -1;

    memcpy(audioData.data, pcmDataPtr, audioData.size);
    return 1;
}

int16_t readAudioFile(char* fileName){
    // open file
    FILE *fp_ptr = NULL;
    fp_ptr = fopen(fileName, "rb");
    if(fp_ptr == NULL){
        return -1;
    }

    // Getting size of file
    fseek(fp_ptr, 0, SEEK_END);
    uint32_t size = ftell(fp_ptr);
    fseek(fp_ptr, 0, SEEK_SET);

    if(size > sizeof(audioDataBuff)){
        printf("File size bigger than buffer\n");
        return -1;
    }
    
    // reading file
    uint32_t num_read = fread(audioDataBuff, 1, size, fp_ptr);
    if(num_read == 0)
        return -1;

    // close file
    fclose(fp_ptr);
    fp_ptr = NULL;
    return 1;
}

ma_format getPlaybackFromat(){
    if(audioData.format == PCM){
        switch(audioData.bitsPerSample){
            case 8:  
                return ma_format_u8;
            case 16: 
                return ma_format_s16;
            case 24: 
                return ma_format_s24;
            case 32: 
                return ma_format_s32;
            default: 
                return ma_format_f32;
        }
    }
    return ma_format_f32;
}



void data_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount)
{
    // In playback mode copy data to pOutput. In capture mode read data from pInput. In full-duplex mode, both
    // pOutput and pInput will be valid and you can move data from pInput into pOutput. Never process more than
    // frameCount frames.
    uint8_t *outPtr = (uint8_t*)pOutput;
    Queue *q = (Queue*)pDevice->pUserData;
    for(uint32_t frameNo = 0; frameNo < frameCount; frameNo++){
        uint32_t frameByteCount = ma_get_bytes_per_frame(pDevice->playback.format, pDevice->playback.channels);
        for(uint32_t byteNo = 0; byteNo < frameByteCount; byteNo++){
            uint32_t index = (frameNo * frameByteCount + byteNo);
            outPtr[index] = 0;
            q->pop(q,&outPtr[index]);
        }
    }
}


void configDevice(ma_device_config *pConfig, Queue *pQueue){
    pConfig->playback.format   = getPlaybackFromat();   // Set to ma_format_unknown to use the device's native format.
    pConfig->playback.channels = audioData.channels;               // Set to 0 to use the device's native channel count.
    pConfig->sampleRate        = audioData.sampleRate;           // Set to 0 to use the device's native sample rate.
    pConfig->dataCallback      = data_callback;   // This function will be called when miniaudio needs more data.
    pConfig->pUserData         = pQueue;   // Can be accessed from the device object (device.pUserData).
}

int main(int argc, char* argv[])
{

    if (argc < 2) {
        fprintf(stderr, "Usage: %s <audio_file.wav>\n", argv[0]);
        return 1;
    }

    char* filePath = argv[1];
    printf("Loading: %s\n", filePath);

    if(readAudioFile(filePath) == -1){
        printf("Failed to read audio file\n");
        return -1;
    }

    printf("Audio File Read Sucessfully!\n");

    if(readAudioData() == -1){
        printf("Failed to read audio data\n");
        return -1;
    }

    printf("Audio data read sucessfully!\n");

    Queue queue;
    if(Queue_init(&queue) != QUEUE_OK){
        printf("Failed to initialize queue\n");
        return -1;
    }

    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    configDevice(&config,&queue);

    ma_device device;
    if (ma_device_init(NULL, &config, &device) != MA_SUCCESS) {
        return -1;  // Failed to initialize the device.
    }
    input_init();
    printf("Device Ready!\n");

    uint32_t i = 0;
    for(;i < audioData.size && queue.push(&queue,(uint8_t*)&audioData.data[i]) != QUEUE_ERROR; i++);

    printf("Playing Audio...\n");
    ma_device_start(&device);     // The device is sleeping by default so you'll need to start it manually.
    
    
    uint8_t running = 1;
    while(i < audioData.size && running == 1){

        int key = getch_silent();
        
        switch (key) {
            case ' ':
                if (ma_device_is_started(&device)) {
                    ma_device_stop(&device);
                } else {
                    ma_device_start(&device);
                }
                break;
            case 'q':
            case 'Q':
                running = 0;
                continue;
        }

        
        if(queue.push(&queue,(uint8_t*)&audioData.data[i]) == QUEUE_ERROR){
            continue;
        }

        i++;
    }

    input_deinit();
    ma_device_stop(&device);
    printf("Audio playing stopped...\n");
    ma_device_uninit(&device);
    printf("Device uninitialized\n");
    return 0;
}