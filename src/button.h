#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

//button callback & parameters types
typedef void (*ButtonCb)(void *);

typedef struct Button {
    char *text;
    int textlen;
    //display fields
    struct {
        SDL_FRect *rect;
        SDL_Surface *surface;
        SDL_Texture *texture;
    } display;
    ButtonCb callback;
    void *cb_params;
} Button;

struct Program;
void SetButtonDisplay(Button *btn, struct Program *p, char *const text, TTF_Font *font, SDL_FRect *rect, SDL_Color fgcolor, SDL_Color bgcolor);
void SetButtonCallback(Button *btn, ButtonCb cb, void *params);
void RenderButtons(SDL_Renderer *renderer, int nbuttons, ...);
void DestroyButtons(SDL_Renderer *renderer, int nbuttons, ...);

void ShowOpenFileDialog(void *);