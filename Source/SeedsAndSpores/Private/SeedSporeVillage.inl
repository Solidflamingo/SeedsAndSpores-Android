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
        Plot(31+I,-2.82,1.33+I*.92,1.01);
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
            const auto Hearth=Site+FRotator(0,-9,0).RotateVector(FVector(108,-48,399)*1.08);
            for(int J=0;J<3;++J)Detail(38,Hearth+FVector(0,0,J*42.),1+.45*J,0);
        }
        if(FMath::IsNearlyEqual(X,24.4,.01)||FMath::IsNearlyEqual(Y,15.17,.01))
        {
            const double Size=X>0?1.24:1.16;
            Detail(27,Site+FVector(0,181,253)*Size,Size,0);
        }
    }
    auto InClearing=[&](const FVector& P,double Radius){
        for(const auto& Site:Clearings)if(FVector::DistSquared2D(P,Site)<FMath::Square(Unit*Radius))return true;
        return false;
    };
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
    // Deep foliage behind the boundary so the lawn never abruptly returns at wide zoom.
    for(int Edge=0;Edge<4;++Edge)
    {
        const FVector Start=Edge<2?A:B;
        const FVector Along=(Edge%2?D:C)-Start;
        const FVector Outer=(Start+Along*.5-SceneryBounds.GetCenter()).GetSafeNormal2D();
        for(int I=-4;I<Along.Size()/(Unit*2.1)+4;++I)
        {
            const auto P=Start+Along.GetSafeNormal2D()*Unit*(2.1*I)+Outer*Unit*Copse.FRandRange(7.18,8.16);
            Detail(7+(Edge+FMath::Abs(I/3))%4,P,Copse.FRandRange(1.62,2.47),Copse.FRandRange(0,360));
        }
    }
    // A low bed of colour at the tree, set back from the last bend.
    for(int I=0;I<10;++I)
    {
        const double Angle=PI*(I/9.-.5);
        const auto P=HeartBase+Unit*2.26*(LastStep*FMath::Cos(Angle)+Across*FMath::Sin(Angle));
        if(!GardenBounds.IsInsideXY(P))
            Detail(35+(I/3)%3,P,1.29,LastStep.Rotation().Yaw+90.+FMath::RadiansToDegrees(Angle));
    }
    for(int I=0;I<15;++I)
    {
        const double Arc=PI*(I/14.-.5);
        const auto P=HeartBase+Unit*3.34*(LastStep*FMath::Cos(Arc)+Across*FMath::Sin(Arc));
        if(Outside(P) && !InClearing(P,1.35))
            Detail(I%4==1?21:35+(I/3)%3,P,1.14,Across.Rotation().Yaw+FMath::RadiansToDegrees(Arc));
    }
    for(int J=0;J<8;++J)Detail(39,Gate,.91,0);
