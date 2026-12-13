#ifndef AUDIO_PLAYER_H
#define AUDIO_PLAYER_H

#define MINIAUDIO_IMPLEMENTATION
#define AUDIO_MAX_SIZE (1024 * 1024 * 15) // 15 MB
#define MAX_AUDIO_BUF_SIZE (1024 * 1024 * 20) // 20 MB





#include <string.h>
#include<stdio.h>

#include "miniaudio.h"
#include "wave.h"
#include "queue.h"




struct AudioData{
    uint32_t sampleRate;
    uint32_t byteRate;
    uint32_t size;
    uint16_t format;
    uint16_t blockAlign;
    uint16_t channels;
    uint16_t bitsPerSample;
    uint8_t data[AUDIO_MAX_SIZE];
};

typedef struct AudioData AudioData;





// Special implementation 

#ifdef _WIN32
    #include <conio.h>
    static inline void input_init(void) {}
    static inline void input_deinit(void) {}
    static inline int getch_silent(void) {
        if (!_kbhit()) {
            return -1;
        }
        return _getch(); // Reads immediately without echoing
    }
#else
    #include <sys/select.h>
    #include <termios.h>
    #include <unistd.h>

    static struct termios g_old_termios;
    static int g_termios_saved = 0;

    static inline void input_init(void) {
        if (!isatty(STDIN_FILENO)) {
            return;
        }
        if (tcgetattr(STDIN_FILENO, &g_old_termios) == 0) {
            struct termios new_attr = g_old_termios;
            new_attr.c_lflag &= (tcflag_t)~(ICANON | ECHO); // Disable line buffering & echo
            new_attr.c_cc[VMIN] = 0;
            new_attr.c_cc[VTIME] = 0;
            if (tcsetattr(STDIN_FILENO, TCSANOW, &new_attr) == 0) {
                g_termios_saved = 1;
            }
        }
    }

    static inline void input_deinit(void) {
        if (g_termios_saved) {
            tcsetattr(STDIN_FILENO, TCSANOW, &g_old_termios);
            g_termios_saved = 0;
        }
    }

    static inline int getch_silent(void) {
        fd_set readfds;
        struct timeval tv = {0, 0};

        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);

        if (select(STDIN_FILENO + 1, &readfds, NULL, NULL, &tv) <= 0) {
            return -1;
        }

        unsigned char ch = 0;
        if (read(STDIN_FILENO, &ch, 1) <= 0) {
            return -1;
        }
        return (int)ch;
    }
#endif








#endif