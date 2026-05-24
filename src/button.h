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
void set_button_display(Button *btn, struct Program *p, char *const text, TTF_Font *font, SDL_FRect *rect, SDL_Color fgcolor, SDL_Color bgcolor);
void set_button_callback(Button *btn, ButtonCb cb, void *params);
void render_buttons(SDL_Renderer *renderer, int nbuttons, ...);
void destroy_buttons(SDL_Renderer *renderer, int nbuttons, ...);

void dialog_callback(button_cb_param_t);
void on_file_given(void *userdata, const char *const *filelist, int filter);
char *get_file_ext(const char *file);