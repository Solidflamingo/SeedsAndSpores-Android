// Use the actual spore meshes and the same world-space mycelium as play.
// Preview components exist only in the lesson capture. No changes to the board.
void ASeedSporeDefenseController::ShowSpores(ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Camera,float Dt)
{
    const double U=SeedSporeBoard::Cell;
    const bool Pass=Game->GetCurrentWave()==5;
    const FVector Site=Pass?SeedSporeBoard::Snap((Game->GetActiveRoute()[2]+Game->GetActiveRoute()[3])*.5):
        SeedSporeBoard::Snap(Game->GetActiveRoute()[1]+FVector(10,5,0)*U);
    if(!LessonCamera)
    {
        OpenLessonPreview(Camera,Site);
        for(const TCHAR* Id:{TEXT("n000"),TEXT("n002"),TEXT("n003")})
        {
            auto* Sample=GetWorld()->SpawnActor<ASeedSporeTower>(Site,FRotator::ZeroRotator);
            if(!Sample)break;
            Sample->bLessonPreview=true;
            if(!Game->InitializeTowerFromRecord(Sample,Id)){Sample->Destroy();break;}
            auto* Mesh=NewObject<UStaticMeshComponent>(Camera);
            Mesh->SetAbsolute(true,true,true);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetVisibleInSceneCaptureOnly(true);
            Mesh->SetCastShadow(false);
            Mesh->SetStaticMesh(Sample->MeshComponent->GetStaticMesh());
            for(int J=0;J<Sample->MeshComponent->GetNumMaterials();++J)
                Mesh->SetMaterial(J,Sample->MeshComponent->GetMaterial(J));
            Mesh->RegisterComponent();
            LessonModels.Add(Mesh);
            Sample->Destroy();
            if(Pass)break;
        }
        if(Pass)
        {
            LessonBug=GetWorld()->SpawnActor<ASeedSporeCreep>(Site,FRotator::ZeroRotator);
            if(LessonBug)
            {
                LessonBug->bLessonPreview=true;
                LessonBug->SetActorTickEnabled(false);
                LessonBug->SetActorEnableCollision(false);
                LessonBug->BuildPest(1);
                for(const auto& Part:LessonBug->PestPieces)
                {
                    Part->SetVisibleInSceneCaptureOnly(true);
                    Part->SetCastShadow(false);
                }
            }
        }
    }
    if(Pass)
    {
        LessonAge+=Dt;
        if(!LessonBug || LessonModels.IsEmpty())return;
        const double Phase=FMath::Fmod(double(LessonAge),3.4);
        auto* Mesh=LessonModels[0].Get();
        const auto Bounds=Mesh->GetStaticMesh()->GetBoundingBox();
        const double Scale=U*1.07/FMath::Max3(1.,Bounds.GetSize().X,Bounds.GetSize().Y);
        Mesh->SetWorldTransform(FTransform(FRotator(0,90,0),Site+FVector(0,0,U*.035-Bounds.Min.Z*Scale),FVector(Scale)));
        LessonBug->SetActorLocation(Site+FVector((Phase/3.4-.5)*6.*U,0,U*.09));
        LessonBug->PestTime=LessonAge*1.45f;
        LessonBug->PosePest();
        SeedFusion::FParticles FX;
        FX.Spores(Site+FVector(0,0,.18*U),Phase-1.42,.88);
        FX.Render(FusionMeshes);
        LessonCamera->OrthoWidth=float(5.*U);
        LessonCamera->CaptureScene();
        return;
    }
    LessonAge+=FMath::Min(.1f,Dt)*SeedFusion::Playback;
    if(LessonModels.Num()!=3 || LessonFrame>4.75f)return;
    const double T=ReducedMotion?5.:LessonAge;
    // Hold the receiving cap in place. The donor feeds it along the same
    // mycelial bridge as a garden combine, then the camera follows the bloom.
    const double Gather=FMath::SmoothStep(.91,1.65,T);
    const double Receive=FMath::SmoothStep(2.04,2.46,T);
    const double Grow=FMath::SmoothStep(2.46,3.02,T);
    const double Bloom=Grow*(1.+.16*sin(PI*FMath::SmoothStep(2.91,3.37,T)));
    const FVector A=Site-FVector(1.28*U,0,0), B=Site+FVector(1.28*U,0,0);
    for(int J=0;J<3;++J)
    {
        auto* Mesh=LessonModels[J].Get();
        const auto Bounds=Mesh->GetStaticMesh()->GetBoundingBox();
        const double Scale=U*(J==2?Bloom*1.16:1.-(J?Receive:Gather))/FMath::Max3(1.,Bounds.GetSize().X,Bounds.GetSize().Y);
        Mesh->SetVisibility(Scale>.0001);
        const auto At=(J?B:A)+FVector(0,0,.035*U);
        Mesh->SetWorldTransform(FTransform(FRotator(0,90,0),At-FVector(0,0,Bounds.Min.Z*Scale),FVector(Scale)));
    }
    SeedFusion::FParticles FX;
    const FVector Floor(0,0,.055*U),Cap(0,0,.25*U);
    FX.Thread(A+Cap,B+Cap,(T-.64)/1.74);
    FX.Colony(A+Floor,T-.38,.89);
    FX.Colony(B+Floor,T-.73,.84);
    FX.Colony(B+Floor,T-2.12,1.18);
    FX.Spores(B+Cap,T-2.73,.95);
    FX.Render(FusionMeshes);
    if(!ReducedMotion)
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
        {
            if(LessonFrame<.64 && T>=.64)Audio->GardenSound(TEXT("CapThread"));
            if(LessonFrame<2.36 && T>=2.36)Audio->GardenSound(TEXT("CapMane"));
        }
    const double Zoom=FMath::SmoothStep(1.72,2.97,T);
    LessonCamera->OrthoWidth=U*(5.4-.67*Zoom);
    LessonCamera->SetWorldLocation(FMath::Lerp(Site,B,Zoom)+FVector(0,0,.3*U)-LessonCamera->GetForwardVector()*10000.);
    LessonCamera->CaptureScene();
    LessonFrame=T;
}
