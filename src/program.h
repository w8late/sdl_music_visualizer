#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_mixer/SDL_mixer.h>
#include "pocketfft.h"

//struct for arguments of SDL_ShowOpenFileDialog
typedef struct {
    SDL_DialogFileCallback callback;
    void *userdata;
    SDL_Window *window;
    const SDL_DialogFileFilter *filters;
    int nfilters;
} FileDialogParams;

//program state (prompting for a file, playing music)
typedef enum {
    STATE_PROMPTING_FOR_FILE,
    STATE_PLAYING_MUSIC,
} ProgramState;

//struct of all the 'global' variables
struct Button;
typedef struct Program {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Event event;
    MIX_Mixer *mixer;
    MIX_Track *track;
    TTF_Font *global_font;
    bool should_quit;
    ProgramState state;
    SDL_FRect visuals[2][240];
    int v_buf;
    float sum[240];
    int samples;
    struct Button *buttons[16];
    int b_count;
} Program;

void VisualiseMix(void *, MIX_Mixer *, const SDL_AudioSpec *, float *, int);

void PlayMusic(void *userdata, const char *const *filelist, int filter);
char *GetFileExt(const char *file);

