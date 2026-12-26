// Six small flocks share instanced geometry. Only an animal in mid-fade needs its own material.
void ASeedSporeDefenseGameMode::PrepareSanctuary()
{
    for(auto Part:Woodland)Part->DestroyComponent();
    Woodland.Reset();
    for(auto Pair:ChangingPets)Pair.Value->DestroyComponent();
    ChangingPets.Reset();
    AnimalCount=-1;
    NextCall=NextGroveFrame=0;
    LastCall=INDEX_NONE;
    if(!FullGrove())return;
    constexpr double U=SeedSporeBoard::Cell*GroveScale;
    auto Model=[](const TCHAR* Key){
        const auto Path=FString::Printf(TEXT("/Game/Art/Gameplay/Sanctuary/SM_%s.SM_%s"),Key,Key);
        return LoadObject<UStaticMesh>(nullptr,*Path);
    };
    auto Setup=[&](UStaticMeshComponent* Part,UStaticMesh* Mesh){
        Part->SetStaticMesh(Mesh);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);
        Part->RegisterComponent();
        Woodland.Add(Part);
    };
    for(const TCHAR* Name:{TEXT("Meadow"),TEXT("Woodland")})
    {
        auto* Part=NewObject<UStaticMeshComponent>(this);
        Setup(Part,Model(Name));
        Part->SetWorldLocation(HeartBase+FVector(0,0,1));
        Part->SetWorldRotation(FRotator(0,90,0));
        Part->SetWorldScale3D(FVector(U/100.));
        if(Woodland.Num()==2)
        {
            Part->SetTranslucentSortPriority(-6);
            Part->SetCastShadow(true);
        }
    }
    int Species=0;
    for(const TCHAR* Name:{TEXT("Fox"),TEXT("Chick"),TEXT("Bunny"),TEXT("Lamb"),TEXT("Duck"),TEXT("Piglet"),TEXT("Shadow")})
    {
        auto* Group=NewObject<UInstancedStaticMeshComponent>(this);
        const bool Shadow=Species==6;
        if(Shadow)Group->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Gameplay/Trails/M_KeeperContact.M_KeeperContact")));
        Setup(Group,Shadow?LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")):Model(Name));
        for(int J=Shadow?0:Species; J<50; J+=Shadow?1:6)
            Group->AddInstance(FTransform(FQuat::Identity,HeartBase,FVector::ZeroVector),true);
        ++Species;
    }
    AnimalFade=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Gameplay/Sanctuary/M_SanctuaryFade.M_SanctuaryFade"));
}

void ASeedSporeDefenseGameMode::UpdateSanctuary(const ASeedSporeDefenseController* Viewer,float Width)
{
    if(Woodland.Num()!=9 || !Viewer)return;
    constexpr double U=SeedSporeBoard::Cell*GroveScale;
    const double T=GetWorld()->GetTimeSeconds();
    const bool Still=Viewer->UsesReducedMotion();
    // The last animal escapes before the trees and fence settle into the soil.
    if(!Lives && Viewer->Scene==ASeedSporeDefenseController::EScene::Defeat)
    {
        const double Fall=FMath::SmoothStep(1.87,2.78,double(Viewer->SceneAge));
        const double Buckle=Still?0.:.065*sin(PI*Fall);
        Woodland[1]->SetWorldScale3D(FVector(1+Buckle,1+Buckle,1-.94*Fall)*(U/100.));
        Woodland[1]->SetWorldLocation(HeartBase+FVector(0,0,1-.085*U*Fall));
    }
    const int LessonLoss=TeachingRoll==3?25-Lives:-1;
    const int Count=LessonLoss>=0?25-LessonLoss:FMath::Clamp(Lives,0,50);
    const double Distance=FVector::Dist2D(HeartBase,ViewCentre)/U;
    const bool Visible=Distance<.64*Width/U+6.;
    const bool ResetCount=AnimalCount<0 || (LessonLoss>=0)!=ShowingDemo || (LessonLoss>=0 && Count>AnimalCount);
    if(ResetCount)
    {
        AnimalCount=Count;
        ShowingDemo=LessonLoss>=0;
        for(double& At:PetTime)At=-100.;
        NextGroveFrame=0;
    }
    if(AnimalCount!=Count)
    {
        for(int I=FMath::Min(AnimalCount,Count);I<FMath::Max(AnimalCount,Count);++I)PetTime[I]=T;
        if(LessonLoss>=0 && !Still)
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GroveCue(TEXT("GroveLeave"),.48f);
        AnimalCount=Count;
        NextGroveFrame=0;
    }
    if(!Visible && !ResetCount){NextCall=0;NextGroveFrame=0;return;}
    if(T<NextGroveFrame)return;
    NextGroveFrame=T+1./32.;
    // Keep quiet at map zoom or when the camera is elsewhere. A new visit has a short lead-in.
    const double Gain=(1.-FMath::SmoothStep(18.,32.,Width/U))*(1.-FMath::SmoothStep(4.5,10.,Distance));
    if(Gain<.08 || Count<1 || LessonLoss>=0 || bGameOver) NextCall=0;
    else if(NextCall==0)NextCall=T+Wildlife.FRandRange(.16f,.32f);
    else if(T>=NextCall)
    {
        static const FName Calls[]={TEXT("GrovePeep"),TEXT("GroveLamb"),TEXT("GroveDuck"),TEXT("GrovePiglet"),TEXT("GroveChick")};
        const int Limit=Count>=6?5:Count>=5?3:Count>=4?2:1;
        int Pick=Wildlife.RandRange(0,Limit-1);
        if(Pick==LastCall)Pick=(Pick+1)%Limit;
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
            Audio->GroveCue(Calls[Pick],float(FMath::Sqrt(Gain))*(Pick==0?.83f:.67f),Wildlife.FRandRange(.93f,1.08f));
        LastCall=Pick;
        NextCall=T+Wildlife.FRandRange(3.3f,6.2f);
    }
    static constexpr double Where[][2]={
        {-2.67,-2.40},{-1.21,-3.18},{.56,-2.85},{1.89,-3.14},{2.47,-1.56},
        {-3.12,-1.07},{-1.88,-1.49},{-.32,-1.49},{1.07,-1.38},{3.13,-.54},
        {-.98,-.14},{.57,.23},{2.08,-.04},{3.01,.66},{-2.78,1.33},
        {-1.38,1.80},{-.2,1.52},{.98,1.82},{2.11,1.11},{-2.31,2.66},
        {-.99,3.21},{.34,3.06},{1.53,2.96},{2.51,2.04},{-2.28,.31},
        {2.8,3.1},{-3.3,2.3},{-0.4,-2.5},{-1.4,0.8},{1.6,-2.2},
        {0.3,-0.7},{-0.4,0.6},{-0.5,2.4},{-2.2,-3.2},{-1.7,-2.4},
        {1.2,0.9},{1.3,-0.5},{3.3,1.6},{-2.0,-0.6},{-1.1,-1.1},
        {0.4,-2.0},{3.3,-1.4},{-1.8,3.3},{2.0,-0.9},{-3.3,-1.9},
        {3.3,2.4},{-1.0,-1.9},{0.4,1.0},{-2.0,1.3},{0.3,2.2}
    };
    static_assert(UE_ARRAY_COUNT(Where)==50);
    for(int I=0;I<50;++I)
    {
        const bool Alive=I<Count;
        const double Age=T-PetTime[I];
        const double Phase=I*2.39996;
        const double Sway=Still?Phase:T*(.83+.1*(I%4))+Phase;
        const double Pace=Still?0:FMath::SmoothStep(.06,.82,FMath::Sin(.88*T+Phase));
        const double Drift=Count>25?.104:.218;
        const double Angle=34*FMath::Sin(Sway*.91)+15*FMath::Sin((Still?0:.53*T)+Phase);
        const double Hop=FMath::Max(0.,FMath::Sin(T*(9.+I%3)+Phase));
        double Size=(1.28+.08*FMath::Cos(Phase))*(1.-.21*FMath::SmoothStep(25.,41.,double(Count)));
        double Alpha=Alive?1.:0.,Roll=0,Jog=Pace,Turn=Angle;
        FVector Feet=HeartBase+U*FVector(Where[I][0]+Drift*cos(Sway),Where[I][1]+Drift*sin(Sway*.76),.033);
        if(!Still && Alive && Age<1.85)
        {
            const double Progress=FMath::SmoothStep(0.,1.85,Age);
            Alpha=FMath::SmoothStep(0.,.66,Age);
            const FVector Entry=HeartBase+FVector(0,-4.47,.033)*U;
            Turn=FMath::Lerp((Feet-Entry).Rotation().Yaw-90.,Angle,FMath::SmoothStep(.6,1.,Progress));
            Feet=FMath::Lerp(Entry,Feet,Progress);
            Jog=1.-Progress;
        }
        if(!Still && !Alive && Age<.84)
        {
            Alpha=1.-FMath::SmoothStep(.25,.84,Age);
            Roll=FMath::SmoothStep(0.,.42,Age)*81.;
            Feet.Z-=U*FMath::SmoothStep(.21,.84,Age)*.23;
            Jog=0;
        }
        if(!I && !Count && Viewer->Scene==ASeedSporeDefenseController::EScene::Defeat)
        {
            const double Seconds=Viewer->SceneAge;
            const double Run=FMath::SmoothStep(1.25,2.89,Seconds);
            Feet=HeartBase+U*FVector(.75*(1.-Run),.4-6.7*Run,.035+(Still?0.:.18*FMath::Abs(sin(Seconds*14))));
            Turn=180+((Seconds<1.25)?35*sin(Seconds*16):0);
            Alpha=1.-FMath::SmoothStep(.89,1.,Run);
            Roll=0; Jog=1; Size=1.49;
        }
        const double Lift=Hop*Jog*(I%6==2?.112:.043);
        const double Bob=Still?0:sin(T*3.+Phase);
        FTransform Pose(FRotator(Roll+Jog*4*cos(Sway*8),Turn,2.8*Bob),Feet+FVector(0,0,U*Lift),FVector(U*.01*Size*(1.+.019*Bob)));
        auto* Group=CastChecked<UInstancedStaticMeshComponent>(Woodland[2+I%6].Get());
        const bool Fade=Alpha>.01 && Alpha<.99 && AnimalFade;
        if(Fade)
        {
            auto& Pet=ChangingPets.FindOrAdd(I);
            if(!Pet)
            {
                Pet=NewObject<UStaticMeshComponent>(this);
                Pet->SetStaticMesh(Group->GetStaticMesh());
                Pet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Pet->SetCanEverAffectNavigation(false);
                Pet->SetCastShadow(false);
                Pet->CreateDynamicMaterialInstance(0,AnimalFade);
                Pet->RegisterComponent();
            }
            Pet->SetWorldTransform(Pose);
            Pet->SetScalarParameterValueOnMaterials(TEXT("Presence"),Alpha);
        }
        else if(auto* Old=ChangingPets.Find(I))
        {
            (*Old)->DestroyComponent();
            ChangingPets.Remove(I);
        }
        if(Fade || Alpha<=.01)Pose.SetScale3D(FVector::ZeroVector);
        Group->UpdateInstanceTransform(I/6,Pose,true,false,true);
        const FTransform Shade(FQuat::Identity,Feet+FVector(.06,.025,.017)*U,FVector(.96*U/100,.74*U/100,1)*Alpha);
        CastChecked<UInstancedStaticMeshComponent>(Woodland[8].Get())->UpdateInstanceTransform(I,Shade,true,false,true);
    }
    for(int I=2;I<9;++I)Woodland[I]->MarkRenderStateDirty();
}
