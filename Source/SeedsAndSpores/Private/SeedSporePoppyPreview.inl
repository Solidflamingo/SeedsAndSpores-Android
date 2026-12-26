// Reuse the same capture and effect pool for both live recipe lessons.
void ASeedSporeDefenseController::OpenLessonPreview(ASeedSporeDefensePawn* Camera,const FVector& Site)
{
    const double U=SeedSporeBoard::Cell;
    PrepareFusionMeshes(Camera);
    for(auto& Batch:FusionMeshes)Batch->SetVisibleInSceneCaptureOnly(true);
    LessonView=NewObject<UTextureRenderTarget2D>(this);
    LessonView->InitCustomFormat(800,240,PF_B8G8R8A8,false);
    LessonView->TargetGamma=1.f;
    LessonView->UpdateResourceImmediate(true);
    LessonCamera=NewObject<USceneCaptureComponent2D>(Camera);
    LessonCamera->bCaptureEveryFrame=false;
    LessonCamera->ShowFlags.SetDynamicShadows(false);
    LessonCamera->ShowFlags.SetMotionBlur(false);
    LessonCamera->ShowFlags.SetAmbientOcclusion(false);
    LessonCamera->ShowFlags.SetBloom(false);
#if PLATFORM_WINDOWS
    // Keep the desktop renderer's exposure state between manually timed captures.
    // The arena uses daylight intensity and needs the same exposure as the main view.
    LessonCamera->bAlwaysPersistRenderingState=true;
#endif
    LessonCamera->bCaptureOnMovement=false;
    LessonCamera->TextureTarget=LessonView;
    LessonCamera->CaptureSource=SCS_FinalColorLDR;
    LessonCamera->ProjectionType=ECameraProjectionMode::Orthographic;
    if(auto* Lens=Camera->FindComponentByClass<UCameraComponent>())
    {
        LessonCamera->PostProcessSettings=Lens->PostProcessSettings;
        LessonCamera->PostProcessBlendWeight=1.f;
    }
    const FRotator Angle(-SeedSporeBoard::CameraDownAngle,-90,0);
    LessonCamera->SetWorldLocationAndRotation(Site+FVector(0,0,.3*U)-Angle.Vector()*10000.,Angle);
    LessonCamera->RegisterComponent();
}

// A short live demonstration on a clear patch beside the guided maze.
// The preview never spawns a tower or edits the player's roll.
void ASeedSporeDefenseController::ShowPoppies(ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Camera,float Dt)
{
    const double U=SeedSporeBoard::Cell;
    const FVector Site=SeedSporeBoard::Snap(Game->GetActiveRoute()[1]+FVector(7,4,0)*U);
    if(!LessonCamera)
    {
        FString Result;
        if(!Game->GetReferenceData()->TryResolveEqualMerge(TEXT("h005"),4,Result))return;
        OpenLessonPreview(Camera,Site);
        for(int I=0;I<5;++I)
        {
            const FString Id=I==4?Result:TEXT("h005");
            const FString Bed=I==4?TEXT("BedSoil2"):TEXT("BedSoil");
            for(const FString& Asset:{FString::Printf(TEXT("Garden/SM_%s.SM_%s"),*Bed,*Bed),
                FString::Printf(TEXT("Nursery/SM_Crown%s.SM_Crown%s"),*Id,*Id)})
            {
                auto* Mesh=NewObject<UStaticMeshComponent>(Camera);
                Mesh->SetAbsolute(true,true,true);
                Mesh->SetCanEverAffectNavigation(false);
                Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Mesh->SetVisibleInSceneCaptureOnly(true);
                Mesh->SetCastShadow(false);
                Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*(TEXT("/Game/Art/Gameplay/")+Asset)));
                Mesh->RegisterComponent();
                LessonModels.Add(Mesh);
            }
        }
    }
    LessonAge+=FMath::Min(.1f,Dt)*SeedFusion::Playback;
    if(LessonFrame>=3.8f)return;
    const double Time=ReducedMotion?4.:LessonAge;
    const double Grow=FMath::SmoothStep(0.,.38,Time-1.98);
    for(int I=0;I<5;++I)
    {
        const bool Reward=I==4;
        const double Pull=FMath::SmoothStep(0.,.87,Time-.96-I*.06);
        const double X=Reward?0.:(I-1.5)*1.17;
        const double Lift=Reward?0.:sin(PI*Pull);
        auto* Bed=LessonModels[2*I].Get();
        auto* Bud=LessonModels[2*I+1].Get();
        const double Size=Reward?Grow*(1.+.17*sin(PI*Grow)):1.-FMath::SmoothStep(.78,1.,Pull);
        Bed->SetVisibility(Reward?Grow>0:Pull<.65);
        Bed->SetWorldLocationAndRotation(Site+FVector(X,0,0)*U,FRotator(0,90,0));
        Bed->SetWorldScale3D(FVector(U/128.*(Reward?Grow:1.-FMath::SmoothStep(0.,.65,Pull))));
        Bud->SetVisibility(Size>0.);
        Bud->SetWorldLocationAndRotation(Site+FVector(X*(1.-Pull),0,.07+.48*Lift)*U,FRotator(0,77+17*Lift*X,16*Lift*X));
        SeedSporeBoard::Fit(Bud,U*Size*(Reward?.78:.58));
    }
    if(!ReducedMotion)
    {
        SeedFusion::FParticles FX;
        FX.Puff(Site,Time-1.98,1.);
        FX.Grow(Site,Time-1.8);
        FX.Render(FusionMeshes);
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
        {
            if(LessonFrame<1.f && Time>=1.)Audio->GardenSound(TEXT("SeedRecall"));
            if(LessonFrame<2.f && Time>=2.)Audio->GardenSound(TEXT("CrownBurst"));
        }
    }
    LessonFrame=Time;
    // Leave headroom for the Rare flower and its bounce above the bed.
    LessonCamera->OrthoWidth=U*(5.55-.20*Grow);
    LessonCamera->SetWorldLocation(Site+FVector(0,0,(.30+.17*Grow)*U)-LessonCamera->GetForwardVector()*10000.);
    LessonCamera->CaptureScene();
}

void ASeedSporeDefenseController::CloseLessonPreview()
{
    if(IsValid(LessonTrap))LessonTrap->Destroy();
    if(IsValid(LessonBug))LessonBug->Destroy();
    LessonTrap=nullptr;
    LessonBug=nullptr;
    LessonHit=-1.f;
    if(LessonCamera)LessonCamera->DestroyComponent();
    LessonCamera=nullptr;
    LessonView=nullptr;
    for(auto& Mesh:LessonModels)Mesh->DestroyComponent();
    LessonModels.Reset();
    for(auto& Batch:FusionMeshes)
    {
        Batch->SetVisibility(false);
        Batch->SetVisibleInSceneCaptureOnly(false);
    }
    LessonAge=0.f;
    LessonFrame=-1.f;
}
