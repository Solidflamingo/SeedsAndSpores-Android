// Standalone editor concept. No persistent game state or changes to normal runs.
if(FParse::Param(FCommandLine::Get(),TEXT("GardenSanctuary")))
{
    constexpr double U=SeedSporeBoard::Cell;
    const FVector Hub=M->HeartBase;
    static ASeedSporeCreep* Visitor=nullptr;
    static int32 Frame=-35;
    static FDelegateHandle Listener;
    auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
    const double T=Frame/30.;
    const double Look=FMath::SmoothStep(2.25,4.15,T);
    const double Close=FMath::SmoothStep(8.55,10.65,T);
    const double Extent=24.7-Look*8.8-Close*5.4;
    Cam->Zoom(Extent*U/Cam->GetViewWidth());
    Cam->LookAtPoint(Hub+FVector(-1.12-1.05*Look+1.8*Close,-.85-.042*Extent+1.25*Look+.45*Close,0)*U);
    if(!CaptureStage)
    {
        CaptureStage=1;
        Listener=UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 Width,int32 Height,const TArray<FColor>& Pixels){
            TArray64<uint8> JPG;
            FImageUtils::CompressImage(JPG,TEXT("jpg"),FImageView(Pixels.GetData(),Width,Height),94);
            const FString Name=FPaths::ProjectSavedDir()/FString::Printf(TEXT("GrovePreview/F%04d.jpg"),Frame);
            FFileHelper::SaveArrayToFile(JPG,*Name);
            ++Frame;
        });
    }
    if(Frame==81)
    {
        int N=1;bool Test=false;
        if(const auto* Row=M->CavernUnit(N,Test))
        {
            Visitor=GetWorld()->SpawnActor<ASeedSporeCreep>(Hub,FRotator::ZeroRotator);
            const FVector EndPoint=M->GetActiveRoute().Last();
            Visitor->InitializeCreep(*Row,{EndPoint-FVector(6*U,0,0),EndPoint});
        }
    }
    if(IsValid(Visitor) && Frame>=81 && Frame<=151)
    {
        Visitor->SetActorLocation(Hub-FVector(U*(2.95+(151-Frame)*6./70.),0,-.076*U));
        if(Frame==151){M->NotifyCreepLeaked(Visitor);Visitor->Destroy();Visitor=nullptr;}
    }
    if(Frame==218)M->BuyLife();
    static int LostAt=0;
    if(!LostAt && M->GetLives()==24) LostAt=Frame;
    if(Frame<0){++Frame;return;}
    if(Frame>=360 || (Frame>=1 && FParse::Param(FCommandLine::Get(),TEXT("QuickYard"))))
    {

        UGameViewportClient::OnScreenshotCaptured().Remove(Listener);
        UE_LOG(LogTemp,Display,TEXT("Grove preview frames %d lost %d lives %d"),Frame,LostAt,M->GetLives());
        FPlatformMisc::RequestExit(false);
        return;
    }
    FScreenshotRequest::RequestScreenshot(false);
    return;
}
