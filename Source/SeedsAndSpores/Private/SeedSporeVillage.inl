// All coordinates here are decorative. The first stretch of cobbles is the local X axis.
    const FVector Gate=SeedSporeBoard::Snap(ActiveRoute[0]);
    const FVector East=(SeedSporeBoard::Snap(ActiveRoute[1])-Gate).GetSafeNormal2D();
    const FVector South=(SeedSporeBoard::Snap(ActiveRoute[2])-SeedSporeBoard::Snap(ActiveRoute[1])).GetSafeNormal2D();
    const auto VillageAt=[&](double X,double Y){return Gate+Unit*(X*East+Y*South);};
    // Keep the path and all valid cells clear even when a route is mirrored.
    auto Outside=[&](FVector P){
        if(!GardenBounds.IsInsideXY(P))return true;
        return Rim.Contains(FIntPoint(FMath::RoundToInt(P.X/Unit),FMath::RoundToInt(P.Y/Unit)));
    };
    TArray<FVector> Clearings;
    auto Plot=[&](int Type,double X,double Y,double Scale,double Rotation=0.) {
        const auto At=VillageAt(X,Y);
        if(!Outside(At))return;
        Detail(Type,At,Scale,Rotation);
        Clearings.Add(At);
    };
    // The cottage and potager overlook the first planting bed.
    if(Full)
    {
        Scenery[53]->AddInstance(FTransform(FQuat::Identity,Gate,FVector(.51,.82,1.)*SeedSporeBoard::TileScale),true);
        for(int K=1;K<=6;++K)
            for(int J=-1;J<=1;++J)Clearings.Add(VillageAt(-K,J*1.55));
        for(int K=0;K<12;++K) Detail(52,VillageAt(-1.3,K%2?1.65:-1.65)+FVector(0,0,45),1.8,K*43);
    }
    auto InClearing=[&](const FVector& P,double Radius){
        for(const auto& Site:Clearings)if(FVector::DistSquared2D(P,Site)<FMath::Square(Unit*Radius))return true;
        return false;
    };
    if(Full)
    {
#include "SeedSporePlanter.inl"
    }
    else
    {
        Plot(25,7.35,-2.94,1.08,-9);
        Plot(33,4.51,-2.79,1.04,5);
        Plot(32,10.1,-2.85,1.1,-5);
        Plot(31,12.06,-2.87,1.07,5);
        Plot(28,15.53,-3.1,1.22,11);
        Plot(29,1.05,-3.12,1.32,-9);
        Plot(30,19.44,-3.13,1.12);
        Plot(26,24.4,2.84,1.24);
        Plot(30,25.25,6.04,1.29);
        Plot(28,26.9,9.53,.96,-9);
        Plot(29,-3.25,4.8,1.25,-37);
        Plot(30,-3.6,10.27,1.38,73);
        Plot(26,-3.67,15.17,1.16);
        Plot(31,3.9,20.24,1.26);
        Plot(32,6.2,20.24,1.26);
        Plot(28,9.7,20.8,1.19,-14);
        Plot(30,16.56,21.0,1.5,22);
        Plot(29,22.4,20.78,1.14,12);
        for(int I=0;I<3;++I)
        {
            if(!Full)Plot(31+I,-2.82,1.33+I*.92,1.01);
            Plot(31+I,24+I*1.65,-.01,.99);
        }
        Plot(28,6.4,21.99,1.02,9);
        Plot(30,12.98,21.45,1.22,-8);
        Plot(33,20.18,21.5,1.06,14);
        Plot(32,24.91,20.94,1.09,-11);
        Plot(31,24.58,21.98,1.16,-10);
        for(const auto& Site:Clearings)
        {
            const double X=FVector::DotProduct(Site-Gate,East)/Unit;
            const double Y=FVector::DotProduct(Site-Gate,South)/Unit;
            if(FMath::IsNearlyEqual(X,7.35,.01))
            {
                const auto Hearth=Site+FRotator(0,-9,0).RotateVector(FVector(108,-48,399)*1.08*SeedSporeBoard::ModelScale);
                for(int J=0;J<3;++J)Detail(38,Hearth+FVector(0,0,J*42.),1+.45*J,0);
            }
            if(FMath::IsNearlyEqual(X,24.4,.01)||FMath::IsNearlyEqual(Y,15.17,.01))
            {
                const double Size=X>0?1.24:1.16;
                Detail(27,Site+FVector(0,181,253)*SeedSporeBoard::ModelScale*Size,Size,0);
            }
        }
        // Northern garden rooms. Keep each landmark in a clearing, with a low front border.
        for(int Room=0;Room<5;++Room)
        {
            const FVector ArborSite(FMath::Lerp(A.X,B.X,(Room+.5)/5.),A.Y-3.6*Unit,A.Z);
            if(Clearings.ContainsByPredicate([&](const FVector& Q){return FVector::Dist2D(Q,ArborSite)<2.65*Unit;}))continue;
            const int FeatureType[]={30,54,28,54,20};
            Detail(FeatureType[Room],ArborSite,Room%2?1.64:1.45,Room%2?0:12);
            Clearings.Add(ArborSite);
            for(int Sign:{-1,1})
            {
                auto Shoulder=ArborSite+FVector(Sign*1.92*Unit,0,0);
                Clearings.Add(Shoulder);
                Detail(Room%2?23:31+Room%3,Shoulder,1.38,Sign*8.);
                Detail(34,Shoulder+FVector(0,Unit*.73,0),1.16,0);
                for(int J=0;J<4;++J)
                    Detail(55+(Room+1)%4,Shoulder+FVector((J-1.5)*Unit*.59,Unit*(1.17+.15*cos(J)),0),1.55,J*8.);
            }
        }
        // Distant canopy breaks up the straight outer border at maximum zoom.
        // Group colour by bank, with open bays around buildings and ponds.
        for(int Edge=0;Edge<4;++Edge)
        {
            const FVector Start=Edge<2?A:B;
            const FVector Along=(Edge%2?D:C)-Start;
            const FVector Tangent=Along.GetSafeNormal();
            const FVector Outward=(Start+Along*.5-SceneryBounds.GetCenter()).GetSafeNormal2D();
            const int Span=FMath::CeilToInt(Along.Size()/Unit);
            for(int I=-3;I<Span+3;++I)
            {
                const auto P=Start+Tangent*(I*Unit);
                for(int J=0;J<3;++J)
                {
                    const auto Q=P+Outward*Unit*(2.35+J*1.72+Orchard.FRandRange(-.62,.62))+Tangent*Orchard.FRandRange(-81,81);
                    if(!InClearing(Q,2.37) && Orchard.FRand()<.76)
                        Detail(7+Orchard.RandRange(0,3),Q,Orchard.FRandRange(.88,1.79),Orchard.FRandRange(0,360));
                }
                if(I<0 || I>=Span)continue;
                const FVector Bed=P+Outward*Unit*.62;
                if(!InClearing(Bed,1.34))
                {
                    if((I+Edge)%6<4)Detail(35+(Edge+I/5)%3,Bed,Orchard.FRandRange(.86,1.24),Tangent.Rotation().Yaw);
                    if((I+Edge)%8<4)Detail(34,Bed-Outward*24,.87,Tangent.Rotation().Yaw);
                }
            }
        }
        for(int I=0;I<19;++I)
        {
            const auto P=VillageAt(I+.3,-2.04);
            if(!Outside(P) || InClearing(P,1.47))continue;
            Detail(I%4==0?22:35+(I/4)%3,P,1.19,East.Rotation().Yaw);
        }
        // Curved orchard banks around the irregular non-playable corners.
        // Enforce clearance over the whole canopy as well as its pivot.
        FRandomStream Copse(1782);
        auto PlantBank=[&](double X,double Y,double Angle,int Count,int Palette)
        {
            const FVector Tangent=East*FMath::Cos(Angle)+South*FMath::Sin(Angle);
            const FVector Normal=South*FMath::Cos(Angle)-East*FMath::Sin(Angle);
            for(int I=0;I<Count;++I)
            {
                const auto Q=VillageAt(X,Y)+Tangent*Unit*I+Normal*Unit*(.4*FMath::Sin(.67*I)+Copse.FRandRange(-.19,.19));
                if(!Outside(Q) || InClearing(Q,1.29) || FVector::Dist2D(Q,HeartBase)<Unit*2.64)continue;
                if(I%3!=2 && !InClearing(Q,1.93) && Outside(Q+South*Unit) && Outside(Q-South*Unit) && Outside(Q+East*Unit) && Outside(Q-East*Unit))
                    Detail(7+(Palette+I/4)%4,Q,Copse.FRandRange(.51,.88),Copse.FRandRange(0,360));
                else Detail(35+(I/4+Palette)%3,Q,Copse.FRandRange(.84,1.14),Tangent.Rotation().Yaw);
                const auto Front=Q+Normal*Unit*.53;
                if(Outside(Front) && !InClearing(Front,1.09) && I%3)
                    Detail(I%6==1?22:11+(I+Palette)%4,Front,1.14,Copse.FRandRange(0,360));
            }
        };
        PlantBank(22.5,-2.22,.4,11,0);
        PlantBank(26.82,1.,1.28,12,1);
        PlantBank(24.76,7.58,1.07,6,2);
        PlantBank(1.6,21.6,.12,29,2);
        PlantBank(7.5,19.97,.065,22,1);
        PlantBank(18.57,18.49,.095,13,0);
        PlantBank(-3.7,-1.7,1.58,21,1);
        // Taper the forest into meadows. Keep the stream clear on both sides.
        for(int Edge=0;Edge<4;++Edge)
        {
            const FVector Start=Edge<2?A:B;
            const FVector Along=(Edge%2?D:C)-Start;
            const FVector Outer=(Start+Along*.5-SceneryBounds.GetCenter()).GetSafeNormal2D();
            const bool Side=FMath::Abs(Along.Y)>FMath::Abs(Along.X);
            const auto Span=Along.Size()/Unit;
            for(double T=-6.8;T<Span+7.;T+=Copse.FRandRange(1.18,1.9))
            {
                const double Wave=FMath::Sin(.68*T+Edge);
                const auto P=Start+Along.GetSafeNormal2D()*Unit*T+Outer*Unit*(6.72+.61*Wave+Copse.FRandRange(-.44,.44));
                const int Shade=(Edge+FMath::FloorToInt(FMath::Abs(T)/4.))%4;
                if(Wave>-.78)
                    Detail(7+Shade,P,Copse.FRandRange(1.02,1.81),Copse.FRandRange(0,360));
                else Detail(35+Shade%3,P,1.42,Edge*90.);
                if(!Side)
                {
                    Detail(7+(Shade+1)%3,P+Outer*Unit*Copse.FRandRange(1.7,2.7),Copse.FRandRange(1.17,1.74),T*78.);
                    if(T>-6 && T<Span+6)
                        Detail(7+Shade,P+Outer*Unit*4.21,Copse.FRandRange(1.32,1.9),T*43.);
                }
            }
        }
        // A looping brook on each flank. Its ends extend beyond the widest camera view.
        // All coordinates are relative to the scenery, independent of the route and build mask.
        for(int Side:{-1,1})
        {
            const double BaseX=Side<0?A.X:B.X;
            const double Span=(B.Y-A.Y)/Unit;
            auto Bank=[&](double X,double Y){
                return FVector(BaseX+Side*Unit*X,A.Y+Unit*Y,A.Z);
            };
            const double BridgeY=Side<0?1.36:5.2;
            for(int Reach=-2;Reach*14+BridgeY<Span+28;++Reach)
            {
                const double Y=BridgeY+Reach*14;
                const int Style=(Reach+3+Side)%2;
                // Blender garden_brook.py exports fourteen cells at the original 1.15 footprint.
                // Detail already applies the shared model scale.
                constexpr double BrookFit=Unit/(128.*1.323*1.05*1.15*SeedSporeBoard::ModelScale);
                Detail(45+Style,Bank(10.12,Y),BrookFit,0.);
                if(Y<-14 || Y>Span+16)continue;
                Detail(47,Bank(10.12,Y),BrookFit,0.);
                const int Feature=(Reach+4+(Side>0?1:0))%3;
                const double Yard=Y+(Side<0?-1.15:1.36);
                if(Feature==1)
                {
                    const auto Mill=Bank(12.94,Yard);
                    Detail(26,Mill,.87,0);
                    Detail(27,Mill+FVector(0,181,253)*SeedSporeBoard::ModelScale*.87,.87,0);
                }
                else Detail(Feature==2?28:25,Bank(12.94,Yard),.92,Side*12.);
                for(int Row=0;Row<3;++Row)
                    Detail(31+(Row+Feature)%3,Bank(12.94,Yard-Side*(2.23+.85*Row)),.84,Side*6.);
                Detail(34,Bank(14.02,Yard-Side*3.),.91,90.);
                Detail(21,Bank(11.98,Yard-Side*1.52),1.,0.);
                Detail(35+Feature,Bank(12.35,Yard+Side*1.47),1.1,0.);
                Detail(7+Feature,Bank(14.93,Yard+Side*1.24),1.32,45.);
                Detail(7+(Feature+1)%4,Bank(15.4,Yard-Side*.54),1.48,21.);
            }
            for(double Y=-17;Y<Span+19;Y+=Copse.FRandRange(.95,1.62))
            {
                const double Phase=(Y-BridgeY)*PI/7.;
                const double Center=10.12+Side*.89*FMath::Sin(Phase);
                const double Margin=FMath::Abs(FMath::Sin(Phase*.5));
                if(Margin>.19 && Copse.FRand()<.57)
                    Detail(35+Copse.RandRange(0,2),Bank(Center-1.52,Y),Copse.FRandRange(.76,1.34),90.);
                if(Margin>.88)
                    Detail(7+Copse.RandRange(0,3),Bank(Center+Copse.FRandRange(2.48,3.49),Y),Copse.FRandRange(.81,1.48),Y*19.);
                if(Margin>.46)
                    Detail(7+Copse.RandRange(0,2),Bank(Copse.FRandRange(14.98,16.85),Y),Copse.FRandRange(.89,1.66),Y*31.);
                if(Margin>.24)
                    Detail(16+Copse.RandRange(0,2),Bank(Center+1.53,Y),1.6,Y*13.);
            }
        }
        // Little orchard clearings between the southern boundary and the forest.
        const double Width=(B.X-A.X)/Unit;
        for(int J=0;J<6;++J)
        {
            const double X=(J+.5)*Width/6.;
            auto SouthPlot=[&](double Dx,double Dy){return FVector(A.X+(X+Dx)*Unit,B.Y+(Dy+10.1)*Unit,A.Z);};
            const auto Center=SouthPlot(0,3.55+.52*FMath::Sin(J*2.));
            if(FVector::Dist2D(Center,HeartBase)<4.*Unit)continue;
            const int Landmark[]={20,30,28,29,30,20};
            Detail(Landmark[J],Center,1.62,J%2?15.:-19.);
            Detail(7+J%4,SouthPlot(-1.62,4.81),1.14,J*71.);
            Detail(7+(J+1)%4,SouthPlot(1.83,5.14),.84,J*49.);
            Detail(J%2?22:19,SouthPlot(1.26,2.75),1.21,28.);
            for(int L=-2;L<=2;++L)
            {
                Detail(35+(J+L+3)%3,SouthPlot(L*.85,1.71+.28*sin(J+L)),1.24,L*17.);
                if(L!=0)Detail(11+(J+L+4)%4,SouthPlot(L*.92,2.15+.28*cos(J+L)),1.1,J*62.);
            }
        }
        // Feather the distant meadow rather than ending the canopy in a straight line.
        for(double X=-7;X<Width+7;X+=1.7)
        {
            const double Depth=16.3+1.25*sin(X*.42);
            Detail(7+Copse.RandRange(0,3),FVector(A.X+Unit*X,B.Y+Unit*Depth,A.Z),Copse.FRandRange(1.16,1.89),X*41.);
            if(cos(X*.82)>.1)Detail(16+Copse.RandRange(0,2),FVector(A.X+Unit*X,B.Y+Unit*13.7,A.Z),1.9,X*29.);
        }
        for(int Side:{-1,1})
        {
            const double Span=(B.Y-A.Y)/Unit;
            for(double T=-16;T<Span+19;T+=6.8)
            {
                const auto Patch=FVector((Side<0?A.X:B.X)+Side*Unit*(18.5+.85*sin(T)),A.Y+Unit*T,A.Z);
                Detail(T<0?30:31+Copse.RandRange(0,2),Patch,1.54,90.);
                Detail(7+Copse.RandRange(0,3),Patch+FVector(Side*Unit*1.6,Unit*2,0),1.6,T*17.);
                Detail(35+Copse.RandRange(0,2),Patch+FVector(0,Unit*1.67,0),1.5,T*13.);
            }
        }
    }
    for(int J=0;J<14;++J)Detail(39,Gate,.91,0);
