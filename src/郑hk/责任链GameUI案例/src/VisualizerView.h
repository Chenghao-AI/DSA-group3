// 仅负责绘制。物品小图、人物和地面均为下列 C++ 图元，无外部素材依赖。
// PNG 导出只保留游戏画面，方便在 PPT 中并排比较；调用记录在程序右侧。
void pixelSprite(Graphics& g,const std::vector<std::string>& rows,float x,float y,float scale,
                 const std::vector<Color>& palette) {
    for(std::size_t r=0;r<rows.size();++r) for(std::size_t c=0;c<rows[r].size();++c) {
        int value=rows[r][c]-'0';
        if(value>0) box(g,x+c*scale,y+r*scale,scale,scale,palette[value-1]);
    }
}
void item(Graphics& g,int index,float x,float y,float scale=5) {
    const std::vector<std::vector<std::string>> sprites={
        {"0000000110","0000001221","0000012231","0000122310","0101223100","0112231000","0013310000","0011331000","0110011000","1100000000"},
        {"0011111100","0122222210","1223333221","1232332321","1232332321","1233333321","0123333210","0012332100","0001221000","0000110000"},
        {"0001111000","0001221000","0001331000","0013333100","0133343310","1233444321","1234444321","1234444321","0122222210","0011111100"},
        {"0000111000","0001222100","0001212100","0001222100","0000111000","0000010000","0000011100","0000010000","0000011100","0000010000"},
        {"0000011000","0000121000","0001221000","0012021000","0120021000","0120021000","0012021000","0001221000","0000121000","0000011000"},
        {"0001110000","0012221000","0123322100","1223333210","1233333210","1233332210","0122222100","0011111000","0000000000","0000000000"}
    };
    std::vector<Color> colors{Color(48,41,37),Color(149,125,84),Color(198,208,206),Color(164,59,65)};
    if(index==1) colors={Color(43,40,39),Color(174,137,78),Color(91,125,147),Color(184,194,195)};
    pixelSprite(g,sprites[index],x,y,scale,colors);
}
void panel(Graphics& g,float x,float y,float w,float h) {
    box(g,x+6,y+7,w,h,Color(100,0,0,0));
    box(g,x,y,w,h,Color(44,42,44),Color(185,168,130));
    box(g,x+5,y+5,w-10,h-10,Color(49,47,49),Color(99,91,76));
}
void closeIcon(Graphics& g,float x,float y) {
    line(g,x,y,x+12,y+12,Color(178,165,141),2);
    line(g,x+12,y,x,y+12,Color(178,165,141),2);
}
void dungeonMap(Graphics& g) {
    // 游戏内小地图：房间、通道、宝箱、楼梯和当前位置，不放讲解文字。
    panel(g,167,136,626,430);
    text(g,L"地图",198,148,560,39,26,Color(235,222,193),false,true);
    closeIcon(g,752,160);
    box(g,188,199,584,343,Color(29,32,34),Color(83,84,78));
    for(int y=211;y<535;y+=18) for(int x=200;x<764;x+=18)
        box(g,static_cast<float>(x),static_cast<float>(y),1,1,Color(54,55,52));
    auto passage=[&](float x,float y,float w,float h) {
        box(g,x-3,y-3,w+6,h+6,Color(20,24,25));
        box(g,x,y,w,h,Color(151,145,123));
        box(g,x+3,y+3,w-6,h-6,Color(106,111,102));
    };
    passage(280,289,20,100);passage(315,388,85,20);
    passage(422,265,20,76);passage(470,335,107,20);
    passage(628,262,20,100);passage(600,390,20,83);
    struct Room {float x,y,w,h;bool current;};
    const Room rooms[]={{227,222,115,78,false},{218,366,118,91,true},
        {388,310,100,119,false},{387,214,170,69,false},
        {561,306,150,101,false},{603,218,108,63,false},{551,457,131,59,false}};
    for(const auto& r:rooms) {
        box(g,r.x-3,r.y-3,r.w+6,r.h+6,Color(17,22,23));
        box(g,r.x,r.y,r.w,r.h,r.current?Color(110,148,147):Color(171,163,135),
            r.current?Color(174,211,201):Color(205,193,153));
        box(g,r.x+5,r.y+5,r.w-10,r.h-10,r.current?Color(60,88,88):Color(77,82,77));
        line(g,r.x+10,r.y+12,r.x+r.w-10,r.y+12,Color(109,115,101),1);
    }
    // 小地图上的门槛、楼梯与宝箱符号。
    for(const auto& p:std::vector<PointF>{{280,299},{336,389},{423,283},{488,335},{629,281},{601,407}})
        box(g,p.X,p.Y,17,4,Color(211,182,117));
    for(int i=0;i<4;++i) box(g,466.0f-i*3,235.0f+i*7,13.0f+i*6,3,Color(221,207,165));
    box(g,644,348,28,21,Color(181,143,69),Color(226,197,120));
    line(g,644,356,672,356,Color(79,67,40),3);box(g,656,354,5,9,Color(239,218,145));
    PointF marker[]={{275,398},{265,419},{275,415},{285,419}};
    SolidBrush player(Color(229,242,224));g.FillPolygon(&player,marker,4);
    Pen ring(Color(105,172,162),2);g.DrawEllipse(&ring,255,391,40,40);
    // 罗盘只用图形表达方向。
    PointF north[]={{739,214},{733,231},{739,226},{745,231}};
    SolidBrush compass(Color(174,161,125));g.FillPolygon(&compass,north,4);
}
void scene(Graphics& g,const UIState& s) {
    g.SetSmoothingMode(SmoothingModeNone);
    box(g,0,0,960,700,Color(54,53,54));
    // 固定的砖地纹理，使实验之间唯一变化来自 UI 状态。
    for(int row=0;row<15;++row) for(int col=0;col<24;++col) {
        int tint=(row*7+col*11)%4;
        box(g,static_cast<float>(col*40+1),static_cast<float>(row*40+101),38,38,Color(65+tint*3,63+tint*3,63+tint*3));
        line(g,static_cast<float>(col*40+5),static_cast<float>(row*40+105),static_cast<float>(col*40+35),static_cast<float>(row*40+105),Color(83,79,76),1);
    }
    for(int row=0;row<3;++row) for(int col=0;col<13;++col) {
        float x=col*80.0f-(row%2)*40;
        box(g,x,static_cast<float>(row*30),77,27,Color(93-row*9,88-row*9,80-row*9));
        line(g,x+3,static_cast<float>(row*30+3),x+74,static_cast<float>(row*30+3),Color(126-row*10,116-row*10,100-row*10),2);
    }
    box(g,0,90,960,12,Color(37,35,35));
    // 火把、柱子和箱子仅为背景。
    for(int x:{145,765}) {
        box(g,static_cast<float>(x),45,12,50,Color(46,38,32));
        box(g,static_cast<float>(x-5),34,22,29,Color(181,90,42));
        box(g,static_cast<float>(x+1),30,10,24,Color(243,179,76));
    }
    for(int x:{50,830}) for(int y:{165,540}) {
        box(g,static_cast<float>(x-8),static_cast<float>(y+47),70,14,Color(39,38,39));
        box(g,static_cast<float>(x),static_cast<float>(y),54,55,Color(102,97,87),Color(49,47,45));
        box(g,static_cast<float>(x+8),static_cast<float>(y+5),12,42,Color(122,115,102));
    }
    box(g,675,553,78,58,Color(83,59,41),Color(38,33,30));
    box(g,675,573,78,8,Color(164,134,79));box(g,708,569,12,18,Color(186,158,98));
    const std::vector<std::string> hero={"000111100000","001222210000","001232310000","000233200000","001444410000","015444451000","015444451000","001444410000","001666610000","001100110000","011000011000","011000011000"};
    box(g,256,467,67,13,Color(38,37,38));
    pixelSprite(g,hero,256,411,5,{Color(34,35,40),Color(184,151,115),Color(234,196,150),Color(69,127,144),Color(180,153,112),Color(74,72,82)});
    if(s.pauseOpen) {
        box(g,0,0,960,700,Color(160,0,0,0));panel(g,280,211,400,258);
        text(g,L"暂停",304,232,352,59,32,Color(237,223,188),true,true);
        line(g,315,289,645,289,Color(115,101,79),1);
        box(g,335,342,290,62,Color(76,79,62),Color(144,136,105));
        text(g,L"继续游戏",335,344,290,58,25,Color(239,227,199),false,true);
    }
    if(s.mapOpen) dungeonMap(g);
    if(s.inventoryOpen) {
        panel(g,538,124,360,389);
        text(g,L"背包",562,140,310,43,28,Color(238,224,189),false,true);
        closeIcon(g,867,152);
        line(g,561,196,874,196,Color(113,99,77),1);
        for(int i=0;i<6;++i) {
            float x=562.0f+(i%3)*103.0f,y=218.0f+(i/3)*103.0f;
            box(g,x,y,88,88,Color(34,34,37),i==0?Color(205,180,118):Color(103,94,79));item(g,i,x+20,y+19,5);
        }
        text(g,L"长剑",562,449,306,35,23,Color(231,216,181));
    }
    if(s.dialogOpen) {
        panel(g,219,251,502,216);
        item(g,0,269,294,5);
        text(g,L"丢弃长剑？",340,292,318,55,29,Color(242,227,190),false,true);
        box(g,257,389,198,47,Color(85,89,67),Color(182,171,129));
        box(g,479,389,203,47,Color(62,54,51),Color(111,94,79));
        text(g,L"取消",257,390,198,44,22,Color(242,229,197),false,true);
        text(g,L"丢弃",479,390,203,44,22,Color(193,166,145),false,true);
    }
}
void draw(Graphics& g,const UIState& s,const ChainOrder& chain,const DispatchReport* report,
          const std::wstring&,bool bug,bool,bool showTrace=false) {
    g.Clear(Color(250,250,250));g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);scene(g,s);
    if(!showTrace) return;
    box(g,960,0,320,700,Color(250,250,250));line(g,960,0,960,700,Color(211,211,211),1);
    text(g,L"调用记录",982,20,274,39,23,Color(40,40,40),true);
    text(g,report?(report->event.key==Key::Escape?L"KeyEvent { Escape }":L"KeyEvent { F2 }"):L"尚未发送按键",982,68,280,32,18,Color(101,101,101));
    line(g,982,119,1258,119,Color(216,216,216),1);
    for(std::size_t i=0;i<chain.size();++i) {
        float y=145.0f+i*76.0f;
        const TraceStep* step=report && i<report->steps.size()?&report->steps[i]:nullptr;
        bool handled=step && step->status==StepStatus::Handled;
        Color color=handled?Color(51,115,81):Color(72,72,72);
        text(g,wide(handlerId(chain[i]))+L"Handler",984,y,272,29,20,color,handled);
        std::wstring result=L"—";
        if(step) result=step->status==StepStatus::Handled?(bug?L"true  ·  错误地继续":L"true  ·  返回"):step->status==StepStatus::Forwarded?L"false ·  传给后继":L"未调用";
        text(g,result,984,y+30,272,26,17,step && step->status==StepStatus::NotVisited?Color(150,150,150):color);
    }
    line(g,982,554,1258,554,Color(216,216,216),1);
    std::wstring count=report?L"访问 "+std::to_wstring(report->visited)+L" 层，处理 "+std::to_wstring(report->handledCount)+L" 次":L"";
    text(g,count,984,568,274,39,20,Color(55,55,55));
}
