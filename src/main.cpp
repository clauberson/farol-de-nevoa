#include "game.hpp"
#include "render.hpp"

#include <GLFW/glfw3.h>
#include <alsa/asoundlib.h>

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace {

using farol::Cue;
using farol::Game;
using farol::Mode;

constexpr int sampleRate = 44100;
constexpr double tau = 6.28318530717958647692;

class Audio {
public:
    Audio() {
        int error = snd_pcm_open(&pcm, "default", SND_PCM_STREAM_PLAYBACK, SND_PCM_NONBLOCK);
        if (error < 0) { pcm = nullptr; return; }
        if (snd_pcm_set_params(pcm, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED,
                               1, sampleRate, 1, 75000) < 0) {
            snd_pcm_close(pcm);
            pcm = nullptr;
        }
    }
    ~Audio() { if (pcm) snd_pcm_close(pcm); }
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    void play(Cue cue) {
        if (!pcm) return;
        switch (cue) {
            case Cue::Jump: tone(330,630,.13,.13); break;
            case Cue::Land: tone(107,65,.075,.065); break;
            case Cue::Relay: tone(523,523,.24,.12); tone(784,784,.25,.11,.074); break;
            case Cue::Checkpoint: tone(392,392,.30,.10); tone(588,588,.32,.09,.08); break;
            case Cue::Fall: tone(385,96,.29,.12); break;
            case Cue::Locked: tone(164,142,.20,.09); break;
            case Cue::Clear:
                tone(523,523,.42,.10); tone(659,659,.43,.11,.12);
                tone(784,784,.43,.10,.24); tone(1046,1046,.55,.09,.36);
                break;
            case Cue::Start: tone(262,392,.27,.075); break;
            case Cue::None: break;
        }
    }

    void pump() {
        if (!pcm) return;
        auto available = snd_pcm_avail_update(pcm);
        if (available < 0) {
            snd_pcm_recover(pcm,static_cast<int>(available),1);
            return;
        }
        if (available < 256) return;
        // Stay comfortably inside the device buffer on a stalled frame.
        const auto frames = std::min<snd_pcm_sframes_t>(available, samples.size());
        const auto before = voices;
        for (int i=0; i<frames; ++i) {
            double value=0.0;
            for (auto& voice : voices) {
                const double t=voice.time;
                if (t>=0.0 && t<voice.duration) {
                    const double envelope=std::min(1.0,t/.012)*std::pow(1-t/voice.duration,2);
                    const double phase=tau*(voice.from*t+(voice.to-voice.from)*t*t/(2*voice.duration));
                    value+=voice.volume*envelope*(std::sin(phase)+.19*std::sin(2*phase));
                }
                voice.time+=1.0/sampleRate;
            }
            samples[static_cast<unsigned>(i)]=static_cast<short>(std::clamp(value,-1.0,1.0)*32767);
        }
        const auto written=snd_pcm_writei(pcm,samples.data(),static_cast<snd_pcm_uframes_t>(frames));
        if (written!=frames) {
            voices=before;
            if (written>0) for (auto& voice : voices) voice.time+=static_cast<double>(written)/sampleRate;
            if (written<0 && written!=-EAGAIN) snd_pcm_recover(pcm,static_cast<int>(written),1);
        }
    }

private:
    struct Voice { double from=0,to=0,duration=0,volume=0,time=0; };
    void tone(double from, double to, double duration, double volume, double delay = 0) {
        const auto voice=std::find_if(voices.begin(),voices.end(),[](const Voice& v){return v.time>=v.duration;});
        if (voice!=voices.end()) *voice={from,to,duration,volume,-delay};
    }
    snd_pcm_t* pcm=nullptr;
    std::array<Voice,12> voices{};
    std::array<short,2048> samples{};
};

struct SavedProgress {
    int unlocked = 0;
    bool complete = false;
};

class Progress {
public:
    Progress() {
        const char* state=std::getenv("XDG_STATE_HOME");
        const char* home=std::getenv("HOME");
        if (state && state[0]=='/') directory=std::filesystem::path(state)/"farol-de-nevoa";
        else if (home && home[0]=='/') directory=std::filesystem::path(home)/".local/state/farol-de-nevoa";
    }

    SavedProgress load() const {
        if (directory.empty()) return {};
        if (!exists("progresso")) return legacy();
        std::ifstream file(directory / "progresso");
        int unlocked;
        if (!(file >> unlocked) || unlocked < 0 || unlocked >= farol::stageCount) return legacy();
        file >> std::ws;
        if (file.eof()) {
            // Prior builds kept the final-stage completion flag in a separate marker.
            return {unlocked, unlocked == farol::stageCount - 1 && exists("farol-aceso")};
        }
        int complete;
        if (!(file >> complete) || (complete != 0 && complete != 1)) return legacy();
        file >> std::ws;
        if (!file.eof()) return legacy();
        return {unlocked, complete == 1 && unlocked == farol::stageCount - 1};
    }

    void save(const Game& game) const {
        if (directory.empty()) return;
        std::error_code error;
        std::filesystem::create_directories(directory, error);
        if (!error) {
            // Lock the directory across the read and atomic replacement of the save file.
            const int lock = open(directory.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
            if (lock >= 0) {
                const bool saved = flock(lock, LOCK_EX) == 0 && writeProgress(game);
                close(lock);
                if (saved) return;
            }
        }
        std::fprintf(stderr, "Farol de Névoa: falha ao salvar progresso em %s\n", directory.c_str());
    }

private:
    std::filesystem::path directory;

    bool exists(const char* file) const {
        std::error_code error;
        return std::filesystem::is_regular_file(directory / file, error);
    }

    SavedProgress legacy() const {
        if (exists("farol-aceso")) return {3, false};
        if (exists("fase-3")) return {2, false};
        if (exists("fase-2")) return {1, false};
        return {};
    }

    bool writeProgress(const Game& game) const {
        const auto previous = load();
        const int unlocked = std::max(game.unlocked, previous.unlocked);
        const bool complete = game.campaignComplete || previous.complete;
        const std::string data = std::to_string(unlocked) + (complete ? " 1\n" : " 0\n");
        const auto destination = directory / "progresso";
        auto temporary = (directory / ".progresso-XXXXXX").string();
        const int file = mkstemp(temporary.data());
        if (file < 0) return false;
        const bool written = write(file, data.data(), data.size()) == static_cast<ssize_t>(data.size());
        const bool closed = close(file) == 0;
        if (written && closed && std::rename(temporary.c_str(), destination.c_str()) == 0) return true;
        std::remove(temporary.c_str());
        return false;
    }
};

struct Input {
    bool enter=false, back=false, menu=false, restart=false, jumpPressed=false;
    int selection=0;
};

void key(GLFWwindow* window,int key,int,int action,int) {
    if (action!=GLFW_PRESS) return;
    auto& input=*static_cast<Input*>(glfwGetWindowUserPointer(window));
    switch (key) {
        case GLFW_KEY_ENTER: case GLFW_KEY_KP_ENTER: input.enter=true; break;
        case GLFW_KEY_ESCAPE: input.back=true; break;
        case GLFW_KEY_BACKSPACE: input.menu=true; break;
        case GLFW_KEY_R: input.restart=true; break;
        case GLFW_KEY_SPACE: input.jumpPressed=true; break;
        case GLFW_KEY_UP: case GLFW_KEY_LEFT: --input.selection; break;
        case GLFW_KEY_DOWN: case GLFW_KEY_RIGHT: ++input.selection; break;
        default: break;
    }
}

bool down(GLFWwindow* window,int key) { return glfwGetKey(window,key)==GLFW_PRESS; }

void showError(int,const char* text) { std::fprintf(stderr,"GLFW: %s\n",text); }

} // namespace

int main(int argc,char** argv) {
    if (argc==2 && std::strcmp(argv[1],"--help")==0) {
        std::puts("Farol de Névoa\n"
                  "WASD ou setas: mover. Espaço: saltar. R: retornar ao marco.\n"
                  "Enter: confirmar. Esc: pausar ou sair do menu.\n"
                  "Controle compatível com GLFW: direcional ou analógico esquerdo; A: saltar.");
        return 0;
    }
    if (argc!=1) {
        std::fprintf(stderr,"Uso: %s [--help]\n",argv[0]);
        return 2;
    }

    glfwSetErrorCallback(showError);
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,1);
    glfwWindowHint(GLFW_SAMPLES,4);
    GLFWwindow* window=glfwCreateWindow(1152,720,"Farol de Névoa",nullptr,nullptr);
    if (!window) {
        glfwWindowHint(GLFW_SAMPLES,0);
        window=glfwCreateWindow(1152,720,"Farol de Névoa",nullptr,nullptr);
    }
    if (!window) { glfwTerminate(); return 1; }
    glfwSetWindowSizeLimits(window,800,460,GLFW_DONT_CARE,GLFW_DONT_CARE);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetInputMode(window,GLFW_STICKY_KEYS,GLFW_FALSE);

    Input input;
    glfwSetWindowUserPointer(window,&input);
    glfwSetKeyCallback(window,key);

    const Progress progress;
    const auto saved = progress.load();
    Game game(saved.unlocked, saved.complete);
    Audio audio;
    GLFWgamepadstate prior{};
    double last=glfwGetTime(), lag=0.0;
    bool pendingJumpPress=false;
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        GLFWgamepadstate pad{};
        glfwGetGamepadState(GLFW_JOYSTICK_1,&pad);
        const auto held=[&](int button){return pad.buttons[button]==GLFW_PRESS;};
        const auto pressed=[&](int button){return held(button) && prior.buttons[button]!=GLFW_PRESS;};
        input.back |= pressed(GLFW_GAMEPAD_BUTTON_START) && game.mode != Mode::Menu;
        input.menu |= pressed(GLFW_GAMEPAD_BUTTON_BACK) && game.mode == Mode::Pause;
        input.enter |= pressed(GLFW_GAMEPAD_BUTTON_A) && game.mode != Mode::Playing;
        input.jumpPressed |= pressed(GLFW_GAMEPAD_BUTTON_A) && game.mode == Mode::Playing;
        input.selection += (pressed(GLFW_GAMEPAD_BUTTON_DPAD_RIGHT) || pressed(GLFW_GAMEPAD_BUTTON_DPAD_DOWN)) -
                           (pressed(GLFW_GAMEPAD_BUTTON_DPAD_LEFT) || pressed(GLFW_GAMEPAD_BUTTON_DPAD_UP));
        if (game.mode==Mode::Menu) {
            game.select(input.selection);
            if (input.back) glfwSetWindowShouldClose(window,GLFW_TRUE);
        } else if (input.back) game.back();
        if (input.menu && game.mode==Mode::Pause) game.mode=Mode::Menu;
        if (input.enter) game.confirm();
        if (input.restart) {
            game.respawn();
            pendingJumpPress=false;
        }
        pendingJumpPress=(pendingJumpPress || input.jumpPressed) && game.mode==Mode::Playing;
        input={};
        prior=pad;

        const int right = down(window,GLFW_KEY_D) || down(window,GLFW_KEY_RIGHT) || held(GLFW_GAMEPAD_BUTTON_DPAD_RIGHT);
        const int left = down(window,GLFW_KEY_A) || down(window,GLFW_KEY_LEFT) || held(GLFW_GAMEPAD_BUTTON_DPAD_LEFT);
        const int forward = down(window,GLFW_KEY_W) || down(window,GLFW_KEY_UP) || held(GLFW_GAMEPAD_BUTTON_DPAD_UP);
        const int back = down(window,GLFW_KEY_S) || down(window,GLFW_KEY_DOWN) || held(GLFW_GAMEPAD_BUTTON_DPAD_DOWN);
        const bool jumpHeld = down(window,GLFW_KEY_SPACE) || held(GLFW_GAMEPAD_BUTTON_A);
        double x=right-left, z=forward-back;
        const float stickX=pad.axes[GLFW_GAMEPAD_AXIS_LEFT_X], stickY=pad.axes[GLFW_GAMEPAD_AXIS_LEFT_Y];
        if (x==0 && z==0 && farol::horizontalLength(stickX,stickY)>.19) { x=stickX; z=-stickY; }

        const double now=glfwGetTime();
        lag+=std::min(now-last,.075);
        last=now;
        if (game.cue!=Cue::None) { audio.play(game.cue); game.cue=Cue::None; }
        while (lag>=farol::stepTime) {
            game.tick({x,z,pendingJumpPress,jumpHeld});
            pendingJumpPress=false;
            if (game.cue!=Cue::None) {
                if (game.cue==Cue::Clear) progress.save(game);
                audio.play(game.cue);
                game.cue=Cue::None;
            }
            lag-=farol::stepTime;
        }
        audio.pump();
        int width,height;
        glfwGetFramebufferSize(window,&width,&height);
        farol::render(game,width,height,now);
        glfwSwapBuffers(window);
        if (width==0 || height==0) glfwWaitEventsTimeout(.10);
    }
    glfwDestroyWindow(window);
    glfwTerminate();
}
