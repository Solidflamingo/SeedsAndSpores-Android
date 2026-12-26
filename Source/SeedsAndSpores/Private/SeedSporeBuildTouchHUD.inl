    // Render the same projected cells that the board uses for snapping.
    if((PC->IsBuilding() || PC->bRelocating) && !GuideOpen && !PC->InventoryOpen && !PC->ShopOpen)
    {
        FVector Origin=SeedSporeBoard::Snap(Gardener->GetFocus());
        Origin.Z=SeedSporeBoard::SoilZ+SeedSporeBoard::Cell*.031;
        const double Step=SeedSporeBoard::Cell;
        const auto GridColor=FLinearColor(.86f,.9f,.51f,.86f);
        const FVector2D Base=Screen(Origin);
        const FVector2D Dx=Screen(Origin+FVector(Step,0,0))-Base;
        const FVector2D Dy=Screen(Origin+FVector(0,Step,0))-Base;
        // Cover the full camera, including partial tiles behind the floating HUD.
        const FVector2D ViewMin=-SafeOrigin/S;
        const FVector2D ViewMax=ViewMin+FVector2D(Canvas->SizeX,Canvas->SizeY)/S;
        const int NX=FMath::CeilToInt(FMath::Max(Base.X-ViewMin.X,ViewMax.X-Base.X)*1.46/FMath::Max(1.,Dx.Size()))+1;
        const int NY=FMath::CeilToInt(FMath::Max(Base.Y-ViewMin.Y,ViewMax.Y-Base.Y)*1.46/FMath::Max(1.,Dy.Size()))+1;
        const auto Soil=M->GardenBounds.ExpandBy(-85);
        TSet<FIntPoint> Hedges;
        auto Key=[Step](FVector P){return FIntPoint(FMath::RoundToInt32(P.X/Step),FMath::RoundToInt32(P.Y/Step));};
        for(auto R:M->Rocks) if(R.IsValid()) Hedges.Add(Key(R->GetActorLocation()));
        // Collect cell state once, then draw contiguous spans. No per-cell line/quad switches.
        constexpr uint8 Empty=0, SoilCell=1, HedgeCell=2;
        const int Columns=2*NX+1, Rows=2*NY+1;
        TArray<uint8,TInlineAllocator<2048>> Cells;
        Cells.SetNumZeroed((Columns+2)*(Rows+2));
        auto CellAt=[&](int I,int J)->uint8& {return Cells[(J+NY+1)*(Columns+2)+I+NX+1];};
        for(int J=-NY;J<=NY;++J) for(int I=-NX;I<=NX;++I)
        {
            const FVector Site=Origin+FVector(I*Step,J*Step,0);
            const auto CellKey=Key(Site);
            if(!Soil.IsInsideXY(Site) || M->Rim.Contains(CellKey) || M->NoPlant.Contains(CellKey)) continue;
            CellAt(I,J)=Hedges.Contains(CellKey)?HedgeCell:SoilCell;
        }
        for(bool Horizontal:{true,false})
        {
            const int Along=Horizontal?NX:NY, Across=Horizontal?NY:NX;
            const FVector AlongX(Step,0,0),AlongY(0,Step,0);
            const FVector U=Horizontal?AlongX:AlongY,V=Horizontal?AlongY:AlongX;
            for(int Row=-Across;Row<=Across+1;++Row)
            {
                const auto Start=Origin+V*(Row-.5)-U*.5;
                int First=INDEX_NONE;
                bool InRun=false;
                for(int Col=-Along;Col<=Along+1;++Col)
                {
                    const uint8 A=Horizontal?CellAt(Col,Row):CellAt(Row,Col);
                    const uint8 B=Horizontal?CellAt(Col,Row-1):CellAt(Row-1,Col);
                    const bool Visible=(A!=Empty || B!=Empty) && !(A==HedgeCell && B==HedgeCell);
                    if(Visible && !InRun)First=Col;
                    if(!Visible && InRun)GroundLines.Emplace(Start+U*First,Start+U*Col,GridColor,-1.f,1.45f*UnitPerPixel,SDPG_World);
                    InRun=Visible;
                }
            }
        }
        auto BadTile=[&](FVector Site)
        {
            Site.Z=Origin.Z;
            const double Half=.5*Step;
            FVector2D Corners[4];
            for(int I=0;I<4;++I)
                Corners[I]=Screen(Site+FVector((I==1 || I==2)?Half:-Half,I<2?-Half:Half,0));
            FCanvasTileItem White(FVector2D::ZeroVector,FVector2D(1,1),FLinearColor::White);
            for(int I=1;I<=2;++I)
            {
                FCanvasTriangleItem Fill(Corners[0]*S,Corners[I]*S,Corners[I+1]*S,White.Texture);
                Fill.BlendMode=SE_BLEND_Translucent;
                Fill.SetColor(Red.CopyWithNewOpacity(.38f));
                Canvas->DrawItem(Fill);
            }
            for(int I=0;I<4;++I)Line(Corners[I],Corners[(I+1)%4],Red,3);
            const auto P=Screen(Site);
            const float Radius=FMath::Clamp((Corners[3]-Corners[0]).Size()*.34,4.,24.);
            Art(TEXT("Socket"),P.X-Radius,P.Y-Radius,Radius*2,Radius*2);
            if(Radius>9)ButtonText(TEXT("!"),P.X-Radius,P.Y-Radius*.7,Radius*2,Gold,Radius*.065f,true);
        };
        if(PC->bContact[0] && PC->TouchCommand==0 && !PC->bGesture && !PC->ShopOpen)
        {
            FVector Hover;
            if(PC->ScreenGround(PC->TouchStart,Hover))
            {
                const FVector Site=SeedSporeBoard::Snap(Hover);
                GroundArc(Site,float(Step*.43),Gold,3.f);
            }
        }
        if(PC->SiteErrorUntil>Now) BadTile(PC->BadSite);
    }
    if(!GuideOpen && !PC->ReducedMotion && Now-PC->SproutAt<.8 && M->Draft.Num())
    {
        const float Age=(Now-PC->SproutAt)/.8f;
        const auto P=Screen(PC->SproutSite);
        const float Fade=1-Age;
        const int GradeIndexFX=M->Draft.Last().IsValid()?FMath::Clamp(M->Draft.Last()->GrowthTier(),0,5):0;
        const auto Hue=SeedTints[GradeIndexFX];
        Ring(PC->SproutSite,38+Age*(58+GradeIndexFX*13),Hue.CopyWithNewOpacity(Fade),3+GradeIndexFX);
        if(GradeIndexFX>=2)
        {
            const float Burst=95+GradeIndexFX*24+Age*85;
            Art(TEXT("Glint"),P.X-Burst*.5f,P.Y-Burst*.5f-36,Burst,Burst,Hue.CopyWithNewOpacity(Fade));
            Ring(PC->SproutSite,33+Age*50,Gold.CopyWithNewOpacity(Fade),2);
        }
        if(GradeIndexFX>=3)
        {
            const int Count=GradeIndexFX+1;
            for(int J=0;J<Count;++J)
            {
                const float Arc=PI*(.13f+.74f*J/(Count-1));
                const float D=(13+GradeIndexFX*3)*FMath::Sin(Age*PI);
                Motion(EFx::Petal,{P.X+72*FMath::Cos(Arc),P.Y-34-67*FMath::Sin(Arc)-Age*20},D*1.5f,LoopFX,Hue);
            }
        }
        const int Rays=9+4*GradeIndexFX;
        for(int I=0;I<Rays;++I)
        {
            const float Angle=I*2*PI/Rays;
            const auto Q=P+FVector2D(FMath::Cos(Angle)*(17+Age*51),FMath::Sin(Angle)*(12+Age*30)-Age*65);
            if(I%3) Spark(Q,(5+GradeIndexFX)*Fade,I%2?Gold:Hue);
            else Art(TEXT("Sprig"),Q.X-9,Q.Y-9,18,18,Cream.CopyWithNewOpacity(Fade));
        }
    }
