// Use the actual spore meshes and the same world-space mycelium as play.
// Preview components exist only in the lesson capture. No changes to the board.
void ASeedSporeDefenseController::ShowSpores(ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Camera,float Dt)
{
    const double U=SeedSporeBoard::Cell;
    const FVector Site=SeedSporeBoard::Snap(Game->GetActiveRoute()[1]+FVector(10,5,0)*U);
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
        }
    }
    LessonAge+=FMath::Min(.1f,Dt);
    if(LessonModels.Num()!=3 || LessonFrame>4.75f || (LessonFrame>=0 && LessonAge-LessonFrame<.032f))return;
    const double T=ReducedMotion?5.:LessonAge;
    const double Gather=FMath::SmoothStep(1.6,2.51,T);
    const double Grow=FMath::SmoothStep(2.36,2.9,T);
    const double Bloom=Grow*(1.+.19*sin(PI*FMath::SmoothStep(2.78,3.28,T)));
    for(int J=0;J<3;++J)
    {
        auto* Mesh=LessonModels[J].Get();
        const auto Bounds=Mesh->GetStaticMesh()->GetBoundingBox();
        const double Scale=U*(J==2?Bloom*1.16:1.-Gather)/FMath::Max3(1.,Bounds.GetSize().X,Bounds.GetSize().Y);
        Mesh->SetVisibility(Scale>.0001);
        const auto At=Site+FVector(J==2?0.:(J?1.:-1.)*1.32*(1.-Gather),0,.035)*U;
        Mesh->SetWorldTransform(FTransform(FRotator(0,90,0),At-FVector(0,0,Bounds.Min.Z*Scale),FVector(Scale)));
    }
    SeedFusion::FParticles FX;
    FX.Thread(Site+FVector(-1.32,0,.26)*U,Site+FVector(1.32,0,.26)*U,(T-.64)/1.74);
    FX.Spores(Site+FVector(0,0,.08*U),T-2.27,1.12);
    FX.Render(FusionMeshes);
    if(!ReducedMotion)
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
        {
            if(LessonFrame<.64 && T>=.64)Audio->GardenSound(TEXT("CapThread"));
            if(LessonFrame<2.36 && T>=2.36)Audio->GardenSound(TEXT("CapMane"));
        }
    LessonCamera->OrthoWidth=U*(5.4-.67*Grow);
    LessonCamera->CaptureScene();
    LessonFrame=T;
}
