#pragma once
// Original four-frame glyph families. Bit 10 is the left edge.
static void glyph(QPainter &p,int x,int y,int kind,int blink,QColor color){
    static const int shapes[][8]={
        {0x104,0x088,0x1fc,0x3fe,0x6db,0x3fe,0x088,0x104},
        {0x020,0x0f8,0x1fc,0x7ff,0x555,0x0f8,0x18c,0x306},
        {0x202,0x104,0x3fe,0x7ff,0x5ad,0x1fc,0x28a,0x450},
        {0x020,0x070,0x2fa,0x7ff,0x2aa,0x0f8,0x050,0x088}
    };
    for(int r=0;r<8;r++){
        int mask=shapes[kind][r];
        if(blink&&r>5)mask=shapes[kind][13-r];
        for(int j=0;j<11;j++)if(mask&(1<<j)){
            int a=x-22+j*4,b=y-16+r*4;
            p.fillRect(a,b+3,4,4,color.darker(240));
            p.fillRect(a,b,4,4,r<3?color.lighter(125):color);
        }
    }
    p.fillRect(x-5,y,10,3,QColor("#0a1126"));
    p.fillRect(x-2,y,4,3,Qt::white);
}

#include "scenes.h"
void Arcade::paintEvent(QPaintEvent*){
    QPainter p(this);
    p.fillRect(rect(),QColor("#07152a"));
    p.setTransform(gameTransform());
    p.setClipRect(QRect(0,0,1024,600));
    const QColor navy("#070e21"),mint("#55f6c1"),amber("#ffd06a"),ink("#07152a"),
        pale("#ecf8ff"),blue("#80b1d3"),red("#ff617d");
    const QColor colors[]={QColor("#ff8c6e"),QColor("#ffca55"),QColor("#b189ff"),QColor("#42dbed")};
    auto text=[&](int x,int y,int w,int h,QString s,int size,QColor c,int align=Qt::AlignCenter){
        QFont f("DejaVu Sans");f.setBold(true);f.setPixelSize(size);
        p.setFont(f);p.setPen(c);p.drawText(QRect(x,y,w,h),align|Qt::AlignVCenter,s);
    };
    auto box=[&](int x,int y,int w,int h,QColor bg,QColor line){
        p.fillRect(x,y,w,h,bg);p.setPen(line);p.drawRect(x,y,w-1,h-1);
    };
    if(menu){
#include "chooser.h"
    }else{
    QLinearGradient sky(0,50,0,560);
    sky.setColorAt(0,navy);sky.setColorAt(.64,QColor("#102049"));sky.setColorAt(1,QColor("#25366a"));
    p.fillRect(0,0,1024,600,sky);
    for(int i=0;i<162;i++){
        int x=(i*719+17)%1024,y=64+(i*i*7+i*13)%463;
        int s=(i%13==0)?3:2;
        p.fillRect(x,y,s,s,i%6==0?blue:QColor("#304974"));
        if(i%31==0){p.fillRect(x-2,y,6,1,blue);p.fillRect(x,y-2,1,6,blue);}
    }
    if(g.mode==Game::Invaders){
    for(int i=0;i<128;i++){
        int h=14+int(24*std::pow(std::sin(i*.34),6)+30*std::pow(std::cos(i*.12),24));
        p.fillRect(i*8,552-h,6,h,QColor("#182c56"));
        p.fillRect(i*8,552-h,6,2,QColor("#2c5282"));
    }
    for(auto e:g.enemies){
        auto q=g.pos(e);
        glyph(p,int(q.x()),int(q.y()),e.row,(g.beatIndex+e.row)%2,colors[e.row]);
    }
    for(auto b:g.cover){
        p.fillRect(b,QColor("#239a8e"));p.fillRect(b.adjusted(0,0,0,-3),mint);
    }
    for(auto s:g.shots){
        p.fillRect(int(s.x)-3,int(s.y)-9,6,18,s.v<0?mint:red);
        p.fillRect(int(s.x)-1,int(s.y)-6,2,12,pale);
    }
    for(auto q:g.sparks){
        p.fillRect(int(q.x),int(q.y),5,5,colors[q.color]);
    }
    if(g.state!=Game::Lost&&(g.state!=Game::Playing||g.grace<=0||int(g.grace*10)%2==0)){
        p.save();p.translate(int(g.x),520);
        p.fillRect(-3,-21,6,19,pale);p.fillRect(-9,-10,18,20,mint);
        for(int i=0;i<4;i++)p.fillRect(-12-i*5,-4+i*4,24+i*10,6,mint);
        p.fillRect(-5,-5,10,11,ink);p.fillRect(-3,-4,6,6,pale);
        for(int i:{-20,13}){p.fillRect(i,10,7,5,amber);p.fillRect(i+2,15,3,4,red);}
        p.restore();
    }
    }else{
        Screens::scene(p,g);
        for(auto q:g.sparks)if(q.y>60&&q.y<546)p.fillRect(int(q.x),int(q.y),5,5,colors[q.color]);
        if(g.mode==Game::Night||g.mode==Game::Drift)
            text(19,97,200,28,QString("%1  %2%").arg(g.mode==Game::Night?"GAS":"THRUST").arg(int(g.throttle)),15,pale,Qt::AlignLeft);
    }
    p.fillRect(0,0,1024,59,ink);p.fillRect(0,58,1024,2,QColor("#244162"));
    text(19,4,205,50,title(g.mode),g.mode>=Game::Night?17:21,Screens::accent[g.mode],Qt::AlignLeft);
    auto stat=[&](int x,QString label,int v,int pad){
        text(x,4,124,18,label,12,blue,Qt::AlignLeft);
        text(x,19,124,35,QString("%1").arg(v,pad,10,QChar('0')),25,pale,Qt::AlignLeft);
    };
    stat(232,"SCORE",g.score,6);stat(397,"BEST",g.best,6);if(g.challenge)stat(551,"HITS / 30",g.hits,2);
    else stat(551,g.mode>=Game::Night?"STAGE":"WAVE",g.wave,2);
    text(657,4,100,18,"LIVES",12,blue,Qt::AlignLeft);
    for(int i=0;i<3;i++){
        int a=657+i*33;auto c=i<g.lives?mint:QColor("#2a415e");
        p.fillRect(a,39,24,7,c);p.fillRect(a+6,32,12,8,c);p.fillRect(a+10,26,4,10,c);
    }
    for(int i=0;i<2;i++){
        const auto r=control(i);
        box(r.x(),r.y(),r.width(),r.height(),QColor("#152d48"),QColor("#345978"));
        text(r.x(),r.y(),r.width(),r.height(),i?"GAMES":g.state==Game::Paused?"RESUME":"PAUSE",16,i?amber:pale);
    }
    p.fillRect(0,552,1024,48,ink);p.fillRect(0,552,1024,2,mint);
    if(ready){
        const auto r=firePad();
        p.fillRect(r,g.touchHeld?amber:mint);
        text(r.x(),r.y(),r.width(),r.height(),g.mode==Game::Night?"BRAKE":"FIRE",21,ink);
        QString tips="MOVE   ◀ ▶ / VFO A       FIRE   SPACE / XMIT       AUTO   HOLD XMIT       GAMES   ESC";
        if(g.mode==Game::Drift)tips="TURN   VFO / ◀ ▶       THRUST   FILTER / ↑ ↓       FIRE   XMIT / SPACE";
        if(g.mode==Game::Flux)tips="ROTATE   VFO / ◀ ▶        FIRE   XMIT / SPACE        DEFEND EVERY LANE";
        if(g.mode==Game::Night)tips="STEER   VFO / ◀ ▶       GAS   FILTER / ↑ ↓       BRAKE   XMIT / SPACE";
        if(g.mode==Game::Lunar){
            tips="SPEED   VFO / ◀ ▶      JUMP   RX ANT / ↑      FIRE   XMIT / SPACE";
            p.fillRect(jumpKey(),amber);text(855,548,169,52,"JUMP",21,ink);
        }
        if(g.panelAuto)tips=g.mode==Game::Night?"BRAKING     •     TAP XMIT TO RELEASE":"AUTO FIRE ON     •     TAP XMIT TO STOP";
        if(g.challenge&&g.state==Game::Playing)
            tips=QString("CHALLENGE   •   %1 / 30 HITS     +%2 PTS     %3").arg(g.hits).arg(g.bonus()).arg(g.panelAuto?"AUTO FIRE":"XMIT / SPACE");
        text(152,554,g.mode==Game::Lunar?703:872,44,tips,16,g.panelAuto?amber:pale);
    }else{
        text(0,554,1024,44,"GAMES    ESC",16,pale);
    }
    if(ready&&g.state==Game::Next&&(g.challenge||g.challengeDue())){
        const bool perfect=g.hits==Game::Total;
        box(174,167,676,264,ink,amber);
        text(180,186,664,44,g.challenge?(perfect?"PERFECT CLEAR!":"CHALLENGE RESULTS"):"CHALLENGE STAGE",33,amber);
        if(g.challenge){
            text(180,242,664,38,QString("%1 / %2 HITS     •     %3 PTS EACH").arg(g.hits).arg(Game::Total).arg(Game::HitPoints),21,pale);
            text(180,289,664,42,QString("+%1 POINTS").arg(g.bonus()),31,mint);
            text(180,337,664,28,perfect?"Includes the 3,000 point perfect bonus":"Clear all 30 for 3,000 extra points",17,blue);
            text(180,380,664,30,QString("NEXT   •   WAVE %1").arg(g.wave+1),18,pale);
        }else{
            text(180,246,664,38,"5 FLIGHTS     •     30 TARGETS     •     NO ENEMY FIRE",20,pale);
            text(180,300,664,40,"100 PER HIT     +3,000 FOR A PERFECT CLEAR",21,mint);
            text(180,365,664,32,"Fire with XMIT or Space",19,blue);
        }
    }else if(!ready||g.state!=Game::Playing){
        QString headline=!ready?note:g.state==Game::Ready?"K4 INVADERS!":g.state==Game::Paused?"PAUSED":
            g.state==Game::Next?"WAVE CLEAR":"SIGNAL LOST";
        QString hint=removing?"Please wait":!ready?"Tap GAMES to return to the menu":g.state==Game::Next?"Incoming wave "+QString::number(g.wave+1):
            g.state==Game::Lost?"Press SPACE or tap to retry":g.state==Game::Paused?"Press SPACE or tap to resume":"Press SPACE or tap to launch";
        box(218,290,588,107,ink,mint);p.fillRect(218,290,6,107,mint);p.fillRect(800,290,6,107,mint);
        text(225,297,574,55,headline,ready?37:23,ready?mint:amber);
        text(224,350,576,36,hint,19,pale);
    }
    }
    if(canRemove()){
        auto r=uninstallKey();
        box(r.x(),r.y(),r.width(),r.height(),ink,blue);
        text(r.x(),r.y(),r.width(),r.height(),"UNINSTALL",17,pale);
    }
    if(confirming){
        p.fillRect(0,0,1024,600,QColor(2,7,18,212));
        box(151,144,722,312,ink,amber);
        text(162,166,700,52,"Uninstall K4 GAMES?",30,amber);
        text(162,228,700,36,"This removes all six games and the Fn button.",21,pale);
        text(162,265,700,36,"Other apps will stay installed.",20,pale);
        text(162,301,700,36,"The radio service will restart. Stay in receive.",20,amber);
        for(int i:{0,1}){
            auto r=choice(i);
            box(r.x(),r.y(),r.width(),r.height(),i?QColor("#57243a"):QColor("#134041"),i?red:mint);
            text(r.x(),r.y(),r.width(),r.height(),i?"UNINSTALL":"CANCEL",21,i?pale:mint);
        }
    }
}
