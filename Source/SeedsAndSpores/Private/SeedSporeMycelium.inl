// The choice stays on the board until the grounded transfer finishes.
// Revalidation and the single commit are shared with plant combinations.
const double EndWidth=(FMath::Max(6.4,Aspect*3.64)-.85)*Unit;
const FVector End=RewardSite-FVector(0,.45*Unit,0);
if(FusionNetwork)
{
    const FVector A=FusionSeeds[1]->GetActorLocation(),B=RewardSite;
    const FVector Delta=B-A;
    const double Wide=FMath::Max3(EndWidth,FMath::Abs(Delta.X)+Unit*3.8,
        (FMath::Abs(Delta.Y)+Unit*3.1)*Aspect);
    const double Out=FMath::SmoothStep(0.,.79,Time),In=FMath::SmoothStep(1.82,2.85,Time);
    const auto Middle=(A+B)*.5-FVector(0,.4*Unit,0);
    Frame(FMath::Lerp(FMath::Lerp(FusionOrigin,Middle,Out),End,In),
          FMath::Lerp(FMath::Lerp(double(FromWidth),Wide,Out),EndWidth,In));
    if(Before<.54 && Time>=.54)Sound(TEXT("CapThread"));
    const double Link=(Time-.55)/2.05;
    const FVector Floor(0,0,.055*Unit), Cap(0,0,.26*Unit);
    FX.Thread(A+Cap,B+Cap,Link);
    ContactBurst(B,Time-2.53,1.28);
    if(Before<2.53 && Time>=2.53)Sound(TEXT("PollenPoof"));
    FX.Colony(A+Floor,Time-.31,1.);
    FX.Colony(B+Floor,Time-.62,.95);
    FX.Colony(B+Floor,Time-2.53,1.62);
    FX.Spores(A+Cap,Time-.81,.83);
    const double Pull=FMath::SmoothStep(.81,1.65,Time);
    FusionSeeds[1]->PresentSeed(-Cap*Pull,1.-.999*Pull,84*Pull);
    const double Receive=FMath::SmoothStep(2.08,2.65,Time);
    Result->PresentSeed(-Cap*Receive,1.-.999*Receive,-60*Receive);
    if(Time<2.85){FX.Render(FusionMeshes);return;}
}
else
{
    const double BeatTime=1.28;
    for(int J=0;J<Count;++J)
    {
        const double Age=Time-J*BeatTime;
        if(Age<0.)break;
        auto* Part=FusionSeeds[(J+1)%Count].Get();
        const FVector Site=Part->GetActorLocation();
        const FVector Last=J?FusionSeeds[J]->GetActorLocation()+Stance*Unit:KeeperHome;
        const double Sink=FMath::SmoothStep(.815,.995,Age);
        const double Hit=FMath::SmoothStep(.76,.83,Age)*(1.-Sink);
        if(Age<BeatTime || J==Count-1)
        {
            if(Age<.38)Walk(Last,Site+Stance*Unit,Age/.38,0.,0.,0.);
            else
            {
                Cam->SetActorLocation(Site+Stance*Unit);
                Cam->SlamSeed(Site,Age);
                CuttingEdge(FMath::SmoothStep(.52,.72,Age)*(1.-FMath::SmoothStep(.85,1.10,Age)));
            }
            const double Pan=FMath::SmoothStep(0.,.63,Age);
            const auto Prior=J?Last-Stance*Unit-FVector(0,.45*Unit,0):FusionOrigin;
            Frame(FMath::Lerp(Prior,Site-FVector(0,.45*Unit,0),Pan),
                FMath::Lerp(J?EndWidth:double(FromWidth),EndWidth,Pan)+Unit*sin(PI*Pan));
        }
        if(Before<J*BeatTime+.45 && Age>=.45)CallSeed(Part,true);
        if(Before<J*BeatTime+.64 && Age>=.64)Sound(TEXT("SpadeWhip"));
        if(Before<J*BeatTime+.83 && Age>=.83)Sound(TEXT("SpadeSlam"));
        Part->PresentSeed(FVector(0,0,-.44*Unit*Sink),1.-.999*Sink,15*Hit);
        const bool LastCap=J==Count-1;
        ContactBurst(Site,Age-.83,.93);
        FX.BreakGround(Site,Age-.83,LastCap?1.21:1.);
        FX.Puff(Site,Age-.83,.86);
        if(!LastCap)FX.Colony(Site+FVector(0,0,.055*Unit),Age-.96,.86);
        FX.Spores(Site,Age-.84,.62);
    }
    // After the last strike, dampen the buried seeds. Keep this in the
    // fusion timeline so fast play, pausing and camera cuts stay in sync.
    const double WaterAt=Count*BeatTime;
    const double Phase=(Time-WaterAt)/1.56;
    if(Phase>=0.)
    {
        const double Tilt=FMath::SmoothStep(0.,.27,Phase)*(1.-FMath::SmoothStep(.70,1.,Phase));
        Cam->ScoopSeed(RewardSite+Stance*Unit,0,0,.44*Tilt,0,-11+15*Tilt,0,.13*Tilt);
        Cam->WaterColony(RewardSite,Phase,Tilt);
        if(Before<WaterAt+.28 && Time>=WaterAt+.28)Sound(TEXT("CrownSplash"));
        FX.Colony(RewardSite+FVector(0,0,.055*Unit),Time-WaterAt-.60,1.16);
        if(Phase>.48)FX.Spores(RewardSite,Time-WaterAt-.75,.74);
    }
    if(Phase<1.){FX.Render(FusionMeshes);return;}
}
