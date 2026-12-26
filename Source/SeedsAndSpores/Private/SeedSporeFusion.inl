// All fusion meshes use the board's world coordinates and normal depth testing.
// The beds stay put. Only the crowns and the root balls travel.
namespace SeedFusion
{
    enum EPart { Roots, Tendrils, Earth, Dust, Leaf, MainFX, AccentFX, Dew, Star, Petal, Hypha, PearlMist, Gas, Velvet, Fruit, Vapour, Turf, Fern, Heart, KickEyes, KickCloud, KickFlash, SilverEdge, NumParts };
    constexpr float Playback=.88f;
    constexpr double Beat=1.48, Bite=.66, Launch=.87, Descent=1.44;
    constexpr double Cell=SeedSporeBoard::Cell;
    struct FParticles
    {
        TArray<FTransform> Items[NumParts];
        void Add(EPart Type,FVector At,double Scale,FRotator Spin={0,0,0})
        {
            if(Scale>.001)Items[Type].Emplace(Spin.Quaternion(),At,FVector(Scale*Cell/100.));
        }
        void ComicBurst(FVector Site,double Age,double Force)
        {
            if(Age<0 || Age>.74)return;
            const FVector Center=Site+FVector(0,0,.38*Cell);
            if(Age<.22)
                Add(KickFlash,Center,Force*(1.13+Age*3.1),FRotator(0,0,48));
            for(int I=0;I<7;++I)
            {
                const double T=FMath::Clamp(Age/(.49+.078*(I%4)),0.,1.);
                const double Angle=2*PI*I/7.;
                const double Spread=Force*(.14+.73*T*(2.-T));
                const FVector Offset(cos(Angle)*Spread,.33*sin(Angle)*Spread,.24*T+.49*sin(Angle)*Spread);
                const double Radius=Force*(.83+.18*sin(I*7.1))*(1.-FMath::SmoothStep(.24,1.,T));
                Add(KickCloud,Center+Offset*Cell,Radius,FRotator(75*T,38*I+T*60,0));
            }
        }
        void Puff(FVector At,double Age,double Power)
        {
            if(Age<0. || Age>1.18)return;
            for(int I=0;I<13;++I)
            {
                const double T=(Age-.023*(I%4))/(.76+.11*(I%3));
                if(T<0. || T>=1.)continue;
                const double A=I*2.4;
                const FVector D(cos(A),sin(A),0);
                const double R=Power*(.16+(.50+.07*(I%5))*(1.-FMath::Square(1.-T)));
                const double Size=Power*(.87+.13*(I%4))*FMath::SmoothStep(0.,.22,T)*(1.-FMath::SmoothStep(.30,1.,T));
                Add(Dust,At+Cell*(R*D+FVector(0,0,.035+Power*T*(.26+.09*(I%3)))),Size,FRotator(0,75*I+T*40,25*T));
                const double Flight=T*1.53;
                if(Flight<1.)
                    Add(Earth,At+Cell*Power*(D*(.10+Flight*(.62+.09*(I%4)))+FVector(0,0,(1.4+.47*(I%5))*Flight*(1.-Flight))),
                        Power*(.55+.19*(I%4))*(1.-Flight*Flight),FRotator(340*Flight,75*I,440*Flight));
            }
        }
        // Chunks peel outwards from the blade. Keep each root ball on a ballistic arc.
        void BreakGround(FVector At,double Age,double Strength)
        {
            if(Age<0. || Age>.81)return;
            for(int I=0;I<9;++I)
            {
                const double T=(Age-.012*(I%4))/(.54+.075*(I%4));
                if(T<0. || T>=1.)continue;
                const double A=I*2.4+.29;
                const double R=.13+Strength*T*(.44+.12*(I%4));
                const double Z=.045+Strength*T*(1.-T)*(1.18+.36*(I%4));
                Add(Turf,At+Cell*FVector(R*cos(A),R*sin(A),Z),
                    Strength*(.78+.10*(I%3))*(1.-FMath::SmoothStep(.54,1.,T)),
                    FRotator(-280*T,137*I,134*T));
            }
        }
        void Grow(FVector At,double Age)
        {
            for(int I=0;I<6;++I)
            {
                const double T=Age-.045*(I%3);
                const double Grow=FMath::SmoothStep(0.,.52,T);
                const double Fold=FMath::SmoothStep(.65,1.42,T);
                Add(Tendrils,At-FVector(0,0,.028*Cell),(.84+.17*(I%3))*Grow*(1.-Fold),
                    FRotator(0,I*60+103*Grow+38*Fold,0));
            }
            for(int I=0;I<17;++I)
            {
                const double T=(Age-.40-.03*(I%4))/(1.13+.13*(I%4));
                if(T<0 || T>1)continue;
                const double A=I*2.4+.82*T;
                const double R=(.76+.15*(I%4))*sin(T*PI*.63);
                Add(Leaf,At+FVector(R*cos(A),R*sin(A),(.68+.18*(I%4))*sin(PI*T))*Cell,
                    (.6+.18*(I%3))*(1.-T*T),FRotator(I*17+T*390,T*141+33*I,T*300));
            }
        }
        // Branches grow out from the actual soil contact point. Small fruiting
        // bodies follow the leading edge, then vent their spores and wilt.
        void Colony(FVector Bed,double Age,double Strength)
        {
            if(Age<0. || Age>2.3)return;
            for(int I=0;I<9;++I)
            {
                const double T=Age-.062*((I*3)%5);
                if(T<=0.)continue;
                const double A=I*2.4;
                const FVector D(cos(A),sin(A),0);
                const double Reach=Strength*(.91+.09*(I%4))*FMath::SmoothStep(0.,.66,T);
                const double Fade=1.-FMath::SmoothStep(1.02,1.87,T);
                const auto Edge=Bed+D*(.43*Reach*Cell);
                // The bed spreads first, then the fruiting bodies break through its rim.
                Add(Velvet,Bed,Reach*Fade,FRotator(0,FMath::RadiansToDegrees(A),0));
                const double Sprout=FMath::SmoothStep(.34,.86,T);
                Add(Fruit,Edge,Strength*Sprout*Fade*(.68+.16*(I%3)),FRotator(0,I*137,6*sin(PI*Sprout)));
                const double Drift=FMath::SmoothStep(.12,1.95,T);
                const double Swell=FMath::SmoothStep(0.,.45,T)*(1.-FMath::SmoothStep(.64,1.84,T));
                const auto Curl=D.RotateAngleAxis(45.*Drift,FVector::UpVector);
                Add(Vapour,Edge+Cell*(Curl*(.32*Drift)+FVector(0,0,.08+(.44+.17*(I%3))*Drift)),
                    Swell*Strength*(.86+.18*(I%3)),FRotator(18*Drift,137*I+95*Drift,33*Drift));
                Add(PearlMist,Edge+Cell*(Curl*(.23*Drift)+FVector(0,0,.18+1.02*Drift)),
                    .55*Strength*Swell,FRotator(0,0,45*Drift));
            }
        }
        // A living bridge unfurls from both caps. A luminous knot carries
        // the donor's spores along the same curve into the chosen colony.
        void Thread(FVector A,FVector B,double T)
        {
            if(T<=0. || T>=1.)return;
            const FVector Across=(B-A).GetSafeNormal2D().RotateAngleAxis(90.,FVector::UpVector);
            const double Close=FMath::SmoothStep(.0,.36,T);
            const double Travel=FMath::SmoothStep(.36,.91,T);
            const double Pulse=FMath::SmoothStep(0.,.09,T)*(1.-FMath::SmoothStep(.87,1.,T));
            const double Lift=FMath::Clamp((A-B).Size()/Cell*.15,.28,1.1);
            auto Path=[&](double U,double K)
            {
                const double Flow=U*9.-T*7.;
                const double Arch=sin(PI*U);
                return FMath::Lerp(A,B,U)+Cell*Arch*(Across*(K*.19*cos(Flow)+.10*sin(PI*U*2.))+
                    FVector(0,0,Lift+K*.15*sin(Flow)));
            };
            const int Segments=FMath::Clamp(FMath::CeilToInt((A-B).Size()/Cell*4),16,32);
            for(int K=-1;K<=1;++K)
            for(int Side=0;Side<2;++Side)
            {
                FVector Prior=Side?B:A;
                for(int J=1;J<=Segments;++J)
                {
                    const double F=.5*Close*J/Segments;
                    const double U=Side?1.-F:F;
                    const FVector P=Path(U,K),V=P-Prior;
                    const double Radius=Cell*Pulse*(K?.61:1.05);
                    if(V.SizeSquared()>.001)
                        Items[Hypha].Emplace(V.Rotation().Quaternion(),Prior,FVector(V.Size()*1.04,Radius,Radius)*.01);
                    if(J==Segments && Close<1.)Add(PearlMist,P,Pulse*1.62);
                    Prior=P;
                }
            }
            if(T<.34)return;
            const double Head=.5+.5*Travel;
            auto Facing=(Path(Head+.001,0)-Path(Head-.001,0)).Rotation();
            Facing.Roll=540*T;
            Add(Heart,Path(Head,0),1.39*Pulse*FMath::SmoothStep(.34,.45,T),Facing);
            for(int J=1;J<=5;++J)
            {
                const double U=Head-.022*J;
                const double Weight=Pulse*(1.-J/6.);
                Add(Vapour,Path(U,0),Weight*.95,FRotator(0,76*J,130*T));
            }
        }
        void Spores(FVector Origin,double Age,double Force)
        {
            for(int I=0;I<19;++I)
            {
                const double T=(Age-.041*(I%6))/(1.+.26*(I%5));
                if(T<=0 || T>=1.)continue;
                const double A=I*2.4+1.5*T;
                const double R=(.24+.14*(I%6))*sqrt(T)*Force;
                const auto At=Origin+Cell*FVector(R*cos(A),R*sin(A),T*(.5+.2*(I%5))*Force);
                const double Fade=sin(PI*sqrt(T));
                if(I%4==0)Add(Gas,At,Force*Fade*(.92+.12*(I%3)),FRotator(0,I*63+120*T,90*T));
                Add(PearlMist,At+FVector(0,0,.11*Cell),Force*Fade*(.68+.21*(I%4)),FRotator(I*16,0,46*T));
            }
        }
        void Render(const TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Batches)
        {
            for(int I=0;I<NumParts;++I)
            {
                auto* Batch=Batches[I].Get();
                if(!Batch->GetStaticMesh())continue;
                auto& Draw=Items[I];
                // Keep dynamic buffers across frames, including the quiet frames between scoops.
                const int N=Batch->GetInstanceCount();
                if(!Draw.Num()){Batch->SetVisibility(false);continue;}
                if(N<Draw.Num())
                {
                    Batch->ClearInstances();
                    const int InitialCapacity=I==SilverEdge?36:I==Velvet || I==Fruit?18:I==Vapour?24:I==Hypha?192:I==Turf?10:I==Fern?6:I==PearlMist?96:I==Leaf?35:I==Tendrils?6:I==Roots?4:I>=MainFX?Draw.Num():13;
                    // Grow by half when a larger burst arrives instead of rebuilding for each particle.
                    const int Capacity=FMath::Max3(InitialCapacity,Draw.Num(),N+N/2);
                    Draw.Reserve(Capacity);
                    while(Draw.Num()<Capacity)Draw.Emplace(FQuat::Identity,Draw[0].GetLocation(),FVector::ZeroVector);
                    Batch->AddInstances(Draw,false,true,false);
                }
                else
                {
                    Draw.Reserve(N);
                    while(Draw.Num()<N)Draw.Emplace(FQuat::Identity,Draw[0].GetLocation(),FVector::ZeroVector);
                    Batch->BatchUpdateInstancesTransforms(0,Draw,true,true,true);
                }
                Batch->SetVisibility(true);
            }
        }
    };
#include "SeedSporeFlourishes.inl"
#include "SeedSporeCrown.inl"

    static void BindSignature(TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Batches,const FString& Product)
    {
        if(const auto* Show=Signature(Product))
        {
            for(int I=MainFX;I<=AccentFX;++I)
            {
                const TCHAR* Name=I==MainFX?Show->Main:Show->Accent;
                const FString Path=FString::Printf(TEXT("/Game/Art/Gameplay/BotanicalFX/SM_%s.SM_%s"),Name,Name);
                Batches[I]->ClearInstances();
                Batches[I]->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
            }
        }
    }
}

void ASeedSporeDefenseController::PrepareFusionMeshes(ASeedSporeDefensePawn* KeeperPawn)
{
    if(!FusionMeshes.IsEmpty())return;
    for(const TCHAR* Piece:{TEXT("Root"),TEXT("Shoot"),TEXT("Clod"),TEXT("Dust"),TEXT("Leaf"),TEXT(""),TEXT(""),TEXT("Dew"),TEXT("Star"),TEXT("BloomPetal"),TEXT("Hypha"),TEXT("SporePearl"),TEXT("MistCap"),TEXT("VelvetMat"),TEXT("FruitingMould"),TEXT("MouldVapour"),TEXT("ShovelTurf"),TEXT("SpringFern"),TEXT("SporeHeart"),TEXT("KickEye"),TEXT("KickCloud"),TEXT("KickFlash"),TEXT("SilverEdge")})
    {
        auto* Mesh=NewObject<UInstancedStaticMeshComponent>(KeeperPawn);
        Mesh->SetAbsolute(true,true,true);
        if(*Piece)
        {
            const FString Path=FusionMeshes.Num()==SeedFusion::SilverEdge?
                FString(TEXT("/Game/Art/Gameplay/Garden/SM_SilverEdge.SM_SilverEdge")):
                FusionMeshes.Num()>=SeedFusion::Dew?
                FString::Printf(TEXT("/Game/Art/Gameplay/BotanicalFX/SM_%s.SM_%s"),Piece,Piece):
                FString::Printf(TEXT("/Game/Art/Gameplay/Nursery/SM_Fusion%s.SM_Fusion%s"),Piece,Piece);
            Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
        }
        Mesh->SetVisibility(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->RegisterComponent();
        FusionMeshes.Add(Mesh);
    }
}

// The game uses a perspective camera tilted toward the garden. Framing is
// relative to the crown, with the same screen centre on tablets and phones.
void ASeedSporeDefenseController::FrameWaveStart()
{
    SelectedWorldTower.Reset();
    SelectedRock.Reset();
    SelectedEnemy.Reset();
    TouchDetails.Reset();
    MineOpen=SwapOpen=bRelocating=bTargeting=false;
    ViewedRecipe=INDEX_NONE;
    auto* Cam=Cast<ASeedSporeDefensePawn>(GetPawn());
    if(!Cam)return;
    CancelCameraEase();
    CameraFrom=Cam->GetFocus();
    CameraTo=Cam->GetActorLocation();
    CameraTo.Z=CameraFrom.Z;
    FromWidth=Cam->GetViewWidth();
    // Keep a wider manual zoom. Cap additional pullback so it doesn't accumulate each round.
    const float CellWidth=float(SeedSporeBoard::Cell);
    ReturnWidth=FMath::Max(FromWidth,1.25f*FMath::Clamp(FromWidth*1.12f,22.f*CellWidth,27.f*CellWidth));
    if(ReducedMotion)
    {
        Cam->Zoom(ReturnWidth/FromWidth);
        Cam->LookAtPoint(CameraTo);
    }
    else ReturnTime=0.f;
}

// One interruptible move per planting turn or accepted order. Never pin the
// player's view to the gardener while they look around for their next tile.
void ASeedSporeDefenseController::FramePlanting(const FVector* Plot)
{
    auto* Cam=Cast<ASeedSporeDefensePawn>(GetPawn());
    auto* Game=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(!Cam || !Game || Game->bSchool || Game->IsGameOver() || Fusing() || bGesture || TourTime>=0)return;
    CancelCameraEase();
    int W=0,H=0;
    GetViewportSize(W,H);
    const double Unit=SeedSporeBoard::Cell;
    const float BuildWidth=1.10*1.12*Unit*FMath::Clamp(7.1*W/FMath::Max(H,1),14.6,17.0);
    CameraFrom=Cam->GetFocus();
    FromWidth=Cam->GetViewWidth();
    // A placement preserves a player's closer inspection zoom.
    ReturnWidth=Plot?FMath::Min(FromWidth,BuildWidth):BuildWidth;
    CameraTo=Plot?*Plot:Cam->GetActorLocation();
    CameraTo.Z=CameraFrom.Z;
    CameraTo.Y-=.042*ReturnWidth+(Plot?.16:.48)*Unit;
    if(ReducedMotion)
    {
        Cam->Zoom(ReturnWidth/FromWidth);
        Cam->LookAtPoint(CameraTo);
        return;
    }
    if(Plot)
        PlotDuration=FMath::Clamp(.25f+.05f*float(FVector::Dist2D(CameraTo,CameraFrom)/Unit),.29f,.72f);
    ReturnTime=0.f;
}

void ASeedSporeDefenseController::FocusSeed()
{
    auto* Cam=Cast<ASeedSporeDefensePawn>(GetPawn());
    auto* Plant=SelectedWorldTower.Get();
    if(!Cam || !Plant || InventoryOpen || Fusing())return;
    CancelCameraEase();
    CameraFrom=Cam->GetFocus();
    CameraTo=Plant->GetActorLocation()-FVector(0,.042*Cam->GetViewWidth()+Plant->CrownHeight()*.35,0);
    FromWidth=ReturnWidth=Cam->GetViewWidth();
    FocusSeedTarget=Plant;
    FocusTime=0.f;
    if(ReducedMotion){Cam->LookAtPoint(CameraTo);FocusTime=-1.f;}
}

void ASeedSporeDefenseController::UpdateSeedCamera(ASeedSporeDefensePawn* Cam,float Dt)
{
    if(bGesture || (FocusTime>=0 && (!FocusSeedTarget.IsValid() || FocusSeedTarget!=SelectedWorldTower)))
    { CancelCameraEase();return; }
    const bool Back=ReturnTime>=0;
    float& Clock=Back?ReturnTime:FocusTime;
    Clock+=Dt;
    const float Duration=Back?(PlotDuration>0.f?PlotDuration:1.28f):.43f;
    const float T=FMath::SmoothStep(0.f,Duration,Clock);
    if(Back || FromWidth!=ReturnWidth)Cam->Zoom(FMath::Lerp(FromWidth,ReturnWidth,T)/Cam->GetViewWidth());
    Cam->LookAtPoint(FMath::Lerp(CameraFrom,CameraTo,double(T)));
    if(Clock>=Duration){Clock=-1.f;PlotDuration=0.f;}
}

float ASeedSporeDefenseController::RevealRate() const
{
    return SeedFusion::Rate*(WaterBranch!=INDEX_NONE || FusionRecipe!=INDEX_NONE?1.f:1.25f);
}

bool ASeedSporeDefenseController::BeginFusion(ASeedSporeDefenseGameMode* Game,int Count,int Upgrade)
{
    if(Fusing())return true;
    auto* Cam=Cast<ASeedSporeDefensePawn>(GetPawn());
    auto* Choice=SelectedWorldTower.Get();
    if(ReducedMotion || !Choice || !Cam || Game->IsGameOver())return false;
    FString Product;
    TArray<ASeedSporeTower*> Parts;
    const bool Water=Upgrade!=INDEX_NONE;
    if(Water)
    {
        const FString Source=Choice->GetTowerId();
        const auto Options=Game->GetUpgradeTargets(Source);
        if(!Options.IsValidIndex(Upgrade) || Game->Draft.Contains(Choice) ||
            Game->GetGold()<Game->GetUpgradeCost(Source,Options[Upgrade]))return false;
        Product=Options[Upgrade];
        Parts.Add(Choice);
    }
    else if(Count)
    {
        if(!Game->CanMerge(Choice,Count,Product))return false;
        Parts.Add(Choice);
        for(const auto& Seed:Game->Draft)
            if(Parts.Num()<Count && Seed.IsValid() && Seed.Get()!=Choice && Seed->GetTowerId()==Choice->GetTowerId())
                Parts.Add(Seed.Get());
        if(Parts.Num()!=Count)return false;
    }
    else
    {
        if(ViewedRecipe==INDEX_NONE || !Game->MatchRecipe(Choice,ViewedRecipe,Parts,Product))return false;
    }
    if(Parts.Num()<(Water?1:2) || Parts[0]!=Choice)return false;
    for(auto* Part:Parts)FusionSeeds.Add(Part);
    WaterBranch=Upgrade;
    FusionRecipe=(Count || Water)?INDEX_NONE:ViewedRecipe;
    static const TMap<FString,int32> BloomStages={
#include "SeedSporeBloomTiers.inl"
    };
    const auto* Row=Game->GetReferenceData()->FindTowerRecord(Product);
    FString Grade;
    if(Row)Row->TryGetStringField(TEXT("grade"),Grade);
    const int Rank=SeedSporeGrades::Keys.IndexOfByKey(Grade);
    const bool DraftRecipe=!Count && Game->Draft.Contains(Choice);
    FusionSpore=Row && USeedSporeDataSubsystem::IsSporeRecord(*Row);
    FusionNetwork=FusionSpore && Choice->IsSpore() && !Water;
    if(Rank==5 || BloomStages.FindRef(Product)>=6)MergeShow=EMergeShow::Ancient;
    else if(DraftRecipe)MergeShow=EMergeShow::OneShot;
    else if(!Count || Rank>=3 || Count==4)MergeShow=EMergeShow::Bloom;
    else MergeShow=EMergeShow::Bud;
    RewardSite=Choice->GetActorLocation();
    CancelCameraEase();
    BladeHistory.Reset();
    FusionTime=0;RevealTime=-1;ImpactHold=0;KeeperHome=Cam->GetActorLocation();
    PrepareFusionMeshes(Cam);
    FusionStrength=BloomStages.FindRef(Product);
    // Grade is the output tier for doubles. Direct recipe stages range from 0 to 4.
    FusionPower=Count?FMath::Clamp(Rank,1,5):Water?FMath::Clamp(2+FusionStrength/3,2,5):FMath::Clamp(FusionStrength+1,1,5);
    if(DraftRecipe)FusionPower=FMath::Max(3,FusionPower);
    const auto* Signature=SeedFusion::Signature(Product);
    FusionStyle=Signature?int(Signature->Kind):int(GetTypeHash(Product)%25);
    if(Signature)SeedFusion::BindSignature(FusionMeshes,Product);
    CameraFrom=Cam->GetFocus();
    FromWidth=ReturnWidth=Cam->GetViewWidth();
    FusionOrigin=CameraFrom;
    TouchDetails.Reset();
    bSteer=bHasPreview=false;
    if(PlacementMarker)PlacementMarker->SetActorHiddenInGame(true);
    DisableInput(this);
    return true;
}

void ASeedSporeDefenseController::PlayFusion(ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Cam,float Dt)
{
    constexpr double Unit=SeedSporeBoard::Cell;
    const int Count=FusionSeeds.Num();
    auto* Result=FusionSeeds[0].Get();
    auto Sound=[&](FName Id){if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(Id);};
    auto Finish=[&](bool Success)
    {
        for(auto Seed:FusionSeeds)if(Seed.IsValid())Seed->PresentSeed({},0,0);
        for(auto& Mesh:FusionMeshes)Mesh->SetVisibility(false);
        Cam->StopPlanting();
        if(!Success)Cam->SetActorLocation(KeeperHome);
        else Cam->FacePlant(RewardSite);
        Cam->MoveKeeper(0.f);
        FusionSeeds.Reset();
        FusionRecipe=INDEX_NONE;WaterBranch=INDEX_NONE;
        RevealTime=-1.f;
        EnableInput(this);
        CameraFrom=Cam->GetFocus();
        FromWidth=Cam->GetViewWidth();
        if(Success)ReturnWidth=FMath::Min(SeedSporeBoard::MaxViewWidth,FMath::Max3(ReturnWidth,FromWidth*1.36f,float(Unit*16)));
        CameraTo=Success?RewardSite-FVector(0,.042*ReturnWidth+Result->CrownHeight()*.35,0):FusionOrigin;
        ReturnTime=0.f;
        RewardAt=SeedRewardAt=-100.;
        MergeOrigins.Reset();
    };
    if(!Result || Game->IsGameOver()){Finish(false);return;}
    SeedFusion::FParticles FX;
    // Accelerate the scoops and merge. Give special recipes a full second to perform after impact.
    const bool Water=WaterBranch!=INDEX_NONE;
    const bool Kicking=!Water && FusionRecipe==INDEX_NONE;
    // Keep reveals at their established tempo. Give the keeper time to
    // transfer weight and complete each stroke before the impact cue.
    const bool Performing=RevealTime<0.f && !Water && !FusionNetwork;
    const float Rate=RevealTime>=0.f || Water?RevealRate():float(SeedFusion::Rate*1.25);
    const int Power=FusionPower;
    const bool BareKick=Kicking && FusionSeeds.IsValidIndex(1) && FusionSeeds[1].IsValid() && FusionSeeds[1]->GrowthTier()<2;
    Cam->SetTools(Water,!Water && !FusionNetwork && !BareKick && !(FusionSpore && RevealTime>=0));
    const bool Royal=Power>=4;
    // A single playback multiplier keeps shovel contacts, audio and the reveal in sync.
    // Use one tempo per action. Hold only the cinematic clock on the impact pose.
    const float Tempo=(Water || Kicking?1.f:1.10f)*1.25f*(Water?1.f:Kicking && Count==2?1.35f:1.25f);
    if(ImpactHold>0.f)
    {
        ImpactHold=FMath::Max(0.f,ImpactHold-Dt*1.25f);
        return;
    }
    const float KickRate=Kicking && Count==4 && RevealTime<0 ? 1.5f : 1.f;
    const float Step=Tempo*(Performing?FMath::Min(Dt,1.f/30.f):
        FMath::Min(.045f,Dt)*Rate*SeedFusion::Playback*(Water?1.f:1.15f));
    const double Before=FusionTime;
    FusionTime+=Step*KickRate;
    const double Time=FusionTime;
    const double RecallAt=SeedFusion::Beat*Count;
    const bool Ancient=MergeShow==EMergeShow::Ancient;
    const bool Volley=MergeShow==EMergeShow::OneShot;
    const bool Bud=MergeShow==EMergeShow::Bud;
    const double Duration=SeedFusion::Descent+(Ancient?.58:Volley?.28:Bud?0.:.15);
    const double MidWidth=6.15*Unit;
    int32 PixelsX=0,PixelsY=0;
    GetViewportSize(PixelsX,PixelsY);
    const double Aspect=double(PixelsX)/FMath::Max(1,PixelsY);
    auto Frame=[&](FVector Point,double Width)
    {
        Cam->Zoom(float(Width/Cam->GetViewWidth()));
        Cam->LookAtPoint(Point);
    };
    const FVector Landing=RewardSite+FVector(0,.08,.11)*Unit;
    const FVector Stance(-.76,-.055,0.);
    // Tangible impact beat anchored to the contact point, shared by all recipes.
    auto ContactBurst=[&](FVector At,double AgeSince,double Strength)
    {
        if(AgeSince<0 || AgeSince>.22 || UsesReducedMotion())return;
        if(AgeSince<Step && Step>0.f)ImpactHold=FMath::Max(ImpactHold,.026f+.003f*Power);
        const double T=AgeSince/.22;
        const FVector Centre=At+FVector(0,.18,.37)*Unit;
        // Tapered silver impact rays in world space. Leave the centre clear
        // after the contact flash so the upgraded silhouette reads immediately.
        for(int Ray=0;Ray<5+2*Power;++Ray)
        {
            const double Angle=2.4*Ray+.18*Power;
            const FVector Dir=FVector(cos(Angle),.7*sin(Angle),.32+.24*cos(Angle*3)).GetSafeNormal();
            const double Reach=(.44+.19*(Ray%3))*Strength*(1.-T*T);
            const double Radius=.11+T*(.74+.1*Power)+Reach*.5;
            const double Wide=Unit*.0032*Strength*(1.-T);
            FX.Items[SeedFusion::SilverEdge].Emplace(Dir.Rotation(),Centre+Dir*Unit*Radius,
                FVector(Reach*Unit*.01,Wide,Wide));
        }
        if(T<.43)FX.Add(SeedFusion::KickFlash,Centre,(1.-T)*Strength*1.62,FRotator(0,0,48));
        for(int I=0;I<8+Power;++I)
        {
            const double A=I*2.4;
            const double R=Strength*(.16+.63*T*(2.-T));
            FX.Add(SeedFusion::Star,Centre+Unit*FVector(R*cos(A),R*sin(A)*.78,.15*T+.18*sin(A)),
                Strength*(1.-T)*.48,FRotator(0,I*47,180*T));
        }
    };
    const FVector CastStance(-.87,-.12,0.);
    // Sample the live tool tip. Clip old segments between beats and taper in animation time.
    auto CuttingEdge=[&](double Weight)
    {
        if(Weight<=0. || UsesReducedMotion()){BladeHistory.Reset();return;}
        const auto Tip=Cam->SpadeEdge();
        const double Span=.14+.046*Power;
        if(!BladeHistory.IsEmpty() && (Time-BladeHistory.Last().Key>.24 ||
           FVector::DistSquared(Tip,BladeHistory.Last().Value)>FMath::Square(1.8*Unit)))BladeHistory.Reset();
        BladeHistory.Emplace(Time,Tip);
        while(BladeHistory.Num()>19 || Time-BladeHistory[0].Key>Span)
            BladeHistory.RemoveAt(0,1,EAllowShrinking::No);
        for(int K=1;K<BladeHistory.Num();++K)
        {
            const auto A=BladeHistory[K-1].Value,B=BladeHistory[K].Value;
            const double Length=(B-A).Size();
            if(Length<.002*Unit)continue;
            const double Fade=Weight*(1.-(Time-BladeHistory[K].Key)/Span);
            const auto Mid=(A+B)*.5;
            const double Width=(.19+.095*Power)*Fade*Unit/100.;
            const auto Axis=(B-A).Rotation();
            FX.Items[SeedFusion::SilverEdge].Emplace(Axis,Mid,FVector(Length*.0106,Width,Width));
            if(Royal)
                FX.Items[SeedFusion::SilverEdge].Emplace(Axis,Mid+FVector(0,-.045,.09)*Unit,
                    FVector(Length*.0104,Width*.34,Width*.34));
            if(Power>=3 && K%4==1)
                FX.Add(SeedFusion::Star,A,.40*Fade,FRotator(Time*180,K*48,37));
        }
    };
    auto Walk=[&](FVector A,FVector B,double T,double Wind,double Press,double Toss)
    {
        T=FMath::Clamp(T,0.,1.);
        const double S=FMath::SmoothStep(0.,1.,T);
        const double Run=FMath::Square(sin(PI*T));
        const double Distance=FVector::Dist2D(A,B);
        const double PhaseRadians=S*Distance*PI/(Cam->RunStep*SeedSporeBoard::BuilderWidth/118.);
        const float Stride=Run*sin(PhaseRadians);
        const double Heading=(B-A).Rotation().Yaw;
        const double Turn=FMath::FindDeltaAngleDegrees(-11.,Heading);
        const float Face=-11.+Turn*FMath::SmoothStep(0.,.16,T)*(1.-FMath::SmoothStep(.8,1.,T));
        Cam->ScoopSeed(FMath::Lerp(A,B,S),Stride,Wind,Press,Toss,Face);
        if(Distance>.12*Unit)Cam->RunPose(PhaseRadians,FMath::SmoothStep(0.,.15,T)*(1.-FMath::SmoothStep(.81,1.,T)));
    };
    if(Water && RevealTime<0)
    {
        const double Zoom=FMath::SmoothStep(0.,.82,Time);
        const double CloseWidth=FMath::Max(6.8,Aspect*(2.6+.7*Result->CrownHeight()/Unit))*Unit;
        Frame(FMath::Lerp(CameraFrom,RewardSite-FVector(.54,.65,0)*Unit,Zoom),FMath::Lerp(double(FromWidth),CloseWidth,Zoom));
        const FVector ThrowAt=RewardSite+FVector(-1.57,.23,0)*Unit;
        if(Time<.81)Walk(KeeperHome,ThrowAt,Time/.81,0,0,0);
        else
        {
            const double Lob=FMath::SmoothStep(.89,1.17,Time);
            Cam->ScoopSeed(ThrowAt,0,1.-Lob,0,1.-Lob,-8+(14+Power*4)*sin(PI*Lob),0,Lob);
            Cam->SetTools(true,false,Lob);
            if(Before<1.04 && Time>=1.04)Sound(TEXT("CrownSplash"));
            for(int I=0;I<28;++I)
            {
                const double T=(Time-1.04-.018*(I%9))/.53;
                if(T<=0 || T>=1)continue;
                const double A=I*2.4;
                const FVector Start=ThrowAt+FVector(.38,0,.69)*Unit;
                const FVector End=Landing+FVector(.37*cos(A),.33*sin(A),.04)*Unit;
                const auto Arc=FMath::Lerp(Start,End,T)+FVector(0,0,(.43+.127*(I%6))*4*T*(1.-T)*Unit);
                FX.Add(I%5?SeedFusion::Dew:SeedFusion::Leaf,Arc,.28+.077*(I%4),FRotator(240*T,I*39,180*T));
            }
            FX.Grow(Landing,Time-1.42);
            if(Before<1.34 && Time>=1.34)Sound(TEXT("BudShiver"));
            if(Time>=1.33 && !ReducedMotion)
            {
                // Wind up at the roots while the water lands. The soil bed never moves.
                const double U=FMath::Clamp((Time-1.33)/.41,0.,1.);
                const double Shake=sin(4*PI*U)*sin(PI*U);
                const double Tuck=FMath::SmoothStep(.52,1.,U);
                Result->PresentSeed({},1.+.07*Shake-.52*Tuck,9.*Shake,5.*Shake);
            }
        }
        if(Time<1.74){FX.Render(FusionMeshes);return;}
        if(!Game->TryUpgradePlacedTower(Result,WaterBranch)){Finish(false);return;}
        UpgradeBranch=0;FeedbackUntil=0;RevealTime=0;
        RewardName=Result->GetBotanicalDisplayName();
    }
    if(RevealTime<0)
    {
        for(auto Seed:FusionSeeds)if(!Seed.IsValid()){Finish(false);return;}
        if(Kicking)
        {
#include "SeedSporeKick.inl"
        }
        else if(FusionSpore)
        {
#include "SeedSporeMycelium.inl"
        }
        else
        {
        // The receiving seed is dug up last. Every root leaves the frame before recall.
        for(int J=0;J<Count;++J)
        {
            auto* Seed=FusionSeeds[(J+1)%Count].Get();
            const double StartTime=J*SeedFusion::Beat;
            const double Age=Time-StartTime;
            if(Age<0.)continue;
            if(Before<StartTime+.41 && Age>=.41)CallSeed(Seed,true);
            if(Before<StartTime+SeedFusion::Bite && Age>=SeedFusion::Bite)Sound(TEXT("SpadeBite"));
            if(Before<StartTime+SeedFusion::Launch && Age>=SeedFusion::Launch)Sound(TEXT("RootVault"));
            const FVector Stem=Seed->StemBase();
            const FVector Site=Seed->GetActorLocation();
            const double Height=Seed->CrownHeight();
            const double Width=FMath::Max(MidWidth,(1.68+.81*Height/Unit)*Aspect*Unit);
            const auto Focal=[&](const ASeedSporeTower* Part)
            {
                return Part->GetActorLocation()-FVector(.21*Unit,.51*Unit+.31*Part->CrownHeight(),0);
            };
            if(Age<SeedFusion::Beat)
            {
                const auto* Prior=J?FusionSeeds[J].Get():nullptr;
                const FVector Last=Prior?Prior->GetActorLocation()+Stance*Unit:KeeperHome;
                const double Wind=FMath::SmoothStep(.22,.48,Age)*(1.-FMath::SmoothStep(.48,.74,Age));
                const double Press=FMath::SmoothStep(.46,.71,Age)*(1.-FMath::SmoothStep(.83,1.,Age));
                const double Toss=FMath::SmoothStep(.82,1.09,Age)*(1.-FMath::SmoothStep(1.14,1.44,Age));
                const double Spring=sin(PI*FMath::Clamp((Age-.85)/.53,0.,1.));
                const auto Feet=Site+Stance*Unit+FVector(0,0,Unit*Spring*(Royal?.15:.07));
                if(Age<.48)Walk(Last,Feet,Age/.48,1.62*Wind,.78*Press,0);
                else
                {
                    const double Twist=(.56*FMath::SmoothStep(.48,.59,Age)-FMath::SmoothStep(.59,.73,Age)+
                        .94*FMath::SmoothStep(.82,1.04,Age))*(1.-FMath::SmoothStep(1.04,1.41,Age));
                    Cam->ScoopSeed(Feet,0,1.62*Wind,.78*Press,(Volley || Royal?1.34:1.16)*Toss,
                        -11+(28+8*Power)*Twist);
                    CuttingEdge(FMath::SmoothStep(.48,.60,Age)*(1.-FMath::SmoothStep(1.07,1.34,Age)));
                }
                if(Royal && Before<StartTime+.52 && Age>=.52)Sound(TEXT("SpadeWhip"));
                const double Pan=FMath::SmoothStep(0.,.51,Age);
                const double PriorWidth=Prior?FMath::Max(MidWidth,(1.68+.81*Prior->CrownHeight()/Unit)*Aspect*Unit):FromWidth;
                const double Sweep=FMath::Min(Unit*2.,.19*FVector::Dist2D(Last,Site))*sin(PI*Pan);
                Frame(FMath::Lerp(Prior?Focal(Prior):FusionOrigin,Focal(Seed),Pan),FMath::Lerp(PriorWidth,Width,Pan)+Sweep);
            }
            const double Pull=FMath::Clamp((Age-.84)/.58,0.,1.);
            const double S=FMath::SmoothStep(0.,1.,Pull);
            const double Anticipation=FMath::SmoothStep(.63,.80,Age)*(1.-S);
            const double Lift=Pull*(.56+Pull*1.18);
            FVector Pos=Stem+FVector(.39*S*Unit,.04*S*Unit,Lift*(Width/Aspect+Unit)*.76);
            double Size=1.-.12*Anticipation-.28*S;
            double Spin=J%2?-98*S:98*S,Pitch=9*Anticipation-47*S;
            ContactBurst(Site,Age-SeedFusion::Bite,.69+.08*Power);
            FX.Puff(Stem,Age-.84,.64);
            FX.BreakGround(Site,Age-.84,Royal?.95:.71);
            if(Pull>=1. && Time<RecallAt)
            {
                Seed->PresentSeed(FVector(0,0,Unit*6),.0001f,0);
                continue;
            }
            if(Time>=RecallAt)
            {
                // Descend from above, fan out long enough to read each ingredient,
                // then sweep the roots together at the centre of the destination bed.
                const double Return=(Time-RecallAt)*SeedFusion::Descent/Duration;
                const double Delay=Volley?.036*J:.10*J;
                const double Fall=FMath::SmoothStep(Delay,.67+Delay,Return);
                const double Close=FMath::SmoothStep(.94,SeedFusion::Descent,Return);
                const double Sweep=FMath::SmoothStep(.19,1.43,Return);
                const double Direction=FusionStyle%2?-1.:1.;
                const double Twist=Ancient?7.4:Royal?4.3+.22*(FusionStyle%6):Power>=3?2.63:Power==2?1.44:.65;
                const double A=PI*.08+2*PI*J/Count+Direction*Twist*Sweep+.58*Close;
                const double Orbit=(1.-Close)*(1.02+.31*(1.-Fall)+.10*Power*sin(PI*Sweep));
                const double Drop=(1.-Fall)*5.6;
                // Ordinary pairs pop together. A one-shot catches the whole
                // hand in a fan. Ancient ingredients cross in a high spiral.
                const double Fan=2.*J/(Count-1.)-1.;
                const double X=Volley?(Fan*(1.18+.19*Power*sin(PI*Sweep))+.15)*(1.-Close):cos(A)*Orbit;
                const double Y=Volley?.08*(1.-Close):sin(A)*Orbit*.57;
                const double Crest=Volley?.55*(1.-Fan*Fan)+.2*sin(PI*Sweep):Ancient?.44+.39*cos(A):
                    Royal?.31+.30*sin(2*A):Power>=2?.21*(1.+cos(A)):0.;
                const double Z=Drop+(.69+Crest+.22*sin(PI*Close))*(1.-Close);
                Pos=Landing+FVector(X,Y,Z)*Unit;
                if(Power>=2 || Volley)
                {
                    for(int K=1;K<=Power+2;++K)
                    {
                        const double B=A-Direction*.17*K;
                        const FVector Trail=Volley?FVector(X+.045*K*Fan,Y,Z+.083*K):FVector(Orbit*cos(B),Orbit*sin(B)*.57,Z-.055*K);
                        FX.Add(Royal && K%3==0?SeedFusion::Star:Power>=3?SeedFusion::Petal:SeedFusion::Leaf,Landing+Trail*Unit,(.86-.09*K)*Fall*(1.-Close),FRotator(48*K,87*K+Return*225,33*K));
                    }
                }
                Size=FMath::Min(.96,1.10*Unit/FMath::Max(.25*Unit,Height))*(1.-.998*Close);
                Spin=(J%2?-1:1)*(136*(1.-Fall)+88*Close);
                Pitch=24*(1.-Fall)+18*Close;
            }
            Seed->PresentSeed(Pos-Stem,Size,Spin,Pitch);
            if(Pull>0.)FX.Add(SeedFusion::Roots,Pos,Size*FMath::SmoothStep(0.,.14,Pull),FRotator(Pitch,77+Spin,0));
        }
        if(Time<RecallAt){FX.Render(FusionMeshes);return;}
        if(Before<RecallAt)Sound(Power>=3?TEXT("CrownRush"):TEXT("SeedRecall"));
        const double Return=(Time-RecallAt)*SeedFusion::Descent/Duration;
        const double Ease=FMath::SmoothStep(0.,.55,Return);
        const double Closing=FMath::SmoothStep(.92,SeedFusion::Descent,Return);
        const double Width=FMath::Max(MidWidth,(1.68+.81*Result->CrownHeight()/Unit)*Aspect*Unit);
        const double MergeWidth=FMath::Max(6.4,Aspect*3.64)*Unit;
        Frame(RewardSite-FVector(.21*Unit*(1.-Ease),FMath::Lerp(.51*Unit+.31*Result->CrownHeight(),(.94-.49*Closing)*Unit,Ease),0),
            FMath::Lerp(Width,MergeWidth,Ease)-Closing*.85*Unit);
        // Keep the boots' contact shadows on the soil. The keeper springs up
        // with the shovel cocked, then swings forward as the roots converge.
        const double Crouch=FMath::SmoothStep(.32,.59,Return)*(1.-FMath::SmoothStep(.59,.74,Return));
        const double Leap=FMath::Clamp((Return-.59)/.85,0.,1.);
        const double Jump=4.*Leap*(1.-Leap)*(Ancient?1.10:Volley?.94:Bud?.63:.81);
        const double Load=FMath::SmoothStep(.38,.91,Return);
        const double Swing=FMath::SmoothStep(1.07,1.44,Return);
        const double Wind=Load*(1.-Swing*Swing);
        const double Slam=Swing*Swing;
        const double Yaw=(Ancient || Royal)?360.*FMath::SmoothStep(.59,1.23,Return):Power==3?32.*sin(PI*Leap):0.;
        const FVector Boots=RewardSite+(FMath::Lerp(Stance,CastStance,Ease)+FVector(-.26*Jump,-.08*Jump,0))*Unit;
        Cam->ScoopSeed(Boots,-sin(PI*Ease)*cos(PI*Ease*3.),.48*Wind,Crouch,Wind,Yaw-11-28*Wind,Jump,Slam);
        const double Whip=RecallAt+Duration*.82;
        if(Before<Whip && Time>=Whip)Sound(TEXT("SpadeWhip"));
        CuttingEdge(FMath::SmoothStep(.48,.68,Return)*(1.-FMath::SmoothStep(1.21,1.43,Return)));
        FX.Puff(RewardSite+CastStance*Unit,Return-.59,.43);
        const double CastAt=RecallAt+Duration*.685;
        if(Before<CastAt && Time>=CastAt)Sound(Volley || Power>=3?TEXT("SeedSurge"):TEXT("ShovelCast"));
        if(Return>=SeedFusion::Descent)Sound(TEXT("SpadeSlam"));
        if(Return<SeedFusion::Descent)
        {
            FX.Grow(Landing,Return-SeedFusion::Descent+.25);
            FX.Render(FusionMeshes);
            return;
        }
        }
        // Only mutate the board once, at impact. Never consume a different
        // ingredient if the preview became invalid during the shot.
        for(auto Seed:FusionSeeds)Seed->PresentSeed({},0,0);
        const bool Recipe=FusionRecipe!=INDEX_NONE;
        if(Recipe)
        {
            TArray<ASeedSporeTower*> Check;
            FString Product;
            if(!Game->MatchRecipe(Result,FusionRecipe,Check,Product) || Check.Num()!=Count ||
                Check.ContainsByPredicate([&](auto* Seed){return !FusionSeeds.Contains(Seed);}))
            {Finish(false);return;}
            while(Game->GetCurrentRecipeIndex()!=FusionRecipe)Game->SelectNextRecipe(1);
        }
        if(!(Recipe?Game->Combine(Result):Game->TryMergePlacedTowers(Result,Count)))
        {Finish(false);return;}
        SelectedWorldTower=Result;
        ViewedRecipe=INDEX_NONE;UpgradeBranch=RecipePage=0;
        RevealTime=0;
        RewardName=Result->GetBotanicalDisplayName();
        RewardSite=Result->GetActorLocation();
        Sound(FusionNetwork?TEXT("CapCrown"):FusionSpore?TEXT("MouldRise"):TEXT("SoilBurst"));
    }
    const double Age=RevealTime;
    RevealTime+=Step;
    ContactBurst(RewardSite,Age,1.+.11*Power);
    if(Water && Age<.24 && RevealTime>=.24)Sound(Royal?TEXT("CrownBreak"):TEXT("BudBreak"));
    if(Water && Age<.66 && RevealTime>=.66)Sound(TEXT("BudSparkle"));
    if(!Water && FusionRecipe==INDEX_NONE && Age<.40 && RevealTime>=.40)
        Sound(Ancient?TEXT("AncientAwaken"):Bud?TEXT("BudSpring"):TEXT("CanopyOpen"));
    if(FusionRecipe!=INDEX_NONE && Age<SeedFusion::FlourishStart && RevealTime>=SeedFusion::FlourishStart)
        if(const auto* Bloom=SeedFusion::Signature(Result->GetTowerId()))Sound(Bloom->Cue);
    const FVector Feet=RewardSite+CastStance*Unit;
    if(Age<=0.)
    {
    RestSite=RewardSite;
    double BestScore=1.e20;
    for(int J=0;J<12;++J)
    {
        const FVector Try=RewardSite+FVector(-cos(J*PI/6.),sin(J*PI/6.),0)*(Unit*1.55);
        if(!Game->GardenBounds.IsInsideXY(Try))continue;
        double Score=Try.X-RewardSite.X+.35*FMath::Abs(Try.Y-RewardSite.Y);
        for(const auto& Hedge:Game->Rocks)if(Hedge.IsValid() && FVector::Dist2D(Hedge->GetActorLocation(),Try)<.77*Unit)Score+=4*Unit;
        for(TActorIterator<ASeedSporeTower> Other(GetWorld());Other;++Other)
            if(FVector::Dist2D(Other->GetActorLocation(),Try)<.84*Unit)Score+=6*Unit;
        for(int H=1;H<Game->GetActiveRoute().Num();++H)
            if(FVector::Dist2D(Game->GetActiveRoute()[H],Try)<1.48*Unit)Score+=8*Unit;
        if(Score<BestScore){RestSite=Try;BestScore=Score;}
    }
    }
    if(!Water && !FusionSpore && Power>=2 && Age<.51 && RevealTime>=.51)
        Sound(Power>=4?TEXT("CrownNova"):TEXT("CrownBurst"));
    if(Water)
    {
        const FVector PourSite=RewardSite+FVector(-1.57,.23,0)*Unit;
        if(Age<.30)
        {
            const double Tilt=1.-FMath::SmoothStep(0.,.30,Age);
            Cam->ScoopSeed(PourSite,0,0,0,0,-8,0,Tilt);
            Cam->SetTools(true,false,Tilt);
        }
        else Walk(PourSite,RestSite,(Age-.30)/1.16,0,0,0);
    }
    else if(Kicking)
    {
        FX.ComicBurst(RewardSite,Age,1.+.075*Power);
        Walk(LastKickSpot,RestSite,(Age-.14)/1.14,0,0,0);
    }
    else if(FusionSpore)
    {
        Walk(FusionNetwork?KeeperHome:RewardSite+Stance*Unit,RestSite,Age/1.25,0,0,0);
    }
    else if(Age<.49)
    {
        Cam->SetActorLocation(Feet);
        Cam->SlamSeed(RewardSite,.83+Age);
        FX.BreakGround(RewardSite,Age,1.15+.19*Power);
        FX.Puff(RewardSite,Age,.81+.11*Power);
        FX.Puff(Feet,Age,.49);
    }
    else
    {
        // Stay out of the new plant's silhouette during the signature move.
        const FVector Exit=RestSite;
        Walk(Feet,Exit,(Age-.49)/.95,0,0,0);
    }
    const double Rise=FusionSpore?FMath::SmoothStep(.19,1.06,Age):FMath::SmoothStep(.19,.73,Age);
    const double SettleAt=FusionSpore?Age-.29:Age;
    const double Bounce=FMath::SmoothStep(.51,.78,SettleAt)*(1.-FMath::SmoothStep(.78,1.18,SettleAt));
    const double Height=Result->CrownHeight();
    // The juvenile stem begins below the soil. Ease it out of the same hole as
    // the roots before settling back to the mesh's natural offset.
    const FVector Buried=Landing-Result->StemBase()-FVector(0,0,.16*Unit);
    const double TShow=(Age-SeedFusion::FlourishStart)/SeedFusion::FlourishSpan;
    const auto* Show=FusionRecipe!=INDEX_NONE && TShow>=0. && TShow<1. ? SeedFusion::Signature(Result->GetTowerId()) : nullptr;
    double Recoil=0.,Turn=0.;
    if(Show)
    {
        using Kind=SeedFusion::EShow;
        if(Show->Kind==Kind::Peas || Show->Kind==Kind::Cannon)
        {
            const bool Peas=Show->Kind==Kind::Peas;
            for(int I=0;I<(Peas?2:3);++I)
            {
                const double Delay=I*(Peas?SeedFusion::SecondVolley:.18);
                const double Shot=TShow-Delay;
                Recoil+=sin(PI*FMath::Clamp(Shot/.23,0.,1.));
                const double Cue=SeedFusion::FlourishStart+(Delay+.08)*SeedFusion::FlourishSpan;
                if(Peas && Age<Cue && RevealTime>=Cue)
                    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
                        Audio->BotanicalSound(TEXT("Pearl"),RewardSite,false,I?1.22f:1.f,false,TEXT("h03X"));
            }
        }
        else Turn=(Show->Kind==Kind::Silver?32.:10.)*sin(PI*TShow)*sin(2*PI*TShow);
    }
    if(Water)
    {
        // The new crown unfurls in place, overshoots, then settles back on its stem.
        const double Open=FMath::SmoothStep(.14,.67,Age);
        const double Spring=FMath::Clamp((Age-.56)/1.04,0.,1.);
        const double Settle=ReducedMotion?0.:sin(3.5*PI*Spring)*FMath::Square(1.-Spring);
        const double Stretch=.30+.70*Open+(Royal?.27:.21)*Settle;
        Result->PresentSeed({},Stretch,ReducedMotion?0.:22.*(Open-1.)+11.*Settle,6.*Settle);
        if(!ReducedMotion && Age>.51 && Age<1.66)
        {
            // Water shaken off the new leaves follows the height of the growing crown.
            const int Drops=Royal?13:9;
            for(int J=0;J<Drops;++J)
            {
                const double T=(Age-.51-.043*(J%4))/.98;
                if(T<=0. || T>=1.)continue;
                const double A=J*2.4+FusionStyle;
                const double R=Result->CrownWidth()*.23+Unit*(.53+.09*(J%4))*T;
                const double Z=Height*.69*(1.-T*T)+Unit*(1.5+.25*(J%3))*T*(1.-T);
                FX.Add(J%3?SeedFusion::Dew:SeedFusion::Leaf,Landing+FVector(R*cos(A),R*sin(A),Z),
                    (.42+.06*(J%3))*sin(PI*T),FRotator(160*T,32*J,220*T));
            }
        }
    }
    else Result->PresentSeed(Buried*(1.-Rise)+FVector(0,0,.116*Unit*Bounce),
        .001+.999*Rise+.115*Bounce-.086*Recoil,(-1.+Rise)*36.+Bounce*5.+Turn,-8.*Bounce+10.*Recoil);
    if(Show)SeedFusion::Perform(FX,*Show,*Result,TShow);
    // Echo the resulting species once the burst has cleared. Snap Pea already
    // has two timed calls tied to the volleys from its mouths.
    const double VoiceAt=SeedFusion::FlourishStart+.17;
    if(!Water && Age<VoiceAt && RevealTime>=VoiceAt && (!Show || Show->Kind!=SeedFusion::EShow::Peas))
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
            Audio->BotanicalSound(TEXT("Silver"),RewardSite,false,.92f+.038f*Power,false,FName(*Result->GetTowerId()));
    if(FusionSpore)
    {
        FX.Colony(RewardSite+FVector(0,0,.055*Unit),Age+.32,FusionNetwork?1.62:1.16);
        FX.Spores(Landing,Age-.29,FusionNetwork?1.42:1.);
    }
    else
    {
        FX.Grow(Landing,Age+.25);
        FX.Puff(Landing,Age,Ancient?1.34:Bud?.83:1.08);
        if(Royal || Volley)FX.BreakGround(RewardSite,Age,Ancient?1.36:1.08);
    }
    if(!FusionSpore)SeedFusion::CrownShower(FX,Landing,Age,Power,FusionStyle,Water,Height/Unit);
    if((Ancient || Volley) && FusionRecipe==INDEX_NONE)
    {
        const double T=FMath::Clamp((Age-.45)/1.62,0.,1.);
        const double Burst=sin(T*PI);
        for(int I=0;I<18;++I)
        {
            const double A=I*2.4+(Ancient?4.6:-1.2)*T;
            const double R=(1.+.21*(I%4))*FMath::SmoothStep(0.,.48,T);
            const double H=Ancient?T*(1.52+.26*(I%5)):(.53+.19*(I%4))*Burst;
            FX.Add(SeedFusion::Leaf,Landing+FVector(R*cos(A),R*sin(A)*.65,H)*Unit,
                Burst*(1.+.18*(I%3)),FRotator(I*17+T*440,T*172+33*I,T*268));
        }
    }
    FX.Render(FusionMeshes);
    const double RevealWidth=FMath::Max((Water?6.9:5.22)*Unit,Aspect*(1.54*Unit+.98*Height));
    const double Focus=FMath::SmoothStep(.02,.92,Age);
    const double Width=FMath::Lerp((FMath::Max(6.4,Aspect*3.64)-.85)*Unit,RevealWidth,Focus);
    const double Rebound=sin(PI*FMath::Clamp((Age-.38)/.5,0.,1.));
    const double Breathing=Water?FMath::Lerp(FMath::Max(6.8,Aspect*(2.6+.7*Height/Unit))*Unit,RevealWidth,Focus):Width;
    Frame(RewardSite-FVector(Water?.54*Unit*(1.-Focus):0,FMath::Lerp((Water?.65:.45)*Unit,.042*Breathing+.29*Height-.09*Unit,Focus),0),Breathing*(1.+.013*Power*Rebound-(UsesReducedMotion()?0.:.054*(1.-FMath::SmoothStep(0.,.24,Age)))));
    if(RevealTime>=2.45f+NameHold())Finish(true);
}
