// Included inside Game so every mode shares pause, lives, scoring and input.
enum Mode {Invaders, Galactic, Flux, Drift, Night, Lunar};
int mode=0;
struct Object {double x,y,dx=0,dy=0; int kind=0; double age=0;};
QVector<Object> targets, rounds;
bool up=false,down=false;
double t=0,throttle=0,heading=0,y=0,vx=0,vy=0,travel=0,roadSpeed=0;
int remaining=0;
double twin=0;
static double bound(double a,double b,double c){return std::max(a,std::min(b,c));}
static double wrap(double z,double n){return z-std::floor(z/n)*n;}
static double gap(double a,double b,double n){return wrap(a-b+n/2,n)-n/2;}
void start(int id,int record){
    mode=id;score=0;wave=1;lives=3;best=record;clock=delay=0;
    release();resetWave();state=Playing;sound('b');
}
void rock(double px,double py,int size){
    double a=(rng()%628)*.01, v=45+std::min(90,wave*8)+(3-size)*25+rng()%35;
    targets.append(Object{px,py,v*cos(a),v*sin(a),size,double(rng()%100)});
}
void setupMode(){
    targets.clear();rounds.clear();sparks.clear();shots.clear();cover.clear();enemies.clear();
    beatIndex=0;beat=.5;
    t=throttle=vx=vy=travel=cooldown=heading=twin=0;
    grace=1.6;incoming=1;x=512;y=510;remaining=0;roadSpeed=0;
    if(mode==Galactic){
        for(int i=0;i<28;i++)targets.append(Object{512.,-40.,0,0,i,-.065*i});
        incoming=3;
    }else if(mode==Flux){
        x=0;remaining=14+wave*3;incoming=.2;
    }else if(mode==Drift){
        y=306;heading=-1.571;
        for(int i=0;i<std::min(10,3+wave);i++)rock(90+840*(i%2),90+rng()%420,3);
    }else if(mode==Night){
        x=0;throttle=45;roadSpeed=65;incoming=.5;
    }else if(mode==Lunar){
        x=151;y=470;roadSpeed=230;incoming=.5;
    }
}
void steer(double d){
    switch(mode){
    case Galactic:x=bound(42,x+d,982);break;
    case Flux:x=wrap(x+d/44.,16);break;
    case Drift:heading=wrap(heading+d*.009,6.2831853);break;
    case Night:x=bound(-1.36,x+d/360.,1.36);break;
    case Lunar:roadSpeed=bound(148,roadSpeed+d*.9,430);break;
    }
}
void adjust(double amount){if(state==Playing)throttle=bound(0,throttle+amount,100);}
void jump(){
    if(mode==Lunar&&state==Playing&&y>=470){vy=-525;sound('b');}
}
int lane()const{return int(x+.5)%16;}
void shoot(){
    if(mode==Night){roadSpeed=std::max(32.,roadSpeed-32);cooldown=.12;return;}
    if(mode==Galactic){
        if(twin>0)for(int d:{-18,18})rounds.append(Object{x+d,y-18,0,-610});
        else rounds.append(Object{x,y-18,0,-610});
    }
    if(mode==Flux)rounds.append(Object{double(lane()),1,0,-2.1});
    if(mode==Drift)rounds.append(Object{x,y,510*cos(heading)+vx,510*sin(heading)+vy});
    if(mode==Lunar){
        rounds.append(Object{x+29,y-9,590,0});
        rounds.append(Object{x,y-21,0,-570});
    }
    sound('s');cooldown=mode==Lunar?.23:.16;
}
void damage(){
    if(grace>0||state!=Playing)return;
    grace=1.65;twin=0;
    burst(mode==Night||mode==Flux?512:x,mode==Night?462:y,0);
    if(--lives==0)lose();else sound('d');
}
void clearStage(){if(state==Playing){state=Next;delay=1.25;release();sound('w');}}
void award(int amount){score+=amount;sound('h');}
bool challenge=false;
int hits=0;
enum { FlightSize=6, FlightCount=5, Total=FlightSize*FlightCount, HitPoints=100, Perfect=3000 };
bool challengeDue()const{return mode==Galactic&&!challenge&&wave%4==2;}
int bonus()const{return hits*HitPoints+(hits==Total?Perfect:0);}
void beginChallenge(){
    challenge=true;hits=0;rounds.clear();targets.clear();sparks.clear();release();
    x=512;y=510;t=twin=cooldown=grace=0;
    for(int i=0;i<Total;++i){
        double start=.35+(i/FlightSize)*4.1+(i%FlightSize)*.26;
        targets.append(Object{0,0,0,0,i,-start});
    }
    sound('b');
}
void fly(double dt){
    for(int i=targets.size()-1;i>=0;--i){
        auto &a=targets[i];a.age+=dt;
        if(a.age<0)continue;
        double u=a.age/3.15;
        if(u>=1){targets.removeAt(i);continue;}
        int group=a.kind/FlightSize;
        double arc=3.14159265*u;
        a.x=-32+1088*u;
        switch((group+wave/4)%FlightCount){
        case 0:a.y=150+236*sin(arc);break;
        case 1:a.y=268-132*sin(2*arc);break;
        case 2:a.x=512+318*sin(2*arc);a.y=32+364*sin(arc);break;
        case 3:a.y=246+129*sin(4*arc);break;
        case 4:a.x=512-359*sin(3*arc);a.y=30+385*sin(arc);break;
        }
        if((group+wave/4)%2)a.x=1024-a.x;
    }
}
void galaxy(double dt){
    if(challenge)fly(dt);
    else {
    if((incoming-=dt)<=0&&!targets.isEmpty()){
        auto &a=targets[int(rng()%targets.size())];
        if(a.age>1.4&&a.dy==0){
            a.dy=1;a.dx=bound(50,x,974);
            rounds.append(Object{a.x,a.y,(x-a.x)*.52,225.+std::min(130,12*wave),1});
        }
        incoming=std::max(.38,1.12-wave*.075);
    }
    for(int i=targets.size()-1;i>=0;--i){
        auto &a=targets[i];a.age+=dt;
        if(a.age<0)continue;
        double home=212+100*(a.kind%7)+62*sin(t*1.45),row=121+(a.kind/7)*43+12*sin(t*2+a.kind%7);
        if(a.dy){
            a.dy+=dt*4;a.y+=dt*std::min(420,186+wave*17);
            a.x=bound(32,a.x+dt*((a.dx-a.x)*1.6+185*cos(a.dy)),992);
            if(a.y>580){a.dy=0;a.age=0;}
        }else{
            double u=std::min(1.,a.age/1.35);
            a.x=home+(1-u)*(a.kind%2?340:-340)*cos(5*u);
            a.y=row-(1-u)*230*cos(5*u);
        }
        if(std::hypot(a.x-x,a.y-y)<34)damage();
    }
    }
    for(int i=rounds.size()-1;i>=0;i--){
        auto &b=rounds[i];b.x+=dt*b.dx;b.y+=dt*b.dy;
        bool gone=b.y<60||b.y>552;
        if(b.kind){
            if(std::hypot(b.x-x,b.y-y)<25){damage();gone=true;}
        }else for(int j=targets.size()-1;j>=0;j--){
            auto a=targets[j];
            if(!gone&&a.age>=0&&a.y>=60&&std::hypot(a.x-b.x,a.y-b.y)<24){
                burst(a.x,a.y,a.kind%4);
                if(challenge){++hits;award(HitPoints);}
                else {
                    award(a.dy?180:80);
                    if(a.kind%7==3){twin=7;sound('w');}
                }
                targets.removeAt(j);gone=true;break;
            }
        }
        if(gone)rounds.removeAt(i);
    }
    if(targets.isEmpty()){
        clearStage();
        if(challenge){
            rounds.clear();delay=4;
            if(hits==Total)score+=Perfect;
        }else if(challengeDue())delay=2.3;
    }
}
void flux(double dt){
    if((incoming-=dt)<=0&&remaining>0){
        int k=remaining%4;
        targets.append(Object{double(rng()%16),.035,0,.135+.014*std::min(14,wave)+.022*k,k});
        incoming=std::max(.34,.89-wave*.055);--remaining;
    }
    for(int i=targets.size()-1;i>=0;i--){
        auto &a=targets[i];a.y+=dt*a.dy;
        if(a.kind==3&&a.y>.53&&a.age==0){a.x=wrap(a.x+1,16);a.age=1;}
        if(a.y>=1){damage();targets.removeAt(i);}
    }
    for(int i=rounds.size()-1;i>=0;i--){
        auto &b=rounds[i];b.y+=dt*b.dy;
        bool hit=b.y<0;
        int closest=-1;
        for(int j=0;j<targets.size();++j){
            auto &a=targets[j];
            if(b.x==a.x&&std::abs(b.y-a.y)<.065&&(closest<0||a.y>targets[closest].y))closest=j;
        }
        if(closest>=0){targets.removeAt(closest);award(115);hit=true;}
        if(hit)rounds.removeAt(i);
    }
    if(!remaining&&targets.isEmpty())clearStage();
}
static void orbit(double &a,double &b){a=wrap(a,1024);b=60+wrap(b-60,492);}
static double distance(double a,double b,const Object &o){
    return std::hypot(gap(a,o.x,1024),gap(b,o.y,492));
}
void drift(double dt){
    vx+=cos(heading)*throttle*dt*2.75;vy+=sin(heading)*throttle*dt*2.75;
    double limit=std::max(1.,std::hypot(vx,vy)/340.);
    vx/=limit;vy/=limit;x+=vx*dt;y+=vy*dt;orbit(x,y);
    for(auto &a:targets){
        a.x+=dt*a.dx;a.y+=dt*a.dy;a.age+=dt;orbit(a.x,a.y);
        if(grace<=0&&distance(x,y,a)<a.kind*13+10){
            damage();x=512;y=306;vx=vy=throttle=0;
        }
    }
    for(int i=rounds.size()-1;i>=0;i--){
        auto &b=rounds[i];b.x+=dt*b.dx;b.y+=dt*b.dy;orbit(b.x,b.y);
        bool hit=(b.age+=dt)>1.05;
        for(int j=targets.size()-1;j>=0;j--){
            auto a=targets[j];
            if(distance(b.x,b.y,a)<a.kind*13+3){
                targets.removeAt(j);burst(a.x,a.y,3);award(50*(4-a.kind));
                if(a.kind>1){rock(a.x,a.y,a.kind-1);rock(a.x,a.y,a.kind-1);}
                hit=true;break;
            }
        }
        if(hit)rounds.removeAt(i);
    }
    if(targets.isEmpty())clearStage();
}
double curve(double ahead=0)const{
    double d=travel+ahead;
    return .75*sin(d*.004)+.45*cos(d*.007+wave);
}
double roadCenter(double z)const{
    return 512-375*x*z+245*curve((1-z)*310)*(1-z)*(1-z);
}
void night(double dt){
    double goal=45+throttle*1.65;
    roadSpeed+=bound(-120*dt,goal-roadSpeed,72*dt);
    double oldTravel=travel;travel+=roadSpeed*dt;
    x=bound(-1.36,x-curve()*roadSpeed*dt*.005,1.36);
    if(std::abs(x)>.92){damage();x=0;roadSpeed=45;}
    if((incoming-=roadSpeed*dt)<0){
        targets.append(Object{rng()%2?.48:-.48,0});
        incoming=std::max(116.,265.-wave*14)+rng()%95;
    }
    for(int i=targets.size()-1;i>=0;i--){
        auto &a=targets[i];a.y+=dt*roadSpeed/342;
        if(a.y>.84&&a.y<1.01&&std::abs(x-a.x)<.31){damage();roadSpeed=42;targets.removeAt(i);}
        else if(a.y>1.08){score+=100;targets.removeAt(i);}
    }
    score+=int(travel/5)-int(oldTravel/5);
    if(travel>3200)clearStage();
}
void lunar(double dt){
    travel+=dt*roadSpeed;
    vy+=1230*dt;y+=vy*dt;if(y>=470){vy=0;y=470;}
    if((incoming-=dt)<=0){
        int k=rng()%4;
        targets.append(Object{1060.,k==2?220.+rng()%97:470.,0,0,k});
        incoming=(365+rng()%215)/roadSpeed;
    }
    for(int i=targets.size()-1;i>=0;i--){
        auto &a=targets[i];a.x-=dt*roadSpeed;
        if(a.kind==2){
            a.y+=dt*90*cos(t*3);
            if(a.x<540&&!a.age){a.age=1;rounds.append(Object{a.x,a.y,-roadSpeed,195,1});}
        }
        if(std::abs(x-a.x)<(a.kind==0?44:34)&&std::abs(y-a.y)<(a.kind==0?9:34))damage();
        if(a.x< -52){score+=65;targets.removeAt(i);}
    }
    for(int i=rounds.size()-1;i>=0;i--){
        auto &b=rounds[i];b.x+=b.dx*dt;b.y+=b.dy*dt;
        bool gone=b.x>1030||b.y<60||b.y>490||b.x<0;
        if(b.kind){
            if(std::hypot(b.x-x,b.y-y)<26){damage();gone=true;}
        }else for(int j=targets.size()-1;j>=0;j--){
            auto a=targets[j];
            if(a.kind&&std::hypot(a.x-b.x,a.y-b.y)<28){
                burst(a.x,a.y,2);targets.removeAt(j);award(85);gone=true;break;
            }
        }
        if(gone)rounds.removeAt(i);
    }
    if(travel>5600)clearStage();
}
void play(double dt){
    t+=dt;cooldown-=dt;grace-=dt;twin-=dt;
    steer((int(right)-int(left))*dt*(mode==Night?640:440));
    if(mode==Drift||mode==Night)adjust((int(up)-int(down))*dt*95);
    if(held||panelAuto||touchHeld)fire();
    if(mode==Drift&&(beat-=dt)<=0){
        sound(beatIndex++%2?'1':'3');
        beat=std::max(.15,.51-.002*throttle-.012*wave);
    }
    switch(mode){
    case Galactic:galaxy(dt);break;
    case Flux:flux(dt);break;
    case Drift:drift(dt);break;
    case Night:night(dt);break;
    case Lunar:lunar(dt);break;
    }
}
