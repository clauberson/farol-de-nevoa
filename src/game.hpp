#pragma once

#include <array>
#include <vector>

namespace farol {

constexpr double stepTime = 1.0 / 120.0;
constexpr int stageCount = 6;

struct Point {
    double x, y, z; // z grows towards the lighthouse
};

double horizontalLength(double x, double z);
double wrap(double value, double period);

struct Deck {
    Point top;
    double width, depth;
    Point travel{};
    double period = 0.0;
    bool fragile = false;
    Point position(double time) const;
};

struct Block { Point bottom; double width, depth, height; };
struct Vent { Point base; double width, depth, phase; };
bool ventOn(const Vent& vent, double time);
bool ventWarning(const Vent& vent, double time);

struct Stage {
    const char* name;
    const char* objective;
    const char* tip;
    Point start, checkpoint, exit;
    std::vector<Point> relays;
    std::vector<Deck> decks;
    std::vector<Block> blocks;
    std::vector<Vent> vents;
    double windStrength = 0.0;
    double windPeriod = 0.0;
    double fragileDelay = 0.0;
    double windVelocity(double time) const;
};

extern const std::array<Stage, stageCount> stages;

enum class Mode { Menu, Playing, Pause, Cleared, Finished };
enum class Cue { None, Jump, Land, Relay, Checkpoint, Fall, Locked, Clear, Start };

struct Controls {
    double x = 0.0, z = 0.0;
    bool jumpPressed = false, jumpHeld = false;
};

class Game {
public:
    explicit Game(int available = 0, bool finished = false);
    void tick(Controls input);
    void start(int index);
    void select(int direction);
    void confirm();
    void back();
    void respawn();
    int activeRelays() const;

    const Stage& stage() const { return stages[level]; }
    int relayCount() const { return static_cast<int>(stage().relays.size()); }
    bool deckBroken(unsigned index) const { return fragileTimers[index] < 0.0; }
    bool relayPresent(Point relay) const;

    Mode mode = Mode::Menu;
    int level = 0, selected = 0, unlocked = 0;
    bool campaignComplete = false;
    Point player{}, velocity{}, camera{};
    double facing = 0.0, stride = 0.0;
    double time = 0.0, messageTime = 0.0, flash = 0.0;
    int support = -1, falls = 0;
    bool grounded = false, reachedCheckpoint = false;
    std::vector<bool> relays;
    std::vector<double> fragileTimers;
    Cue cue = Cue::None;
    const char* message = "";

private:
    void place(Point location);
    void tell(const char* text, double seconds);
    double jumpBuffer = 0.0, coyote = 0.0, exitCooldown = 0.0;
};

} // namespace farol
