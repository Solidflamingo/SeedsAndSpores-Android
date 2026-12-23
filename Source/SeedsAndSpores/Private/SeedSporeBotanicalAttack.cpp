#include "SeedSporeDefenseActors.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

FVector ASeedSporeTower::ShotOrigin() const
{
    if(!LocalLip.IsZero())return MeshComponent->GetComponentTransform().TransformPosition(LocalLip);
    return GetActorLocation()+FVector(0,0,ShootHeight());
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
    for(const auto& C:AttackParts) C->SetVisibility(false);
    auto Load=[](const TCHAR* Shape)
    {
        return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Art/Gameplay/BotanicalFX/SM_%s.SM_%s"),Shape,Shape));
    };
    auto* Style=Styles.Find(Family.IsEmpty()?TowerId:Family);
    AttackMesh=FragmentMesh=nullptr;
    if(!Style)return;
    AttackStyle=Style->Voice;
    AttackMesh=Load(Style->Shape);
    FragmentMesh=Load(Style->Part);
    Pattern=Style->Motif;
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

void ASeedSporeTower::AnimateBotanicalAttack(float Delta)
{
    constexpr float Lifetime=.52f;
    if(AttackAge>=Lifetime || !AttackMesh || !FragmentMesh)return;
    AttackAge+=Delta;
    const double T=FMath::Min(1.,AttackAge/.15);
    const double Hit=FMath::Clamp((AttackAge-.15)/(Lifetime-.15),0.,1.);
    const double Wave=FMath::Sin(T*PI);
    const double Strength=IsHybrid()?BloomStage/11.:Tier/5.;
    const double Scale=bSpore?.92:bHybrid?1.22+Strength*.58:.92+Strength*.96;
    const double Spin=Pattern*.87+GetActorLocation().X*.001;
    const double Twist=Pattern%2?-1.:1.;
    const FVector Up=FVector::UpVector;
    const FVector O=ShotOrigin();
    const FVector B=LastImpact;
    const FVector Side=FVector::CrossProduct(Up,AimDirection);
    auto Radial=[](double A){return FVector(FMath::Cos(A),FMath::Sin(A),0.);};
    int32 Used=0;
    // Reuse the small pool across volleys, including when a tower is upgraded in place.
    auto Piece=[&](UStaticMesh* Mesh,FVector P,FQuat Q,FVector Size)
    {
        if(Size.GetMin()<=.012 || AttackAge>=Lifetime)return;
        if(Used==AttackParts.Num())
        {
            auto* C=NewObject<UStaticMeshComponent>(this);
            C->SetupAttachment(MeshComponent);
            C->SetAbsolute(true,true,true);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetCastShadow(false);
            C->SetCanEverAffectNavigation(false);
            C->RegisterComponent();
            AttackParts.Add(C);
        }
        auto* C=AttackParts[Used++].Get();
        if(C->GetStaticMesh()!=Mesh) C->SetStaticMesh(Mesh);
        C->SetWorldTransform(FTransform(Q,P,Size));
        if(!C->IsVisible())C->SetVisibility(true);
    };
    auto Head=[&](FVector P,double S,double Yaw,double Pitch=12.,double Roll=0.)
    {
        Piece(AttackMesh,P,FRotator(Pitch,Yaw,Roll).Quaternion(),FVector(S*Scale));
    };
    auto Part=[&](FVector P,double S,double Yaw,double Pitch=0.)
    {
        Piece(FragmentMesh,P,FRotator(Pitch,Yaw,12.).Quaternion(),FVector(S*Scale));
    };
    auto Stem=[&](FVector A,FVector End,double Width)
    {
        FVector V=End-A;
        Piece(AttackMesh,A,FQuat::FindBetweenNormals(Up,V.GetSafeNormal()),FVector(Width,Width,V.Size()/50.));
    };
    const FName Kind=AttackStyle;
    if(!bHybrid && !bSpore && T<1.)
    {
        // Start directly on the animated mouth. Twin spirals tighten at impact.
        const double Loft=Kind==TEXT("Acorn")?145.:Kind==TEXT("Dew")?94.:Kind==TEXT("Cap")?105.:36.;
        auto Flight=[&](double U){
            const double Lateral=Kind==TEXT("Chime")?70.:Kind==TEXT("Poppy")?32.*FMath::Sin(U*PI*2):
                Kind==TEXT("Pearl")?44.*FMath::Cos(U*PI):Kind==TEXT("Fluff")?50.:0.;
            const double Bounce=Kind==TEXT("Cap")?FMath::Abs(FMath::Cos(U*PI*1.5)):1.;
            return FMath::Lerp(O,B,U)+FMath::Sin(PI*U)*(Up*Loft*Bounce+Side*Lateral);
        };
        Head(Flight(T),1.+Strength*.18,AimDirection.Rotation().Yaw+T*300.,T*175.);
        // Rare grows paired fins, Epic spins them, Mythic and Ancient carry a crown.
        if(Tier>=2)
        {
            const int Petals=Tier==5?5:Tier==4?3:2;
            for(int I=0;I<Petals;++I)
            {
                const double A=I*2.*PI/Petals+(Tier==2?0.:T*PI*(Tier-1));
                const FVector Rim=Side*FMath::Cos(A)+Up*FMath::Sin(A);
                Part(Flight(T)+Rim*((24.+Tier*7.)*Wave),Wave*(.42+.075*Tier),A*57.3,T*250.);
            }
        }
        for(int I=1;I<=2+Tier;++I)
        {
            const double U=T-I*.065;
            if(U<=0)break;
            const double Angle=Spin+U*12.+PI*I;
            const double Radius=FMath::Sin(U*PI)*(Tier<2?6.:12.+Tier*4.);
            Part(Flight(U)+(Side*FMath::Cos(Angle)+Up*FMath::Sin(Angle))*Radius,
                .65-I*.06,Angle*57.,U*190.);
        }
    }
    else if(bHybrid && T<1. && (Kind==TEXT("Bloom") || Kind==TEXT("Fluff") || Kind==TEXT("Sun")))
    {
        const double Phase=Spin+T*(Pattern%2?7.:-7.);
        const int Rays=3+Pattern%4;
        const FVector Tip=FMath::Lerp(O,B,T)+Up*(Wave*(40.+(Pattern%3)*34.));
        Head(Tip,1.10,Phase*57.);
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
            return FMath::Lerp(O,B,U)+Arc*(Up*75.+Side*((37.+Pattern*6.)*FMath::Sin(Spin+U*(4.+Pattern)-AttackAge*15.)));
        };
        if(Reach>.035)for(int I=0;I<10;I++)
        {
            double U=(I+1)*Reach*.1;
            auto P=Point(U);
            Stem(Point(I*Reach*.1),P,Scale*(1.46-.72*U));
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
            Stem(At(U),At(V),Scale*(1.4-Hit*2.8));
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
            const double Height=Kind==TEXT("Acorn")?178.:Kind==TEXT("Cap")?108.:85.;
            Head(Along+Up*(Height*4*T*(1-T)),1.18,T*210,T*350,20);
            if(Kind==TEXT("Cap") || Strength>.55)
                for(int I:{-1,1})Part(Along+Up*(Height*.78*Wave)+Side*(I*Wave*44.),.52*Wave,T*330*I);
        }
        else if(Kind==TEXT("Chime"))
        {
            Head(O+AimDirection*(T*56),1.1*(1.-T*.4),30.,Wave*53.);
            for(int I=0;I<3;I++)
            {
                double U=T-I*.17;
                if(U>0)Part(FMath::Lerp(O,B,U),.4+U*1.1,Spin*40+T*150,28);
            }
        }
        else if(Kind==TEXT("Wing"))
        {
            for(int I:{-1,1}) Head(Along+Side*(I*Wave*73.)+Up*(50*Wave),.95, AimDirection.Rotation().Yaw,8,I*52*FMath::Sin(4*PI*T));
        }
        else if(Kind==TEXT("Dew") || Kind==TEXT("Poppy") || Kind==TEXT("Ember"))
        {
            const double Height=Kind==TEXT("Dew")?121.:Kind==TEXT("Ember")?68.:34.;
            Head(Along+Up*(Wave*Height),.94,T*300);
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
            Head(Point(T),1.04,T*(Kind==TEXT("Silver")?620.:245.));
            for(int I=1;I<=4;I++)
            {
                double U=T-I*.105;
                if(U<=0)continue;
                Part(Point(U)+Side*(I%2?1.:-1.)*(12+I*3),.91-I*.126,T*620+I*138);
            }
        }
    }
    if(Hit>0 && Hit<1)
    {
        const int N=BurstCount?BurstCount:3+Tier;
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
            Part(B+Offset,(.63+.15*(I%2))*(1.-Hit*Hit),A*57.296+(Scatter?Hit*240.:0.),Scatter?90.-Hit*220.:Hit*50.);
        }
        if(Kind==TEXT("Bloom") || Kind==TEXT("Sun") || Kind==TEXT("Poppy") || Kind==TEXT("Fluff"))
            Head(B+Up*18.,1.85*FMath::Sin(PI*FMath::Sqrt(Hit)),45.*Hit);
    }
    for(int32 I=Used;I<AttackParts.Num();++I) if(AttackParts[I]->IsVisible()) AttackParts[I]->SetVisibility(false);
}

