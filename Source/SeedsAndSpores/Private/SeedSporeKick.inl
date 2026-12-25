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
    const FVector Site=Donor->GetActorLocation();
    const FVector Aim=(RewardSite-Site).GetSafeNormal2D();
    const FVector Boots=Site-Unit*(.60*Aim+.13*FVector(-Aim.Y,Aim.X,0));
    const double Yaw=Aim.Rotation().Yaw;
    const double Distance=FVector::Dist2D(Site,RewardSite)/Unit;
    const double KickAt=1.16+FMath::Clamp((FVector::Dist2D(Previous,Boots)/Unit-6.)*.034,0.,.68);
    const double Air=.99+FMath::Clamp((Distance-4.)*.05,0.,.70);
    const double Now=Time-Start;
    const double Flight=Now-KickAt;
    const double Hit=Flight-Air;
    const bool Final=J==Count-1;
    if(Before<Start+KickAt-.19 && Flight>=-.19)CallSeed(Donor,true);
    if(Before<Start+KickAt && Flight>=0.)Sound(TEXT("BootThock"));
    if(Before<Start+KickAt+Air && Hit>=0.)Sound(Final && (Royal || Count==4)?TEXT("CrownGoal"):TEXT("PollenPoof"));
    if(Hit>=0.)Donor->PresentSeed({},.0001f,0);
    if(!Final)FX.ComicBurst(RewardSite,Hit,.85);
    if(Hit>=(Final?0.:.33))
    {
        Previous=Boots;
        LastKickSpot=Boots;
        Start+=KickAt+Air+.33;
        continue;
    }

    const double Run=FMath::SmoothStep(0.,KickAt-.37,Now);
    const double Stride=sin(PI*Run)*sin(6*PI*Run);
    const double Heading=(Boots-Previous).Rotation().Yaw;
    if(Flight<-.37)
        Cam->ScoopSeed(FMath::Lerp(Previous,Boots,Run),Stride,0,0,0,
                       Heading+FMath::FindDeltaAngleDegrees(Heading,Yaw)*Run);
    else Cam->BootSeed(Boots,Site+FVector(0,0,.27*Unit),Yaw,Flight);

    const double T=FMath::Clamp((Flight-.065)/(Air-.065),0.,1.);
    const double Lift=4.*T*(1.-T);
    const double Peak=FMath::Min(2.32,1.02+.092*Distance+.062*Power);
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
                // Advance only along the orthographic view ray to clear sculpted eyelids.
                FX.Add(SeedFusion::KickEyes,At+EyeAxis*(R*1.36+Height*.15),R*1.53*100./(11.*Unit),FRotator(0,0,48));
            }
        }
        if(Flight<.14)FX.Add(SeedFusion::KickFlash,Site+FVector(0,0,.27*Unit),.8,FRotator(0,0,48));
        FX.BreakGround(Site,Flight,.6);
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
