// Decode only the current video frame. The same staged data works on Android and Win64.
void ASeedSporeDefenseHUD::StreamMenu(int32 Frame)
{
    if(!TriedMenu)
    {
        TriedMenu=true;
        const FString Folder=FPaths::ProjectContentDir()/TEXT("Data");
        TArray<uint8> Logo;
        if(FFileHelper::LoadFileToArray(Logo,*(Folder/TEXT("Wordmark.png"))))
            Wordmark=FImageUtils::ImportBufferAsTexture2D(Logo);
        if(FFileHelper::LoadFileToArray(Logo,*(Folder/TEXT("KeeperRun.png"))))
            KeeperRun=FImageUtils::ImportBufferAsTexture2D(Logo);
        FFileHelper::LoadFileToArray(MenuBytes,*(Folder/TEXT("Dewdrop.frames")));
        int32 At=0;
        while(At<=MenuBytes.Num()-4 && FrameOffsets.Num()<256)
        {
            int32 Bytes=0;
            FMemory::Memcpy(&Bytes,MenuBytes.GetData()+At,4);
            At+=4;
            if(Bytes<=0 || Bytes>MenuBytes.Num()-At) break;
            FrameOffsets.Add(At);
            At+=Bytes;
        }
        UE_LOG(LogTemp,Display,TEXT("GardenMenu frames=%d wordmark=%d"),FrameOffsets.Num(),Wordmark!=nullptr);
    }
    if(LastFrame==Frame || !FrameOffsets.IsValidIndex(Frame))return;
    const int32 Start=FrameOffsets[Frame];
    int32 Bytes=0;
    FMemory::Memcpy(&Bytes,MenuBytes.GetData()+Start-4,4);
    FImage Decoded;
    if(!FImageUtils::DecompressImage(MenuBytes.GetData()+Start,Bytes,Decoded) || Decoded.SizeX!=1024 || Decoded.SizeY!=576) return;
    if(Decoded.Format!=ERawImageFormat::BGRA8) Decoded.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    if(!MenuFrame)
    {
        MenuFrame=UTexture2D::CreateTransient(1024,576,PF_B8G8R8A8,NAME_None,Decoded.RawData);
        MenuFrame->SRGB=true;
        MenuFrame->UpdateResource();
    }
    else
    {
        auto* Region=new FUpdateTextureRegion2D(0,0,0,0,1024,576);
        auto* Pixels=new TArray64<uint8>(MoveTemp(Decoded.RawData));
        MenuFrame->UpdateTextureRegions(0,1,Region,4096,4,Pixels->GetData(),
            [Pixels](uint8*,const FUpdateTextureRegion2D* Part){delete Pixels;delete Part;});
    }
    LastFrame=Frame;
}
