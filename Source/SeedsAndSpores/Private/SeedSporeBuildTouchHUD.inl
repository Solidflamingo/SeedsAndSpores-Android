    // Render the same projected cells that the board uses for snapping.
    if(Mobile && PC->IsBuilding() && !GuideOpen)
    {
        const FVector Origin=SeedSporeBoard::Snap(Gardener->GetFocus());
        const double Step=SeedSporeBoard::Cell;
        const auto GridColor=C(TEXT("fff6cb")).CopyWithNewOpacity(.24f);
        const FVector2D Base=Screen(Origin);
        const FVector2D Dx=Screen(Origin+FVector(Step,0,0))-Base;
        const FVector2D Dy=Screen(Origin+FVector(0,Step,0))-Base;
        // Cover the full camera, including partial tiles behind the floating HUD.
        const FVector2D ViewMin=-SafeOrigin/S;
        const FVector2D ViewMax=ViewMin+FVector2D(Canvas->SizeX,Canvas->SizeY)/S;
        const int NX=FMath::CeilToInt(FMath::Max(Base.X-ViewMin.X,ViewMax.X-Base.X)/FMath::Max(1.,Dx.Size()))+1;
        const int NY=FMath::CeilToInt(FMath::Max(Base.Y-ViewMin.Y,ViewMax.Y-Base.Y)/FMath::Max(1.,Dy.Size()))+1;
        const auto Soil=M->GardenBounds.ExpandBy(-85);
        TSet<FIntPoint> Occupied,Hedges;
        auto Key=[Step](FVector P){return FIntPoint(FMath::RoundToInt32(P.X/Step),FMath::RoundToInt32(P.Y/Step));};
        for(auto R:M->Rocks) if(R.IsValid()) Hedges.Add(Key(R->GetActorLocation()));
        for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
            if(!It->IsHidden()) Occupied.Add(Key(It->GetActorLocation()));
        auto Open=[&](FVector Site)
        {
            return Soil.IsInsideXY(Site) && !M->Rim.Contains(FIntPoint(FMath::RoundToInt32(Site.X/Step),FMath::RoundToInt32(Site.Y/Step)));
        };
        for(int I=-NX;I<=NX;++I) for(int J=-NY;J<=NY;++J)
        {
            const FVector Site=Origin+FVector(I*Step,J*Step,0);
            if(!Open(Site)) continue;
            const auto A=Base+Dx*(I-.5)+Dy*(J-.5);
            const auto B=A+Dx,C0=A+Dy,D=B+Dy;
            if(D.Y<ViewMin.Y || A.Y>ViewMax.Y || D.X<ViewMin.X || A.X>ViewMax.X) continue;
            if(Occupied.Contains(Key(Site)))
            {
                const auto Edge=C(TEXT("153928")).CopyWithNewOpacity(.76f);
                for(auto Corner:{A,B,C0,D})
                {
                    Line(Corner,Corner+(A+D-2.*Corner)*FVector2D(.20,0),Edge,3.f);
                    Line(Corner,Corner+(A+D-2.*Corner)*FVector2D(0,.20),Edge,3.f);
                }
            }
            const FIntPoint CellKey=Key(Site);
            const bool Wall=Hedges.Contains(CellKey);
            if(!Wall || !Hedges.Contains(CellKey-FIntPoint(0,1))) Line(A,B,GridColor,1.f);
            if(!Wall || !Hedges.Contains(CellKey-FIntPoint(1,0))) Line(A,C0,GridColor,1.f);
            if(!Open(Site+FVector(Step,0,0))) Line(B,D,GridColor,1.f);
            if(!Open(Site+FVector(0,Step,0))) Line(C0,D,GridColor,1.f);
            Rect(A.X-1,A.Y-1,2,2,Cream.CopyWithNewOpacity(.53f));
        }
        auto Tile=[&](FVector Site,FLinearColor Hue,FString Label)
        {
            auto P=Screen(Site);
            const double A=FMath::Abs(Screen(Site+FVector(Step/2,0,0)).X-P.X)-2;
            const double B=FMath::Abs(Screen(Site+FVector(0,Step/2,0)).Y-P.Y)-2;
            Rect(P.X-A,P.Y-B,A*2,B*2,Hue.CopyWithNewOpacity(.38f));
            for(int D:{-1,1})
            {
                Line(P+FVector2D(-A,D*B),P+FVector2D(A,D*B),Hue,3);
                Line(P+FVector2D(D*A,-B),P+FVector2D(D*A,B),Hue,3);
            }
            const float Radius=FMath::Min(24.,B-1.);
            Art(TEXT("Socket"),P.X-Radius,P.Y-Radius,Radius*2,Radius*2);
            Txt(Label,P.X-Radius,P.Y-14,Radius*2,Cream,1.55f,true);
        };
        if(PC->bContact[0] && PC->TouchCommand==0 && !PC->bGesture && !PC->ShopOpen)
        {
            FVector Hover;
            if(PC->ScreenGround(PC->TouchStart,Hover))
            {
                const FVector Site=SeedSporeBoard::Snap(Hover);
                const auto P=Screen(Site);
                Rect(P.X-Dx.X*.5+1,P.Y-Dy.Y*.5+1,Dx.X-2,Dy.Y-2,Cream.CopyWithNewOpacity(.28f));
                Ring(Site,49,Cream,2.4f);
            }
        }
        for(const FVector& Site:PC->GetOrders())
        {
            Tile(Site,Gold,FString::FromInt(M->Draft.Num()+1));
            const FVector2D Point=Screen(Site);
            Rect(Point.X-32,Point.Y+19,64,7,Ink);
            Rect(Point.X-31,Point.Y+20,62*PC->PlantTime/PC->PlantDuration,5,Mint);
            if(PC->PlantTime>0)
            {
                const float Growth=PC->PlantTime/PC->PlantDuration;
                const float D=PC->ReducedMotion?22.f:13+13*Growth+9*FMath::Sin(Growth*PI);
                if(!PC->ReducedMotion)Ring(Site,60-28*Growth,Mint.CopyWithNewOpacity(Growth),2);
                Art(TEXT("Sprig"),Point.X-D*.5,Point.Y-D-12,D,D);
            }
        }
        if(PC->SiteErrorUntil>Now) Tile(PC->BadSite,Red,TEXT("!"));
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
                Art(TEXT("Sparkle"),P.X+72*FMath::Cos(Arc)-D*.5f,P.Y-34-67*FMath::Sin(Arc)-Age*20-D*.5f,D,D,Hue);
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
