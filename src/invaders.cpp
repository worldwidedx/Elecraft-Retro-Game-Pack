#include <QtWidgets/QApplication>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QStylePainter>
#include <QtWidgets/QStyleOptionButton>
#include <QtGui/QGenericPlugin>
#include <QtGui/QPainter>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtCore/QProcess>
#include <QtCore/QElapsedTimer>
#include <QtCore/QCryptographicHash>
#include <QtCore/QFile>
#include <QtCore/QTimer>
#include <QtCore/QPointer>
#include <QtCore/private/qobject_p.h>
#include <cstring>
#include "fnapp.h"
#include "game.h"
#ifndef INVADERS_TEST
#include "removal.h"
#endif

class InvadersKey final : public QPushButton {
    QPointer<QWidget> factory;
    QPointer<QWidget> rightKey;
    // The shared host reapplies sequential geometry whenever Fn opens.
    void alignRight(){
        if(rightKey && geometry()!=rightKey->geometry())
            setGeometry(rightKey->geometry());
    }
    bool eventFilter(QObject *source,QEvent *e) override{
        if(source==rightKey && (e->type()==QEvent::Move || e->type()==QEvent::Resize))
            alignRight();
        return QPushButton::eventFilter(source,e);
    }
    void scheduleAlignment(){
        QTimer::singleShot(0,this,[this]{alignRight();});
    }
    void moveEvent(QMoveEvent *e) override{
        QPushButton::moveEvent(e);
        if(rightKey && geometry()!=rightKey->geometry())scheduleAlignment();
    }
    void showEvent(QShowEvent *e) override{
        QPushButton::showEvent(e);
        alignRight();
    }
public:
    InvadersKey(QWidget *row,QWidget *key,QWidget *fn)
        : QPushButton(QStringLiteral("K4 GAMES"),row),factory(key){
        rightKey=fn->findChild<QWidget *>("b_FN_7");
        if(rightKey)rightKey->installEventFilter(this);
        setObjectName("k4InvadersAction");
        setFocusPolicy(Qt::NoFocus);
        setFont(key->font());
        setStyleSheet(key->styleSheet());
    }
    QFont labelFont() const {
        QFont f=factory->property("actionFont").value<QFont>();
        f.setWeight(f.resolve(factory->font()).weight());
        const int available=width()-6;
        const int advance=QFontMetrics(f).horizontalAdvance(text());
        if(advance>available && advance>0){
            int px=qMax(12,QFontInfo(f).pixelSize()*available/advance);
            f.setPixelSize(px);
            while(px>12 && QFontMetrics(f).horizontalAdvance(text())>available)
                f.setPixelSize(--px);
        }
        return f;
    }
    void paintEvent(QPaintEvent *e) override{
        if(!factory){QPushButton::paintEvent(e);return;}
        QStyleOptionButton face;
        initStyleOption(&face);
        face.text.clear();
        QStylePainter painter(this);
        painter.drawControl(QStyle::CE_PushButton,face);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(factory->property("actionColor").value<QColor>());
        painter.setFont(labelFont());
        painter.drawText(rect(),Qt::AlignCenter|Qt::TextSingleLine,text());
    }
};

// R40 RtMidi queues a Qt functor to FrontPanel. Read only that specific
// functor, before Qt dispatches it. Never call into the executable.
static bool panelAction(QObject *receiver,QEvent *event,int &action,int &delta){
    if(event->type()!=QEvent::MetaCall || std::strcmp(receiver->metaObject()->className(),"FrontPanel"))return false;
    const auto *call=dynamic_cast<QMetaCallEvent*>(event);
    if(!call)return false;
    const char *slot=nullptr;
    std::memcpy(&slot,reinterpret_cast<const char*>(call)+sizeof(QAbstractMetaCallEvent),sizeof slot);
    if(!slot)return false;
    quintptr impl=0;
    std::memcpy(&impl,slot+8,8);
    if(impl+0xd8d180-0xac440!=quintptr(receiver->metaObject()))return false;
    QObject *target=nullptr;
    std::memcpy(&target,slot+16,8);
    if(target!=receiver)return false;
    std::memcpy(&action,slot+24,4);
    std::memcpy(&delta,slot+28,4);
    return true;
}

static bool r40(){
    QFile f(QCoreApplication::applicationFilePath());
    QCryptographicHash hash(QCryptographicHash::Sha256);
    return sizeof(void*)==8 && QByteArray(qVersion())=="5.14.2" && f.open(QIODevice::ReadOnly)
        && hash.addData(&f) && hash.result().toHex()=="1ed58870cea82dad845b272b67f3a579cb43d32bf2768617c9627125c441697d";
}

class Arcade final:public QWidget {
public:
    Game g;
    bool music=true;
    char currentTrack='-';
    static QRect musicKey(){return QRect(690,4,198,51);}
    void toggleMusic(){music=!music;update();}
    char track() const{
        if(!music||!ready||menu)return '-';
        if(g.challenge&&g.state==Game::Next)return g.hits==Game::Total?'P':'R';
        if(g.state!=Game::Playing)return '-';
        if(g.challenge)return 'C';
        return "-GT-NL"[g.mode];
    }
    bool menu=true,lastConfirm=false,lastReady=false;
    int lastSelection=-1;
    QString lastNote;
    int selection=0,records[6]={},dial=0;
    static QRect tile(int n){return QRect(10+(n%3)*338,75+(n/3)*231,327,216);}
    static QString title(int n){
        static const char *names[]={"K4 INVADERS!","K4 GALACTIC!","K4 TEMPEST!","K4 ASTEROIDS!","K4 NIGHT DRIVER","K4 MOON PATROL"};
        return names[n];
    }
    void launch(int n){
        if(!ready||!menu||confirming||removing)return;
        selection=n;menu=false;dial=0;carry=0;g.start(n,records[n]);update();
    }
    void back(){
        if(menu){leave();return;}
        records[selection]=g.best;
        g.pause();menu=true;dial=0;update();
    }
    static QRect jumpKey(){return QRect(855,548,169,52);}

    QProcess audio;
    QProcess remover;
    bool confirming=false,removing=false;
    QByteArray pluginHash;
    static QRect uninstallKey(){return QRect(848,548,176,52);}
    static QRect choice(int i){return QRect(267+i*264,351,226,64);}
    bool canRemove()const{return menu&&!leaving&&!removing&&(failed||ready);}
    void removalFailed(){
        removing=false;failed=true;ready=false;note="Removal stopped. Check radio and DVR";
        update();
    }
    void launchRemoval(){
#ifndef INVADERS_TEST
        if(pluginHash.size()!=64){removalFailed();return;}
        remover.start("/usr/bin/systemd-run",QStringList{"--quiet","--wait","--collect","--pipe",
            "--unit=k4-invaders-remove","/usr/bin/python3","-I","-B","-c",
            "import base64,sys;exec(base64.b64decode(sys.argv.pop()))",
            QString::fromLatin1(pluginHash),QString::fromLatin1(removal)});
#endif
    }
    void confirmRemoval(){
        confirming=false;removing=true;ready=false;note="Removing K4 GAMES";
        if(audio.state()==QProcess::Running){
            audio.write("q",1);audio.closeWriteChannel();
            QTimer::singleShot(3000,this,[this]{
                if(removing&&audio.state()!=QProcess::NotRunning)removalFailed();
            });
        }else if(audio.state()==QProcess::NotRunning)launchRemoval();
        else removalFailed();
    }
    QTimer timer;
    QElapsedTimer time,reply,heart;
    bool ready=false,leaving=false,failed=false;
    QString note="Checking RX, TX TEST and sound";
    double carry=0;
    // KUI composites its GL meters and waterfall above ordinary child widgets.
    // Use a separate transient surface, as the K4 FT8 page does.
    void position(){
        if(auto *panel=parentWidget()){
            const QRect bounds(panel->mapToGlobal(QPoint()),panel->size());
            if(geometry()!=bounds)setGeometry(bounds);
        }
    }
    Arcade(QWidget *parent):QWidget(parent,Qt::Tool|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint){
        setObjectName("k4InvadersGame");position();
        setAttribute(Qt::WA_OpaquePaintEvent);
        setFocusPolicy(Qt::StrongFocus);
        setAttribute(Qt::WA_DeleteOnClose);
        qApp->installEventFilter(this);
        time.start();reply.start();heart.start();
        g.sound=[this](char code){
            if(!music&&code>='0'&&code<='3')return;
            if(ready&&audio.state()==QProcess::Running)audio.write(&code,1); };
        connect(&timer,&QTimer::timeout,this,[this]{
            double dt=std::min(.08,time.restart()*.001);
#ifndef INVADERS_TEST
            if(reply.elapsed()>(ready?950:3000)&&!leaving&&!failed&&!removing)stop("Audio offline");
            if(ready&&heart.elapsed()>300){audio.write("!",1);heart.restart();}
#endif
            if(ready&&!menu){carry+=dt;while(carry>=.01){g.tick(.01);carry-=.01;}}
            if(track()!=currentTrack){
                currentTrack=track();
                if(audio.state()==QProcess::Running)audio.write(&currentTrack,1);
            }
            // The selector has no animation. Repaint it only when something changes.
            if(!menu||lastSelection!=selection||lastConfirm!=confirming||lastReady!=ready||lastNote!=note){
                lastSelection=selection;lastConfirm=confirming;lastReady=ready;lastNote=note;
                update();
            }
        });
        timer.setTimerType(Qt::PreciseTimer);timer.start(25);
#ifdef INVADERS_TEST
        ready=true;
#else
        QFile plugin("/opt/k4-invaders/plugins/generic/libk4invaders.so");
        if(plugin.open(QIODevice::ReadOnly))
            pluginHash=QCryptographicHash::hash(plugin.readAll(),QCryptographicHash::Sha256).toHex();
        connect(&remover,&QProcess::errorOccurred,this,[this]{removalFailed();});
        connect(&remover,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),this,
            [this](int code,QProcess::ExitStatus status){
                if(code||status!=QProcess::NormalExit)removalFailed();
                else QTimer::singleShot(5000,this,&QWidget::close);
            });
        connect(&audio,&QProcess::readyReadStandardOutput,this,[this]{
            while(audio.canReadLine()){
                auto line=audio.readLine().trimmed();
                if(leaving||failed||removing)continue;
                if(line=="ready"||line=="ok"){ready=true;reply.restart();}
                else if(line.startsWith("stop "))stop(QString::fromUtf8(line.mid(5)));
            }
        });
        connect(&audio,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),this,[this]{
            if(removing)launchRemoval();
            else if(leaving)close();else stop("Audio worker stopped");
        });
        connect(&audio,&QProcess::errorOccurred,this,[this]{if(!leaving)stop("Cannot start audio");});
        audio.start("/usr/bin/python3",QStringList{"-B","-u","/opt/k4-invaders/effects.py"});
#endif
    }
    ~Arcade() override{
        qApp->removeEventFilter(this);
        audio.disconnect(this);
        if(audio.state()!=QProcess::NotRunning){audio.closeWriteChannel();audio.waitForFinished(950);}
    }
    void stop(QString why){
        if(failed)return;
        failed=true;g.pause();ready=false;note=why;reply.restart();
        if(audio.state()==QProcess::Running)audio.write("q",1);
    }
    void leave(){
        if(leaving)return;
        leaving=true;ready=false;note="Returning to radio";
        if(audio.state()==QProcess::Running){
            audio.write("q",1);audio.closeWriteChannel();
            QTimer::singleShot(1200,this,&QWidget::close);
        }else close();
    }
    bool panel(int action,int value){
        bool active=ready&&!confirming&&!removing&&!leaving;
        if(action==104){
            if(active&&menu){
                dial+=qBound(-100,value,100);
                if(std::abs(dial)>=12){selection=(selection+(dial>0?1:5))%6;dial=0;}
            }else if(active)g.move(qBound(-400,value,400)*1.45);
            return true;
        }
        if(action==123||action==124){
            if(active&&menu){if(action==124)launch(selection);}
            else if(active)g.xmit(action==123);
            return true;
        }
        if(!menu&&g.mode==Game::Lunar&&(action==90||action==91)){
            if(active)g.jump();
            return true;
        }
        if(!menu&&(g.mode==Game::Drift||g.mode==Game::Night)&&action==20){
            if(active)g.adjust(value*5.);
            return true;
        }
        return false;
    }
    bool eventFilter(QObject *obj,QEvent *e) override{
        if(!isVisible())return false;
        if(obj==parentWidget()&&(e->type()==QEvent::Move||e->type()==QEvent::Resize))position();
        int a=0,d=0;
        if(panelAction(obj,e,a,d))return panel(a,d);
        if(e->type()==QEvent::ApplicationDeactivate||(obj==this&&e->type()==QEvent::WindowDeactivate))g.pause();
        if(e->type()!=QEvent::KeyPress&&e->type()!=QEvent::KeyRelease&&e->type()!=QEvent::ShortcutOverride)return false;
        auto k=static_cast<QKeyEvent*>(e);
        bool down=e->type()==QEvent::KeyPress;
        e->accept();
        if(k->isAutoRepeat()||e->type()==QEvent::ShortcutOverride)return true;
        if(removing)return true;
        if(confirming){
            if(k->key()==Qt::Key_Escape&&down)confirming=false;
            return true;
        }
        if(k->key()==Qt::Key_Escape&&down){back();return true;}
        if(!ready)return true;
        if(menu){
            if(!down)return true;
            switch(k->key()){
            case Qt::Key_M:toggleMusic();break;
            case Qt::Key_Left:selection=(selection+5)%6;break;
            case Qt::Key_Right:selection=(selection+1)%6;break;
            case Qt::Key_Up:case Qt::Key_Down:selection=(selection+3)%6;break;
            case Qt::Key_Return:case Qt::Key_Enter:case Qt::Key_Space:launch(selection);break;
            }
            return true;
        }
        switch(k->key()){
        case Qt::Key_8:case Qt::Key_Up:g.up=down;if(down)g.jump();break;
        case Qt::Key_Down:g.down=down;break;
        case Qt::Key_Left:g.left=down;break;
        case Qt::Key_Right:g.right=down;break;
        case Qt::Key_0:case Qt::Key_Space:
            if(down){bool playing=g.state==Game::Playing;g.fire();g.held=playing;}
            else g.held=false;
            break;
        case Qt::Key_P:if(down){if(g.state==Game::Paused)g.fire();else g.pause();}break;
        }
        return true;
    }
    // Keep the visible HUD and all hit targets inside the physical LCD bezel.
    QTransform gameTransform() const{
        QTransform t;
        t.scale(width()/1024.,height()/600.);
        t.translate(22,36);
        t.scale(980./1024.,540./600.);
        return t;
    }
    static QRect control(int i){return QRect(794+i*113,4,102,51);}
    static QRect firePad(){return QRect(0,548,152,52);}
    void mouseReleaseEvent(QMouseEvent *) override{g.touchHeld=false;}
    void mousePressEvent(QMouseEvent *event) override{
        const auto pt=gameTransform().inverted().map(event->pos());
        if(!QRect(0,0,1024,600).contains(pt))return;
        if(removing||event->button()!=Qt::LeftButton)return;
        if(confirming){
            if(choice(0).contains(pt))confirming=false;
            else if(choice(1).contains(pt))confirmRemoval();
            return;
        }
        if(canRemove()&&uninstallKey().contains(pt)){confirming=true;return;}
        if(control(1).contains(pt)){back();return;}
        if(menu){
            if(musicKey().contains(pt)){toggleMusic();return;}
            for(int i=0;i<6;i++)if(tile(i).contains(pt))launch(i);
            return;
        }
        if(g.mode==Game::Lunar&&jumpKey().contains(pt)){if(ready)g.jump();return;}
        if(!ready)return;
        if(firePad().contains(pt)){
            g.panelAuto=false;
            g.touchHeld=g.state==Game::Playing;
            g.fire();
        }else if(control(0).contains(pt)){
            if(g.state==Game::Playing)g.pause();
            else if(g.state==Game::Paused)g.fire();
        }else if(pt.y()>=60 && pt.y()<552)g.fire();
    }
    void paintEvent(QPaintEvent*) override;
};

#include "paint.h"

class Invaders final: public QGenericPlugin, public K4FnApp {
    Q_OBJECT
    Q_INTERFACES(K4FnApp)
    Q_PLUGIN_METADATA(IID QGenericPluginFactoryInterface_iid FILE "invaders.json")
    QPointer<Arcade> game;
public:
#ifdef INVADERS_TEST
    Invaders(){
        auto *t=new QTimer(this);
        connect(t,&QTimer::timeout,this,[t]{
            for(auto w:qApp->allWidgets())if(w->objectName()=="b_FN"&&w->isVisible()&&w->isEnabled()){
                auto pt=w->rect().center();
                for(auto type:{QEvent::MouseButtonPress,QEvent::MouseButtonRelease}){
                    QMouseEvent e(type,pt,w->mapToGlobal(pt),Qt::LeftButton,
                        type==QEvent::MouseButtonPress?Qt::LeftButton:Qt::NoButton,Qt::NoModifier);
                    QApplication::sendEvent(w,&e);
                }
                t->stop();break;
            }
        });
        t->start(400);
    }
#endif
    QObject *create(const QString &,const QString &) override{return nullptr;}
    QWidget *createButton(QWidget *fn,QWidget *row,QWidget *key,int) override{
        if(QCoreApplication::arguments().contains("PAN")||!r40())return nullptr;
        auto *b=new InvadersKey(row,key,fn);
        connect(b,&QPushButton::clicked,this,[this,b]{
            if(!game){
                game=new Arcade(b->window());
                connect(game.data(),&QObject::destroyed,b,[b]{b->window()->activateWindow();});
            }
            game->position();game->show();game->raise();game->activateWindow();game->setFocus();
        });
#ifdef INVADERS_TEST
        fixture(b);
#endif
        return b;
    }
#ifdef INVADERS_TEST
    void fixture(QPushButton*);
#endif
};

#ifdef INVADERS_TEST
#include "fixture.h"
#endif
#include "invaders.moc"
