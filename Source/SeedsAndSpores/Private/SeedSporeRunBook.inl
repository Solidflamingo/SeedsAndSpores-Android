namespace GroveRecord
{
    FString Slot()
    {
#if WITH_EDITOR
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenCheck")))return TEXT("ReviewGroveHistory");
#endif
        return TEXT("GroveHistory");
    }
}

void ASeedSporeDefenseController::LoadBook()
{
    if(Book)return;
    if(UGameplayStatics::DoesSaveGameExist(GroveRecord::Slot(),0))
        Book=Cast<USeedSporeRunBook>(UGameplayStatics::LoadGameFromSlot(GroveRecord::Slot(),0));
    if(!Book)Book=NewObject<USeedSporeRunBook>(this);
}

void ASeedSporeDefenseController::ShowRun(int32 Index)
{
    LoadBook();
    RunPage=FMath::Clamp(Index,0,FMath::Max(0,Book->Games.Num()-1));
    MazePhoto=nullptr;
    PlantPage=0;
    PhotoLarge=false;
    if(!Book->Games.IsValidIndex(RunPage))return;
    const auto& Slot=Book->Games[RunPage].Photo;
    TArray<uint8> Bytes;
    if(!Slot.IsEmpty() && UGameplayStatics::LoadDataFromSlot(Bytes,Slot,0))
        MazePhoto=FImageUtils::ImportBufferAsTexture2D(Bytes);
}

bool ASeedSporeDefenseController::TakePhoto(ASeedSporeDefenseGameMode* Game,const FString& Slot)
{
    // One offscreen view per run. No HUD or changes to the player's zoom.
    auto* Lens=GetPawn()?GetPawn()->FindComponentByClass<UCameraComponent>():nullptr;
    if(!Lens || !Game->GardenBounds.IsValid || !FApp::CanEverRender())return false;
    constexpr int W=1280,H=768;
    auto* Target=NewObject<UTextureRenderTarget2D>(this);
    Target->InitCustomFormat(W,H,PF_B8G8R8A8,false);
    Target->UpdateResourceImmediate(true);
    auto* Capture=NewObject<USceneCaptureComponent2D>(GetPawn());
    Capture->bCaptureEveryFrame=false;
    Capture->bCaptureOnMovement=false;
    Capture->TextureTarget=Target;
    Capture->CaptureSource=SCS_FinalColorLDR;
    Capture->ProjectionType=ECameraProjectionMode::Orthographic;
    Capture->PostProcessSettings=Lens->PostProcessSettings;
    Capture->PostProcessBlendWeight=1.f;
    const auto Span=Game->GardenBounds.GetSize();
    const double U=SeedSporeBoard::Cell;
    const FRotator Angle(-SeedSporeBoard::CameraDownAngle,-90,0);
    const double Vertical=Span.Y*FMath::Abs(Angle.Vector().Z)+1.1*U;
    Capture->OrthoWidth=FMath::Max(Span.X+1.4*U,Vertical*W/H);
    Capture->SetWorldLocationAndRotation(Game->GardenBounds.GetCenter()-FVector(0,1.32*U,0)-Angle.Vector()*10000.,Angle);
    Capture->RegisterComponent();
    Capture->CaptureScene();
    TArray<FColor> Pixels;
    FReadSurfaceDataFlags ReadSettings;
    ReadSettings.SetLinearToGamma(false);
    const bool Read=Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,ReadSettings);
    Capture->DestroyComponent();
    if(!Read || Pixels.Num()!=W*H)return false;
    TArray64<uint8> Encoded;
    if(!FImageUtils::CompressImage(Encoded,TEXT("jpg"),FImageView(Pixels.GetData(),W,H),90))return false;
    TArray<uint8> Bytes(Encoded.GetData(),int32(Encoded.Num()));
    return UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

void ASeedSporeDefenseController::LogRun(ASeedSporeDefenseGameMode* Game)
{
    Recorded=true;
    CancelCameraEase();
    SelectedWorldTower.Reset();SelectedRock.Reset();SelectedEnemy.Reset();
    bRelocating=bBuilding=bTargeting=bRemove=bSteer=ShopOpen=InventoryOpen=false;
    PendingRecipe=INDEX_NONE; PendingUpgrade.Reset();
    Orders.Reset();
    LoadBook();
    FSeedSporeResult R;
    R.Mode=Game->IsGardenRace()?FString(TEXT("Race")):Game->GetModeName();
    R.Wave=Game->GetCurrentWave();
    R.Won=Game->HasWon();
    R.Date=FDateTime::Now().ToString(TEXT("%d/%m/%Y   %H:%M"));
    R.Bugs=Game->BugsDefeated;
    R.Cleared=Game->ClearedWaves;
    R.Damage=FMath::RoundToInt64(Game->RunDamage);
    NewBest=R.Points()>Book->Best(R.Mode);
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
    {
        if(It->IsHidden() || Game->Draft.Contains(*It))continue;
        auto& List=It->IsSpore()?R.Spores:It->IsHybrid()?R.Plants:R.Seeds;
        List.Add(It->GetTowerId());
    }
    R.Plants.Sort();R.Spores.Sort();R.Seeds.Sort();
    R.Photo=GroveRecord::Slot()+TEXT("_")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
    if(!TakePhoto(Game,R.Photo))R.Photo.Reset();
    Book->Games.Insert(MoveTemp(R),0);
    BookSaved=UGameplayStatics::SaveGameToSlot(Book,GroveRecord::Slot(),0);
    TallyAt=FPlatformTime::Seconds();
}
