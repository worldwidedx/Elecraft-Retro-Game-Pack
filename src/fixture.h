#pragma once
#include <QtCore/QDebug>
#include <cstdlib>
#include <dlfcn.h>
#define CHECK(x) do {if(!(x)){qCritical()<<"FAIL"<<#x;std::_Exit(4);}}while(0)
void Invaders::fixture(QPushButton *b){
    QTimer::singleShot(300,b,[this,b]{
        CHECK(b->isVisible());
        auto *right=b->window()->findChild<QWidget *>("b_FN_7");
        CHECK(right);
        CHECK(b->geometry()==right->geometry());
        CHECK(b->geometry().right()==b->parentWidget()->rect().right());
        CHECK(b->parentWidget()->childAt(b->geometry().center())==b);
        CHECK(b->text()=="K4 GAMES");
        CHECK(QFontMetrics(static_cast<InvadersKey*>(b)->labelFont()).horizontalAdvance(b->text())<=b->width()-6);
        CHECK(b->grab().save(qEnvironmentVariable("ART")+"/fn.png"));
        auto center=b->rect().center();
        for(auto type:{QEvent::MouseButtonPress,QEvent::MouseButtonRelease}){
            QMouseEvent event(type,center,b->mapToGlobal(center),Qt::LeftButton,
                type==QEvent::MouseButtonPress?Qt::LeftButton:Qt::NoButton,Qt::NoModifier);
            QApplication::sendEvent(b,&event);
        }
        CHECK(game && game->isVisible());
        CHECK(game->isWindow() && game->windowHandle()!=b->window()->windowHandle());
        CHECK(game->geometry()==QRect(b->window()->mapToGlobal(QPoint()),b->window()->size()));
        auto &g=game->g;
        CHECK(game->size()==QSize(1024,600));
        const QRect safe(22,36,980,540);
        CHECK(game->gameTransform().mapRect(QRect(0,0,1024,600))==safe);
        for(int i:{0,1}){
            auto bounds=game->gameTransform().mapRect(game->control(i));
            CHECK(safe.contains(bounds)&&bounds.height()>=44);
        }
        auto tap=[&](QPoint pt){
            QMouseEvent e(QEvent::MouseButtonPress,pt,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(game,&e);
        };
        auto key=[&](int k,bool down){
            QKeyEvent e(down?QEvent::KeyPress:QEvent::KeyRelease,k,Qt::NoModifier);
            QApplication::sendEvent(game,&e);
        };
        CHECK(game->grab().save(qEnvironmentVariable("ART")+"/ready.png"));
        auto hit=[&](QRect r){tap(game->gameTransform().map(r.center()));};
        for(auto rect:{game->retryKey(),game->musicKey(),game->uninstallKey(),game->choice(0),game->choice(1),game->jumpKey(),game->firePad()})
            CHECK(safe.contains(game->gameTransform().mapRect(rect)));
        for(int i=0;i<6;++i)CHECK(safe.contains(game->gameTransform().mapRect(game->tile(i))));
        game->stop("TX TEST is off");
        hit(game->tile(1));key(Qt::Key_Space,true);
        CHECK(game->panel(124,127)&&game->failed&&!game->ready&&game->menu);
        CHECK(game->grab().save(qEnvironmentVariable("ART")+"/blocked.png"));
        hit(game->retryKey());CHECK(!game->failed&&!game->ready&&game->menu);
        game->stop("DVR busy");key(Qt::Key_R,true);CHECK(!game->failed&&!game->ready);
        game->ready=true;
        hit(game->musicKey());CHECK(!game->music);
        key(Qt::Key_M,true);CHECK(game->music);
        hit(game->uninstallKey());CHECK(game->confirming);
        CHECK(game->grab().save(qEnvironmentVariable("ART")+"/uninstall.png"));
        key(Qt::Key_Space,true);key(Qt::Key_Return,true);
        CHECK(game->panel(123,127)&&game->confirming&&!game->removing&&g.state==Game::Ready);
        hit(game->choice(0));CHECK(!game->confirming&&!game->removing);
        hit(game->uninstallKey());key(Qt::Key_Escape,true);
        CHECK(!game->confirming&&!game->leaving);
        auto send=reinterpret_cast<bool(*)(int,int,int)>(dlsym(RTLD_DEFAULT,"simulate"));
        auto rxAnt=[&](bool hold){
            CHECK(send&&send(0x91,hold?127:126,hold?29:70));
            QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
        };
        CHECK(game->menu&&game->canRemove());
        CHECK(game->panel(104,22)&&game->selection==1);
        CHECK(game->panel(124,127)&&g.mode==Game::Galactic&&!game->menu);
        for(int wave:{2,6,10}){
            g.start(Game::Galactic,0);g.wave=wave;g.targets.clear();g.tick(.01);
            CHECK(g.state==Game::Next&&g.challengeDue());
            CHECK(game->grab().save(qEnvironmentVariable("ART")+"/bonus-intro.png"));
            for(int j=0;j<235;j++)g.tick(.01);
            CHECK(game->track()=='C');
            CHECK(g.challenge&&g.wave==wave&&g.targets.size()==30);
            g.pause();double stamp=g.t;g.tick(.01);CHECK(g.t==stamp);g.fire();
            for(int j=0;j<2250&&g.state==Game::Playing;j++){
                CHECK(g.rounds.isEmpty());
                if(j==175&&wave==2)CHECK(game->grab().save(qEnvironmentVariable("ART")+"/bonus-play.png"));
                if(wave!=2)for(auto a:g.targets){
                    if(a.age>.55&&a.y>90&&(wave==6||a.kind%2==0))
                        g.rounds.append(Game::Object{a.x,a.y+6,0,-610});
                }
                g.tick(.01);
            }
            CHECK(g.lives==3&&g.state==Game::Next&&g.challenge);
            CHECK(game->track()==(wave==6?'P':'R'));
            CHECK(g.hits==(wave==2?0:wave==6?30:15));
            CHECK(g.score==(wave==2?0:wave==6?6000:1500)&&g.best==g.score);
            if(wave==6)CHECK(game->grab().save(qEnvironmentVariable("ART")+"/bonus-results.png"));
            for(int j=0;j<410;j++)g.tick(.01);
            CHECK(!g.challenge&&g.wave==wave+1&&g.state==Game::Playing&&g.targets.size()==28);
        }
        g.start(Game::Galactic,0);
        key(Qt::Key_Escape,true);
        for(int id=1;id<6;id++){
            hit(game->tile(id));
            CHECK(!game->menu&&g.mode==id&&g.state==Game::Playing&&!game->canRemove());
            CHECK(game->track()=="-GT-NL"[id]);
            game->toggleMusic();CHECK(game->track()=='-');game->toggleMusic();
            if(id==Game::Drift){
                CHECK(send(0x80,0,2));QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
                CHECK(g.throttle==10);
                CHECK(send(0x83,127,126));QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
                CHECK(g.throttle==0);
            }
            if(id==Game::Lunar){
                rxAnt(false);CHECK(g.vy<0);
                for(int j=0;j<95;j++)g.tick(.01);
                rxAnt(true);CHECK(g.vy<0);
                g.pause();rxAnt(false);rxAnt(true);CHECK(g.state==Game::Paused);g.fire();
            }
            for(int j=0;j<245;j++)g.tick(.01);
            key(Qt::Key_Space,true);g.tick(.01);key(Qt::Key_Space,false);
            CHECK(game->grab().save(qEnvironmentVariable("ART")+"/game"+QString::number(id)+".png"));
            hit(game->control(1));CHECK(game->menu);
        }
        Game check;
        check.start(Game::Galactic,0);
        check.targets={Game::Object{512,120,0,0,3,2}};
        check.rounds={Game::Object{512,116,0,-600}};
        check.tick(.01);CHECK(check.twin>0&&check.score==80&&check.state==Game::Next);
        for(int i=0;i<140;i++)check.tick(.01);
        CHECK(check.wave==2&&check.targets.size()==28);
        check.start(Game::Flux,0);check.move(-44);CHECK(check.lane()==15);
        check.targets={Game::Object{15,.98,0,.1}};check.fire();check.tick(.01);
        CHECK(check.score==115&&check.targets.isEmpty());
        check.start(Game::Drift,0);check.adjust(100);check.tick(.01);
        CHECK(check.vy<0);check.adjust(-100);double coast=check.vy;
        check.tick(.01);CHECK(check.vy==coast);
        check.targets={Game::Object{512,240,0,0,3}};check.fire();
        for(int i=0;i<9;i++)check.tick(.01);
        CHECK(check.targets.size()==2&&check.score==50);
        check.start(Game::Night,0);check.fire();CHECK(check.roadSpeed<65);
        check.grace=0;check.x=1;check.tick(.01);CHECK(check.lives==2);
        check.travel=3200;check.tick(.01);CHECK(check.state==Game::Next);
        check.start(Game::Lunar,0);check.fire();CHECK(check.rounds.size()==2);
        check.jump();for(int i=0;i<40;i++)check.tick(.01);
        check.grace=0;check.targets={Game::Object{151,470}};
        check.tick(.01);CHECK(check.lives==3);
        check.y=470;check.vy=0;check.tick(.01);CHECK(check.lives==2);
        for(int i=0;i<6;i++){
            check.start(i,0);
            for(int j=0;j<6000;j++){
                if(j%30==0)check.move((j%120==0?-1:1)*40);
                if(j%115==0)check.jump();
                check.held=true;check.tick(.01);
                if(check.state==Game::Lost)check.fire();
                CHECK(check.targets.size()<200&&check.rounds.size()<200&&std::isfinite(check.x));
            }
        }
        qWarning()<<"Filter capture done";
        key(Qt::Key_Right,true);CHECK(!game->selection);

        key(Qt::Key_Space,true);key(Qt::Key_Space,false);
        CHECK(g.state==Game::Playing);
        tap(QPoint(936,12));CHECK(game&&game->isVisible()&&g.state==Game::Playing);
        tap(QPoint(830,62));CHECK(g.state==Game::Paused);
        tap(QPoint(830,62));CHECK(g.state==Game::Playing);
        key(Qt::Key_Left,true);g.tick(.05);CHECK(g.x<512);
        key(Qt::Key_Left,false);double x=g.x;g.tick(.05);CHECK(g.x==x);
        key(Qt::Key_Right,true);g.tick(.05);key(Qt::Key_Right,false);CHECK(g.x==512);
        CHECK(send&&send(0x8c,0,30));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
        qWarning()<<"VFO test"<<g.x;
        CHECK(g.x>512);
        g.x=935;
        CHECK(send(0x91,127,4));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
        CHECK(g.panelAuto&&g.shots.size()==1);
        for(int i=0;i<38;i++)g.tick(.01);
        CHECK(g.shots.size()==3);
        CHECK(game->grab().save(qEnvironmentVariable("ART")+"/auto.png"));
        CHECK(send(0x91,126,30));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
        CHECK(!g.panelAuto&&g.shots.size()==3);
        g.shots.clear();g.tick(.2);CHECK(g.shots.isEmpty());
        g.x=555.5;
        CHECK(send(0x91,126,30));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
        CHECK(g.shots.size()==1);
        CHECK(send(0x8f,127,98));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
        CHECK(g.x==512);
        CHECK(!game->panel(105,0));
        g.shots.clear();g.incoming=3;g.x=935;g.tick(.2);
        CHECK(!game->panel(74,127)&&!game->panel(75,127));
        tap(QPoint(87,552));
        CHECK(g.touchHeld&&g.shots.size()==1);
        for(int i=0;i<38;i++)g.tick(.01);
        CHECK(g.shots.size()==3);
        QMouseEvent up(QEvent::MouseButtonRelease,QPoint(87,552),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
        QApplication::sendEvent(game,&up);
        CHECK(!g.touchHeld);g.shots.clear();g.tick(.2);CHECK(g.shots.isEmpty());
        Game pace;
        pace.fire();pace.gx=347;pace.tick(.01);
        CHECK(pace.dir==-1&&pace.gy==118&&pace.speed()>48.);
        double step=pace.speed()-48.;
        for(int i=2;i<=9;i++){
            double before=pace.speed();pace.descend();
            CHECK(pace.speed()-before>step);
            step=pace.speed()-before;
        }
        CHECK(pace.speed()>163.&&pace.speed()<164.);
        pace.enemies.resize(27);
        CHECK(pace.speed()>164.);
        double retained=pace.speed();pace.descend();CHECK(pace.speed()==retained);
        pace.enemies.resize(1);
        CHECK(pace.speed()>465.);
        pace.resetWave();
        pace.enemies.resize(9);
        double high=pace.speed();pace.descend();CHECK(pace.speed()==high);
        for(int j=0;j<20;j++)pace.descend();
        CHECK(std::abs(pace.speed()-high-120.)<.001);
        pace.resetWave();
        double previous=0;
        while(!pace.enemies.isEmpty()){
            CHECK(pace.speed()>previous);
            previous=pace.speed();
            pace.enemies.removeLast();
        }
        CHECK(previous>350&&previous<360);
        pace.resetWave();CHECK(pace.speed()==48.);
        QByteArray march;
        pace.sound=[&](char c){if(c>='0'&&c<='3')march+=c;};
        pace.fire();
        for(int j=0;j<200;j++)pace.tick(.01);
        CHECK(march.startsWith("0123"));
        int slow=march.size();march.clear();pace.enemies.resize(1);
        for(int j=0;j<200;j++)pace.tick(.01);
        CHECK(march.size()>=2*slow);
        pace.pause();march.clear();pace.tick(1);CHECK(march.isEmpty());
        g.shots.clear();g.incoming=2;g.x=935;g.tick(.2);key(Qt::Key_Space,true);
        for(int i=0;i<28;i++)g.tick(.01);
        CHECK(g.shots.size()==2);key(Qt::Key_Space,false);
        g.grace=0;
        CHECK(game->grab().save(qEnvironmentVariable("ART")+"/playing.png"));
        CHECK(game->panel(123,127)&&g.panelAuto);
        key(Qt::Key_P,true);CHECK(g.state==Game::Paused&&!g.panelAuto);
        CHECK(game->panel(123,127)&&!g.panelAuto);
        key(Qt::Key_P,true);CHECK(g.state==Game::Playing);
        g.shots.clear();g.enemies.resize(1);
        auto e=g.pos(g.enemies.first());g.shots.append(Game::Bolt{e.x(),e.y(),-565});
        g.tick(.01);CHECK(g.state==Game::Next&&g.score==100);
        for(int i=0;i<120;i++)g.tick(.01);
        CHECK(g.wave==2&&g.state==Game::Playing);
        g.lives=1;g.grace=0;g.shots.append(Game::Bolt{g.x,520,180});
        g.tick(.01);CHECK(g.state==Game::Lost);g.tick(.8);g.fire();
        CHECK(g.wave==1&&g.lives==3&&g.best==100);
        CHECK(!game->canRemove());
        game->back();CHECK(game->records[0]==100);game->stop("Audio offline");hit(game->uninstallKey());CHECK(game->confirming);
        hit(game->choice(1));CHECK(game->removing&&!game->confirming);
        game->removalFailed();
        tap(QPoint(936,62));
        QTimer::singleShot(100,b,[this,send]{
            CHECK(!game);
            qWarning()<<"Panel restored";
            CHECK(send(0x80,0,2));
            QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
            CHECK(send(0x91,126,70));
            QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
            CHECK(send(0x91,127,29));
            QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
            CHECK(!game);qWarning()<<"K4 INVADERS PASS";std::_Exit(0);
        });
    });
}
