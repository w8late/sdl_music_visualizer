#include "button.h"
#include "program.h"

//set disply fields and text
void SetButtonDisplay(Button *btn, Program *p, char *const text, TTF_Font *font, SDL_FRect *rect, SDL_Color fgcolor, SDL_Color bgcolor)
{
    btn->text = text;
    btn->textlen = strlen(text);
    btn->display.rect = rect;
    if (!font)
        font = p->global_font;
    if (!btn->text)
        return;
    btn->display.surface = TTF_RenderText_Shaded(font, btn->text, btn->textlen, fgcolor, bgcolor);
    btn->display.texture = SDL_CreateTextureFromSurface(p->renderer, btn->display.surface);
}

//set button callback & params
void SetButtonCallback(Button *btn, ButtonCb cb, void *params) 
{
    btn->callback = cb;
    btn->cb_params = params;
}

void ShowOpenFileDialog(void *_args) 
{
    FileDialogParams *args = _args;
    SDL_ShowOpenFileDialog(args->callback, args->userdata, args->window, args->filters, args->nfilters, NULL, false);
}

void RenderButtons(SDL_Renderer *renderer, int nbuttons, ...) 
{
    va_list args;
    va_start(args, nbuttons);
    for (int i = 0; i < nbuttons; i++) {
        Button b = va_arg(args, Button);
        SDL_RenderTexture(renderer, b.display.texture, NULL, b.display.rect);
    }
    va_end(args);
}

void DestroyButtons(SDL_Renderer *renderer, int nbuttons, ...) 
{
    va_list args;
    va_start(args, nbuttons);
    for (int i = 0; i < nbuttons; i++) {
        Button b = va_arg(args, Button);
        SDL_DestroySurface(b.display.surface);
        SDL_DestroyTexture(b.display.texture);
    }
    va_end(args);
}