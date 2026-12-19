p.fillRect(0,0,1024,600,ink);
text(10,0,310,61,"K4 GAMES",37,mint,Qt::AlignLeft);
for(int i=0;i<6;i++)p.fillRect(256+23*i,20,15,23,Screens::accent[i]);
text(400,0,273,61,"SELECT A GAME",18,blue);
auto m=musicKey();
box(m.x(),m.y(),m.width(),m.height(),ink,music?mint:blue);
text(m.x(),m.y(),m.width(),m.height(),music?"MUSIC ON":"MUSIC OFF",17,music?mint:blue);
auto exit=control(1);box(exit.x(),exit.y(),exit.width(),exit.height(),ink,amber);
text(exit.x(),exit.y(),exit.width(),exit.height(),"EXIT",17,amber);
for(int i=0;i<6;i++){
    auto r=tile(i);auto c=Screens::accent[i];
    p.fillRect(r,selection==i?QColor("#19324c"):QColor("#0e2039"));
    Screens::preview(p,i,r);
    int x=r.x(),y=r.y();
    p.fillRect(x,y+145,r.width(),3,c);
    text(x+14,y+151,302,34,title(i),23,c,Qt::AlignLeft);
    text(x+15,y+184,205,23,QString("BEST   %1").arg(records[i],6,10,QChar('0')),14,blue,Qt::AlignLeft);
    if(i==selection&&ready)text(x+207,y+179,102,31,"PLAY  ▶",16,pale,Qt::AlignRight);
    p.setBrush(Qt::NoBrush);p.setPen(QPen(i==selection?mint:QColor("#253c5a"),i==selection?4:1));p.drawRect(r.adjusted(1,1,-1,-1));
}
if(failed&&!confirming&&!removing&&!leaving){
    p.fillRect(0,66,1024,474,QColor(2,7,18,215));
    box(117,152,790,286,ink,amber);
    text(130,177,764,50,"PLAY UNAVAILABLE",31,amber);
    text(130,235,764,40,QFontMetrics(p.font()).elidedText(note,Qt::ElideRight,730),23,pale);
    text(130,282,764,42,note=="TX TEST is off"?
         "Exit and enable TX TEST before reopening K4 GAMES.":
         "Check receive mode, TX TEST and DVR slot 8, then retry.",19,blue);
    auto r=retryKey();
    box(r.x(),r.y(),r.width(),r.height(),QColor("#134041"),mint);
    text(r.x(),r.y(),r.width(),r.height(),"RETRY",21,mint);
}
text(10,544,820,54,failed&&!removing&&!leaving?"R   RETRY      •      ESC   EXIT      •      LEAVE XMIT AND PTT UNTOUCHED":ready?"TAP TO PLAY      •      VFO / ARROWS   SELECT      •      XMIT / SPACE   PLAY":note,17,ready?pale:amber,Qt::AlignLeft);
