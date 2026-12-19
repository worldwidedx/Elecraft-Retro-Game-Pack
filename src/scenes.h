#pragma once
namespace Screens {
const QColor dark("#061124"),white("#f0fbff"),mint("#57ffca"),gold("#ffd15e"),pink("#ff587c"),cyan("#54ddff");
static const QColor accent[]={mint,gold,QColor("#cc93ff"),cyan,pink,QColor("#ff9952")};
static void line(QPainter &p,QPointF a,QPointF b,QColor c,int w=2){
    p.setPen(QPen(c,w));p.drawLine(a,b);
}
static void orb(QPainter &p,double x,double y,double r,QColor c){
    p.setPen(Qt::NoPen);p.setBrush(c);p.drawEllipse(QPointF(x,y),r,r);
}
static void ship(QPainter &p,double x,double y,double a,double scale,bool burn){
    p.save();p.translate(x,y);p.rotate(a*57.29578);p.scale(scale,scale);
    QPolygonF hull;hull<<QPointF(21,0)<<QPointF(-15,14)<<QPointF(-8,0)<<QPointF(-15,-14);
    p.setBrush(dark);p.setPen(QPen(cyan,2));p.drawPolygon(hull);
    if(burn){line(p,{-12,-5},{-26,0},gold);line(p,{-12,5},{-26,0},pink);}
    p.restore();
}
static void rock(QPainter &p,double x,double y,double r,double angle){
    QPolygonF poly;
    for(int i=0;i<12;i++){
        double a=angle+i*.5235988,s=r*(.75+.35*((i*13)%5)/4.);
        poly<<QPointF(x+cos(a)*s,y+sin(a)*s);
    }
    p.setPen(QPen(cyan,2));p.setBrush(QColor("#122845"));p.drawPolygon(poly);
    line(p,poly[1],poly[4],QColor("#396084"),1);line(p,poly[4],poly[6],QColor("#396084"),1);
}
static void wing(QPainter &p,double x,double y,int k,double scale=1){
    p.save();p.translate(x,y);p.scale(scale,scale);
    for(int s:{-1,1}){
        p.fillRect(s*17-4,-13,8,19,accent[k%6]);
        p.fillRect(s*11-5,-5,10,15,accent[k%6]);
        p.fillRect(s*9-3,9,6,6,gold);
        p.fillRect(s*14-3,-10,6,6,white);
    }
    p.fillRect(-6,-11,12,23,pink);p.fillRect(-4,-5,8,9,dark);p.fillRect(-3,-4,6,4,white);p.restore();
}
static QPointF node(double n,double z){
    double a=n*.39269908+1.57079633;
    return {512+cos(a)*(53+383*z),301+sin(a)*(33+192*z)};
}
static void tunnel(QPainter &p){
    for(int i=0;i<16;i++){
        line(p,node(i,0),node(i,1),QColor("#8859db"));
        for(double z:{0.,.14,.33,.61,1.})
            line(p,node(i,z),node(i+1,z),z==1?cyan:QColor("#673d98"));
    }
}
static void marker(QPainter &p,int lane,double z,QColor c){
    auto a=node(lane,z);
    line(p,a+QPointF(-14,-9),a+QPointF(0,8),c,5);
    line(p,a+QPointF(14,-9),a+QPointF(0,8),c,5);
}
static void rover(QPainter &p,double x,double y,double scale){
    p.save();p.translate(x,y);p.scale(scale,scale);
    p.fillRect(-33,-12,65,20,gold);p.fillRect(-15,-24,31,14,white);
    p.fillRect(-10,-21,21,10,cyan);p.fillRect(12,-12,32,6,white);p.fillRect(-4,-34,7,14,white);
    for(int n:{-24,0,24}){orb(p,n,11,11,dark);orb(p,n,11,6,QColor("#869bcc"));orb(p,n,11,3,dark);}
    p.restore();
}
static void car(QPainter &p,double x,double y,double scale,QColor body){
    p.save();p.translate(x,y);p.scale(scale,scale);
    for(int n:{-48,32})p.fillRect(n,-14,16,20,dark);
    p.fillRect(-52,-32,104,28,body);p.fillRect(-36,-49,72,21,body);
    p.fillRect(-29,-45,58,16,dark);p.fillRect(-47,-24,94,14,dark);
    for(int n:{-43,19})p.fillRect(n,-21,24,8,pink);
    p.fillRect(-10,-19,20,7,white);p.restore();
}
static void dusk(QPainter &p,double d,bool moon){
    QLinearGradient sky(0,60,0,moon?490:260);
    sky.setColorAt(0,QColor("#130e36"));sky.setColorAt(1,moon?QColor("#913d72"):QColor("#ed527e"));
    p.fillRect(0,60,1024,490,sky);
    const int horizon=moon?490:258;
    orb(p,moon?760:512,moon?213:185,moon?86:70,moon?gold:QColor("#ffab53"));
    if(!moon)for(int i=0;i<7;i++)p.fillRect(433,171+i*12,160,2+i,QColor("#df4d7a"));
    for(int i=0;i<74;i++)p.fillRect((i*83+i*i*13)%1024,65+(i*43+i*i*23)%107,2,2,white);
    for(int i=0;i<1024;i+=4){
        double q=i+d*.17;
        int h=int((moon?109:34)+(moon?60:18)*cos(q*.019)+18*sin(q*.051)+12*cos(q*.073));
        p.fillRect(i,horizon-h,4,h+2,QColor("#312453"));
        if(moon)p.fillRect(i,431+int(19*sin((i+d*.39)*.021)),4,84,QColor("#5c3362"));
    }
}
static void road(QPainter &p,const Game &g){
    dusk(p,g.travel,false);
    p.fillRect(0,258,1024,294,QColor("#160c29"));
    for(int i=0;i<98;i++){
        double z=i/98.,c=g.roadCenter(z),r=20+368*z;
        int y=258+3*i;
        p.fillRect(int(c-r),y,int(2*r)+1,3,QColor("#29203d"));
        for(int s:{-1,1})p.fillRect(int(c+s*r)-3,y,6,3,pink);
        if(int(g.travel/22+10/(.07+z))%2)p.fillRect(int(c-1-z*4),y,int(3+z*7),3,gold);
    }
    for(int i=0;i<12;i++){
        double z=Game::wrap(i+g.travel/30,12)/12;
        for(int s:{-1,1}){
            int x=int(g.roadCenter(z)+s*(37+397*z)),y=int(258+294*z);
            p.fillRect(x,y-int(10+65*z),int(2+8*z),int(10+65*z),cyan);
        }
    }
    for(auto a:g.targets)car(p,g.roadCenter(a.y)+a.x*375*a.y,258+294*a.y,.13+1.24*a.y,gold);
    if(g.grace<=0||int(g.grace*9)%2==0)car(p,512,530,1.8,cyan);
}
static void scene(QPainter &p,const Game &g){
    p.save();p.setClipRect(0,60,1024,492,Qt::IntersectClip);
    bool visible=g.grace<=0||int(g.grace*9)%2==0;
    if(g.mode==Game::Night)road(p,g);
    if(g.mode==Game::Lunar){
        dusk(p,g.travel,true);
        p.fillRect(0,490,1024,62,QColor("#884442"));p.fillRect(0,490,1024,6,gold);
        for(int i=0;i<70;i++)p.fillRect(int(Game::wrap(i*193-g.travel,1030)),501+i*11%48,16,4,QColor("#492b4b"));
        for(auto a:g.targets){
            if(!a.kind){p.fillRect(int(a.x)-39,490,78,64,dark);p.fillRect(int(a.x)-42,488,6,10,pink);p.fillRect(int(a.x)+37,488,6,10,pink);}
            else if(a.kind==2)wing(p,a.x,a.y,0);
            else {rock(p,a.x,a.y,25,a.kind);p.fillRect(int(a.x)-10,465,20,7,pink);}
        }
        if(visible)rover(p,g.x,g.y,1);
    }
    if(g.mode==Game::Galactic){
        for(auto a:g.targets)if(a.age>=0){
            wing(p,a.x,a.y,g.challenge?a.kind/Game::FlightSize:(a.kind%7==3?1:2+a.kind%4));
            if(a.dy)line(p,{a.x,a.y-18},{a.x,a.y-32},pink);
        }
        if(visible){
            if(g.twin>0)for(int i:{-18,18})ship(p,g.x+i,g.y,-1.57,.94,true);
            else ship(p,g.x,g.y,-1.57,1.2,true);
        }
    }
    if(g.mode==Game::Drift){
        for(auto a:g.targets)rock(p,a.x,a.y,a.kind*13,a.age*.4);
        if(visible)ship(p,g.x,g.y,g.heading,1,g.throttle>0);
    }
    if(g.mode==Game::Flux){
        tunnel(p);
        for(auto a:g.targets)marker(p,int(a.x),a.y,a.kind==3?gold:pink);
        int k=g.lane();
        line(p,node(k-.46,1),node(k,.86),mint,6);line(p,node(k+.46,1),node(k,.86),mint,6);
    }
    for(auto b:g.rounds){
        QPointF pos=g.mode==Game::Flux?node(b.x,b.y):QPointF(b.x,b.y);
        orb(p,pos.x(),pos.y(),b.kind?7:5,b.kind?pink:mint);orb(p,pos.x(),pos.y(),2,white);
    }
    if(g.mode==Game::Drift||g.mode==Game::Night){
        p.fillRect(22,80,160,14,dark);p.fillRect(24,82,int(g.throttle*1.56),10,mint);
    }
    if(g.mode>=Game::Night){
        p.fillRect(0,546,int(1024*g.travel/(g.mode==Game::Night?3200:5600)),6,mint);
    }
    if(g.grace>1.35&&g.t>1.6)p.fillRect(0,60,1024,492,QColor(255,30,55,68));
    p.restore();
}

static void preview(QPainter &p,int n,QRect r){
    p.save();p.translate(r.topLeft());p.setClipRect(0,0,327,146,Qt::IntersectClip);
    QLinearGradient bg(0,0,0,146);
    bg.setColorAt(0,dark);bg.setColorAt(1,accent[n].darker(480));p.fillRect(0,0,327,146,bg);
    for(int i=0;i<60;i++)p.fillRect(i*79%326,i*23%146,i%4?1:3,2,QColor("#9fafd6"));
    if(n==0){
        for(int j=0;j<2;j++)for(int i=0;i<5;i++)glyph(p,46+i*59,38+j*46,j,j,accent[j]);
        p.fillRect(139,135,49,8,mint);p.fillRect(158,119,10,20,mint);p.fillRect(161,102,4,11,white);
    }else if(n==1){
        for(int i=0;i<6;i++){
            wing(p,41+48*i,28+7*(i%2),i+1==6?0:i,.75);
            line(p,{41.+48*i,45},{68.+41*i,74},QColor("#433078"));
        }
        wing(p,164,73,1,1.16);
        ship(p,125,122,-1.57,1,true);ship(p,202,122,-1.57,1,true);
    }else if(n==2){
        p.scale(.32,.32);p.translate(0,-75);tunnel(p);
        for(int i=0;i<4;i++)marker(p,i*4+1,.62,pink);
        line(p,node(2,1),node(2.4,.61),mint,11);line(p,node(2.8,1),node(2.4,.61),mint,11);
    }else if(n==3){
        rock(p,58,48,38,.72);rock(p,263,91,48,.1);rock(p,109,126,20,1);
        ship(p,163,78,-.58,1.65,true);
        for(int i=0;i<3;i++)orb(p,201+i*25,54-i*16,3,mint);
    }else if(n==4){
        p.scale(.32,.32);p.translate(0,-60);dusk(p,0,false);p.fillRect(0,258,1024,294,QColor("#160c29"));
        for(int i=0;i<260;i++){
            p.fillRect(451-i,258+i,122+2*i,1,QColor("#21253b"));
            p.fillRect(448-i,258+i,9,1,pink);p.fillRect(573+i,258+i,9,1,pink);
            if(i%52<25)p.fillRect(507,258+i,10,1,gold);
        }
        car(p,512,473,2.55,cyan);
    }else{
        p.scale(.32,.32);p.translate(0,-60);dusk(p,0,true);
        p.fillRect(0,485,1024,60,gold);p.fillRect(346,485,326,60,dark);
        rover(p,474,306,3.05);rock(p,854,431,51,.2);
    }
    p.restore();
}
}
