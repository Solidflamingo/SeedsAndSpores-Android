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

    }
    if(LastFrame==Frame || Frame<0 || Frame>=1290)return;
    // Only one clip plays at a time. BeforeLanding retains the last decoded texture.
    const int32 Clip=Frame>=960?1:0;
    const int32 LocalFrame=Frame-Clip*960;
    if(MenuClip!=Clip)
    {
        MenuClip=Clip;
        FrameOffsets.Reset();
        FrameOffsets.Add(0);
        WindowAt=-1;
        MenuFile.Reset(IFileManager::Get().CreateFileReader(*(FPaths::ProjectContentDir()/TEXT("Data")/
            (Clip?TEXT("Landing.frames"):TEXT("Dewdrop.frames")))));
    }
    if(!MenuFile || MenuFile->IsError())return;
    // Grow a tiny seek index as frames are requested. Read ahead a few frames
    // at a time through Unreal's packaged filesystem, including on Android.
    constexpr int32 WindowSize=512*1024;
    auto Read=[&](int32 At,int32 Length)->const uint8*
    {
        const int64 Remaining=MenuFile->TotalSize()-At;
        if(At<0 || Length<=0 || Length>WindowSize || Length>Remaining)return nullptr;
        if(WindowAt<0 || At<WindowAt || At-WindowAt>MenuBytes.Num()-Length)
        {
            MenuBytes.SetNumUninitialized(int32(FMath::Min<int64>(WindowSize,Remaining)),EAllowShrinking::No);
            MenuFile->Seek(At);
            MenuFile->Serialize(MenuBytes.GetData(),MenuBytes.Num());
            if(MenuFile->IsError())return nullptr;
            WindowAt=At;
        }
        return MenuBytes.GetData()+(At-WindowAt);
    };
    while(FrameOffsets.Num()<=LocalFrame+1)
    {
        const int32 At=FrameOffsets.Last();
        const uint8* Header=Read(At,4);
        if(!Header)return;
        int32 Size;
        FMemory::Memcpy(&Size,Header,4);
        if(Size<=0 || Size>WindowSize || int64(At)+4+Size>MenuFile->TotalSize())return;
        FrameOffsets.Add(At+4+Size);
    }
    const int32 Start=FrameOffsets[LocalFrame]+4;
    const int32 Bytes=FrameOffsets[LocalFrame+1]-Start;
    const uint8* Encoded=Read(Start,Bytes);
    if(!Encoded)return;
    FImage Decoded;
    if(!FImageUtils::DecompressImage(Encoded,Bytes,Decoded) || Decoded.SizeX!=1024 || Decoded.SizeY!=576) return;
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
    if(LastFrame==INDEX_NONE || (Clip && LastFrame<960))
        UE_LOG(LogTemp,Display,TEXT("GardenMenu clip=%d decoded=%d buffer=%d"),Clip,LocalFrame,MenuBytes.Num());
    LastFrame=Frame;
}
