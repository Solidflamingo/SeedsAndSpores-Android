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
    FX.Thread(A+FVector(0,0,.23*Unit),Landing,Link);
    FX.Spores(A,Time-.59,.92);
    FX.Spores(Landing,Time-1.62,1.18);
    const double Pull=FMath::SmoothStep(1.59,2.43,Time);
    FusionSeeds[1]->PresentSeed(Delta*Pull+FVector(0,0,.33*Unit*sin(PI*Pull)),1.-.999*Pull,255*Pull);
    Result->PresentSeed({},1.-.999*In,-130*In);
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
        const double Sink=FMath::SmoothStep(.78,1.12,Age);
        const double Lift=FMath::SmoothStep(.32,.68,Age)*(1.-FMath::SmoothStep(.68,.83,Age));
        const double Hit=FMath::SmoothStep(.65,.84,Age)*(1.-FMath::SmoothStep(.84,1.14,Age));
        if(Age<BeatTime || J==Count-1)
        {
            Walk(Last,Site+Stance*Unit,Age/.53,1.62*Lift,1.65*Hit,0.);
            const double Pan=FMath::SmoothStep(0.,.63,Age);
            const auto Prior=J?Last-Stance*Unit-FVector(0,.45*Unit,0):FusionOrigin;
            Frame(FMath::Lerp(Prior,Site-FVector(0,.45*Unit,0),Pan),
                FMath::Lerp(J?EndWidth:double(FromWidth),EndWidth,Pan)+Unit*sin(PI*Pan));
        }
        if(Before<J*BeatTime+.81 && Age>=.81)Sound(TEXT("CapTamp"));
        Part->PresentSeed(FVector(0,0,-.44*Unit*Sink),1.-.999*Sink,15*Hit);
        FX.Puff(Site,Age-.8,.62);
        FX.Spores(Site,Age-.82,.73);
    }
    if(Time<Count*BeatTime){FX.Render(FusionMeshes);return;}
}
