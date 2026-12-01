#include "render.hpp"

#include <GL/gl.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <string_view>

namespace farol {
namespace {

constexpr double pi = 3.14159265358979323846;

struct Color { float r, g, b; };

constexpr Color hex(unsigned rgb) {
    return {((rgb >> 16) & 255) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f};
}

struct Palette {
    Color sky, horizon, water, stone, surface, edge, accent, haze, sun;
};

constexpr Palette palettes[]{
    {hex(0x122b3c), hex(0x769e97), hex(0x173d49), hex(0x35505b), hex(0x477676),
     hex(0x91c8a5), hex(0xffc26e), hex(0x507c7c), hex(0xffdea1)},
    {hex(0x151f3f), hex(0x7a6c93), hex(0x262e54), hex(0x3d4468), hex(0x5c6087),
     hex(0xaabdf2), hex(0xffad85), hex(0x65648d), hex(0xffbaa3)},
    {hex(0x2a2149), hex(0xb87883), hex(0x362b58), hex(0x504363), hex(0x6b556c),
     hex(0xebafad), hex(0xffd383), hex(0x89647d), hex(0xffca9a)}
};

constexpr Color ink = hex(0x0c1927);
constexpr Color white = hex(0xf4f3e8);
constexpr Color soft = hex(0xb5cdd2);
constexpr Color cyan = hex(0x91f1d7);

Color shade(Color c, float k) { return {c.r * k, c.g * k, c.b * k}; }
Color mix(Color a, Color b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

void color(Color c, float alpha = 1.f) { glColor4f(c.r, c.g, c.b, alpha); }
void vertex(double x, double y, double z) { glVertex3d(x, y, -z); }
void translate(double x, double y, double z) { glTranslated(x, y, -z); }

void box(double x, double y, double z, double w, double h, double d, Color c) {
    const double l = x-w/2, r = x+w/2, b = y-h/2, t = y+h/2, n = z-d/2, f = z+d/2;
    glBegin(GL_QUADS);
    color(shade(c, 1.10f)); vertex(l,t,n); vertex(r,t,n); vertex(r,t,f); vertex(l,t,f);
    color(shade(c, 0.75f)); vertex(l,b,n); vertex(l,t,n); vertex(l,t,f); vertex(l,b,f);
    color(shade(c, 0.56f)); vertex(r,b,n); vertex(r,b,f); vertex(r,t,f); vertex(r,t,n);
    color(shade(c, 0.85f)); vertex(l,b,n); vertex(r,b,n); vertex(r,t,n); vertex(l,t,n);
    color(shade(c, 0.63f)); vertex(r,b,f); vertex(l,b,f); vertex(l,t,f); vertex(r,t,f);
    color(shade(c, 0.48f)); vertex(l,b,f); vertex(r,b,f); vertex(r,b,n); vertex(l,b,n);
    glEnd();
}

void cylinder(double x, double y, double z, double lo, double hi, double h, Color c, int sides = 12) {
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= sides; ++i) {
        const double angle = 2*pi*i/sides, s = std::sin(angle), u = std::cos(angle);
        color(shade(c, static_cast<float>(0.77 + 0.21*std::cos(angle + 0.85))));
        vertex(x + u*lo, y-h/2, z + s*lo);
        vertex(x + u*hi, y+h/2, z + s*hi);
    }
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    color(shade(c, 1.08f)); vertex(x, y+h/2, z);
    for (int i = 0; i <= sides; ++i) {
        const double angle = 2*pi*i/sides;
        vertex(x + std::cos(angle)*hi, y+h/2, z + std::sin(angle)*hi);
    }
    glEnd();
}

void crystal(double x, double y, double z, double radius, double height, Color c, double turn = 0) {
    glPushMatrix();
    translate(x,y,z);
    glRotated(turn,0,1,0);
    cylinder(0,0,0,radius,radius*0.88,height*0.44,c,5);
    cylinder(0,height*0.36,0,radius*0.88,0,height*0.28,c,5);
    cylinder(0,-height*0.36,0,0,radius,height*0.28,shade(c,0.65f),5);
    glPopMatrix();
}

void floorDisk(double x, double y, double z, double a, double b, Color c, float alpha) {
    glBegin(GL_TRIANGLE_FAN);
    color(c,alpha); vertex(x,y,z);
    for (int i = 0; i <= 28; ++i) {
        const double v = i*2*pi/28;
        vertex(x+a*std::cos(v),y,z+b*std::sin(v));
    }
    glEnd();
}

void rect(double x, double y, double w, double h, Color c, float alpha = 1.f) {
    color(c,alpha);
    glBegin(GL_QUADS);
    glVertex2d(x,y); glVertex2d(x+w,y); glVertex2d(x+w,y+h); glVertex2d(x,y+h);
    glEnd();
}

void band(double width, double from, double to, Color top, Color bottom) {
    glBegin(GL_QUADS);
    color(top); glVertex2d(0,from); glVertex2d(width,from);
    color(bottom); glVertex2d(width,to); glVertex2d(0,to);
    glEnd();
}

void screenDisk(double x, double y, double radius, Color c, float alpha, bool fill = true) {
    color(c,alpha);
    glBegin(fill ? GL_TRIANGLE_FAN : GL_LINE_LOOP);
    if (fill) glVertex2d(x,y);
    for (int i=0; i<=80; ++i) {
        const double a=i*2*pi/80;
        glVertex2d(x+radius*std::cos(a), y+radius*std::sin(a));
    }
    glEnd();
}

void hudProjection(double width, double verticalMargin = 0) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 720+verticalMargin, -verticalMargin, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);
}

double random01(unsigned i) {
    i ^= i >> 16;
    i *= 0x7feb352du;
    i ^= i >> 15;
    i *= 0x846ca68bu;
    i ^= i >> 16;
    return static_cast<double>(i & 65535) / 65535.0;
}

void sky(double width, const Palette& p, int level, const Game& game, double time) {
    hudProjection(width);
    band(width,0,405,p.sky,p.horizon);
    band(width,405,720,p.horizon,p.water);
    const double sunX = width * (level == 0 ? .77 : level == 1 ? .31 : .78)
                        + game.camera.x * 2.4;
    const double sunY = 140 + game.camera.y * 4;
    const double radius = level == 1 ? 48 : 80;
    screenDisk(sunX,sunY,radius+53,p.sun,0.07f);
    screenDisk(sunX,sunY,radius+27,p.sun,0.09f);
    screenDisk(sunX,sunY,radius+40,p.sun,0.34f,false);
    screenDisk(sunX,sunY,radius,p.sun,0.92f);
    for (int i=0; i<8; ++i) {
        const double y = (i+1)*7.5;
        const double half = std::sqrt(std::max(0.0,radius*radius-y*y));
        rect(sunX-half,sunY+y,half*2,1+i/4.0,p.haze,0.23f);
    }
    for (unsigned i=1; i<44; ++i) {
        double x = random01(i+321)*width, y = 16+random01(i+443)*250;
        double size = 0.8+random01(i+776)*1.8;
        rect(x,y,size,size,white,0.19f+static_cast<float>(0.20*random01(i+987)));
    }
    for (unsigned i=1; i<24; ++i) {
        const double x = wrap(random01(i+75)*width+time*(6+i%4),width+150)-90;
        const double y = 260 + random01(i+885)*96;
        rect(x,y,20+random01(i+94)*120,0.8+random01(i+95)*1.3,p.sun,0.13f);
    }
}

Point normalize(Point v) {
    const double len = std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);
    return {v.x/len,v.y/len,v.z/len};
}

void perspective(double aspect, Point pos, Point aim, const Palette& p) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    const double h = 0.15 * std::tan(53.0 * pi / 360);
    glFrustum(-h*aspect, h*aspect, -h, h, 0.15, 105);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    const Point f = normalize({aim.x-pos.x,aim.y-pos.y,pos.z-aim.z});
    const Point r = normalize({-f.z,0,f.x});
    const Point u{r.y*f.z-r.z*f.y, r.z*f.x-r.x*f.z, r.x*f.y-r.y*f.x};
    const double matrix[]{r.x,u.x,-f.x,0,r.y,u.y,-f.y,0,r.z,u.z,-f.z,0,0,0,0,1};
    glMultMatrixd(matrix);
    glTranslated(-pos.x,-pos.y,pos.z);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_FOG);
    const GLfloat fog[]{p.haze.r,p.haze.g,p.haze.b,1};
    glFogfv(GL_FOG_COLOR,fog);
    glFogi(GL_FOG_MODE,GL_LINEAR);
    glFogf(GL_FOG_START,13.f);
    glFogf(GL_FOG_END,70.f);
}

void landscape(const Palette& p, const Game& game, double time) {
    const int level = game.level;
    const double waterY = -4.7;
    glBegin(GL_QUADS);
    color(p.water);
    vertex(-85,waterY,-50); vertex(85,waterY,-50); vertex(85,waterY,95); vertex(-85,waterY,95);
    glEnd();
    glBegin(GL_LINES);
    for (unsigned i=1; i<690; ++i) {
        const double x = random01(i+81)*126-63, z = random01(i+543)*99-20;
        const double length = 0.28+random01(i+432)*4.3;
        const float a = static_cast<float>(0.12 + 0.08*std::sin(time*1.7+i));
        color(p.edge,a); vertex(x,waterY+0.014,z); vertex(x+length,waterY+0.014,z+0.15);
    }
    glEnd();
    const Stage& stage = game.stage();
    if (stage.windStrength > 0.0) {
        const double wind = stage.windVelocity(time) / stage.windStrength;
        const double drift = stage.windVelocity(time - stage.windPeriod / 4.0) * stage.windPeriod;
        glBegin(GL_LINES);
        for (int i = 0; i < 18; ++i) {
            const double z = 4.0 + i * 2.15;
            const double x = -5.2 + wrap(drift + i * 1.7, 10.4);
            const double y = 1.35 + std::sin(time + i) * .12;
            color(p.sun, 0.0f);
            vertex(x - wind * 1.25, y, z);
            color(p.sun, static_cast<float>(0.40 * std::abs(wind)));
            vertex(x, y, z);
        }
        glEnd();
    }
    for (unsigned i=1; i<42; ++i) {
        const double z = random01(i+122)*86-5;
        const double x = (i%2 ? 1 : -1)*(10+random01(i+511)*30);
        const double r = .7+random01(i+97)*3.1, h = 1+random01(i+27)*(level==2 ? 12 : 7);
        const Color rock = mix(p.stone,p.haze,static_cast<float>(random01(i+912)*0.37));
        cylinder(x,waterY+h*0.38,z,r*1.35,r*0.65,h,rock,5+i%3);
        if (level==2) crystal(x,waterY+h*0.86,z,r*0.56,h*.58,p.surface,i*9);
    }
    for (int i=0; i<6; ++i) {
        const double x = i%2==0 ? -11-i*.7 : 13+i*.75, z = 13+i*8.1;
        const double h = 6+i*.44;
        cylinder(x,waterY+h/2,z,0.48,0.19,h,p.stone,7);
        if (level == 1) {
            glPushMatrix();
            translate(x,waterY+h,z);
            cylinder(0,0.05,0,0.29,0.29,0.32,p.edge,8);
            glRotated(time*45+i*33,0,0,1);
            for (int blade=0; blade<3; ++blade) {
                box(0,1.26,0,0.18,2.30,0.12,p.edge);
                glRotated(120,0,0,1);
            }
            glPopMatrix();
        } else {
            cylinder(x,waterY+h,z,0.74,0.42,0.43,p.stone,8);
            cylinder(x,waterY+h+.29,z,0.16,.10,.19,p.accent,8);
        }
    }
}

void deckArt(const Deck& d, double time, const Palette& p, int level, int index, double fragileTimer) {
    Point o = d.position(time);
    if (fragileTimer < 0.0) {
        const double rise = 1.0 + fragileTimer / .30;
        if (rise > 0.0)
            box(o.x, o.y - .135 - (1.0 - rise) * 1.35, o.z, d.width, .27, d.depth, p.edge);
        return;
    }
    const bool ferry = d.period > 0;
    const Color stone = index % 2 == 0 ? p.stone : mix(p.stone,p.surface,0.18f);
    const bool trembling = fragileTimer > 0.0;
    if (trembling) o.y += .025 * std::sin(time * 55.0);
    const Color top = trembling ? mix(p.surface,p.accent,0.25f) :
                      ferry ? mix(p.surface,p.edge,0.18f) : p.surface;

    box(o.x,o.y-.72,o.z,d.width-.16,1.22,d.depth-.16,stone);
    box(o.x,o.y-.135,o.z,d.width,0.27,d.depth,top);
    box(o.x,o.y-.40,o.z,d.width+.005,0.095,d.depth+.005,ferry ? p.accent : p.edge);
    const unsigned rows = static_cast<unsigned>(std::ceil(d.depth));
    const unsigned columns = static_cast<unsigned>(std::ceil(d.width)+1);
    const double cellW=(d.width-.36)/columns, cellD=(d.depth-.36)/rows;
    for (unsigned u=0; u<columns; ++u)
        for (unsigned v=0; v<rows; ++v) {
            const float k = 0.88f+0.19f*static_cast<float>(random01(u*49+v*27+index*101));
            const double x=o.x-d.width/2+.18+(u+.5)*cellW;
            const double z=o.z-d.depth/2+.18+(v+.5)*cellD;
            box(x,o.y+.008,z,cellW-.028,.016,cellD-.028,shade(top,k));
        }
    for (int corner=0; corner<4; ++corner) {
        const double x = o.x + (corner&1 ? 1 : -1)*(d.width*.5-.19);
        const double z = o.z + (corner&2 ? 1 : -1)*(d.depth*.5-.19);
        box(x,o.y+.026,z,0.18,0.052,0.34,ferry ? p.accent : p.edge);
        if (ferry) {
            box(x,o.y-.48,z,0.32,0.75,0.48,ink);
            box(x,o.y-.34,z,0.35,0.09,0.51,p.accent);
        }
    }
    if (ferry) return;

    for (int k : {-1,1}) {
        auto c = level == 2 ? p.haze : shade(stone,0.76f);
        const double x=o.x+k*d.width*.29, z=o.z+.015*k;
        if (level==0)
            cylinder(x,o.y-2.13,z,0.10,d.width*.23,2.4,c,6);
        if (level==1) {
            box(x,o.y-2.65,z,0.33,3.1,d.depth*.53,c);
            box(x,o.y-1.68,z,0.39,.13,d.depth*.66,p.edge);
        }
        if (level==2) {
            cylinder(x,o.y-2.9,z,0.12,d.width*.25,4.2,c,5);
            cylinder(x,o.y-1.77,z,d.width*.18,d.width*.20,.22,p.edge,5);
        }
    }
    for (int k=0; k<3; ++k) {
        const double x=o.x + (index%2 ? 1 : -1)*(d.width*.5-.13);
        const double z=o.z-d.depth*.38+k*d.depth*.105;
        box(x,o.y-.75,z,.055,0.1,.17,p.accent);
        if (level==0) {
            const double h=0.17+0.22*random01(index*13+k+1);
            cylinder(x,o.y+h/2,z,.045,.012,h,hex(0xa8dca9),5);
        }
    }
}

void crane(Point end, const Palette& p, double time, int level, bool energized) {
    const double x=end.x+1.67, z=end.z+1.55, y=end.y;
    if (level==2) {
        cylinder(x,y+.20,z,.64,.55,.40,p.stone,8);
        cylinder(x,y+1.13,z,.53,.35,1.72,p.edge,8);
        cylinder(x,y+2.16,z,.57,.57,.31,p.stone,8);
        cylinder(x,y+2.51,z,.41,.41,.43,energized?p.accent:p.haze,10);
        cylinder(x,y+2.84,z,.60,.03,.30,p.edge,8);
        if (energized) {
            glDepthMask(GL_FALSE);
            glBegin(GL_TRIANGLES);
            color(p.accent,0.48f); vertex(x,y+2.55,z);
            color(p.accent,0.025f); vertex(x+32*std::cos(time),y+3.5,z+32*std::sin(time));
            vertex(x+32*std::cos(time+.25),y+3.3,z+32*std::sin(time+.25));
            glEnd();
            glDepthMask(GL_TRUE);
        }
    } else if (level==1) {
        box(x,y+1.55,z,0.33,3.1,0.36,p.edge);
        box(x-.71,y+3.1,z,1.76,.21,.33,p.accent);
        box(x-1.47,y+2.65,z,.045,.80,.045,p.edge);
        box(x-1.47,y+2.23,z,.22,.13,.22,p.accent);
    } else {
        for(int side : {-1,1}) {
            cylinder(x+side*.52,y+.66,z,.21,.15,1.32,p.stone,6);
            crystal(x+side*.52,y+1.39,z,.19,.46,p.accent,side*16);
        }
        box(x,y+1.14,z,1.24,.16,.26,p.edge);
    }
}

void portal(const Game& g, const Palette& p, double time) {
    const Point o = g.stage().exit;
    const bool active = g.activeRelays() == g.relayCount() || g.mode == Mode::Menu;
    const Color c = active ? p.accent : shade(p.edge,0.52f);
    cylinder(o.x,o.y+.075,o.z,1.03,.93,.15,p.stone,12);
    floorDisk(o.x,o.y+.154,o.z,.83,.83,c,0.40f);
    for (int i=0; i<10; ++i) {
        const double a=(i+.5)*pi/10, r=1.12;
        glPushMatrix();
        translate(o.x+std::cos(a)*r,o.y+.25+std::sin(a)*r,o.z);
        glRotated(a*180/pi-90,0,0,1);
        box(0,0,0,.38,.29,.44,p.edge);
        box(0,.006,-.235,.23,.13,.055,c);
        glPopMatrix();
    }
    for (int side : {-1,1}) {
        box(o.x+1.08*side,o.y+.27,o.z,.31,.54,.42,p.edge);
        box(o.x+1.08*side,o.y+.29,o.z-.23,.11,.29,.055,c);
    }
    crystal(o.x,o.y+1.63+std::sin(time*2)*.11,o.z,.14,.43,c,time*70);
    if (active) {
        glDepthMask(GL_FALSE);
        for (unsigned i=0; i<23; ++i) {
            const double y=wrap(time*.54+random01(76+i),1.18);
            const double x=o.x+(random01(40+i)-.5)*(1.64-y*.33);
            const double z=o.z+std::sin(time+i)*.08;
            box(x,o.y+.19+y,z,.026,.095,.026,c);
        }
        glDepthMask(GL_TRUE);
    }
    crane(o,p,time,g.level,active);
}

void machinery(const Game& game, const Palette& p, double time) {
    for (const Block& b : game.stage().blocks) {
        const Point o=b.bottom;
        box(o.x,o.y+b.height/2,o.z,b.width,b.height,b.depth,p.stone);
        box(o.x,o.y+b.height-.11,o.z,b.width+.05,.23,b.depth+.05,p.edge);
        for (int i=-1; i<=1; ++i)
            box(o.x+i*b.width*.26,o.y+b.height*.77,o.z-b.depth/2-.018,b.width*.11,.13,.04,p.accent);
    }
    for (const Vent& v : game.stage().vents) {
        const Point o=v.base;
        const bool active=ventOn(v,time);
        const bool warning=ventWarning(v,time);
        box(o.x,o.y+.035,o.z,v.width,.05,v.depth,shade(p.stone,.56f));
        for (int i=-2; i<=2; ++i)
            box(o.x,o.y+.071,o.z+i*v.depth*.17,v.width*.84,.025,.061,active ? p.accent : warning ? p.sun : p.edge);
        if (active) {
            glDepthMask(GL_FALSE);
            for (unsigned i=0; i<15; ++i) {
                const double a=wrap(random01(i+8)+time*1.85,1.0);
                const double x=o.x+(random01(i+89)-.5)*v.width*.85;
                const double z=o.z+(random01(i+56)-.5)*v.depth*.75;
                cylinder(x+a*.17,o.y+a*1.03,z,.036+a*.1,.08+a*.11,.16,
                         mix(p.accent,p.haze,static_cast<float>(a)),5);
            }
            glDepthMask(GL_TRUE);
        }
    }
    const Point o=game.stage().checkpoint;
    const Color m=game.reachedCheckpoint ? cyan : p.accent;
    cylinder(o.x,o.y+.055,o.z,.71,.65,.10,p.stone,9);
    floorDisk(o.x,o.y+.115,o.z,.51,.51,m,0.53f);
    for (int side : {-1,1}) {
        cylinder(o.x+.58*side,o.y+.28,o.z,.058,.041,.55,p.edge,6);
        crystal(o.x+.58*side,o.y+.59,o.z,.10,.24,m,time*62);
    }
    for (unsigned i=0; i<game.relays.size(); ++i) {
        const Point relay = game.stage().relays[i];
        if (!game.relayPresent(relay)) continue;
        cylinder(relay.x,relay.y+.08,relay.z,.38,.35,.16,p.stone,8);
        floorDisk(relay.x,relay.y+.165,relay.z,.30,.30,game.relays[i] ? cyan : p.accent,0.75f);
        if (game.relays[i]) {
            cylinder(relay.x,relay.y+.24,relay.z,.17,.12,.16,cyan,8);
        } else {
            const double y=relay.y+.70+std::sin(time*4+i)*.13;
            crystal(relay.x,y,relay.z,.22,.72,p.accent,time*105+i*33);
            crystal(relay.x,y,relay.z,.24,.25,white,time*105+i*33);
        }
    }
}

void robot(const Game& g, const Palette& p, double displayTime) {
    const Point o=g.player;
    const double time = g.mode==Mode::Menu ? displayTime : g.time;
    double ground=-100;
    for (unsigned i = 0; i < g.stage().decks.size(); ++i) {
        if (g.deckBroken(i)) continue;
        const Deck& d = g.stage().decks[i];
        const Point top=d.position(time);
        if (std::abs(o.x-top.x) < d.width/2-.02 && std::abs(o.z-top.z) < d.depth/2-.02 &&
            top.y < o.y+.08) ground=std::max(ground,top.y);
    }
    for (const Block& b : g.stage().blocks) {
        const double top=b.bottom.y+b.height;
        if (std::abs(o.x-b.bottom.x) < b.width/2-.02 && std::abs(o.z-b.bottom.z) < b.depth/2-.02 &&
            top < o.y+.08) ground=std::max(ground,top);
    }
    if (ground>-50)
        floorDisk(o.x,ground+.040,o.z,.44,.32,ink,static_cast<float>(0.62/(1+(o.y-ground)*.6)));

    const double walk=std::min(1.0,horizontalLength(g.velocity.x,g.velocity.z)/4.0);
    const double bob=g.grounded ? .038*std::sin(g.stride*2)*walk : .025*std::sin(time*4.4);
    const Color shell=hex(0xffce74), dark=hex(0x233043);
    glPushMatrix();
    translate(o.x,o.y+bob,o.z);
    glRotated((g.mode==Mode::Menu ? 145.0 : -180/pi*g.facing),0,1,0);
    glRotated(walk*7,1,0,0);
    for (int side : {-1,1}) {
        const double swing=std::sin(g.stride)*walk*side;
        const double y=g.grounded ? std::max(0.0,-swing*.15) : .07;
        box(side*.195,.19+y,swing*.16,.24,.24,.38,dark);
        box(side*.195,.10+y,swing*.16+.036,.25,.12,.42,hex(0x586b7a));
        box(side*.195,.15+y,swing*.16+.20,.17,.08,.09,cyan);
        cylinder(side*.195,.34+y,swing*.10,.091,.105,.29,shell,7);
        box(side*.399,.58,-swing*.10,.142,.27,.19,hex(0xd78958));
        box(side*.411,.48,-swing*.12,.13,.12,.18,dark);
    }
    cylinder(0,.56,0,.32,.37,.42,shell,9);
    box(0,.43,-.28,.42,.28,.18,hex(0x467982));
    box(0,.48,-.382,.26,.065,.025,cyan);
    box(0,.72,0,.59,.085,.53,dark);
    cylinder(0,.94,0,.32,.285,.42,shell,10);
    box(0,.96,.258,.58,.28,.13,dark);
    box(0,1.035,.329,.43,.105,.025,hex(0x40596b));
    for (int side : {-1,1}) {
        box(side*.12,.973,.336,.083,.105,.023,cyan);
        box(side*.10,1.002,.351,.036,.029,.010,white);
        cylinder(side*.31,.92,0,.078,.09,.22,hex(0xd78958),7);
    }
    cylinder(-.12,1.23,-.02,.025,.019,.19,dark,6);
    crystal(-.12,1.34,-.02,.049,.135,p.accent);
    glPopMatrix();
}

constexpr std::uint8_t letters[][5]{
    {0x7e,0x11,0x11,0x11,0x7e}, {0x7f,0x49,0x49,0x49,0x36},
    {0x3e,0x41,0x41,0x41,0x22}, {0x7f,0x41,0x41,0x22,0x1c},
    {0x7f,0x49,0x49,0x49,0x41}, {0x7f,0x09,0x09,0x09,0x01},
    {0x3e,0x41,0x49,0x49,0x7a}, {0x7f,0x08,0x08,0x08,0x7f},
    {0x00,0x41,0x7f,0x41,0x00}, {0x20,0x40,0x41,0x3f,0x01},
    {0x7f,0x08,0x14,0x22,0x41}, {0x7f,0x40,0x40,0x40,0x40},
    {0x7f,0x02,0x0c,0x02,0x7f}, {0x7f,0x04,0x08,0x10,0x7f},
    {0x3e,0x41,0x41,0x41,0x3e}, {0x7f,0x09,0x09,0x09,0x06},
    {0x3e,0x41,0x51,0x21,0x5e}, {0x7f,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7f,0x01,0x01},
    {0x3f,0x40,0x40,0x40,0x3f}, {0x1f,0x20,0x40,0x20,0x1f},
    {0x7f,0x20,0x18,0x20,0x7f}, {0x63,0x14,0x08,0x14,0x63},
    {0x03,0x04,0x78,0x04,0x03}, {0x61,0x51,0x49,0x45,0x43}
};

constexpr std::uint8_t digits[][5]{
    {0x3e,0x51,0x49,0x45,0x3e}, {0x00,0x42,0x7f,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4b,0x31},
    {0x18,0x14,0x12,0x7f,0x10}, {0x27,0x45,0x45,0x45,0x39},
    {0x3c,0x4a,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1e}
};

void textAt(double x, double y, double scale, const char* text, Color c) {
    const auto* bytes = reinterpret_cast<const unsigned char*>(text);
    for (; *bytes; ++bytes, x+=scale*6) {
        unsigned letter=*bytes;
        if ((letter&0xe0)==0xc0 && bytes[1]!=0)
            letter=((letter&31)<<6)|(*++bytes&63);
        unsigned accent=0;
        switch(letter) {
            case U'Á': letter='A'; accent=1; break;
            case U'É': letter='E'; accent=1; break;
            case U'Í': letter='I'; accent=1; break;
            case U'Ó': letter='O'; accent=1; break;
            case U'Ú': letter='U'; accent=1; break;
            case U'Ê': letter='E'; accent=2; break;
            case U'Ô': letter='O'; accent=2; break;
            case U'Ã': letter='A'; accent=3; break;
            case U'Õ': letter='O'; accent=3; break;
            case U'Ç': letter='C'; accent=4; break;
            default: break;
        }
        const std::uint8_t* glyph=nullptr;
        constexpr std::uint8_t slash[]{0x60,0x18,0x08,0x06,0x01};
        constexpr std::uint8_t left[]{0x08,0x14,0x22,0x00,0x00};
        constexpr std::uint8_t right[]{0x00,0x00,0x22,0x14,0x08};
        constexpr std::uint8_t dash[]{0x08,0x08,0x08,0x08,0x08};
        constexpr std::uint8_t bar[]{0,0,0x7f,0,0};
        if (letter>='A' && letter<='Z') glyph=letters[letter-'A'];
        else if (letter>='0' && letter<='9') glyph=digits[letter-'0'];
        else if (letter=='/') glyph=slash;
        else if (letter=='<') glyph=left;
        else if (letter=='>') glyph=right;
        else if (letter=='-') glyph=dash;
        else if (letter=='|') glyph=bar;
        if (!glyph) continue;
        for (int col=0; col<5; ++col)
            for(int row=0; row<7; ++row)
                if ((glyph[col]>>row)&1) rect(x+col*scale,y+row*scale,scale,scale,c);
        if (accent==1 || accent==2 || accent==3) {
            rect(x+2*scale,y-(accent==2 ? 3 : 2)*scale,scale,scale,c);
            rect(x+3*scale,y-(accent==3 ? 2 : 3)*scale,scale,scale,c);
        }
        if (accent==2 || accent==3) rect(x+scale,y-scale*2,scale,scale,c);
        if (accent==4) rect(x+scale*2,y+scale*7,scale*2,scale,c);
    }
}

double textWidth(const char* text, double scale) {
    int count=0;
    for (auto byte : std::string_view(text))
        if ((static_cast<unsigned char>(byte)&0xc0)!=0x80) ++count;
    return (count*6-1)*scale;
}

void center(double x,double y,double scale,const char* text,Color c) {
    textAt(x-textWidth(text,scale)*.5,y,scale,text,c);
}

void panel(double x,double y,double w,double h,Color accent,float opacity = .89f) {
    rect(x,y,w,h,ink,opacity);
    rect(x,y,w,1,accent,.64f);
    rect(x,y,2,h,accent);
    rect(x+w-1,y+h-17,1,17,accent,.65f);
    rect(x+w-18,y+h-1,18,1,accent,.65f);
}

void diamond(double x, double y, double r, Color c, bool fill) {
    color(c);
    glBegin(fill ? GL_QUADS : GL_LINE_LOOP);
    glVertex2d(x,y-r); glVertex2d(x+r,y); glVertex2d(x,y+r); glVertex2d(x-r,y);
    glEnd();
}

void menu(const Game& g,const Palette& p) {
    const double x = 48, y=42, w=475;
    panel(x,y,w,630,p.edge,.96f);
    textAt(x+26,y+31,1.7,"EXPEDIÇÃO DE MANUTENÇÃO",p.edge);
    textAt(x+24,y+74,5.3,"FAROL DE",white);
    textAt(x+21,y+144,8.3,"NÉVOA",p.accent);
    rect(x+25,y+215,w-50,1,p.edge,.37f);
    textAt(x+25,y+239,1.60,g.campaignComplete ? "CAMPANHA CONCLUÍDA" : "PINGO PRECISA REACENDER O FAROL",soft);
    const double button = y+284;
    for (int i=0; i<stageCount; ++i) {
        const bool selected=i==g.selected;
        const bool open=i<=g.unlocked;
        const double top=button+i*54;
        if (selected) {
            rect(x+24,top,w-49,44,p.edge,.18f);
            rect(x+24,top,3,44,p.accent);
        } else rect(x+24,top+44,w-49,1,p.edge,.22f);
        char number[8]; std::snprintf(number,sizeof(number),"%02d",i+1);
        textAt(x+39,top+15,1.8,number,open ? p.accent : soft);
        textAt(x+77,top+15,1.8,stages[i].name,open ? white : soft);
        if (!open) textAt(x+w-120,top+17,1.4,"FECHADA",soft);
    }
    textAt(x+25,y+602,1.45,"ENTER  INICIAR    SETAS  ESCOLHER    ESC  SAIR",p.edge);
}

void status(const Game& g,double width,const Palette& p) {
    constexpr double top=27;
    panel(28,top,364,92,p.edge);
    char chapter[24]; std::snprintf(chapter,sizeof(chapter),"%02d / %02d",g.level+1,stageCount);
    textAt(45,top+13,1.65,chapter,p.accent);
    textAt(45,top+37,2.0,g.stage().name,white);
    textAt(45,top+64,1.55,g.stage().objective,soft);

    const double right=width-213;
    panel(right,top,185,92,p.edge);
    textAt(right+18,top+15,1.55,"RELÉS",white);
    for (unsigned i=0; i<g.relays.size(); ++i)
        diamond(right+27+i*29,top+45,8,g.relays[i] ? p.accent : soft,g.relays[i]);
    textAt(right+18,top+66,1.30,g.reachedCheckpoint ? "MARCO ATIVO" : "MARCO PENDENTE",
           g.reachedCheckpoint ? cyan : soft);

    rect(28,662,536,30,ink,.85f);
    textAt(40,672,1.5,"WASD  MOVER     ESPAÇO  SALTAR     R  RETORNAR     ESC  PAUSA",soft);
    if (g.messageTime>0 && g.mode==Mode::Playing) {
        const double w=textWidth(g.message,1.85)+39;
        rect((width-w)/2,592,w,34,ink,.88f);
        rect((width-w)/2,625,w,1,p.edge,.66f);
        center(width/2,602,1.85,g.message,p.accent);
    }
}

void modal(const Game& g,double width,const Palette& p) {
    const double centerX=width/2, w=520, y=255;
    panel(centerX-w/2,y,w,204,p.edge);
    const bool complete=g.mode==Mode::Finished;
    const bool pause=g.mode==Mode::Pause;
    center(centerX,y+31,1.60,pause ? g.stage().name : "SINAL RESTAURADO",p.accent);
    center(centerX,y+63,3.35,pause ? "PAUSA" : complete ? "FAROL ACESO" : "FASE CONCLUÍDA",white);
    center(centerX,y+108,1.65,pause ? "BACKSPACE  MENU" : complete ? "A LUZ VOLTOU AO ARQUIPÉLAGO" :
           stages[g.level+1].name,soft);
    rect(centerX-154,y+141,308,39,p.edge,.20f);
    center(centerX,y+153,1.75,pause ? "ENTER  RETOMAR" : complete ? "ENTER  VOLTAR AO MENU" :
           "ENTER  PRÓXIMA FASE",p.accent);
}

} // namespace

void render(const Game& g,int width,int height,double displayTime) {
    if (width<=0 || height<=0) return;
    const double aspect=static_cast<double>(width)/height, logicalWidth=720*aspect;
    const bool title=g.mode==Mode::Menu;
    Game preview;
    if (title) {
        preview.unlocked=g.unlocked;
        preview.start(g.selected);
        preview.mode=Mode::Menu;
    }
    const Game& world=title ? preview : g;
    const Palette& p=palettes[world.level % 3];
    glViewport(0,0,width,height);
    glDepthMask(GL_TRUE);
    glClearColor(p.sky.r,p.sky.g,p.sky.b,1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    sky(logicalWidth,p,world.level,world,displayTime);
    const double time=title ? displayTime : g.time;
    const Point focus=title ? Point{-1.75,0,2.05} : g.camera;
    const Point eye=title ? Point{3.25,3.65,-6.7} :
                           Point{focus.x+2.35,focus.y+4.8,focus.z-7.5};
    const Point aim=title ? Point{-3.1,.85,4.7} :
                           Point{focus.x+.16,focus.y+.93,focus.z+3.1};
    perspective(aspect,eye,aim,p);
    landscape(p,world,time);
    for (unsigned i=0; i<world.stage().decks.size(); ++i)
        deckArt(world.stage().decks[i],time,p,world.level,static_cast<int>(i),world.fragileTimers[i]);
    machinery(world,p,time);
    portal(world,p,time);
    robot(world,p,displayTime);

    const double hudWidth=std::max(640.0,logicalWidth);
    const double verticalMargin=(hudWidth-logicalWidth)/(2*aspect);
    hudProjection(hudWidth,verticalMargin);
    if (!title && g.flash>0)
        rect(0,-verticalMargin,hudWidth,720+2*verticalMargin,p.accent,static_cast<float>(g.flash*.82));
    if (title) menu(g,p);
    else {
        status(g,hudWidth,p);
        if (g.mode!=Mode::Playing) {
            rect(0,-verticalMargin,hudWidth,720+2*verticalMargin,ink,.62f);
            modal(g,hudWidth,p);
        }
    }
}

} // namespace farol
