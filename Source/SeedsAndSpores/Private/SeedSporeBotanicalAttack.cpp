#include "SeedSporeDefenseActors.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "SeedSporeDefenseGameMode.h"
#include "SeedSporeDefenseController.h"
#include "SeedSporeBoard.h"
#include "Engine/StaticMesh.h"

FVector ASeedSporeTower::CrownPoint(FVector Local) const
{
    return MeshComponent->GetComponentTransform().TransformPosition(Local);
}

FVector ASeedSporeTower::ShotOrigin() const
{
    if(!LocalLip.IsZero())return MeshComponent->GetComponentTransform().TransformPosition(LocalLip);
    return MeshComponent->GetComponentLocation()+FVector(0,0,ShootHeight());
}

void ASeedSporeTower::SetBotanicalAttack(const FString& Family)
{
    struct FStyle {FName Voice; const TCHAR* Shape; const TCHAR* Part; int32 Motif;};
    static const TMap<FString,FStyle> Styles={
#define BOTANICAL_STYLE(Name)
#define BOTANICAL_CAST(Key,Name,Head,Part,Index) {TEXT(#Key),{FName(TEXT(#Name)),TEXT(#Head),TEXT(#Part),Index}},
#include "SeedSporeAttackCast.inl"
#undef BOTANICAL_STYLE
#undef BOTANICAL_CAST
    };
    static const TMap<FString,FVector> Lips={
#include "SeedSporeMouths.inl"
        {TEXT("h01O"),FVector(17,34,160)},
        {TEXT("h02U"),FVector(16,-26,214)},
        {TEXT("h016"),FVector(25,-26,163)},
        {TEXT("h05E"),FVector(15,24,222)},
        {TEXT("h029"),FVector(27,-29,181)},
        {TEXT("e006"),FVector(16,34,203)},
        {TEXT("h01B"),FVector(15,-27,159)},
        {TEXT("h02W"),FVector(20,27,187)},
        {TEXT("h05D"),FVector(20,-31,217)},
        {TEXT("h01N"),FVector(22,43,186)},
        {TEXT("h05B"),FVector(18,-24,243)},
        {TEXT("h052"),FVector(26,-42,202)},
        {TEXT("h040"),FVector(26,28,197)},
        {TEXT("h019"),FVector(21,37,176)},
        {TEXT("h058"),FVector(19,-36,212)},
        {TEXT("h02Q"),FVector(24,-25,183)},
        {TEXT("h05F"),FVector(25,34,223)},
    };
    LocalLip=Lips.FindRef(TowerId);
    // Petal counts, arcs and silhouettes are art direction only.
    struct FBurst { FName Form; int32 Count; };
    static const TMap<FString,FBurst> Bursts={
#define BLOOM_BURST(Id,Form,N) {TEXT(#Id),{FName(TEXT(#Form)),N}},
#include "SeedSporeBursts.inl"
#undef BLOOM_BURST
    };
    const auto Burst=Bursts.FindRef(TowerId);
    BurstForm=Burst.Form;
    BurstCount=Burst.Count;
    AttackAge=1;
    Volley.Reset();
    for(const auto& C:AttackParts) if(C) C->SetVisibility(false);
    auto Load=[](const TCHAR* Shape)
    {
        return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Art/Gameplay/BotanicalFX/SM_%s.SM_%s"),Shape,Shape));
    };
    auto* Style=Styles.Find(Family.IsEmpty()?TowerId:Family);
    Splashes.Reset();
    AttackMesh=FragmentMesh=nullptr;
    if(!Style)return;
    AttackStyle=Style->Voice;
    AttackMesh=Load(Style->Shape);
    FragmentMesh=Load(Style->Part);
    const bool Chill=SlowFactor<1.f;
    const bool ColdAura=Auras.ContainsByPredicate([](const FGardenAura& Aura){return Aura.Slow>0;});
    const bool Venom=PoisonRate>0 || TowerId==TEXT("n008");
    Rime=Chill || ColdAura || TowerId==TEXT("h040")?Load(TEXT("Rime")):nullptr;
    if(BlastRadius()>0)
    {
        // Use the same two batches for the pod in flight and its rising splash lip.
        SplashKind=Venom?ESplash::Sap:Chill || BurstForm==TEXT("Frost")?ESplash::Ice:
            AttackStyle==TEXT("Ember") || BurnPerSecond>0?ESplash::Fire:AttackStyle==TEXT("Poppy")?ESplash::Berry:ESplash::Bloom;
        static const TCHAR* const Names[]={TEXT("Berry"),TEXT("Ice"),TEXT("Fire"),TEXT("Sap"),TEXT("Bloom")};
        const TCHAR* Juice=Names[int(SplashKind)];
        AttackMesh=Load(*FString::Printf(TEXT("Nectar%s"),Juice));
        FragmentMesh=Load(*FString::Printf(TEXT("Splash%s"),Juice));
    }
    else if(Venom || Chill)
    {
        if(AttackStyle!=TEXT("Vine") && !bSpore)
            AttackMesh=Load(Venom?TEXT("NectarSap"):TEXT("IceBud"));
        FragmentMesh=Load(Chill?TEXT("Rime"):TEXT("Puff"));
    }
    else if(BurnPerSecond>0 && !bSpore && AttackStyle!=TEXT("Root"))
        AttackMesh=Load(TEXT("NectarFire"));
    if(Venom)Pollen=FLinearColor(.48f,1.f,.07f);
    else if(Chill)Pollen=FLinearColor(.23f,.81f,1.f);
    else if(BurnPerSecond>0)Pollen=FLinearColor(1.f,.24f,.045f);
    Wick=BurnPerSecond>0?Load(TEXT("Wick")):nullptr;
    Pattern=Style->Motif;
    if(!Family.IsEmpty())
    {
        // The three Blender cuts add fins and longer tails, independent of calibre.
        AttackMesh=Load(*FString::Printf(TEXT("Bolt%s%d"),*AttackStyle.ToString(),FMath::Clamp(Tier/2,0,2)));
        // Seed impacts use the same fragment choreography as their botanical relatives.
        static const TMap<FName,FName> SeedForms={
            {TEXT("Dew"),TEXT("Fountain")},{TEXT("Chime"),TEXT("Frost")},
            {TEXT("Sun"),TEXT("Rosette")},{TEXT("Pearl"),TEXT("Fan")},
            {TEXT("Acorn"),TEXT("Pulse")},{TEXT("Fluff"),TEXT("Flutter")},
            {TEXT("Cap"),TEXT("Whorl")}};
        BurstForm=Tier>=2?SeedForms.FindRef(AttackStyle):NAME_None;
        BurstCount=3+Tier;
    }
    ImpactVoice=AttackStyle;
    if(bHybrid)
    {
        // Match the impact sound to the material carried by each flower.
        static const TMap<FName,FName> Voices={
            {TEXT("Star"),TEXT("Sun")},{TEXT("Chorus"),TEXT("Chime")},
            {TEXT("Dew"),TEXT("Dew")},{TEXT("Ripple"),TEXT("Dew")},
            {TEXT("Sap"),TEXT("Acorn")},{TEXT("EmberPetal"),TEXT("Ember")},
            {TEXT("Leaf"),TEXT("Vine")},{TEXT("Frond"),TEXT("Root")},
            {TEXT("BloomPetal"),TEXT("Bloom")},{TEXT("PoppyPetal"),TEXT("Poppy")},
            {TEXT("Corona"),TEXT("Sun")},{TEXT("Pearl"),TEXT("Pearl")},
            {TEXT("Puff"),TEXT("Puff")},{TEXT("Fluff"),TEXT("Fluff")},
            {TEXT("Wing"),TEXT("Wing")},{TEXT("Silver"),TEXT("Silver")}
        };
        if(const auto* Voice=Voices.Find(FName(Style->Part))) ImpactVoice=*Voice;
    }
    VoicePitch=FMath::Clamp(1.09f-.031f*(Family.IsEmpty()?BloomStage:Tier)+.035f*((Pattern*7)%5-2),.76f,1.2f);
}

// Two material batches per firing plant. Grow in small blocks and reuse the
// transforms across volleys, including volleys still airborne on the next cast.
void ASeedSporeTower::SubmitPetals(int32 Slot,UStaticMesh* Shape,TArray<FTransform>& Batch)
{
    if(AttackParts.Num()<=Slot)AttackParts.SetNum(Slot+1);
    auto* C=AttackParts[Slot].Get();
    if(!Batch.Num())
    {
        if(C && C->IsVisible())C->SetVisibility(false);
        return;
    }
    if(!C)
    {
        C=NewObject<UInstancedStaticMeshComponent>(this);
        C->SetupAttachment(GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->SetCastShadow(false);
        C->SetStaticMesh(Shape);
        C->RegisterComponent();
        AttackParts[Slot]=C;
    }
    if(C->GetStaticMesh()!=Shape)C->SetStaticMesh(Shape);
    const FTransform Hidden(FQuat::Identity,GetActorLocation(),FVector::ZeroVector);
    if(Batch.Num()>C->GetInstanceCount())
    {
        TArray<FTransform> Extra;
        Extra.Init(Hidden,Align(Batch.Num(),4)-C->GetInstanceCount());
        C->AddInstances(Extra,false,true,false);
    }
    while(Batch.Num()<C->GetInstanceCount())Batch.Add(Hidden);
    C->BatchUpdateInstancesTransforms(0,Batch,true,true,true);
    if(!C->IsVisible())C->SetVisibility(true);
}

void ASeedSporeTower::AnimateElements()
{
    const auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    const bool InView=Mode && !Mode->IsGameOver() && Mode->InAnimationView(GetActorLocation());
    const bool Fire=InView && Wick && BurningNow>0 && !Mode->InBuildPhase();
    const bool Frost=InView && Rime && BloomTime<.1f &&
        (SlowFactor<1.f || PetalPulse>0 || (EffectText==TEXT("Frost") && EffectAge<.6f));
    auto Hide=[this](int I){
        if(AttackParts.IsValidIndex(I) && AttackParts[I] && AttackParts[I]->IsVisible())AttackParts[I]->SetVisibility(false);
    };
    if(!Frost)Hide(3);
    if(!Fire)Hide(2);
    if(!Fire && !Frost)
    {
        return;
    }
    Flames.Reset();
    const auto* PC=::Cast<ASeedSporeDefenseController>(GetWorld()->GetFirstPlayerController());
    const bool Calm=PC && PC->UsesReducedMotion();
    const FVector Tip=ShotOrigin();
    const double Clock=Calm?0.:GetWorld()->GetTimeSeconds();
    const double Heat=FMath::SmoothStep(0.,.095,double(BurningNow));
    const double Radius=VisualWidth*(bSpore?.37:.255);
    if(Frost)
    {
        const double IceScale=(bSpore?.72:.91)+.45*FMath::Min(1.f,BeamTime*4);
        const FVector Anchor=MeshComponent->GetComponentLocation()+FVector(0,0,VisualHeight*.62);
        for(int I=0;I<4;++I)
        {
            const double A=I*PI*.5+Pattern*.7+.45;
            const FVector Edge=Anchor+FVector(FMath::Cos(A)*Radius,FMath::Sin(A)*Radius,4.*FMath::Sin(A+Clock*2.));
            Flames.Emplace(FRotator(-28.,A*57.3,0).Quaternion(),Edge,FVector(IceScale*(1.+.11*FMath::Cos(Clock*3.+A))));
        }
        SubmitPetals(3,Rime,Flames);
        Flames.Reset();
    }
    if(!Fire)return;
    const int Count=bSpore?4:5+Pattern%3;
    for(int I=0;I<Count;++I)
    {
        const double Base=I*2.*PI/Count+Pattern*.68;
        const double Wind=FMath::Sin(Clock*4.8+I*2.4+Tip.Y*.002);
        const double Sway=FMath::Cos(Clock*7.4+I*1.6);
        const FVector Root=Tip+FVector(FMath::Cos(Base),FMath::Sin(Base),0)*(Radius*(.9+.08*Wind));
        const double Size=Heat*(bSpore?.74:1.16)*(1.+.19*Wind+.08*Sway);
        const auto Facing=FRotator(9.*Wind,Base*57.296+13.*Sway,12.*Sway).Quaternion();
        Flames.Emplace(Facing,Root,FVector(.89,.88,1.17+.29*Sway)*Size);
    }
    SubmitPetals(2,Wick,Flames);
}

void ASeedSporeTower::AnimateBotanicalAttack(float Delta)
{
    constexpr float Lifetime=.52f;
    if(AttackAge>=Lifetime || !AttackMesh || !FragmentMesh)return;
    AttackAge+=Delta;
    const auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(!bLessonPreview && Mode && !Mode->InAnimationView(GetActorLocation()) && !Mode->InAnimationView(LastImpact)
        && !Volley.ContainsByPredicate([Mode](const FPetalShot& S){return Mode->InAnimationView(S.Contact);}))
    {
        for(auto& Shot:Volley)Shot.Age+=Delta;
        Volley.RemoveAllSwap([](const FPetalShot& S){return S.Age>=.26f;},EAllowShrinking::No);
        for(const auto& C:AttackParts)if(C && C->IsVisible())C->SetVisibility(false);
        return;
    }
    const double Travel=FMath::Min(1.,AttackAge/.15);
    const double T=Travel*(1.+.23*(1.-Travel));
    const double Hit=FMath::Clamp((AttackAge-.15)/(Lifetime-.15),0.,1.);
    const double Wave=FMath::Sin(T*PI);
    const double Strength=IsHybrid()?BloomStage/11.:Tier/5.;
    const bool Seed=!bHybrid && !bSpore;
    const double Scale=(SeedSporeBoard::ModelScale/1.20)*(bSpore?.92:bHybrid?1.22+Strength*.58:.92+Strength*.96);
    // The median extent excludes the long tail and the thin edge of a petal.
    const auto Span=AttackMesh->GetBounds().BoxExtent;
    const double BodySpan=2.*(Span.X+Span.Y+Span.Z-Span.GetMax()-Span.GetMin());
    static constexpr double Calibre[]={.20,.26,.32,.385,.46,.54};
    const double TargetWidth=Seed?Calibre[FMath::Clamp(Tier,0,5)]:.37+.15*Strength;
    const double Core=SeedSporeBoard::Cell*TargetWidth/FMath::Max(1.,BodySpan*Scale);
    const int Flourish=Seed?FMath::Max(0,Tier-1):0;
    const double Spin=Pattern*.87+GetActorLocation().X*.001;
    const double Twist=Pattern%2?-1.:1.;
    const FVector Up=FVector::UpVector;
    const FVector O=ReleasePoint;
    const FVector B=LastImpact;
    const FVector Side=FVector::CrossProduct(Up,AimDirection);
    auto Radial=[](double A){return FVector(FMath::Cos(A),FMath::Sin(A),0.);};
    Heads.Reset();
    Fragments.Reset();
    auto Piece=[&](UStaticMesh* Mesh,FVector P,FQuat Q,FVector Size)
    {
        if(Size.GetMin()<=.012 || AttackAge>=Lifetime)return;
        (Mesh==AttackMesh?Heads:Fragments).Emplace(Q,P,Size);
    };
    auto Head=[&](FVector P,double S,double Yaw,double Pitch=12.,double Roll=0.)
    {
        Piece(AttackMesh,P,FRotator(Pitch,Yaw,Roll).Quaternion(),FVector(S*Scale));
    };
    auto Part=[&](FVector P,double S,double Yaw,double Pitch=0.)
    {
        Piece(FragmentMesh,P,FRotator(Pitch,Yaw,12.).Quaternion(),FVector(S*Scale));
    };
    auto Stem=[&](FVector A,FVector End,double Thickness)
    {
        FVector V=End-A;
        Piece(AttackMesh,A,FQuat::FindBetweenNormals(Up,V.GetSafeNormal()),FVector(Thickness,Thickness,V.Size()/50.));
    };
    const FName Kind=AttackStyle;
    const bool Pea=TowerId==TEXT("h03X");
    const bool Barrage=Volley.Num()>0;
    for(auto& Shot:Volley)
    {
        Shot.Age+=Delta;
        if(Shot.Age>=.26f)continue;
        if(auto* Bug=Shot.Target.Get();Bug && Bug->IsAlive() && Shot.Age<.15f+Delta)
            Shot.Contact=Bug->DisplayPoint()+Up*(40.*SeedSporeBoard::PestScale);
        const FVector Dir=(Shot.Contact-Shot.Origin).GetSafeNormal2D();
        const FVector Right=FVector::CrossProduct(Up,Dir);
        const int Lane=Shot.Lane;
        const double Fan=((Lane+1)/2)*(Lane%2?1.:-1.);
        const double Bend=142.*FMath::Tanh(Fan*.43);
        const bool Thorn=Kind==TEXT("Vine");
        const double Rise=Thorn?22.:Kind==TEXT("Sun")?48.:Kind==TEXT("Ember")?86.:bSpore?68.:123.;
        const double Angle=Dir.Rotation().Yaw;
        if(Shot.Age<.15f)
        {
            auto Arc=[&](double U){
                const double Lift=4.*U*(1.-U);
                return FMath::Lerp(Shot.Origin,Shot.Contact,U)+Lift*(Right*Bend+Up*(Rise+14.*(Lane%3)));
            };
            const double U=Shot.Age/.15;
            const double Radius=Thorn?1.35:Core*(Lane?.82:1.)*(Pea?1.13:1.);
            if(Thorn)
                Piece(FragmentMesh,Arc(U),FRotator(-15,Angle,0).Quaternion(),FVector(1.9,.7,.76)*Scale*Radius);
            else if(Seed)Piece(AttackMesh,Arc(U),(Arc(U+.012)-Arc(U)).Rotation().Quaternion()*FQuat(FVector::ForwardVector,U*6.),FVector(Radius*Scale));
            else Head(Arc(U),Radius,Angle+U*(Kind==TEXT("Sun")?455.:170.),18+U*155.);
            // Sunflower casts a fan of petals behind the lead shot, keeping side lanes readable.
            if(Flourish && !Lane)
                for(int I=0;I<Flourish+1;++I)
                {
                    const double A=I*2*PI/(Flourish+1)+U*PI*Flourish;
                    Part(Arc(U)+(Right*FMath::Cos(A)+Up*FMath::Sin(A))*
                        (FMath::Sin(U*PI)*(31.+12.*Flourish)),.67*FMath::Sin(U*PI),A*57.3,U*180.);
                }
            for(int I=1;I<=(Lane?1:3);++I)
                if(U>I*.101)Part(Arc(U-I*.101),(.77-.14*I)*Radius,Angle+I*65+U*240,32.);
        }
        else if(Lane)
        {
            const double Fade=(.26-Shot.Age)/.11;
            for(int Sign:{-1,1})
                Part(Shot.Contact+(Right*(Sign*45.)+Up*37.)*(1.-Fade),.84*Fade,Angle+Sign*80.,Fade*120.);
        }
    }
    Volley.RemoveAllSwap([](const FPetalShot& S){return S.Age>=.26f;},EAllowShrinking::No);
    const double RadiusFX=BlastRadius()*SeedSporeBoard::ModelScale;
    if(RadiusFX>0.)
    {
        // Arc from the lip, then open out to the actual outer damage radius.
        if(T<1.)
        {
            auto Lob=[&](double U){
                return FMath::Lerp(O,B,U)+4.*U*(1.-U)*(Up*(92.+Strength*48.+Pattern*6.)+Side*(Twist*Pattern*6.));
            };
            const double Pod=Core*(Seed?1.31:1.48);
            if(Seed) Piece(AttackMesh,Lob(T),(Lob(T+.012)-Lob(T)).Rotation().Quaternion()*FQuat(FVector::ForwardVector,T*5.),FVector(Pod*Scale));
            else Head(Lob(T),Pod,T*210.,T*245.);
            for(int I=1;I<=3 && T>I*.091;++I)
            {
                const double U=T-I*.091;
                const double Curl=Flourish*I*4.*FMath::Sin(U*PI)*FMath::Sin(U*9.+I*PI);
                Head(Lob(U)+Side*Curl,Pod*(.65-I*.15),T*230.+I*28.);
            }
        }
        else if(Hit<.85)
        {
            const double Progress=Hit/.85;
            const double Reach=RadiusFX*.01*(.16+.84*FMath::SmoothStep(0.,.52,Progress));
            const double Z=FMath::Sin(PI*Progress);
            const FVector SplashAt=B-Up*(40.*SeedSporeBoard::PestScale-14.);
            Piece(FragmentMesh,SplashAt,FRotator(0,Spin*36.,0).Quaternion(),FVector(Reach,Reach,Z*(.34+.14*Strength)));
            for(int I=0;I<4;++I)
            {
                const double A=Spin*.63+I*2.4;
                const double Spread=(I%2?.64:.94)*RadiusFX*(1.-FMath::Square(1.-Progress));
                Head(SplashAt+Radial(A)*Spread+Up*(Z*(55.+I%3*32.+Flourish*14.)),.55*(1.-Progress*Progress),A*57.,Progress*170.);
            }
        }
    }
    else if(Barrage || (MaxTargets>1 && Hit>0))
    {
        // All missiles were drawn above. Only the lead hit uses a full bloom.
    }
    else if(!bHybrid && !bSpore && T<1.)
    {
        // Start directly on the animated mouth. Twin spirals tighten at impact.
        const double Loft=Kind==TEXT("Acorn")?145.:Kind==TEXT("Dew")?94.:Kind==TEXT("Cap")?105.:36.;
        auto Flight=[&](double U){
            const double Lateral=Kind==TEXT("Chime")?70.:Kind==TEXT("Poppy")?32.*FMath::Sin(U*PI*2):
                Kind==TEXT("Pearl")?44.*FMath::Cos(U*PI):Kind==TEXT("Fluff")?50.*FMath::Sin(U*PI*1.5):Kind==TEXT("Dew")?18.*FMath::Sin(3.*PI*U):0.;
            const double Bounce=Kind==TEXT("Cap")?FMath::Abs(FMath::Cos(U*PI*1.5)):1.;
            return FMath::Lerp(O,B,U)+FMath::Sin(PI*U)*(Up*Loft*Bounce+Side*Lateral);
        };
        const FQuat Heading=(Flight(T+.01)-Flight(T)).Rotation().Quaternion();
        Piece(AttackMesh,Flight(T),Heading*FQuat(FVector::ForwardVector,T*(3.+Tier)),FVector(Core*Scale));
        // A taper of overlapping cores survives fast playback and partial canopy occlusion.
        for(int J=1;J<=2+Tier/2;++J)
        {
            const double U=T-.055*J;
            if(U<=0.)break;
            Piece(AttackMesh,Flight(U),Heading,FVector(Core*Scale*(.71-.125*J)));
        }
        // Rare grows paired fins, Epic spins them, Mythic and Ancient carry a crown.
        if(Tier>=2)
        {
            const int Petals=Tier==5?6:Tier==4?4:2;
            for(int I=0;I<Petals;++I)
            {
                const double A=I*2.*PI/Petals+(Tier==2?0.:T*PI*(Tier-1));
                const FVector Rim=Side*FMath::Cos(A)+Up*FMath::Sin(A);
                Part(Flight(T)+Rim*((26.+Tier*11.)*Wave),Wave*(.42+.075*Tier),A*57.3,T*250.);
            }
        }
        for(int I=1;I<=2+Tier;++I)
        {
            const double U=T-I*.065;
            if(U<=0)break;
            const double Angle=Spin+U*12.+PI*I;
            const double Radius=FMath::Sin(U*PI)*(Tier<2?6.:12.+Tier*4.);
            Part(Flight(U)+(Side*FMath::Cos(Angle)+Up*FMath::Sin(Angle))*Radius,
                (.65-I*.06)*(1.+.115*Flourish),Angle*57.,U*190.);
        }
    }
    else if(bHybrid && T<1. && (Kind==TEXT("Bloom") || Kind==TEXT("Fluff") || Kind==TEXT("Sun")))
    {
        const double Phase=Spin+T*(Pattern%2?7.:-7.);
        const int Rays=3+Pattern%3;
        const FVector Tip=FMath::Lerp(O,B,T)+Wave*(Up*(36.+(Pattern%4)*31.)+Side*Twist*(20.+7.*Pattern));
        Head(Tip,Core,Phase*57.);
        for(int I=0;I<Rays;++I)
        {
            double A=Phase+I*2*PI/Rays;
            const FVector Offset=Kind==TEXT("Sun")?Radial(A):Side*FMath::Cos(A)+Up*FMath::Sin(A);
            Part(Tip+Offset*(Wave*(42.+Strength*64.)),.71*Wave,A*57.,T*180.);
        }
    }
    else if(Kind==TEXT("Vine"))
    {
        // A tendril uncoils from the crown, grips briefly and recoils to its stem.
        const double Reach=T*(1.-FMath::SmoothStep(.13,.85,Hit));
        auto Point=[&](double U){
            double Arc=FMath::Sin(PI*U);
            return FMath::Lerp(O,B,U)+Arc*(Up*75.+Side*((31.+Pattern*5.)*FMath::Sin(Spin+U*(4.+Pattern)-AttackAge*15.)));
        };
        if(Reach>.035)for(int I=0;I<8;I++)
        {
            double U=(I+1)*Reach*.125;
            auto P=Point(U);
            Stem(Point(I*Reach*.125),P,Scale*(2.08-.84*U));
            if(I%(2+Pattern%3)==1) Part(P,.74,Spin*57+I*110,35.);
        }
    }
    else if(Kind==TEXT("Root"))
    {
        // The red rhizome travels along the soil and erupts below the target.
        const FVector Soil=GetActorLocation()+Up*8.;
        const FVector Foot=FVector(B.X,B.Y,Soil.Z);
        for(int I=0;I<7;I++)
        {
            double U=I/7., V=FMath::Min(T,(I+1)/7.);
            if(U>=V || Hit>.48)continue;
            auto At=[&](double F){return FMath::Lerp(Soil,Foot,F)+Side*(FMath::Sin(F*PI*4)*18.)+Up*(10+7*FMath::Sin(F*PI*5));};
            Stem(At(U),At(V),Scale*(2.-Hit*4.));
        }
        for(int I=0;I<4+Pattern;I++)
        {
            double A=I*2*PI/(4+Pattern)+Spin;
            auto Base=Foot+Radial(A)*48.;
            double Rise=FMath::Sin(PI*FMath::Clamp((T-.7+Hit)/1.3,0.,1.));
            if(Rise<.02)continue;
            auto Joint=Base+(B-Base+Up*5.)*Rise*.65+Radial(A)*19.;
            Stem(Base,Joint,1.45*Scale*Rise);
            Stem(Joint,Joint+(Up*66.-Radial(A)*37.)*Rise,.82*Scale*Rise);
        }
    }
    else if(bSpore)
    {
        // Patch attacks originate underfoot. No projectile between patch and pest.
        const FVector Floor=B-Up*28.;
        if(Kind==TEXT("Ring"))
        {
            for(int I=0;I<2;I++)
            {
                double U=FMath::Clamp(AttackAge*2.3-I*.19,0.,1.);
                if(U>.01 && U<.99)
                    Piece(AttackMesh,Floor+Up*(5+U*24),FRotator(0,U*100.,0).Quaternion(),FVector(.45+U*2.35,.45+U*2.35,1.-U));
            }
        }
        else for(int I=0;I<6;I++)
        {
            double A=I*2.4+Spin;
            double U=FMath::Clamp((AttackAge-I*.013)*2.4,0.,1.);
            Head(Floor+Radial(A)*(17+U*38)+Up*(U*(65+I*11)),.66*FMath::Sin(U*PI),U*185+I*60);
        }
    }
    else if(bHybrid && T<1.)
    {
        FVector Along=FMath::Lerp(O,B,T);
        if(Kind==TEXT("Acorn") || Kind==TEXT("Cap") || Kind==TEXT("Pearl"))
        {
            const double Height=Kind==TEXT("Acorn")?178.:Kind==TEXT("Cap")?108.:56.+19.*Pattern;
            Along+=Side*(Wave*Twist*Pattern*10.);
            Head(Along+Up*(Height*4*T*(1-T)),Core*(Pea?1.16:1.),T*210,T*350,20);
            if(Pea)
                for(int I=1;I<=2;++I)
                {
                    const double U=T-I*.095;
                    if(U>0)Part(FMath::Lerp(O,B,U)+Side*(FMath::Sin(PI*U)*Twist*Pattern*10.)+
                        Up*(Height*4*U*(1-U)),.83-I*.18,T*240+I*110,24.);
                }
            if(Kind==TEXT("Cap") || Strength>.55)
                for(int I:{-1,1})Part(Along+Up*(Height*.78*Wave)+Side*(I*Wave*44.),.52*Wave,T*330*I);
        }
        else if(Kind==TEXT("Chime"))
        {
            Head(Along+Up*(Wave*(38.+Pattern*15.)),Core,Spin*30.+T*230.,Wave*53.);
            for(int I=0;I<3;I++)
            {
                double U=T-I*.17;
                if(U>0)Part(FMath::Lerp(O,B,U)+Up*(FMath::Sin(PI*U)*(38.+Pattern*15.)),.85-I*.21,Spin*40+T*150,28);
            }
        }
        else if(Kind==TEXT("Wing"))
        {
            for(int I:{-1,1}) Head(Along+Side*(I*Wave*73.)+Up*(50*Wave),.82*Core, AimDirection.Rotation().Yaw,8,I*52*FMath::Sin(4*PI*T));
        }
        else if(Kind==TEXT("Dew") || Kind==TEXT("Poppy") || Kind==TEXT("Ember"))
        {
            const double Height=Kind==TEXT("Dew")?83.+11.*Pattern:Kind==TEXT("Ember")?45.+Pattern*12.:34.;
            Along+=Side*(Wave*Twist*(Pattern*11.));
            Head(Along+Up*(Wave*Height),Core,T*300);
            for(int I=0;I<4+int(Strength*3);I++)
            {
                double A=Spin+2.4*I+T*(Kind==TEXT("Poppy")?3.:1.);
                Part(Along+Wave*(Side*(67*FMath::Cos(A))+Up*(Height+52*FMath::Sin(A))),.77*Wave,I*47+T*280,23);
            }
        }
        else
        {
            const double Curl=Kind==TEXT("Silver")?91.:Kind==TEXT("Sun")?0.:52.;
            auto Point=[&](double U){return FMath::Lerp(O,B,U)+FMath::Sin(U*PI)*(Side*Curl+Up*45.);};
            Head(Point(T),Core,T*(Kind==TEXT("Silver")?620.:245.));
            for(int I=1;I<=4;I++)
            {
                double U=T-I*.105;
                if(U<=0)continue;
                Part(Point(U)+Side*(I%2?1.:-1.)*(12+I*3),.91-I*.126,T*620+I*138);
            }
        }
    }
    if(RadiusFX<=0 && Hit>0 && Hit<1)
    {
        const int N=FMath::Min(BurstCount?BurstCount:3+Tier,MaxTargets>1?5:9);
        const double Open=1.-FMath::Pow(1.-Hit,3.);
        const bool Scatter=Kind==TEXT("Acorn") || Kind==TEXT("Dew") || Kind==TEXT("Cap") || Kind==TEXT("Pearl");
        for(int I=0;I<N;I++)
        {
            const double A=Spin+I*2.*PI/N+Hit*(Scatter?.22:1.6);
            const double Lift=Scatter?(62+I%3*25)*4.*Hit*(1.-Hit)-22.*Hit:Hit*(25+12*(I%4));
            const double Radius=(Scatter?68.:58.)*(1.+.7*Strength)*Open*(.88+.13*(I%3));
            const double Arc=FMath::Sin(PI*Hit);
            const double Phase=Spin+I*2.*PI/N;
            FVector Offset=Radial(A)*Radius+Up*Lift;
            if(BurstForm==TEXT("Fountain"))
                Offset=Radial(Phase)*Radius+Up*((115.+30.*(I%3))*Arc-32.*Hit);
            else if(BurstForm==TEXT("Cage"))
                Offset=Radial(Phase)*((96.+Strength*38.)*(1.-Open))+Up*(Arc*(60.+22.*(I%2)));
            else if(BurstForm==TEXT("Whorl"))
                Offset=Radial(Phase+Twist*Hit*5.)*(Radius*.83)+Up*(Hit*(78.+I*9.));
            else if(BurstForm==TEXT("Fan"))
                Offset=Side*((2.*I/(N-1)-1.)*Radius*1.4)+Up*(Arc*(54.+96.*FMath::Sin(PI*I/(N-1))));
            else if(BurstForm==TEXT("Flare"))
                Offset=Radial(Phase+Hit)*Radius*(1.-Hit*.85)+Up*(Hit*(135.+I%3*48.));
            else if(BurstForm==TEXT("Frost"))
                Offset=Radial(Phase)*Radius+Up*(Arc*(I%2?98.:18.));
            else if(BurstForm==TEXT("Flutter"))
                Offset=Side*((I%2?1.:-1.)*Radius)+AimDirection*(Radius*FMath::Cos(Phase))+Up*(Hit*100.+Arc*38.*FMath::Sin(Hit*12.+I));
            else if(BurstForm==TEXT("Rosette"))
                Offset=Radial(Phase+Twist*Hit)*Radius*(I%2?1.18:.58)+Up*(Arc*(I%2?27.:76.));
            else if(BurstForm==TEXT("Pulse"))
                Offset=Radial(Phase)*Radius*1.38+Up*(Arc*15.);
            else if(BurstForm==TEXT("Rain"))
                Offset=Radial(Phase)*Radius*.77+Up*((1.-Hit)*(85.+I%3*45.));
            Part(B+Offset,(.86+.18*(I%2))*(1.-Hit*Hit),A*57.296+(Scatter?Hit*240.:0.),Scatter?90.-Hit*220.:Hit*50.);
        }
        if(Kind==TEXT("Bloom") || Kind==TEXT("Sun") || Kind==TEXT("Poppy") || Kind==TEXT("Fluff"))
            Head(B+Up*18.,1.85*FMath::Sin(PI*FMath::Sqrt(Hit)),45.*Hit);
    }
    SubmitPetals(0,AttackMesh,Heads);
    SubmitPetals(1,FragmentMesh,Fragments);
}

