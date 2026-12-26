    if(Section==0)
    {
        struct FPageInfo {const TCHAR* Name;const TCHAR* Heading;const TCHAR* A;const TCHAR* B;const TCHAR* D;};
        const FPageInfo PagesFX[]={
            {TEXT("The goal"),TEXT("Protect the Animal Grove"),M->FullGrove()?TEXT("Sidewinder crosses itself. Bugs visit five huts before reaching the grove."):TEXT("Bugs visit the huts in order, then head for the grove."),TEXT("Each animal is one life. Lose all 25 and the game ends."),M->IsGardenRace()?TEXT("Defeat a boss every 8 waves. Beat wave 40 to finish."):TEXT("Solo Boss Tests award points. Race bosses cost 5 lives per leak.")},
            {TEXT("Controls"),TEXT("Explore your garden"),Mobile?TEXT("Drag to pan. Pinch to zoom. Twist two fingers to rotate."):TEXT("Pan with WASD or the screen edges. Scroll to zoom."),TEXT("Select a plant, hedge or bug to inspect it."),M->IsGardenRace()?TEXT("Race runs at 4x. Tap Players under the track to check progress."):TEXT("In single player, tap Speed during a wave to cycle from 1x to 16x.")},
            {TEXT("Planting"),TEXT("One roll, five seeds"),TEXT("Each round, tap Plant and choose 5 open tiles. These 5 seeds are your roll."),TEXT("Keep or combine. Pay to downgrade one tier and keep that seed."),TEXT("Unused seeds become hedges. Press Start wave at the bottom right.")},
            {TEXT("Hedge mazes"),TEXT("Longer paths give plants more shots"),TEXT("Ground bugs take the shortest path. Flying bugs ignore hedges."),TEXT("Build beside the crossing to hit bugs on the way down and on their return."),TEXT("Leave a gap. Put the next gap on the opposite side to make a turn.")},
            {TEXT("Paths and gaps"),TEXT("Close shortcuts, keep an exit"),TEXT("Bugs can move diagonally when both side tiles are clear."),TEXT("One gap can cut a maze short. Check the arrows before the wave."),TEXT("Select a hedge and tap Remove. Keep a route to every hut.")},
            {TEXT("Combining"),TEXT("Match seeds to grow stronger"),TEXT("Combine two or four matching seeds from one roll to raise rarity."),TEXT("Outer rings show combos. Green for spores, pink for plants, gold for pairs."),TEXT("A glowing seed may finish a recipe. Keep it, then select it to combine.")},
            {TEXT("Spore traps"),TEXT("Put spores where bugs walk"),TEXT("Basic spores use seeds from a single roll."),TEXT("Advanced spores use your garden. The Spores tab lists recipes."),TEXT("Bugs walk over spores. Replacing a hedge with one can open a shortcut.")},
            {TEXT("Garden and gold"),TEXT("Buy better odds"),TEXT("Earn gold from kills and waves. Buy Life brings an animal back for 10 gold."),TEXT("Tap Upgrade for better rolls. Tap the sprout at the top to check odds."),TEXT("At level 8, buy Seed Boost before planting to favour one Mythic seed for this roll.")},
            {TEXT("Combat"),TEXT("Watch the next wave"),M->IsGardenRace()?TEXT("Only the wave 16 boss flies. Check normal waves for flying bugs too."):TEXT("Flying bugs ignore hedges. Use plants that attack air."),M->IsGardenRace()?TEXT("Bosses lose 10 armour per leak and heal 10% on the first four returns."):TEXT("Select a bug to see how many lives it costs if it reaches the grove."),TEXT("Tap the wave number for HP, armour, weaknesses and lives at risk.")},
            {TEXT("Garden"),TEXT("Find the seed you need"),TEXT("Open Garden to see your plants and possible recipes."),TEXT("Dim portraits show missing seeds. Select a recipe to see their names."),TEXT("Pin a recipe to mark the seeds you need as you plant.")},
            {TEXT("Plant growth"),TEXT("Strengthen your defenses"),TEXT("Each kill earns 1 XP. Level up every 10 XP. Combined plants inherit all XP."),TEXT("Open Plants and tap an upgrade to see its stats and cost."),TEXT("Select a plant and tap Move (15 gold). Pick soil or a hedge.")}
        };
        const auto& PageFX=PagesFX[Lesson];
        const float L=GX+268,T=GY+144;
        MenuRound(GX+20,GY+134,948,440,20,Ink);
        for(int I=0;I<11;++I)
        {
            const float V=T+38*I;
            const bool Over=Hit(160+I,GX+29,V,210,38);
            LeafKey(Lesson==I?2:0,GX+29,V,210,33,Over);
            ButtonText(PagesFX[I].Name,GX+42,V+7,184,Lesson==I?Gold:Cream,1.00f,true);
        }
        Rect(GX+249,T+5,1,407,Brass);
        Txt(PageFX.Heading,L,T+5,680,Gold,1.45f,true);
        const float V0=T+49;
        MenuRound(L,V0,680,184,16,C(TEXT("1a3f36")));
        if(Lesson==3 || Lesson==4)
        {
            for(int J=0;J<2;++J)
            {
                const float X=L+35+340*J;
                Txt(J?(Lesson==3?TEXT("Long route     More shots"):TEXT("Shortcut closed")):(Lesson==3?TEXT("Short route     Fewer shots"):TEXT("Gap in the hedge")),X,V0+7,270,J?Gold:Cream,1.04f,true);
                auto Pos=[&](int C0,int R0){return FVector2D(X+15+C0*30,V0+46+R0*29);};
                for(int R0=0;R0<5;++R0)for(int C0=0;C0<9;++C0)
                {
                    const auto P=Pos(C0,R0);
                    MenuRound(P.X-14,P.Y-13,28,26,4,C(TEXT("345449")));
                    if((J || Lesson==4) && ((C0==2 && R0>0)||(C0==6 && R0<4)) && !(J==0 && R0==2))
                    {
                        MenuRound(P.X-12,P.Y-11,24,23,9,C(TEXT("132e28")));
                        MenuRound(P.X-10,P.Y-10,20,17,7,C(TEXT("468340")));
                        MenuRound(P.X-7,P.Y-8,10,5,2,C(TEXT("a8d761")));
                    }
                }
                TArray<FVector2D> Steps={Pos(0,2),Pos(1,2)};
                if(J)Steps.Append({Pos(1,0),Pos(3,0),Pos(5,2),Pos(5,4),Pos(7,4),Pos(7,2)});
                Steps.Add(Pos(8,2));
                for(int I=1;I<Steps.Num();++I)
                {
                    Line(Steps[I-1],Steps[I],Gold,3);
                    const auto D=(Steps[I]-Steps[I-1]).GetSafeNormal();
                    const auto Mid=(Steps[I]+Steps[I-1])*.5;
                    for(int Sign:{-1,1})Line(Mid+D*4,Mid-D*3+FVector2D(D.Y,-D.X)*Sign*5,Gold,2);
                }
                Art(TEXT("Bug"),X,V0+89,30,30);
                Art(TEXT("Wayhouse"),X+233,V0+82,44,44);
            }
        }
        else if(Lesson==8)
        {
            const TCHAR* LabelsFX[]={TEXT("Stunned"),TEXT("Slowed"),TEXT("Poisoned"),TEXT("Armor down"),TEXT("Burning")};
            for(int I=0;I<5;++I)
            {
                const float U=L+74+I*133;
                StatusGlyph(I,FVector2D(U,V0+69),3.f);
                Txt(LabelsFX[I],U-64,V0+119,128,Cream,1.06f,true);
            }
        }
        else if(Lesson==9 || Lesson==10)
        {
            if(Lesson==9)
            {
                const TCHAR* PartsFX[]={TEXT("h00X"),TEXT("h00O"),TEXT("h03R")};
                for(int I=0;I<3;++I)
                {
                    SeedTile(PartsFX[I],L+32+122*I,V0+26,90,I==1);
                    Txt(I==1?TEXT("Missing"):TEXT("Owned"),L+22+122*I,V0+134,110,I==1?Gold:Mint,1.f,true);
                }
                Art(TEXT("Arrow"),L+393,V0+48,49,49);
                Portrait(TEXT("h015"),L+507,V0+9,116);
                Txt(M->GetTowerDisplayName(TEXT("h015")),L+453,V0+135,223,Gold,1.04f,true);
            }
            else
            {
                Portrait(TEXT("h015"),L+56,V0+10,115);
                Portrait(TEXT("h02K"),L+507,V0+10,115);
                Art(TEXT("Gold"),L+319,V0+33,42,42);
                Txt(FString::Printf(TEXT("Upgrade for %d gold"),M->GetUpgradeCost(TEXT("h015"),TEXT("h02K"))),L+216,V0+87,248,Gold,1.f,true);
                Txt(M->GetTowerDisplayName(TEXT("h015")),L+5,V0+135,220,Mint,1.f,true);
                Txt(M->GetTowerDisplayName(TEXT("h02K")),L+453,V0+135,223,Gold,1.f,true);
            }
        }
        else if(Lesson==2 || Lesson==5)
        {
            const TCHAR* Types[]={TEXT("h002"),TEXT("h001"),TEXT("h003"),TEXT("h005"),TEXT("h000")};
            for(int I=0;I<5;++I)
            {
                const float U=L+(Lesson==5?103:50)+119*I;
                if(Lesson==5 && I==2){Art(TEXT("Arrow"),U+19,V0+61,54,54);continue;}
                if(Lesson==5 && I==4)continue;
                if(Lesson==2 && I!=2) HedgeIcon(U+13,V0+55,69);
                else SeedTile(Lesson==2?Types[I]:I<2?TEXT("h002"):TEXT("h009"),U,V0+36,95,false,Lesson==2?I==2:I==3);
                Txt(Lesson==2?(I==2?TEXT("Keep"):TEXT("Hedge")):(I<2?TEXT("Common"):TEXT("Uncommon")),U-12,V0+142,119,I==2||Lesson==5?Gold:Dim,1.f,true);
            }
        }
        else
        {
            struct FIllustration{const TCHAR* Icon;const TCHAR* Label;};
            static const FIllustration Pictures[][3]={
                {{TEXT("Bug"),TEXT("Entrance")},{TEXT("Wayhouse"),TEXT("Huts")},{TEXT("Heart"),TEXT("Animal Grove")}},
                {{TEXT("Map"),TEXT("Pan")},{TEXT("Sprig"),TEXT("Inspect")},{TEXT("Arrow"),TEXT("Speed")}},
                {},{},{},{},
                {{TEXT("Bug"),TEXT("Ground bug")},{TEXT("Cap"),TEXT("Spore trap")},{TEXT("Sparkle"),TEXT("Effect")}},
                {{TEXT("Gold"),TEXT("Gold")},{TEXT("Sprig"),TEXT("Rarity")},{TEXT("Sparkle"),TEXT("Seed boost")}},
                {{TEXT("Bug"),TEXT("Leak cost 3")},{TEXT("Heart"),TEXT("25 lives")},{TEXT("Heart"),TEXT("22 left")}}
            };
            for(int I=0;I<3;++I)
            {
                const auto& Pic=Pictures[Lesson][I];
                const float U=L+117+223*I;
                if(Lesson==1 && I==0)
                {
                    MenuRound(U-7,V0+60,14,14,7,Gold);
                    for(const auto& DirFX:{FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1)})
                    {
                        const FVector2D Mid(U,V0+67),Side(-DirFX.Y,DirFX.X);
                        Line(Mid+DirFX*13,Mid+DirFX*39,Gold,4);
                        for(int Sign:{-1,1})Line(Mid+DirFX*39,Mid+DirFX*28+Side*Sign*11,Gold,4);
                    }
                }
                else Art(Pic.Icon,U-39,V0+28,78,78);
                Txt(Pic.Label,U-95,V0+129,190,Cream,1.14f,true);
                if(I<2 && Lesson!=1)Art(TEXT("Arrow"),U+91,V0+52,38,38);
            }
        }
        int RowFX=0;
        for(auto Copy:{PageFX.A,PageFX.B,PageFX.D})
        {
            const float V=T+258+57*RowFX++;
            MenuRound(L+6,V,28,28,14,C(TEXT("30644b")));
            Txt(FString::FromInt(RowFX),L+6,V+4,28,Gold,1.f,true);
            Txt(Copy,L+49,V+2,626,Cream,1.1f);
        }
        return;
    }
