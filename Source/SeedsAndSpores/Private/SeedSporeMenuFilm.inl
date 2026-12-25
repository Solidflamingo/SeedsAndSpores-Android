// Decode only the current video frame. The same staged data works on Android and Win64.
void ASeedSporeDefenseHUD::StreamMenu(int32 Frame)
{
    if(!TriedMenu && Frame<720)
    {
        TriedMenu=true;
        const FString Folder=FPaths::ProjectContentDir()/TEXT("Data");
        TArray<uint8> Logo;
        if(FFileHelper::LoadFileToArray(Logo,*(Folder/TEXT("Wordmark.png"))))
            Wordmark=FImageUtils::ImportBufferAsTexture2D(Logo);

    }
    if(LastFrame==Frame || Frame<0 || Frame>=720)return;
    // Only one clip plays at a time.
    const int32 Clip=Frame>=360?1:0;
    const int32 LocalFrame=Frame-Clip*360;
    if(MenuClip!=Clip)
    {
        PendingFilm=TFuture<TArray64<uint8>>();
        MenuClip=Clip;
        FrameOffsets.Reset();
        FrameOffsets.Add(0);
        WindowAt=-1;
        MenuFile.Reset(IFileManager::Get().CreateFileReader(*(FPaths::ProjectContentDir()/TEXT("Data")/
            (Clip?TEXT("Orchard1.frames"):TEXT("Orchard0.frames")))));
    }
    if(!MenuFile || MenuFile->IsError())return;
    if(PendingFilm.IsValid() && !PendingFilm.IsReady())return;
    // Grow a tiny seek index as frames are requested. Read ahead a few frames
    // at a time through Unreal's packaged filesystem, including on Android.
    constexpr int32 WindowSize=2*1024*1024;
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
    auto Decode=[](const uint8* Data,int32 Count)->TArray64<uint8>{
        FImage Image;
        if(!FImageUtils::DecompressImage(Data,Count,Image) || Image.SizeX!=1440 || Image.SizeY!=810)return {};
        if(Image.Format!=ERawImageFormat::BGRA8)Image.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        return MoveTemp(Image.RawData);
    };
    TArray64<uint8> ReadyPixels;
    if(MenuFrame && LastFrame/360==Clip)
    {
        // Never wait on a worker or enqueue stale frames. Worker owns its bytes, never the HUD.
        const int32 Completed=PendingFrame;
        if(PendingFilm.IsValid())ReadyPixels=PendingFilm.Get();
        PendingFrame=Frame;
        PendingFilm=Async(EAsyncExecution::ThreadPool,[Decode,Packet=TArray<uint8>(Encoded,Bytes)](){
            return Decode(Packet.GetData(),Packet.Num());
        });
        Frame=Completed;
    }
    else ReadyPixels=Decode(Encoded,Bytes);
    if(ReadyPixels.Num()!=1440*810*4)return;
    if(!MenuFrame)
    {
        MenuFrame=UTexture2D::CreateTransient(1440,810,PF_B8G8R8A8,NAME_None,ReadyPixels);
        MenuFrame->SRGB=true;
        MenuFrame->UpdateResource();
    }
    else
    {
        auto* Region=new FUpdateTextureRegion2D(0,0,0,0,1440,810);
        auto* Pixels=new TArray64<uint8>(MoveTemp(ReadyPixels));
        MenuFrame->UpdateTextureRegions(0,1,Region,5760,4,Pixels->GetData(),
            [Pixels](uint8*,const FUpdateTextureRegion2D* Part){delete Pixels;delete Part;});
    }
    if(LastFrame==INDEX_NONE || (Clip && LastFrame<360))
        UE_LOG(LogTemp,Display,TEXT("GardenMenu clip=%d decoded=%d buffer=%d"),Clip,LocalFrame,MenuBytes.Num());
    LastFrame=Frame;
}
