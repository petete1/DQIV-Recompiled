#pragma once
#include "BattleWindows.hpp"
#include "OverlayMenus.hpp"
#include "GpuRenderer.hpp"
#include "TextCanvas.hpp"
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <vector>

struct SDL_Window;
struct SDL_Gamepad;

namespace pc {
class AudioOutput;
// A PNG file as straight ARGB pixels (empty when it can't be read).
std::vector<std::uint32_t> decodePng(const std::vector<std::uint8_t>& data,int& width,int& height);

// Game window: OpenGL presentation, input, audio output, frame pacing and the
// PC interface (settings screen, frame counter).
class GameWindow {
public:
    GameWindow(bool hidden,bool mute);
    ~GameWindow();
    bool poll();
    GpuRenderer& gpu() {return *gpu_;}
    // Drawable size in pixels and the size the canvas occupies inside it.
    void drawableSize(int& width,int& height) const;
    void canvasPixels(const GpuLayout&,float& width,float& height) const;
    void present(const GpuLayout&,std::span<const std::uint32_t> recipes);
    void audio(std::span<const std::int16_t> samples);
    void pace();
    // Frame rates above 60: the presenter draws frames between the game's
    // (`alpha` of the way from the previous one), until the next one is due.
    void setInterpolator(std::function<bool(float)> interpolator) {interpolator_=std::move(interpolator);}
    bool interpolating() const;
    int frameRateTarget() const; // 0: unlimited
    // Applies gameSettings() to the window, the renderer and the audio.
    void applySettings();
    // The version, in a corner of the first screens, until an adventure is chosen.
    void hideVersion() {versionShown_=false;}
private:
    // The wide picture takes the window's shape (4:3 to 2.4:1, the ultrawides); see DualScreen.hpp.
    void updatePictureWidth();
    void fitWindowToPicture(int height);
    SDL_Window* window_=nullptr;
    void* context_=nullptr;
    SDL_Gamepad* gamepad_=nullptr;
    std::unique_ptr<AudioOutput> audio_;
    std::unique_ptr<GpuRenderer> gpu_;
    GpuLayout layout_;
    std::span<const std::uint32_t> recipes_;
    std::uint64_t deadline_=0,fpsStart_=0;
    unsigned fpsFrames_=0,fpsShown_=0;
    int supersampleShown_=0;
    bool running_=true,stretch_=false,screenshot_=false,hidden_=false,settingsUsed_=false,fpsChanged_=true,suppressInput_=false;
    std::unique_ptr<TextCanvas> fpsPicture_;
    std::unique_ptr<TextCanvas> debugPicture_; // debug menu's position overlay
    std::unique_ptr<TextCanvas> versionPicture_;
    bool versionShown_=true;
    std::function<bool(float)> interpolator_;
    bool stickZoom_=false; // the right stick is zooming (saved when released)
    bool partyChatHeld_=false; // the party chat control was down at the last poll
    void measureBetween(std::uint64_t cost);
    std::uint64_t betweenCost_=4'000'000; // nanoseconds an interpolated frame takes
    std::uint64_t nextShown_=0; // when the next interpolated frame is due (a steady cadence across the game's frames)
    void drawInterface(int width,int height);
    // Classic battle menus: the game's battle menu as windows along the bottom.
    void drawBattleWindows(int width,int height);
    std::vector<std::uint32_t> battlePicture_,partyPicture_,messagePicture_,goldPicture_;
    std::array<std::vector<std::uint32_t>,4> platePictures_;
    std::uint32_t battleRevision_=0;int battleWidth_=0,battleHeight_=0;bool battleBlink_=false;
    std::uint64_t partySignature_=0,messageSignature_=0,goldSignature_=0;
    std::array<std::uint64_t,4> plateSignatures_{};
    bool partyValid_=false,messageValid_=false,goldValid_=false;
    std::array<bool,4> plateValid_{};
    std::uint32_t mouseButtons_=0; // the mouse buttons down at the last poll (SDL_MouseButtonFlags)
    BattleMouse battleMouse_; // clicks on the battle windows, as A and B
    std::array<float,4> cardSlides_{}; std::uint64_t cardTime_=0; // the party cards' slide (0 in place, 1 out)
    std::array<float,4> cardBacks_{};  // the cards' backgrounds fading (0 hidden, 1 shown)
    // Overlay menus: the game's menu layers placed on the window (OverlayMenus.hpp).
    void drawOverlayMenus(int width,int height);
    std::vector<LayerPlacement> menuPlacements_;
    std::array<ScreenPlace,2> menuScreens_{}; // where the presenter showed each DS screen
    int menuTouchX_=0,menuTouchY_=0; // the last bottom-screen place touched
    void setFullscreen(bool);
    // An unlocked achievement, announced in the window's bottom right corner for a few seconds.
    int toast_=-1;
    std::uint64_t toastStart_=0;
    std::unique_ptr<TextCanvas> toastPicture_;
    std::vector<std::uint32_t> toastFaded_;
    void drawToast(int width,int height,float scale);
    void buildToast(float scale);
};
}
