#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_metal.h>
#include <filesystem>
#include <thread>
#include <unistd.h>
#include <os/touch_pad.h>
struct ANativeWindow { SDL_Window* window; void* layer; int width, height; };
void SetGpuSurface(ANativeWindow*);
int XportMain();
static ANativeWindow surface{};
static SDL_Gamepad* pad;
static bool foreground=true;
SDL_AppResult SDL_AppInit(void**, int, char**) {
    SDL_SetHint(SDL_HINT_ORIENTATIONS,"LandscapeLeft LandscapeRight");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return SDL_APP_FAILURE;
    const auto* docs=SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS);
    if (!docs) return SDL_APP_FAILURE;
    const auto root=std::filesystem::path(docs);
    if (chdir(root.c_str()) != 0) return SDL_APP_FAILURE;
    const auto game=root/"game", save=root/"profile", shaders=root/"shaders";
    std::error_code ec;
    std::filesystem::create_directories(save,ec);
    if (ec) return SDL_APP_FAILURE;
    if (!std::filesystem::exists(game/"default.xex",ec) ||
        !std::filesystem::exists(game/"maps/mainmenu.map",ec) ||
        !std::filesystem::exists(shaders,ec)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,"Halo 4 setup",
            "Use Files to copy your extracted game folder and shader cache into Halo 4 as game and shaders. Reopen the app with a controller connected.",nullptr);
        return SDL_APP_SUCCESS;
    }
    setenv("XPORT_GAME_DIR",game.c_str(),1);
    setenv("XPORT_SAVE_DIR",save.c_str(),1);
    setenv("XNATIVE_SHADER_CACHE_DIR",shaders.c_str(),1);
    const auto patches=std::filesystem::path(SDL_GetBasePath())/"patch";
    setenv("XPORT_PATCH_SHADERS",patches.c_str(),1);
    setenv("XPORT_LANGUAGE","1",1);
    setenv("XPORT_LOG_FILES","1",1);
    setenv("XPORT_LOG_INPUT","1",1);
    setenv("XPORT_GPU","native",1);
    setenv("XNATIVE_CVARS","vulkan_moltenvk_synchronous_queue_submits=true,xnative_max_queued_frames=1,xnative_pipelined_recording=false,xnative_async_command_retire=false,xnative_async_pipelines=false,xnative_full_barriers=true,xnative_memexport_compute=0,xnative_memexport_batch=0",1);
    surface.window=SDL_CreateWindow("Halo 4",1280,720,SDL_WINDOW_FULLSCREEN|SDL_WINDOW_METAL);
    if (!surface.window) return SDL_APP_FAILURE;
    auto view=SDL_Metal_CreateView(surface.window);
    if (!view) return SDL_APP_FAILURE;
    surface.layer=SDL_Metal_GetLayer(view);
    if (!surface.layer || !SDL_GetWindowSizeInPixels(surface.window,&surface.width,&surface.height)) return SDL_APP_FAILURE;
    SetGpuSurface(&surface);
    std::thread([]{XportMain();}).detach();
    return SDL_APP_CONTINUE;
}
SDL_AppResult SDL_AppEvent(void*,SDL_Event* event) {
    if(event->type==SDL_EVENT_FINGER_DOWN) {
        fprintf(stderr,"Halo touch: Y\n");
        os::touch_pad::Press(0x8000,350);
    }
    if(event->type==SDL_EVENT_GAMEPAD_BUTTON_DOWN)
        fprintf(stderr,"Halo controller button: %d\n",int(event->gbutton.button));
    if(event->type==SDL_EVENT_GAMEPAD_ADDED && !pad) pad=SDL_OpenGamepad(event->gdevice.which);
    if(event->type==SDL_EVENT_GAMEPAD_REMOVED && pad && SDL_GetGamepadID(pad)==event->gdevice.which) {
        SDL_CloseGamepad(pad);pad=nullptr;
    }
    if(event->type==SDL_EVENT_WILL_ENTER_BACKGROUND) foreground=false;
    if(event->type==SDL_EVENT_DID_ENTER_FOREGROUND) foreground=true;
    return SDL_APP_CONTINUE;
}
SDL_AppResult SDL_AppIterate(void*) {
    os::touch_pad::State state{};
    if(foreground && pad && SDL_GamepadConnected(pad)) {
        const SDL_GamepadButton buttons[]={SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_DOWN,
            SDL_GAMEPAD_BUTTON_DPAD_LEFT,SDL_GAMEPAD_BUTTON_DPAD_RIGHT,SDL_GAMEPAD_BUTTON_START,
            SDL_GAMEPAD_BUTTON_BACK,SDL_GAMEPAD_BUTTON_LEFT_STICK,SDL_GAMEPAD_BUTTON_RIGHT_STICK,
            SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER};
        for(int i=0;i<10;i++) if(SDL_GetGamepadButton(pad,buttons[i])) state.buttons|=1<<i;
        for(int i=0;i<4;i++) if(SDL_GetGamepadButton(pad,SDL_GamepadButton(i))) state.buttons|=0x1000<<i;
        auto axis=[](SDL_GamepadAxis a){return SDL_GetGamepadAxis(pad,a);};
        state.thumbLX=axis(SDL_GAMEPAD_AXIS_LEFTX);state.thumbLY=~axis(SDL_GAMEPAD_AXIS_LEFTY);
        state.thumbRX=axis(SDL_GAMEPAD_AXIS_RIGHTX);state.thumbRY=~axis(SDL_GAMEPAD_AXIS_RIGHTY);
        state.leftTrigger=axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER)>>7;
        state.rightTrigger=axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)>>7;
    }
    os::touch_pad::Set(state);
    return SDL_APP_CONTINUE;
}
void SDL_AppQuit(void*,SDL_AppResult) { if(pad) SDL_CloseGamepad(pad); }
