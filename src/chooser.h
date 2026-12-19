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
    if(i==selection)text(x+207,y+179,102,31,"PLAY  ▶",16,pale,Qt::AlignRight);
    p.setBrush(Qt::NoBrush);p.setPen(QPen(i==selection?mint:QColor("#253c5a"),i==selection?4:1));p.drawRect(r.adjusted(1,1,-1,-1));
}
text(10,544,820,54,ready?"TAP TO PLAY      •      VFO / ARROWS   SELECT      •      XMIT / SPACE   PLAY":note,17,ready?pale:amber,Qt::AlignLeft);
