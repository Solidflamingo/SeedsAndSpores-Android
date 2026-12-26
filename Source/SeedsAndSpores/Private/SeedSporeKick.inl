// Slot zero is the player's choice. Each other crown gets its own run-up,
// strike, tracking shot and collision. The recipe is committed after the last hit.
const FVector Goal=RewardSite-FVector(0,.45*Unit,0);
const double GoalWidth=(FMath::Max(6.4,Aspect*3.64)-.85)*Unit;
const FVector EyeAxis(0,.743145,.669131);
FVector Previous=KeeperHome;
double Start=0.;
for(int J=1;J<Count;++J)
{
    auto* Donor=FusionSeeds[J].Get();
    // Donor rank stays the same for a two-seed or four-seed recipe.
    const int Tier=Donor->GrowthTier();
    const bool Bat=Tier==2,Spin=Tier==3,Meteor=Tier>=4;
    const double Load=Tier<2?.52:Bat?.63:Spin?.79:.94;
    const FVector Site=Donor->GetActorLocation();
    const FVector Aim=(RewardSite-Site).GetSafeNormal2D();
    // On tall crowns, approach from the near side so the wind-up stays visible.
    // The blade still tracks the donor and the flight still follows the chosen tile.
    FVector StrikeOffset=-.60*Aim-.13*FVector(-Aim.Y,Aim.X,0);
    if(Tier>=2)
    {
        StrikeOffset.X=FMath::Abs(StrikeOffset.X)<.32?(StrikeOffset.X<0?-.42:.42):StrikeOffset.X;
        StrikeOffset.Y=FMath::Max(StrikeOffset.Y,.36+.105*(Tier-2));
    }
    const FVector Boots=Site+Unit*StrikeOffset;
    const double Yaw=Tier>=2?(-StrikeOffset).Rotation().Yaw:Aim.Rotation().Yaw;
    const double Distance=FVector::Dist2D(Site,RewardSite)/Unit;
    const double KickAt=.79+Load+FMath::Clamp((FVector::Dist2D(Previous,Boots)/Unit-6.)*.034,0.,.68);
    const double Air=.99+FMath::Clamp((Distance-4.)*.05,0.,.70);
    const double Now=Time-Start;
    const double Flight=Now-KickAt;
    const double Hit=Flight-Air;
    const bool Final=J==Count-1;
    if(Before<Start+KickAt-.19 && Flight>=-.19)CallSeed(Donor,true);
    if(Tier>=2 && Before<Start+KickAt-.19 && Flight>=-.19)Sound(TEXT("SpadeWhip"));
    if(Spin && Before<Start+KickAt-.53 && Flight>=-.53)Sound(TEXT("CrownRush"));
    if(Meteor && Before<Start+KickAt-.66 && Flight>=-.66)Sound(TEXT("SeedSurge"));
    if(Before<Start+KickAt && Flight>=0.)Sound(Meteor?TEXT("SpadeSlam"):Spin?TEXT("CrownBreak"):Bat?TEXT("SpadeBite"):TEXT("BootThock"));
    if(Before<Start+KickAt+Air && Hit>=0.)Sound(Final && (Royal || Count==4)?TEXT("CrownGoal"):TEXT("PollenPoof"));
    ContactBurst(Site,Flight,1.+Tier*.12);
    ContactBurst(RewardSite,Hit,1.14+Tier*.13);
    if(Hit>=0.)Donor->PresentSeed({},.0001f,0);
    if(!Final)FX.ComicBurst(RewardSite,Hit,.85);
    if(Hit>=(Final?0.:.33))
    {
        Previous=Boots;
        LastKickSpot=Boots;
        Start+=KickAt+Air+.33;
        continue;
    }

    const double Run=FMath::SmoothStep(0.,KickAt-Load,Now);
    const double Stride=sin(PI*Run)*sin(6*PI*FMath::Clamp(Now/(KickAt-Load),0.,1.));
    const double Heading=(Boots-Previous).Rotation().Yaw;
    if(Flight<-Load)
    {
        Cam->ScoopSeed(FMath::Lerp(Previous,Boots,Run),Stride,0,0,0,
                       Heading+FMath::FindDeltaAngleDegrees(Heading,Yaw)*FMath::SmoothStep(.72,1.,Run));
        Cam->RunPose(Run*FVector::Dist2D(Previous,Boots)*PI/(Cam->RunStep*SeedSporeBoard::BuilderWidth/118.),
                     FMath::SmoothStep(0.,.12,Run)*(1.-FMath::SmoothStep(.8,1.,Run)));
    }
    else if(Tier>=2)
    {
        const double Coil=FMath::SmoothStep(-Load,-.31,Flight);
        const double Cut=FMath::SmoothStep(-.29,.0,Flight);
        const double BatFollow=FMath::SmoothStep(.0,.20,Flight);
        const double Reset=1.-FMath::SmoothStep(.22,.61,Flight);
        const double Back=Coil*(1.-Cut);
        const double Hop=Meteor?.99*sin(PI*FMath::SmoothStep(-.80,0.,Flight)):
            Spin?.47*sin(PI*FMath::SmoothStep(-.14,.5,Flight)):0.;
        const double Turn=Bat?(-109*Back+81*BatFollow*Reset):
            Spin?360*FMath::SmoothStep(-.69,0.,Flight)+73*BatFollow*Reset:-47*Back;
        const double Wind=Meteor?2.12*Back:Bat?1.28*Back:.29*Back;
        const double Drive=Cut*(1.-BatFollow);
        Cam->ScoopSeed(Boots,0,Wind,(Meteor?1.:.82)*Drive,
            (Spin?1.27:Bat?.9:.24)*BatFollow*Reset,Yaw+Turn,Hop,Meteor?Drive*.51:0.);
        const double Lock=FMath::SmoothStep(-.21,0.,Flight)*(1.-FMath::SmoothStep(.015,.23,Flight));
        const FVector Contact=Site+FVector(0,0,(Meteor?.17:Spin?.23:.35)*Unit);
        Cam->SetActorLocation(Boots+(Contact-Cam->SpadeEdge()).GetClampedToMaxSize(.48*Unit)*Lock);
        CuttingEdge(Coil*(1.-FMath::SmoothStep(.21,.45,Flight)));
        if(Meteor)FX.Puff(Site,Flight,1.24);
        if(Flight>=0. && Flight<.56)
        {
            const double U=Flight/.56;
            for(int Q=0;Q<4*Tier;++Q)
            {
                const double Angle=Q*2.4+(Spin?U*3.:.0);
                const double R=(.36+.28*Tier)*U*(2.-U);
                const FVector Offset(R*cos(Angle),R*sin(Angle),.24+sin(PI*U)*(.23+.16*(Q%5)));
                FX.Add(Q%3 && !Meteor?SeedFusion::Petal:SeedFusion::Star,Site+Offset*Unit,
                    (1.-U)*(.51+.11*Tier),FRotator(Q*47,U*360,Q*23));
            }
        }
    }
    else Cam->BootSeed(Boots,Site+FVector(0,0,.27*Unit),Yaw,Before<Start+KickAt && Flight>=0.?0.:Flight);

    const double T=FMath::Clamp((Flight-.065)/(Air-.065),0.,1.);
    const double Lift=4.*T*(1.-T);
    const double Peak=(Meteor?.61:Spin?.44:Bat?-.21:0.)+FMath::Min(2.32,1.02+.092*Distance+.062*Power);
    const FVector Travel=(RewardSite-Site)*T+FVector(0,0,Peak*Lift*Unit);
    const double Height=Donor->CrownHeight();
    if(Flight>=0. && Hit<0.)
    {
        const double Stretch=1.+.17*Lift-.15*(1.-FMath::SmoothStep(0.,.13,Flight));
        Donor->PresentSeed(Travel,Stretch,4.*sin(2.*PI*T));
        // The mesh's live transform carries the twist, launch squash and stage-specific scale.
        struct FEyeSocket { double X,Y,Z,W; };
        static const TMap<FString,TArray<FEyeSocket>> Pupils={
#include "SeedSporeKickSockets.inl"
        };
        if(const auto* Eyes=Pupils.Find(Donor->GetTowerId()))
        {
            const FTransform Pose=Donor->FlightCrown()->GetComponentTransform();
            const double CM=Pose.GetScale3D().X;
            for(const FEyeSocket& Eye:*Eyes)
            {
                const FVector At=Pose.TransformPosition(FVector(Eye.X,Eye.Y,Eye.Z));
                const double R=CM*Eye.W;
                // Advance only along the viewing direction to clear sculpted eyelids.
                FX.Add(SeedFusion::KickEyes,At+EyeAxis*(R*1.36+Height*.15),R*1.53*100./(11.*Unit),FRotator(0,0,48));
            }
        }

        FX.BreakGround(Site,Flight,.6+.14*Tier);
    }
    if(!Final && Hit>=0.)Result->PresentSeed({},1.-.18*sin(PI*Hit/.33),8.*sin(PI*Hit/.33));
    else Result->PresentSeed({},1.,0);
    // Follow the projected arc, then let the receiving tile occupy centre frame.
    const double Follow=FMath::SmoothStep(0.,1.,T);
    const FVector Takeoff=Site-.22*Unit*Aim-FVector(0,.5*Unit+.28*Height,0);
    const FVector Tracking=FMath::Lerp(Takeoff,Goal,.65*T+.35*Follow)-FVector(0,.84*Travel.Z,0);
    const double Wide=FMath::Max(6.3,Aspect*(2.46+.56*Height/Unit))*Unit;
    const double Size=FMath::Lerp(Wide,GoalWidth,Follow)+Lift*Unit*FMath::Min(3.,Distance*.14);
    Frame(FMath::Lerp(J==1?FusionOrigin:Goal,Tracking,Run),FMath::Lerp(J==1?double(FromWidth):GoalWidth,Size,Run));
    FX.Render(FusionMeshes);
    return;
}
