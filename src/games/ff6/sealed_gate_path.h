#pragma once
#include "sealed_gate_chests.h"
#include <algorithm>
#include <array>
#include <string_view>

namespace ffpr::ff6::sealed_gate {
inline constexpr int northward=-2, southward=-3, west_chest_revisit=-4;
struct BridgeControl {Cell cell; int entity; int mode;};
inline constexpr BridgeControl controls[]{
    {{1,8,4},12,1}, {{1,15,4},13,1}, {{1,16,5},9,2}, {{1,18,13},10,2}
};

struct BridgeLeg {
    std::vector<Cell> cells;
    int phase=-1;
    bool immediate=false;
    const BridgeControl* control=nullptr;
    bool exit=false;
};

namespace bridge_geometry {
inline constexpr int width=27, height=20, cells=width*height;
inline constexpr std::string_view layout[]{
#include "sealed_gate_edges.inl"
};
static_assert(std::size(layout)==9 && layout[0].size()==2*cells);
inline int position(Cell at) {return at.y*width+at.x;}
inline Cell cell(int p) {return {1,p%width,p/width};}
inline bool in_bounds(Cell at) {
    return at.layer==1&&at.x>=0&&at.x<width&&at.y>=0&&at.y<height;
}
inline int index(int mode,int a,int b) {return mode==0?0:1+(mode-1)*4+a*2+b;}
inline int mode(int bank) {return bank==0?0:1+(bank-1)/4;}
inline int phase(int bank) {return bank==0?-1:mode(bank)==1?(bank-1)/2%2:(bank-1)%2;}
inline int alternate(int bank) {return bank==0?0:1+((bank-1)^(mode(bank)==1?2:1));}
inline int change_mode(int bank,int next) {return 1+(next-1)*4+(bank==0?0:(bank-1)%4);}
inline int nibble(char c) {return c<='9'?c-'0':c-'a'+10;}
inline int mask(int bank,int p) {return 16*nibble(layout[bank][2*p])+nibble(layout[bank][2*p+1]);}
inline bool stable(int bank,int p) {return (mask(bank,p)&mask(alternate(bank),p)&16)!=0;}
inline const BridgeControl* control(int bank,int p) {
    if(!(mask(bank,p)&32))return nullptr;
    const auto at=cell(p);
    for(const auto& entry:controls)if(entry.cell==at)return &entry;
    return nullptr;
}
}

// Each path state holds only a tile, the timer configuration, and the bounded
// distance since stable ground. A wait is legal only on both-phase ground.
// The output is one stable walk or one qualified native timing window.
inline BridgeLeg next_bridge_leg(Cell start,int mode,int a,int b,int destination,
                                 const std::function<bool()>& cancelled={}) {
    using namespace bridge_geometry;
    if(!in_bounds(start)||mode<0||mode>2||a<0||a>1||b<0||b>1)return {};
    const auto objective=[destination](Cell at) {
        switch(destination) {
        case northward:return at==north_exit;
        case southward:return at==south_exit;
        case west_chest_revisit:return at==west_chest_shelf;
        case west_chest:return at==west_contact;
        case east_chest:return at==Cell{1,18,6}||at==Cell{1,19,5};
        default:return false;
        }
    };
    constexpr int max_run=6;
    const auto key=[](int bank,int p,int run){return (bank*cells+p)*(max_run+1)+run;};
    const auto p_of=[](int k){return k/(max_run+1)%cells;};
    const auto bank_of=[](int k){return k/(max_run+1)/cells;};
    const auto run_of=[](int k){return k%(max_run+1);};
    const int initial=index(mode,a,b), begin=key(initial,position(start),0);
    if(!(mask(initial,position(start))&16))return {};
    std::vector<int> previous(9*cells*(max_run+1),-1);
    std::vector<int> pending{begin};
    previous[begin]=begin;
    const auto enqueue=[&](int from,int to) {
        if(previous[to]!=-1)return;
        previous[to]=from;pending.push_back(to);
    };
    int goal=-1;
    constexpr int dx[]{0,1,0,-1},dy[]{-1,0,1,0};
    for(size_t cursor=0;cursor<pending.size();++cursor) {
        if(cancelled&&cancelled())return {};
        const int from=pending[cursor], p=p_of(from), bank=bank_of(from);
        const Cell at=cell(p);
        if(objective(at)){goal=from;break;}
        const int edges=mask(bank,p);
        for(int dir=0;dir<4;++dir) {
            if(!(edges&(1<<dir)))continue;
            const Cell next{1,at.x+dx[dir],at.y+dy[dir]};
            if(!in_bounds(next)||((next==north_exit||next==south_exit)&&!objective(next)))continue;
            const int to=position(next);
            const auto* activation=control(bank,to);
            const int updated=activation?change_mode(bank,activation->mode):bank;
            const int run=run_of(from)+1;
            if(run<=max_run)enqueue(from,key(updated,to,stable(updated,to)?0:run));
        }
        if(bank!=0&&stable(bank,p))enqueue(from,key(alternate(bank),p,0));
    }
    if(goal<0)return {};
    std::vector<int> path;
    for(int k=goal;;k=previous[k]) {
        path.push_back(k);
        if(k==begin)break;
    }
    std::reverse(path.begin(),path.end());
    BridgeLeg result;
    result.cells.push_back(start);
    if(path.size()==1) {
        result.exit=start==north_exit||start==south_exit;
        return result;
    }
    size_t i=1;
    const bool wait=p_of(path[i])==position(start);
    if(wait)++i;
    const int bank=bank_of(path[i-1]);
    const auto invariant=[&](int from,int to) {
        const Cell u=cell(from),v=cell(to);
        const int direction=v.x>u.x?1:v.x<u.x?3:v.y>u.y?2:0;
        return stable(bank,from)&&stable(bank,to)&&
            ((mask(bank,from)&mask(alternate(bank),from))&(1<<direction));
    };
    const bool timed=wait||!invariant(position(start),p_of(path[i]));
    if(timed) {
        result.phase=phase(bank);
        result.immediate=!stable(bank,position(start));
    }
    for(;i<path.size()&&result.cells.size()<=max_run;++i) {
        const int from=p_of(path[i-1]),to=p_of(path[i]);
        if(from==to||(!timed&&!invariant(from,to)))break;
        const auto* activation=control(bank,to);
        const Cell next=cell(to);
        const bool exit=next==north_exit||next==south_exit;
        if(activation||exit) {
            if(result.cells.size()==1||timed){result.control=activation;result.exit=exit;result.cells.push_back(next);}
            break;
        }
        result.cells.push_back(next);
        if(timed&&stable(bank,to))break;
    }
    return result;
}
}
