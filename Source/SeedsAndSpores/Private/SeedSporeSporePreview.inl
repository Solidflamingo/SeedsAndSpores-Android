// The guided roll stays on the board. Capture a different stretch of the road,
// with an isolated target list and the same movement, range and hit logic as play.
void ASeedSporeDefenseController::ShowSpores(ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Camera,float Dt)
{
    const double U=SeedSporeBoard::Cell;
    const auto& Route=Game->GetActiveRoute();
    FVector Site=SeedSporeBoard::Snap((Route[2]+Route[3])*.5);
    double Span=0.;
    for(int I=3;I<Route.Num()-1;++I)
    {
        const FVector A=SeedSporeBoard::Snap(Route[I-1]), B=SeedSporeBoard::Snap(Route[I]);
        if(FMath::Abs(A.Y-B.Y)<.1*U && FMath::Abs(A.X-B.X)>Span)
        {
            Span=FMath::Abs(A.X-B.X);
            Site=SeedSporeBoard::Snap((A+B)*.5);
        }
    }
    auto CaptureOnly=[](AActor* Actor)
    {
        Actor->SetActorEnableCollision(false);
        TInlineComponentArray<UPrimitiveComponent*> Pieces(Actor);
        for(auto* Piece:Pieces)
        {
            Piece->SetVisibleInSceneCaptureOnly(true);
            Piece->SetCastShadow(false);
        }
    };
    const auto* Data=Game->GetReferenceData();
    if(!LessonCamera)
    {
        OpenLessonPreview(Camera,Site);
        LessonCamera->OrthoWidth=float(U*5.2);
        // The data subsystem narrows the original list to one valid partner.
        // Use the resolved pair for both the meshes and the caption.
        TArray<FString> Ingredients,Partners;
        for(int I=0;I<Data->GetRecipeCount();++I)
        {
            const auto* R=Data->GetRecipeRecord(I);
            if(!R || R->GetStringField(TEXT("id"))!=TEXT("n000"))continue;
            R->TryGetStringArrayField(TEXT("required"),Ingredients);
            R->TryGetStringArrayField(TEXT("plus_one_of"),Partners);
            break;
        }
        if(Ingredients.Num()!=1 || Partners.Num()!=1)return;
        Ingredients.Add(Partners[0]);
        auto ShortName=[Game](const FString& Id)
        {
            FString Name=Game->GetTowerDisplayName(Id);
            Name.RemoveFromEnd(TEXT(" Seed"));
            return Name;
        };
        LessonFormula=ShortName(Ingredients[0])+TEXT(" + ")+ShortName(Ingredients[1])+TEXT(" = ")+ShortName(TEXT("n000"));
        for(const auto& Id:Ingredients)
        {
            auto* Mesh=NewObject<UStaticMeshComponent>(Camera);
            Mesh->SetAbsolute(true,true,true);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetVisibleInSceneCaptureOnly(true);
            Mesh->SetCastShadow(false);
            Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Art/Gameplay/Nursery/SM_Crown%s.SM_Crown%s"),*Id,*Id)));
            Mesh->RegisterComponent();
            LessonModels.Add(Mesh);
        }
        LessonTrap=GetWorld()->SpawnActor<ASeedSporeTower>(Site,FRotator::ZeroRotator);
        if(!LessonTrap)return;
        LessonTrap->bLessonPreview=true;
        LessonTrap->SetActorTickEnabled(false);
        if(!Game->InitializeTowerFromRecord(LessonTrap,TEXT("n000")))return;
        // The lesson animates the reveal itself instead of ticking the seedling phase.
        LessonTrap->BloomTime=0.f;
        LessonTrap->Kernel->SetVisibility(false);
        LessonTrap->MeshComponent->SetVisibility(true);
        CaptureOnly(LessonTrap);
    }
    if(!IsValid(LessonTrap) || LessonModels.Num()!=2)return;
    LessonAge+=FMath::Min(.1f,Dt);
    if(LessonFrame>=0 && LessonAge-LessonFrame<.032f)return;
    const bool Walking=SchoolSporePage==1;
    if(!Walking && LessonFrame>3.95f)return;
    const double Time=Walking?5.:LessonAge;
    const double Lift=FMath::SmoothStep(1.15,2.15,Time);
    const double Grow=FMath::SmoothStep(2.07,2.48,Time);
    SeedFusion::FParticles FX;
    if(!Walking || LessonFrame<0)
    {
        for(int I=0;I<2;++I)
        {
            auto* Model=LessonModels[I].Get();
            const double Side=I?1.:-1.;
            Model->SetVisibility(Lift<1.);
            Model->SetWorldLocationAndRotation(Site+U*FVector(Side*(1.-Lift),0,.08+(ReducedMotion?0.:.27*sin(PI*Lift))),FRotator(0,83,0));
            SeedSporeBoard::Fit(Model,U*(I?.63:.8)*(1.-FMath::SmoothStep(.82,1.,Lift)));
        }
        LessonTrap->SetActorHiddenInGame(Grow<=0);
        LessonTrap->MeshComponent->SetRelativeScale3D(LessonTrap->RestScale*(Grow*(1.+(ReducedMotion?0.:.12*sin(PI*Grow)))));
        if(!Walking)
        {
            if(!ReducedMotion){FX.Puff(Site,Time-2.07,.72);FX.Grow(Site,Time-1.93);}
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
            {
                if(LessonFrame<1.15f && Time>=1.15)Audio->GardenSound(TEXT("SeedRecall"));
                if(LessonFrame<2.1f && Time>=2.1)Audio->PlayBuildSpore();
            }
        }
    }
    if(Walking)
    {
        if(!IsValid(LessonBug))
        {
            const auto* Wave=Data->GetWaveRecord(5);
            const TSharedPtr<FJsonObject>* Unit=nullptr;
            if(!Wave || !Wave->TryGetObjectField(TEXT("standard"),Unit))return;
            const FVector Start=Site-FVector(2.24*U,0,0);
            LessonBug=GetWorld()->SpawnActor<ASeedSporeCreep>(Start,FRotator::ZeroRotator);
            if(!LessonBug)return;
            LessonBug->bLessonPreview=true;
            LessonBug->InitializeCreep(**Unit,{Start,Site+FVector(4.*U,0,0)});
            CaptureOnly(LessonBug);
            LessonHit=-1.f;
        }
        const float Delta=LessonFrame<0?0.f:LessonAge-LessonFrame;
        auto* Bug=LessonBug.Get();
        const float Before=Bug->GetCurrentHealth();
        Bug->AdvanceCombat(Delta);
        LessonTrap->AdvanceCombat(Delta,MakeArrayView(&Bug,1));
        LessonTrap->AnimateBotanicalAttack(Delta);
        LessonBugX=float((Bug->GetActorLocation().X-Site.X)/U);
        if(Bug->GetCurrentHealth()<Before)LessonHit=LessonAge;
        if(!Bug->IsAlive() || LessonBugX>3.)
        {
            Bug->Destroy();
            LessonBug=nullptr;
        }
    }
    FX.Render(FusionMeshes);
    LessonFrame=LessonAge;
    LessonCamera->CaptureScene();
}
