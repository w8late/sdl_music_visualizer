#include <stdbool.h>
#include <stdarg.h>
#include <string.h>
#include "button.h"
#include "program.h"
#include "pocketfft.h"

//helper
#define LOG_IF_ERR(expr, stat)  \
    do {                        \
        if (!expr) {            \
            SDL_Log("%s", SDL_GetError());  \
            stat;               \
        }                       \
    } while(0);                 

int main(void) 
{
    Program p = {0};
    p.state = ProgramState_PromptingForFile;
    LOG_IF_ERR(SDL_Init(SDL_INIT_VIDEO), return 1);
    LOG_IF_ERR(TTF_Init(), return 1);
    LOG_IF_ERR(MIX_Init(), return 1);
    LOG_IF_ERR(SDL_CreateWindowAndRenderer("Music Visualiser", 1280, 960, 0, &p.window, &p.renderer), return 1);

    SDL_SetRenderLogicalPresentation(p.renderer, 1280, 960, SDL_LOGICAL_PRESENTATION_LETTERBOX); 

    p.global_font = TTF_OpenFont("./font/ELEPHNT.TTF", 24);
    LOG_IF_ERR(p.global_font,)

    //Open file dialog button (callback opens dialog prompt)
    Button open_file_dialog = {0};
    SDL_DialogFileFilter filters[] = {"WAV Files", "wav", "MP3 Files", "mp3"};
    set_button_display(&open_file_dialog, &p, "OPEN FILE", NULL, &(SDL_FRect){(1280-350)/2, (960-150)/2 - 100, 350, 150}, 
                        (SDL_Color){255, 255, 255}, (SDL_Color){255, 0, 0});
    set_button_callback(&open_file_dialog, dialog_callback, &(FDialogParams)
    {
        .callback = on_file_given,
        .userdata = &p,
        .window = p.window,
        .nfilters = 2,
        .filters = filters,
    });

    //drag file prompt
    Button drag_file_prompt = {0};
    set_button_display(&drag_file_prompt, &p, "OR DRAG FILE HERE", NULL, &(SDL_FRect){(1280-350)/2, (960-50)/2, 350, 50}, 
                        (SDL_Color){255, 255, 255}, (SDL_Color){255, 0, 0});

    p.mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    MIX_SetPostMixCallback(p.mixer, visualize_post_mix, &p);
    LOG_IF_ERR(p.mixer,)

    p.track = MIX_CreateTrack(p.mixer);
    LOG_IF_ERR(p.track,)

    while (!p.should_quit) {
        int tick = SDL_GetTicks();
        while (SDL_PollEvent(&p.event))
        {
            switch (p.event.type)
            {
                case SDL_EVENT_QUIT:
                    p.should_quit = true;
                    break;
                //If the user's mouse is in the dialog's rectangle and clicks, call its callback
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    SDL_FPoint coords;
                    //activate open_file_dialog if clicked inside its rect and in the correct program state
                    SDL_GetMouseState(&coords.x, &coords.y);
                    if (SDL_PointInRectFloat(&coords, open_file_dialog.display.rect) && p.state == ProgramState_PromptingForFile)
                        open_file_dialog.callback(open_file_dialog.cb_params);
                    break;
                //Filter the dropped file against the pattern; pass to on_file_accept
                case SDL_EVENT_DROP_FILE:
                    const char *file = p.event.drop.data;
                    for (int i = 0; i < 2; i++)
                        if (strcmp(get_file_ext(file), filters[i].pattern))
                            continue;
                    on_file_given(&p, (const char *[]){file}, 0);
                    break;
                case SDL_EVENT_KEY_DOWN:
                    if (p.event.key.key == SDLK_X) 
                    {
                        MIX_StopTrack(p.track, MIX_TrackMSToFrames(p.track, 3000));
                        p.state = ProgramState_PromptingForFile;
                    }
                    break;
                default:
                    break;
            }
        }

        SDL_SetRenderDrawColor(p.renderer, 25, 25, 25, SDL_ALPHA_OPAQUE);
        SDL_RenderClear(p.renderer);
        
        //render depending on program state
        switch (p.state) 
        {
            case ProgramState_PromptingForFile:
                render_buttons(p.renderer, 2, open_file_dialog, drag_file_prompt);
                break;
            case ProgramState_PlayingMusic:
                if (!MIX_TrackPlaying(p.track)) 
                    p.state = ProgramState_PromptingForFile;
                    
                for (int i = 0; i < 240; i++) 
                {
                    float s = p.visuals[p.v_buf][i].h / 50;
                    if (s<0.0) s=0;
                    if (s>1.0) s=1;
                    if (s<0.3)
                        SDL_SetRenderDrawColor(p.renderer, 255-(1-s)*255, 0.75*255, 0, SDL_ALPHA_OPAQUE);
                    else
                        SDL_SetRenderDrawColor(p.renderer, 255, (1-s)*255, 0, SDL_ALPHA_OPAQUE);
                    SDL_RenderFillRect(p.renderer, &p.visuals[p.v_buf][i]);
                }
                break;
        }
        SDL_RenderPresent(p.renderer);
    }

    destroy_buttons(p.renderer, 2, open_file_dialog, drag_file_prompt);

    SDL_DestroyWindow(p.window);
    SDL_DestroyRenderer(p.renderer);
    MIX_Quit();
    TTF_Quit();
    SDL_Quit();

    return 0;
}

void visualize_post_mix(void *userdata, MIX_Mixer *mixer, const SDL_AudioSpec *spec, float *pcm, int samples) 
{
    Program *p = userdata;
    p->samples = samples;
    double *data = malloc(sizeof(double)*samples);
    double *mag = malloc(sizeof(double)*samples);

    for (int i = 0; i < samples; i++) 
    {
        double w = 0.5 * (1 - cos(2 * SDL_PI_D * i / (samples - 1))); // hann window
        data[i] = pcm[i] * w;
    }
    
    rfft_plan plan = make_rfft_plan(samples);
    rfft_forward(plan, data, 1.);

    for (int i = 0; i < samples/2; i++) 
        mag[i] = sqrt(data[2*i] * data[2*i] + data[2*i+1] * data[2*i+1]);
    

    for (int n = 0; n <= 239; n++) 
    {
        double b = (float)samples * 20.0 * pow((20000.0/20), (float)n/239) / 44100;
        int b1, b2;
        b1 = floor(b);
        b2 = ceil(b);
        double off = b-b1;
        if (b1==b2)
            b2++;
        double v = mag[b1]*(1-off)+mag[b2]*off;
        p->sum[n] += (v - p->sum[n]) * 0.2;
        p->visuals[p->v_buf][n] = (SDL_FRect)
        {
            n*1280.0/239,
            960-p->sum[n],
            1280.0/239,
            p->sum[n],
        };
    }
    p->v_buf = 1 - p->v_buf;

    destroy_rfft_plan(plan);
    free(data);
    free(mag);
}

void on_file_given(void *userdata, const char *const *filelist, int filter) 
{
    Program *p = userdata;
    
    MIX_Audio *audio = MIX_LoadAudio(p->mixer, filelist[0], false);
    LOG_IF_ERR(audio, return)
    
    MIX_SetTrackAudio(p->track, audio);
    MIX_PlayTrack(p->track, 0);
    p->state = ProgramState_PlayingMusic;
}

char *get_file_ext(const char *file)
{
    char *dot = strrchr(file, '.');
    if (!dot || dot == file) return "";
    return dot + 1;
}