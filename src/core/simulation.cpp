#include "simulation.hpp"
#include "reference_rules.hpp"
#include "physics_profiles.hpp"
#include "reference_physics.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace platformer {
namespace {

constexpr int tile = tilePixels * unit;
constexpr int worldRows = roomCount * roomRows;
constexpr auto makeCollisionGrid() {
    std::array<std::uint64_t, worldRows> grid{};
    for (const auto& ledge : platforms) {
        const auto mask = ((std::uint64_t{1} << ledge.width) - 1) << ledge.x;
        for (int row = 0; row < ledge.height; ++row)
            grid[ledge.room * roomRows + ledge.y + row] |= mask;
    }
    return grid;
}

static_assert(roomColumns < 64);
constexpr auto grid = makeCollisionGrid();

bool solid(const World& world, int column, int row) {
    if (column < 0 || column >= roomColumns || row < 0 || row >= world.roomCount * roomRows)
        return true;
    const auto* rows=world.terrain12 ? world.terrain12->rows[Terrain12::Solid].data() : world.rows;
    return (rows[row] & (std::uint64_t{1} << column)) != 0;
}

int tileAt(int position) {
    // Floor division for the outermost left and top contacts.
    return position < 0 ? (position + 1) / tile - 1 : position / tile;
}

// Closed-open AABB and four triangular tile orientations. All coordinates fixed point.
// Test the extreme corner of the overlap rather than iterating over pixels.
bool triangle(const World& world,int x,int y,int width,int height,int kind=-1) {
    if(!world.terrain12)return false;
    int c0=std::max(0,tileAt(x)),c1=std::min(roomColumns-1,tileAt(x+width-1));
    int r0=std::max(0,tileAt(y)),r1=std::min(world.roomCount*roomRows-1,tileAt(y+height-1));
    if(c0>c1||r0>r1)return false;
    const uint64_t mask=((uint64_t(1)<<(c1-c0+1))-1)<<c0;
    for(int r=r0;r<=r1;++r){
        const auto& rows=world.terrain12->rows;
        const uint64_t nearby=kind>=Terrain12::FloorRise&&kind<=Terrain12::RoofFall
            ?rows[kind][r]:(rows[Terrain12::FloorRise][r]|rows[Terrain12::FloorFall][r]|rows[Terrain12::RoofRise][r]|rows[Terrain12::RoofFall][r]);
        if(!(nearby&mask))continue;
        for(int c=c0;c<=c1;++c){
        uint64_t bit=uint64_t(1)<<c;if(!(nearby&bit))continue;
        int left=std::max(0,x-c*tile),right=std::min(tile,x+width-c*tile);
        int top=std::max(0,y-r*tile),bottom=std::min(tile,y+height-r*tile);
        for(int k=Terrain12::FloorRise;k<=Terrain12::RoofFall;++k){if(kind>=0&&kind!=k)continue;if(!(world.terrain12->rows[k][r]&bit))continue;
            bool hit=k==Terrain12::FloorRise?bottom>tile-right:k==Terrain12::FloorFall?bottom>left:k==Terrain12::RoofRise?top<tile-left:top<right;
            if(hit)return true;
        }
        }
    }return false;
}
bool material(const World& w,int k,int x,int y,int width,int height){
    if(!w.terrain12)return false;
    int c0=std::max(0,tileAt(x)),c1=std::min(roomColumns-1,tileAt(x+width-1));
    int r0=std::max(0,tileAt(y)),r1=std::min(w.roomCount*roomRows-1,tileAt(y+height-1));if(c0>c1)return false;
    uint64_t mask=((uint64_t(1)<<(c1-c0+1))-1)<<c0;
    for(int r=r0;r<=r1;++r)if(w.terrain12->rows[k][r]&mask)return true;
    return false;
}
int slopeDirection(const World& w,const Player& p){
    if(triangle(w,p.x,p.y+1,width253(w),height253(w),Terrain12::FloorRise))return -1;
    if(triangle(w,p.x,p.y+1,width253(w),height253(w),Terrain12::FloorFall))return 1;
    return 0;
}

enum class Axis { X, Y };

bool sweepSolid(const World& world, Axis axis, int& position, int size, int velocity, int other, int otherSize) {
    if (velocity == 0)
        return false;

    const int target = position + velocity;
    const int direction = velocity > 0 ? 1 : -1;
    const int first = direction > 0 ? tileAt(position + size - 1) + 1 : tileAt(position) - 1;
    const int last = direction > 0 ? tileAt(target + size) : tileAt(target - 1);
    const int firstOther = tileAt(other);
    const int lastOther = tileAt(other + otherSize - 1);
    for (int edge = first; edge * direction <= last * direction; edge += direction) {
        bool blocked=false;
        if(axis==Axis::Y && firstOther>=0 && lastOther<roomColumns){
            if(edge<0||edge>=world.roomCount*roomRows)blocked=true;
            else {const auto* rows=world.terrain12?world.terrain12->rows[Terrain12::Solid].data():world.rows;
                uint64_t mask=((uint64_t(1)<<(lastOther-firstOther+1))-1)<<firstOther;blocked=(rows[edge]&mask)!=0;}
        } else for(int cell=firstOther;cell<=lastOther&&!blocked;++cell)blocked=axis==Axis::X?solid(world,edge,cell):solid(world,cell,edge);
        if(blocked){position=direction>0?edge*tile-size:(edge+1)*tile;return true;}
    }
    position = target;
    return false;
}

// PC BodyComp::GetHitbox converts position to integer rectangle. Y uses
// original coordinate origin; conversion truncates toward zero, not floor.
int quant253(const World& w,int p,Axis a){const int origin=a==Axis::Y&&w.roomCount==43?42*roomHeight*unit:0;return ((p-origin)/unit)*unit+origin;}
// Last overlapping integer rectangle before retreat determines the contact type.
// Solid wins when a corner touches both a box and a triangle.
int contact254(const World& w,int x,int y){
    x=quant253(w,x,Axis::X);y=quant253(w,y,Axis::Y);
    for(int r=tileAt(y);r<=tileAt(y+height253(w)-1);++r)
        for(int c=tileAt(x);c<=tileAt(x+width253(w)-1);++c)if(solid(w,c,r))return 0;
    for(int k=1;k<=4;++k)if(triangle(w,x,y,width253(w),height253(w),k))return k;
    return -1;
}
// The original projects the velocity onto the contact tangent, not the normal.
int tangent254(int kind){return kind==Terrain12::FloorRise||kind==Terrain12::RoofFall?-1:1;}
void project254(int& vx,int& vy,int kind){int d=tangent254(kind);int x=(vx+d*vy)/2;vx=x;vy=d*x;}
bool inward254(int vx,int vy,int kind){int d=tangent254(kind);return kind<=2?vy-d*vx>0:vy-d*vx<0;}
bool rawFits253(const World& w,int x,int y){
    const int width=width253(w),height=height253(w);
    const int c0=tileAt(x),c1=tileAt(x+width-1),r0=tileAt(y),r1=tileAt(y+height-1);
    // Equivalent to the previous per-cell solid loop, including outer walls.
    if(c0<0||c1>=roomColumns||r0<0||r1>=w.roomCount*roomRows)return false;
    const uint64_t mask=((uint64_t(1)<<(c1-c0+1))-1)<<c0;
    const auto* rows=w.terrain12?w.terrain12->rows[Terrain12::Solid].data():w.rows;
    for(int row=r0;row<=r1;++row)if(rows[row]&mask)return false;
    return !triangle(w,x,y,width,height);
}
bool integerFits253(const World& w,int x,int y){return rawFits253(w,quant253(w,x,Axis::X),quant253(w,y,Axis::Y));}
// Candidate only: move by velocity, then back out in whole pixels on contact.
// Bound recovery so corrupted/injected positions cannot hang the PSP.
bool retreat253(const World& w,Axis axis,int& pos,int velocity,int other){
    if(!velocity)return false;
    const int start=pos,target=pos+velocity,dir=velocity>0?1:-1;
    auto fits=[&](int v){return axis==Axis::X?integerFits253(w,v,other):integerFits253(w,other,v);};
    if(fits(target)){pos=target;return false;}
    int trial=quant253(w,target,axis);for(int i=0;i<40;++i){trial-=dir*unit;if(fits(trial)){pos=trial;return true;}}
    pos=start;return true;
}
// Broad-phase solid sweep first, then exact triangle contact on the bounded segment.
bool sweep(const World& world,Axis axis,int& position,int size,int velocity,int other,int otherSize){
    if(world.parity253)return retreat253(world,axis,position,velocity,other);
    const int start=position;bool hit=sweepSolid(world,axis,position,size,velocity,other,otherSize);
    if(!world.terrain12||position==start)return hit;
    const int target=position,dir=target>start?1:-1,total=std::abs(target-start);
    auto overlap=[&](int d){int v=start+d*dir;return axis==Axis::X?triangle(world,v,other,size,otherSize):triangle(world,other,v,otherSize,size);};
    // Fast broad phase for rooms with no slope under the swept rectangle.
    int loX=axis==Axis::X?std::min(start,target):other,loY=axis==Axis::Y?std::min(start,target):other;
    int wid=(axis==Axis::X?size+total:otherSize),hei=(axis==Axis::Y?size+total:otherSize);
    bool nearby=false;for(int k=Terrain12::FloorRise;k<=Terrain12::RoofFall;++k)nearby|=material(world,k,loX,loY,wid,hei);
    if(!nearby)return hit;
    int last=0;
    for(int d=std::min(unit,total);;d=std::min(d+unit,total)){
        if(overlap(d)){int a=last,b=d;while(b-a>1){int m=(a+b)/2;if(overlap(m))b=m;else a=m;}position=start+dir*a;return true;}
        if(d==total)break;
        last=d;
    }return hit;
}

// One-way 45-degree surfaces are sampled under the player's center.
int slopeFloor(const World& world, int x, int start, int end) {
    if (!world.slopeUpRight || world.terrain12)
        return end + 1;
    const int column = tileAt(x);
    const int localX = x - column * tile;
    const auto mask = std::uint64_t{1} << column;
    const int first = std::max(0, tileAt(start - 1));
    const int last = std::min(world.roomCount * roomRows - 1, tileAt(end));
    for (int row = first; row <= last; ++row) {
        const bool right = (world.slopeUpRight[row] & mask) != 0;
        if (!right && !(world.slopeUpLeft[row] & mask))
            continue;
        const int surface = row * tile + (right ? tile - localX : localX);
        if (surface >= start && surface <= end)
            return surface;
    }
    return end + 1;
}

bool fits(const World& world, int x, int y) {
    if(world.parity253)return integerFits253(world,x,y);
    for (int row = tileAt(y); row <= tileAt(y + height253(world) - 1); ++row)
        for (int col = tileAt(x); col <= tileAt(x + width253(world) - 1); ++col)
            if (solid(world, col, row))
                return false;
    return !triangle(world,x,y,width253(world),height253(world));
}

} // namespace

const World& demoWorld() {
    static constexpr World world{grid.data(), roomCount};
    return world;
}

bool validBody(const World& world,const Player& player){return fits(world,player.x,player.y);}

bool validSpawn(const World& world, int x, int y) {
    if (x < 0 || y < 0 || x > roomWidth - width253(world) / unit ||
        y > world.roomCount * roomHeight - height253(world) / unit)
        return false;

    const int firstColumn = x / tilePixels;
    const int lastColumn = (x + width253(world) / unit - 1) / tilePixels;
    const int firstRow = y / tilePixels;
    const int lastRow = (y + height253(world) / unit - 1) / tilePixels;
    for (int row = firstRow; row <= lastRow; ++row) {
        for (int column = firstColumn; column <= lastColumn; ++column) {
            if (solid(world, column, row))
                return false;
        }
    }
    if(triangle(world,x*unit,y*unit,width253(world),height253(world)))return false;
    int position = y * unit;
    if(world.parity253)return !integerFits253(world,x*unit,(y+1)*unit);
    return sweep(world, Axis::Y, position, height253(world), 1, x * unit, width253(world)) &&
           position == y * unit;
}

bool validPhysics(const Physics& p) {
    const auto speed = [](int v) { return v > 0 && v <= 32 * unit; };
    return speed(p.walk) && speed(p.gravity) && speed(p.terminal) &&
           p.hardLanding > 0 && p.hardLanding <= p.terminal &&
           p.recovery >= 0 && p.recovery <= 600 && p.chargeFrames > 0 && p.chargeFrames <= 600 &&
           p.jumpX >= 0 && p.jumpX <= 32 * unit && p.chargeX >= 0 && p.chargeX <= unit &&
           speed(p.jumpY) && p.chargeY >= 0 && p.chargeY <= unit &&
           p.jumpX + p.chargeX * p.chargeFrames <= 32 * unit &&
           p.jumpY + p.chargeY * p.chargeFrames <= 32 * unit &&
           p.rebound >= 0 && p.rebound <= unit;
}

int roomOf(const Player& player) {
    return (player.y + bodyHeight / 2) / (roomHeight * unit);
}

void step(Player& player, Input input, const World& world) {
    const auto& p = world.physics;
    if(world.controlProfile11){if(input.jump&&!player.jumpWasHeld)player.jumpAvailable=true;if(!input.jump)player.jumpAvailable=false;player.jumpWasHeld=input.jump;}
    const bool ice=player.grounded&&material(world,Terrain12::Ice,player.x,player.y+height253(world),width253(world),1);
    const bool snow=player.grounded&&material(world,Terrain12::Snow,player.x,player.y+height253(world),width253(world),1);
    const bool thin=player.grounded&&material(world,Terrain12::ThinSnow,player.x,player.y+height253(world),width253(world),1);
    const bool sand=player.grounded&&material(world,Terrain12::Sand,player.x,player.y+height253(world),width253(world),1);
    const int slide=player.grounded?slopeDirection(world,player):0;
    const int priorVx=player.vx;
    const bool wasGrounded254=player.grounded;
    const bool sheltered=material(world,Terrain12::NoWind,player.x,player.y,width253(world),height253(world));
    const bool water=!sheltered&&material(world,Terrain12::Water,player.x,player.y,width253(world),height253(world));
    const bool lowG=!sheltered&&material(world,Terrain12::LowGravity,player.x,player.y,width253(world),height253(world));
    int gravity=water||lowG?std::max<int>(1,p.gravity/2):p.gravity;
    if(world.parity253&&world.controlProfile11&&!water&&!lowG){gravity=parity253::gravity(player.gravityRemainder253);}
    if(world.bodyOnly253 && player.vy<0)player.grounded=false;
    if (player.grounded && !world.bodyOnly253) {
        player.vx = ice?priorVx:0;
        const int direction = int(input.right) - int(input.left);
        if (player.recovery > 0) {
            if(!world.controlProfile11 || player.recovery>physics250::waitForInput) --player.recovery;
            else if(input.left||input.right||input.jump) player.recovery=0;
            player.jumpDirectionHistory=0;
        } else if (input.jump && (!world.controlProfile11 || ((player.charge>0||player.jumpAvailable)&&player.charge < p.chargeFrames-1))) {
            if(world.controlProfile11&&player.charge==0){player.jumpAvailable=false;player.jumpDirectionHistory=0;}
            if(world.controlProfile11)player.jumpDirectionHistory=physics250::push(player.jumpDirectionHistory,direction);
            player.charge = std::min<int>(player.charge + 1, p.chargeFrames);
        } else if (snow && player.charge>0 && player.charge<7 && !input.jump) {
            player.charge=0;player.jumpDirectionHistory=0;
        } else if (player.charge > 0 || (world.controlProfile11 && input.jump && player.jumpAvailable)) {
            if (world.controlProfile11 && input.jump) player.charge=p.chargeFrames;
            const int jumpDir=world.controlProfile11?physics250::releaseDirection(player.jumpDirectionHistory,direction):direction;
            const int speed=p.jumpX+p.chargeX*player.charge;
            player.vx = world.controlProfile11?physics250::launchX(player.vx,jumpDir,speed):jumpDir*speed;
            const int launch=world.controlProfile11?referenceLaunchY(player.charge):(p.jumpY+p.chargeY*player.charge);
            player.vy = -(world.controlProfile11&&snow?physics250::snowLaunch(player.charge,launch):launch);
            if(world.parity253){player.positionResidual253=0;player.verticalResidual253=0;
                if(world.controlProfile11){const int n=snow&&player.charge<10?-(54*17*unit+2)/5:-(1+std::min(player.charge,35))*17*unit;player.vy=parity253::round70(n);player.verticalResidual253=n-player.vy*70;}}

            player.jumpDirectionHistory=0;
            player.charge = 0;
            player.grounded = false;
        } else {
            if(snow||thin)player.vx=0;
            else if(ice){
                // The original walk state applies 2*friction towards the input target;
                // body integration then moves, resolves collisions and applies friction.
                if(world.controlProfile11){
                    if(world.parity253&&direction&&direction*priorVx<referenceWalk){int n=256+player.iceAccelResidual254;player.vx=fidelity022::towards(priorVx,direction*referenceWalk,n/5);player.iceAccelResidual254=uint8_t(n%5);}
                    else player.vx=fidelity022::iceInput(priorVx,direction);
                }
                else player.vx=std::clamp<int>(priorVx+(direction?direction*12:(priorVx>0?-std::min(priorVx,4):std::min(-priorVx,4))),-p.jumpX,p.jumpX);
            }
            else { const int walk = world.controlProfile11 && !sand ? referenceWalk : p.walk; player.vx=direction*(sand?walk/2:walk); }
        }
    }

    if(!world.parity253&&player.grounded&&slide&&!player.recovery&&!world.bodyOnly253)player.vx=slide*p.walk;
    int wind=0;
    if(world.terrain12){
        const int room=roomOf(player);const bool windRoom=room>=0&&room<world.roomCount&&world.terrain12->windRoom[room];
        if(world.parity253){
            // Original latch: enter from above or touch ground before wind activates.
            if(!windRoom)player.windLatch254=false;
            else if(wasGrounded254||(player.lastWindRoom254>=0&&player.lastWindRoom254<room))player.windLatch254=true;
            player.lastWindRoom254=room;
            if(world.bodyOnly253&&world.windOverride253!=2147483647){if(windRoom&&!sheltered&&!snow)wind=world.windOverride253;}
            else if(windRoom&&player.windLatch254&&!sheltered&&!snow)wind=parity253::wind(world.tick12);
        }else if(windRoom&&!sheltered&&!(world.controlProfile11&&snow)){
            const unsigned phase=world.tick12%600;const int triangleWave=phase<150?int(phase):phase<450?300-int(phase):int(phase)-600;wind=triangleWave/3;
        }
    }
    if(world.parity253){player.vx+=wind;wind=0;}
    const int previousX = player.x;
    const int cachedVx254=player.vx,cachedVy254=player.vy;
    
    const int xMove254=(water?player.vx/2:player.vx)+wind;
    const int xKind254=world.parity253?contact254(world,player.x+xMove254,player.y):-1;
    if (sweep(world, Axis::X, player.x, width253(world), (water?player.vx/2:player.vx)+wind, player.y, height253(world))) {
        if(world.parity253&&xKind254>0){
            if(player.grounded&&std::abs(player.vx)<=referenceWalk&&player.vy>0)player.vx=0;
            else if(inward254(cachedVx254,cachedVy254,xKind254)){project254(player.vx,player.vy,xKind254);player.verticalResidual253=player.positionResidual253=0;}
        }else{player.vx = player.grounded&&!world.parity253 ? 0 : -player.vx * p.rebound / unit;
            if(world.parity253)player.knocked253=true;}
    }

    // A small downward probe keeps ground contact and detects walking off ledges.
    const int foot = player.y + height253(world);
    const int movement = player.grounded ? std::abs(player.x - previousX) : 0;
    const bool movingAir=!player.grounded;
    int dy = player.grounded ? (slide?std::max(gravity,movement):world.parity253?unit:gravity) : (water?player.vy/2:player.vy);
    const bool precise253=world.parity253&&world.controlProfile11&&!water&&!lowG;
    const int velocityNumer253=player.vy*70+player.verticalResidual253;
    if(precise253&&!player.grounded){const int n=velocityNumer253+player.positionResidual253;dy=parity253::round70(n);player.positionResidual253=n-dy*70;}
    if (!world.terrain12 && world.slopeUpRight && movement > dy && player.grounded &&
        slopeFloor(world, previousX + width253(world) / 2, foot, foot) == foot)
        dy = movement;
    const int yKind254=world.parity253?contact254(world,player.x,player.y+dy):-1;
    bool hit = sweep(world, Axis::Y, player.y, height253(world), dy, player.x, width253(world));
    if(world.parity253&&player.grounded&&!slide&&!hit&&dy==unit){player.y-=unit-gravity;dy=gravity;}
    if (!world.terrain12 && world.slopeUpRight && dy >= 0) {
        const int top = foot - movement;
        const int bottom = hit ? player.y + height253(world) : foot + std::max(dy, movement);
        const int surface = slopeFloor(world, player.x + width253(world) / 2, top, bottom);
        if (surface <= bottom && fits(world, player.x, surface - height253(world))) {
            player.y = surface - height253(world);
            hit = true;
        }
    }
    // The experimental adapter handles unambiguous downward contacts on 45-degree
    // floor triangles. Do not treat a simultaneous solid floor as a slope.
    const int floorDir=world.controlProfile11 && world.slopeFidelity022 && hit && dy>0 &&
        !material(world,Terrain12::Solid,player.x,player.y+height253(world),width253(world),1)
        ? slopeDirection(world,player):0;
    const auto projected=fidelity022::projectFloor(player.vx,dy,floorDir);
    if(world.parity253&&hit&&yKind254>0){
        const bool inward=inward254(cachedVx254,cachedVy254,yKind254);
        if(dy>0){
            if(inward){project254(player.vx,player.vy,yKind254);player.knocked253=true;}
            else player.knocked253=false;
            player.grounded=false;
            if(player.vy<=0)player.vy=0;
        }else{
            if(inward){int x=player.vx,y=player.vy;project254(x,y,yKind254);player.vy=y;player.vx=player.vx*p.rebound/unit;}
            if(player.vy<=0)player.vy=0;
            player.grounded=false;
        }
        player.vy=std::min<int>(player.vy+gravity,p.terminal);player.recovery=0;player.charge=0;
        player.verticalResidual253=player.positionResidual253=0;
    }else if(!world.parity253&&floorDir && projected.inward && projected.y>0){
        player.vx=projected.x;player.vy=std::min<int>(projected.y+gravity,p.terminal);
        player.grounded=false;player.recovery=0;player.charge=0;
    } else if (hit && dy > 0) {
        if (!player.grounded && dy >= p.hardLanding)
            player.recovery = world.controlProfile11 ? int(physics250::recoveryTicks)+physics250::waitForInput : p.recovery;
        player.grounded = true;
        player.vy = 0;
        if(!world.parity253&&!material(world,Terrain12::Ice,player.x,player.y+height253(world),width253(world),1))player.vx=0;
        if(world.parity253){player.vy=gravity;player.gravityRemainder253=0;player.knocked253=false;player.positionResidual253=0;player.verticalResidual253=precise253?4608-player.vy*70:0;}
    } else {
        player.grounded = false;
        player.recovery = 0;
        player.charge = 0;player.jumpDirectionHistory=0;
        if(world.parity253&&hit&&dy<0)player.vx=player.vx*p.rebound/unit;
        player.vy = hit ? (world.parity253?gravity:0) : std::min<int>((water && movingAir ? player.vy : dy) + gravity, p.terminal);
        if(precise253){const int n=hit?4608:std::min<int>((movingAir?velocityNumer253:dy*70)+4608,p.terminal*70);player.vy=parity253::round70(n);player.verticalResidual253=n-player.vy*70;if(hit)player.positionResidual253=0;}

    }
    if(world.controlProfile11 && player.grounded && material(world,Terrain12::Ice,player.x,player.y+height253(world),width253(world),1))
        {
        int friction=fidelity022::iceFriction;
        if(world.parity253){int n=128+player.iceResidual254;friction=n/5;player.iceResidual254=uint8_t(n%5);}
        player.vx=fidelity022::towards(player.vx,0,friction);
    }else if(world.parity253){player.iceResidual254=2;player.iceAccelResidual254=2;}
}

} // namespace platformer
