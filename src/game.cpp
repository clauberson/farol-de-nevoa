#include "game.hpp"

#include <algorithm>
#include <cmath>

namespace farol {
namespace {

constexpr double pi = 3.14159265358979323846;
constexpr double footRadius = 0.30;
constexpr double bodyHeight = 1.23;
constexpr double tolerance = 0.00001;
constexpr double maxSpeed = 5.9;

bool overlaps(Point a, Point b, double halfWidth, double halfDepth, double radius) {
    return std::abs(a.x - b.x) < halfWidth + radius &&
           std::abs(a.z - b.z) < halfDepth + radius;
}

double steer(double value, double target, double amount) {
    return value + std::clamp(target - value, -amount, amount);
}

} // namespace

double horizontalLength(double x, double z) { return std::sqrt(x*x + z*z); }
double wrap(double value, double period) { return value - period * std::floor(value / period); }

const std::array<Stage, stageCount> stages{{
    {"JARDIM DE CAPTAÇÃO", "ALIMENTE O PORTAL DO JARDIM", "SALTE ENTRE OS TERRAÇOS",
     {0,0,0}, {-1.7,0.5,16.3}, {0,1.05,33.4},
     {{ {0,0.15,7.6}, {-2.5,0.5,17.8}, {1.8,1.05,27.8} }},
     {{{0,0,0.8},6,6.4}, {{0,0.15,7.2},4.6,4.2}, {{-1.9,0.5,12.1},4.7,4.1}, {{-1.4,0.5,17.1},5.2,4.6}, {{1.8,0.85,22.3},4.6,4.1}, {{1.6,1.05,27.5},4.8,4.3}, {{0,1.05,33.1},6.2,5.0}},
     {{{0.25,0.5,17.2},1.1,1.6,1.45}}, {}},
    {"ESTALEIRO EÓLICO", "LEVE ENERGIA AO GUINDASTE", "EMBARQUE NA BALSA QUANDO ELA ATRACAR",
     {0,0,0}, {3.4,0.22,22.5}, {-3,0.65,37.4},
     {{{0,0,7.5}, {3.9,0.22,23.8}, {-3.4,0.65,32.1}}},
     {{{0,0,0.8},6,6.4}, {{0,0,6.8},5.1,4.6}, {{0,0.02,10.65},3.8,2.8,{3.4,0,8.45},7.8}, {{3.4,0.22,22.8},5.5,4.5}, {{0.15,0.45,27.3},4.1,3.5}, {{-3.15,0.65,31.8},4.7,4.0}, {{-3,0.65,37.2},6.0,5.1}},
     {{{4.98,0.22,22.7},0.7,1.55,1.35}}, {}},
    {"ESPINHA DO FAROL", "REACENDA A LENTE DO FAROL", "CONTORNE OU SALTE OS JATOS DE VAPOR",
     {0,0,0}, {0.2,2.4,17.4}, {0,5.6,37.6},
     {{{1.3,0.8,7.0}, {0.35,2.4,18.0}, {-4.3,4,27.7}}},
     {{{0,0,1.0},5.9,6.3}, {{1.3,0.8,7.0},4.4,4.0}, {{3.25,1.6,12.0},4.4,4.1}, {{0.4,2.4,16.9},4.9,4.25}, {{-2.1,3.2,22.0},4.8,4.1}, {{-4.0,4.0,27.0},4.6,4.2}, {{-2.0,4.8,32.0},4.6,4.15}, {{0,5.6,37.4},5.7,5.0}}, {},
     {{{3.7,1.6,12.1},1.4,2.5,0.5}, {{-2.4,3.2,22.1},1.6,2.3,1.7}, {{-1.9,4.8,32.4},1.5,2.1,0.65}}},
    {"CAIS DAS MARÉS", "ALIMENTE O PORTAL DAS MARÉS", "ESPERE A MARÉ BAIXAR PARA AVANÇAR",
     {0,0,0}, {0,0.35,18}, {0,0.55,37},
     {{{0,0.2,7}, {-2,0.4,18}, {2,0.55,29}}},
     {{{0,0,0.8},6,6.4}, {{0,0.5,8},4.5,3.6,{0,-0.75,0},4.0}, {{-2,0.35,18},4.8,4.0,{0,0.9,0},5.0}, {{2,0.5,29},4.8,4.2}, {{0,0.55,37},6,5}}, {}, {}},
    {"PASSARELA DE RAJADAS", "LEVE ENERGIA PELO VENTO", "USE AS CAIXAS COMO ABRIGO",
     {0,0,0}, {1,0.35,17}, {-1,0.55,36},
     {{{0,0,8}, {-2,0.3,18}, {1,0.55,29}}},
     {{{0,0,0.8},6,6.4}, {{0,0,8},4.5,3.8}, {{1,0.25,15},3.4,2.6}, {{-2,0.3,22},4.0,3.8}, {{1,0.55,29},4.2,3.8}, {{-1,0.55,36},6,5}},
     {{{0,0,12},1.0,1.0,1.2}, {{-1,0.3,25},1.0,1.0,1.2}}, {}, 1.25, 3.5, 0.0},
    {"TELHAS FRÁGEIS", "ATRAVESSE ANTES QUE TUDO CAIA", "NÃO PARE SOBRE AS TELHAS",
     {0,0,0}, {0,0.4,18}, {0,0.8,38},
     {{{0,0.1,8}, {-1.5,0.4,19}, {1.4,0.8,31}}},
     {{{0,0,0.8},6,6.4}, {{0,0.1,8},4.2,3.4}, {{-1.5,0.4,19},4.5,3.5}, {{1.5,0.6,28},4.0,3.5}, {{1.4,0.8,31},4.4,3.5}, {{0,0.8,38},6,5}}, {},
     {{{-1.5,0.4,19},0.7,1.4,0.45}}, 0.0, 0.0, 0.8}
}};

Point Deck::position(double time) const {
    if (period == 0.0) return top;
    const double progress = (1.0 - std::cos(2.0*pi*time/period))*0.5;
    return {top.x+travel.x*progress, top.y+travel.y*progress, top.z+travel.z*progress};
}

bool ventOn(const Vent& vent, double time) { return wrap(time+vent.phase,2.8) < 1.08; }
bool ventWarning(const Vent& vent, double time) { return wrap(time+vent.phase,2.8) >= 1.08 && wrap(time+vent.phase,2.8) < 1.48; }

Game::Game(int available, bool finished)
    : selected(std::clamp(available,0,stageCount-1)), unlocked(selected), campaignComplete(finished && unlocked==stageCount-1) {
    relays.assign(stages[0].relays.size(), false);
    fragileTimers.assign(stages[0].decks.size(), 0.0);
    place(stage().start);
}

void Game::place(Point location) { player=camera=location; velocity={}; facing=stride=0; support=-1; grounded=false; jumpBuffer=coyote=0; jumpHeld=false; }
void Game::start(int index) {
    if (index<0 || index>unlocked) return;
    selected=level=index; mode=Mode::Playing; time=flash=exitCooldown=0; falls=0;
    relays.assign(stage().relays.size(),false); fragileTimers.assign(stage().decks.size(),0.0);
    reachedCheckpoint=false; place(stage().start); tell(stage().tip,5); cue=Cue::Start;
}
void Game::select(int direction) { selected=std::clamp(selected+direction,0,unlocked); }
void Game::confirm() {
    switch(mode) { case Mode::Menu: start(selected); break; case Mode::Pause: mode=Mode::Playing; break; case Mode::Cleared: start(level+1); break; case Mode::Finished: mode=Mode::Menu; break; case Mode::Playing: break; }
}
void Game::back() { if (mode==Mode::Playing) mode=Mode::Pause; else if (mode==Mode::Pause) mode=Mode::Playing; else mode=Mode::Menu; }
void Game::tell(const char* text,double seconds) { message=text; messageTime=seconds; }
void Game::respawn() {
    if (mode!=Mode::Playing) return;
    place(reachedCheckpoint ? stage().checkpoint : stage().start); ++falls; flash=.34;
    tell(reachedCheckpoint ? "RETORNO AO MARCO" : "RETORNO AO INÍCIO",1.7); cue=Cue::Fall;
}
int Game::activeRelays() const { return static_cast<int>(std::count(relays.begin(),relays.end(),true)); }

void Game::tick(Controls input) {
    if (mode!=Mode::Playing) return;
    const Stage& map=stage(); const double previousTime=time; time+=stepTime;
    messageTime=std::max(0.0,messageTime-stepTime); flash=std::max(0.0,flash-stepTime); exitCooldown=std::max(0.0,exitCooldown-stepTime);
    coyote=grounded ? .10 : std::max(0.0,coyote-stepTime);
    for (double& timer : fragileTimers) {
        if (timer > 0.0) timer = std::max(-4.0, timer-stepTime);
        else if (timer < 0.0) timer = std::min(0.0, timer+stepTime/2.5);
    }
    if (input.jump) jumpBuffer=.13; else jumpBuffer=std::max(0.0,jumpBuffer-stepTime);
    const double magnitude=horizontalLength(input.x,input.z), speed=maxSpeed/std::max(1.0,magnitude), acceleration=magnitude>.01 ? (grounded?38.:30.) : 37.;
    velocity.x=steer(velocity.x,input.x*speed,acceleration*stepTime); velocity.z=steer(velocity.z,input.z*speed,acceleration*stepTime);
    if (map.windStrength > 0.0 && map.windPeriod > 0.0)
        velocity.x += std::sin(2.0*pi*time/map.windPeriod) * map.windStrength * stepTime;
    if (magnitude>.05) { const double desired=std::atan2(input.x,input.z); facing+=(wrap(desired-facing+pi,2*pi)-pi)*.16; }
    if (grounded) stride+=horizontalLength(velocity.x,velocity.z)*stepTime*2.6;
    Point carry{}; if (support>=0) { const Deck& deck=map.decks[static_cast<unsigned>(support)]; Point before=deck.position(previousTime), now=deck.position(time); carry={now.x-before.x,now.y-before.y,now.z-before.z}; player.y+=carry.y; }
    if (jumpBuffer>0 && coyote>0) { velocity.y=8.65; grounded=false; support=-1; jumpBuffer=coyote=0; jumpHeld=true; cue=Cue::Jump; }
    if (!input.jump && jumpHeld && velocity.y>2.2) { velocity.y=2.2; jumpHeld=false; }
    const auto eachSolid=[&](auto visit) { for (unsigned i=0;i<map.decks.size();++i) { const bool canBreak = i > 0 && i+1 < map.decks.size(); if (map.fragileDelay > 0.0 && canBreak && fragileTimers[i] < 0.0) continue; const Deck& d=map.decks[i]; Point top=d.position(time); visit(top,top.y-1.35,d.width/2,d.depth/2,static_cast<int>(i)); } for (const Block& b:map.blocks) { Point top=b.bottom; top.y+=b.height; visit(top,b.bottom.y,b.width/2,b.depth/2,-1); } };
    const auto slide=[&](double Point::*axis,double Point::*cross,double shift) { if (std::abs(shift)<tolerance) return; double before=player.*axis,target=before+shift; eachSolid([&](Point top,double bottom,double hx,double hz,int) { bool alongX=axis==&Point::x; double half=alongX?hx:hz,width=alongX?hz:hx; if(player.y>=top.y-tolerance||player.y+bodyHeight<=bottom||std::abs(player.*cross-top.*cross)>=width+footRadius)return; double edge=top.*axis-std::copysign(half+footRadius,shift); if(shift>0&&before<=edge+tolerance&&target>edge)target=edge; if(shift<0&&before>=edge-tolerance&&target<edge)target=edge; }); player.*axis=target; if(std::abs(target-before-shift)>tolerance) velocity.*axis=0; };
    slide(&Point::x,&Point::z,carry.x+velocity.x*stepTime); slide(&Point::z,&Point::x,carry.z+velocity.z*stepTime);
    velocity.y-=19.5*stepTime; double beforeY=player.y,targetY=beforeY+velocity.y*stepTime; bool wasGrounded=grounded; grounded=false; support=-1;
    eachSolid([&](Point top,double bottom,double hx,double hz,int index) { if(velocity.y<=0&&beforeY>=top.y-tolerance&&targetY<=top.y&&overlaps(player,top,hx,hz,footRadius)){targetY=top.y;grounded=true;support=index;} if(velocity.y>0&&beforeY+bodyHeight<=bottom+tolerance&&targetY+bodyHeight>=bottom&&overlaps(player,top,hx,hz,footRadius)){targetY=bottom-bodyHeight;velocity.y=0;} });
    player.y=targetY; if(grounded){if(!wasGrounded&&velocity.y<-3)cue=Cue::Land;velocity.y=0;
        if (map.fragileDelay > 0.0 && support > 0 && support+1 < static_cast<int>(map.decks.size()) && fragileTimers[static_cast<unsigned>(support)] == 0.0)
            fragileTimers[static_cast<unsigned>(support)] = map.fragileDelay;
    }
    double lowest=map.start.y; for(const Deck& d:map.decks) lowest=std::min(lowest,d.top.y); for(const Block& b:map.blocks) lowest=std::min(lowest,b.bottom.y); if(player.y<lowest-5.0){respawn();return;}
    for(const Vent& v:map.vents) if(ventOn(v,time)&&player.y<v.base.y+1.04&&player.y+bodyHeight>v.base.y&&overlaps(player,v.base,v.width/2,v.depth/2,footRadius*.7)){respawn();return;}
    for(unsigned i=0;i<relays.size();++i){Point relay=map.relays[i];if(!relays[i]&&std::abs(player.y-relay.y)<1.65&&horizontalLength(player.x-relay.x,player.z-relay.z)<.88){relays[i]=true;cue=Cue::Relay;tell(activeRelays()==relayCount()?"PORTAL ENERGIZADO":"RELÉ ATIVADO",2);}}
    if(!reachedCheckpoint&&grounded&&std::abs(player.y-map.checkpoint.y)<.20&&horizontalLength(player.x-map.checkpoint.x,player.z-map.checkpoint.z)<1.20){reachedCheckpoint=true;cue=Cue::Checkpoint;tell("MARCO ATIVADO",2.3);}
    if(grounded&&std::abs(player.y-map.exit.y)<.32&&horizontalLength(player.x-map.exit.x,player.z-map.exit.z)<.96){if(activeRelays()==relayCount()){bool last=level==stageCount-1;if(last)campaignComplete=true;else unlocked=std::max(unlocked,level+1);mode=last?Mode::Finished:Mode::Cleared;cue=Cue::Clear;}else if(exitCooldown==0){tell("FALTAM RELÉS: ACENDA OS SINAIS PENDENTES",2.4);cue=Cue::Locked;exitCooldown=3;}}
    camera.x+=(player.x-camera.x)*.075; camera.y+=(player.y-camera.y)*(player.y<camera.y?.034:.060); camera.z+=(player.z-camera.z)*.075;
}

} // namespace farol
