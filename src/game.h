#pragma once
#include <QtCore/QPointF>
#include <QtCore/QRectF>
#include <QtCore/QVector>
#include <algorithm>
#include <cmath>
#include <functional>
#include <random>

struct Game {
    enum State {Ready, Playing, Paused, Lost, Next} state=Ready;
    struct Enemy {int col,row;};
    struct Bolt {double x,y,v;};
    struct Dust {double x,y,dx,dy,life; int color;};
    QVector<Enemy> enemies;
    QVector<Bolt> shots;
    QVector<Dust> sparks;
    QVector<QRectF> cover;
    std::mt19937 rng{421};
    std::function<void(char)> sound=[](char){};
    double x=512, gx=0, gy=0, clock=0, cooldown=0, incoming=0, grace=0, delay=0;
    int dir=1, score=0, wave=1, lives=3, best=0;
    bool left=false,right=false,held=false,panelAuto=false,touchHeld=false;
    double beat=0;
    int beatIndex=0;
    static constexpr int shieldTop=421, initialFront=102+3*52+16;
    int furthestFront=initialFront;
    #include "modes.h"
    Game(){ resetWave(); }
    void release(){ up=down=left=right=held=panelAuto=touchHeld=false; }
    double speed() const {
        const int n=std::max(1,enemies.size());
        const double advance=double(furthestFront-initialFront)/(shieldTop-initialFront);
        return std::min(120.,40.+wave*8)+3.1*(36-n)+235.*(1./std::sqrt(n)-1./6)
               +120.*advance*advance;
    }
    void descend(){
        gy+=16;
        // Clearing the lowest row must never slow the survivors down.
        for(auto e:enemies)
            furthestFront=std::max(furthestFront,std::min(int(shieldTop),int(pos(e).y())+16));
    }
    void xmit(bool longPress){
        // Panel v357 reports a hold once and does not report its release.
        if(panelAuto){panelAuto=false;return;}
        if(longPress && state!=Playing)return;
        panelAuto=longPress;
        fire();
    }
    void resetWave(){
        challenge=false;hits=0;
        if(mode){setupMode();return;}
        enemies.clear(); shots.clear(); sparks.clear(); cover.clear();
        x=512; gx=204; gy=102; dir=1; cooldown=0; grace=1; incoming=1;
        beat=0;beatIndex=0;furthestFront=initialFront;
        for(int r=0;r<4;r++) for(int c=0;c<9;c++) enemies.append(Enemy{c,r});
        for(int base : {194,406,618,830})
            for(int r=0;r<4;r++) for(int c=-4;c<=4;c++){
                if((r==0 && std::abs(c)>2)||(r==1 && std::abs(c)>3)||(r==3 && std::abs(c)<2)) continue;
                cover.append(QRectF(base+c*11-5,shieldTop+r*9,10,8));
            }
    }
    void pause(){release(); if(state==Playing)state=Paused;}
    void move(double dx){if(state!=Playing)return;if(mode){steer(dx);return;}x=std::max(52.,std::min(972.,x+dx));}
    void fire(){
        if(state==Lost && delay>0)return;
        if(state==Lost){score=0;wave=1;lives=3;resetWave();state=Ready;}
        if(state==Ready||state==Paused){state=Playing;sound('b');return;}
        if(state!=Playing||cooldown>0)return;
        if(mode){shoot();return;}
        shots.append(Bolt{x,502,-565}); cooldown=.174; sound('s');
    }
    QPointF pos(Enemy e) const {return {gx+e.col*77,gy+e.row*52};}
    void burst(double a,double b,int color){
        for(int i=0;i<15;i++){
            double q=rng()%628*.01,s=35+rng()%110;
            sparks.append(Dust{a,b,s*std::cos(q),s*std::sin(q),.21+(rng()%23)*.01,color});
        }
    }
    void lose(){state=Lost;delay=.65;release();sound('d');}
    void tick(double dt){
        if(state==Paused||state==Ready)return;
        clock+=dt; delay-=dt;
        for(int i=sparks.size()-1;i>=0;--i){
            auto &p=sparks[i]; p.x+=dt*p.dx;p.y+=dt*p.dy;p.dy+=dt*160;
            if((p.life-=dt)<=0)sparks.removeAt(i);
        }
        if(state==Next&&delay<=0){
            if(challengeDue())beginChallenge();
            else {++wave;resetWave();}
            state=Playing;
        }
        if(state!=Playing)return;
        if(mode){play(dt);best=std::max(score,best);return;}
        move((int(right)-int(left))*440*dt);
        grace-=dt;cooldown-=dt;if(held||panelAuto||touchHeld)fire();
        const double pace=speed();
        beat-=dt;
        if(beat<=0){
            sound(char('0'+beatIndex));
            beat+=std::max(.125, .46*std::pow(48./pace,.64))*(beatIndex%2?1.12:.88);
            beatIndex=(beatIndex+1)%4;
        }
        gx+=dir*dt*pace;
        for(auto e:enemies){
            auto p=pos(e);
            if((dir>0&&p.x()>963)||(dir<0&&p.x()<61)){
                dir=-dir;descend();break;
            }
        }
        for(auto e:enemies) if(pos(e).y()>=490){lose();return;}
        if(!enemies.isEmpty() && (incoming-=dt)<=0){
            auto e=enemies[int(rng()%enemies.size())];
            for(auto f:enemies)if(f.col==e.col&&f.row>e.row)e=f;
            auto p=pos(e);shots.append(Bolt{p.x(),p.y()+13,std::min(360.,178.+wave*14)});
            incoming=std::max(.27,.93-wave*.06)+(rng()%21)*.01;
        }
        for(int i=shots.size()-1;i>=0;--i){
            auto &s=shots[i]; s.y+=dt*s.v;
            bool hit=s.y<60||s.y>552;
            for(int j=cover.size()-1;!hit&&j>=0;--j){
                if(cover[j].adjusted(-1,-2,1,2).contains(s.x,s.y)){
                    cover.removeAt(j);hit=true;
                }
            }
            if(!hit&&s.v<0){
                for(int j=enemies.size()-1;j>=0;--j){
                    auto e=enemies[j];auto p=pos(e);
                    if(std::abs(p.x()-s.x)<23&&std::abs(p.y()-s.y)<16){
                        burst(p.x(),p.y(),e.row); enemies.removeAt(j);
                        score+=(4-e.row)*25;best=std::max(score,best);hit=true;sound('h');break;
                    }
                }
            }else if(!hit&&grace<=0&&std::abs(x-s.x)<25&&std::abs(521-s.y)<15){
                burst(x,521,2);hit=true;grace=1.6;
                if(--lives<=0){lose();return;}
                sound('d');
            }
            if(hit)shots.removeAt(i);
        }
        if(enemies.isEmpty()){state=Next;delay=1.1;release();sound('w');}
    }
};
