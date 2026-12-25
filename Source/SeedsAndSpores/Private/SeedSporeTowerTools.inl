    // Keep commands for a placed unit beside that unit. The bottom dock belongs
    // to planting and roll choices. A map drag moves this cluster with the unit.
    if(Mobile && !GuideOpen && !M->IsGameOver() && ((Selected && !M->Draft.Contains(Selected)) || Stone))
    {
        TArray<FPhoneAction> Tools;
        PhoneActions.RemoveAll([&](const FPhoneAction& Item)
        {
            if(Item.Id==1 || Item.Id==17 || Item.Id==63 || Item.Id==75) return false;
            Tools.Add(Item);
            return true;
        });
        if(PC->bRelocating) Tools.Reset();
        const bool Cancel=PC->SwapOpen;
        if(Cancel)
        {
            Tools.Reset();
            Tools.Add(FPhoneAction{77,TEXT("Cancel"),TEXT(""),false});
        }
        if(!Tools.IsEmpty() && !ShowingDetail && !PC->InventoryOpen)
        {
            const auto World=Stone?Stone->GetActorLocation():Selected->GetActorLocation();
            const auto P=Screen(World);
            const float Radius=FMath::Clamp(float((Screen(World+FVector(80,0,0))-P).Size()),28.f,82.f);
            const int N=Tools.Num();
            const float WW=Cancel?114:110, HH=Cancel?52:68;
            const int Cols=FMath::Min(2,N),Rows=(N+Cols-1)/Cols;
            const float CW=Cols*(WW+7)-7,CH=Rows*(HH+7)-7;
            float Best=MAX_flt;
            FVector2D At(Left+150,126);
            TArray<FVector2D,TInlineAllocator<32>> Neighbours;
            auto Nearby=[&](FVector Location)
            {
                if(FVector::DistSquared2D(Location,World)<1100.*1100.)
                    Neighbours.Add(Screen(Location+FVector(0,0,42)));
            };
            for(auto R:M->Rocks) if(R.IsValid() && R.Get()!=Stone) Nearby(R->GetActorLocation());
            for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
                if(*It!=Selected) Nearby(It->GetActorLocation());
            for(int I=0;I<6;++I)
            {
                const bool Right=(I%2)==0,Above=I<2;
                const float X=FMath::Clamp(float(I>=4?P.X-CW*.5:Right?P.X+Radius:P.X-Radius-CW),8.f,W-CW-(Planting?123.f:8.f));
                const float T=FMath::Clamp(float(I==4?P.Y-Radius-CH-36:I==5?P.Y+Radius+10:Above?P.Y-CH-18:P.Y+8),124.f,Y-37-CH);
                const float NearestX=FMath::Clamp(float(P.X),X,X+CW);
                const float NearestY=FMath::Clamp(float(P.Y),T,T+CH);
                float Cost=FVector2D::Distance(P,FVector2D(NearestX,NearestY))+I*5;
                if(X<Left+537 && T+CH>Y-60) Cost+=1000;
                if(FMath::Abs(P.X-NearestX)<Radius*.85f && T<P.Y+16 && T+CH>P.Y-70) Cost+=3000;
                for(const auto& Other:Neighbours)
                    if(Other.X>X-Radius*.6f && Other.X<X+CW+Radius*.6f && Other.Y>T-Radius*.6f && Other.Y<T+CH+Radius*.6f)
                        Cost+=330;
                if(Cost<Best){Best=Cost;At=FVector2D(X,T);}
            }
            const auto End=FVector2D(FMath::Clamp(P.X,At.X+10,At.X+CW-10),FMath::Clamp(P.Y,At.Y+10,At.Y+CH-10));
            const auto Dir=(End-P).GetSafeNormal();
            Line(P+Dir*Radius*.65,End,Gold.CopyWithNewOpacity(.8f),2);
            Hit(-1,At.X-3,At.Y-3,CW+6,CH+6);
            for(int I=0;I<N;++I)
            {
                const auto& A=Tools[I];
                const float X=At.X+(I%Cols)*(WW+7),T=At.Y+(I/Cols)*(HH+7);
                const bool Down=Hit(A.Id,X,T,WW,HH);
                const bool Upgrade=A.Id==17;
                Frame(X,T,WW,HH,Down?C(TEXT("896338")):Cancel?C(TEXT("713c38")):Upgrade?C(TEXT("78421e")):C(TEXT("123639")),Upgrade?Gold:Brass);
                if(!Cancel) Art(A.Picture,X+WW*.5f-14,T+6,28,28);
                Txt(A.Name,X+6,T+(Cancel?16:39),WW-12,Upgrade?Gold:Cream,1.08f,true);
            }
        }
    }
