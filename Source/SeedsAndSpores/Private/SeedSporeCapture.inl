// Standalone development capture only. Frames come from the game viewport,
// and samples from the game's main output. No desktop or input devices.
#include "AudioDevice.h"
#include "Engine/GameViewportClient.h"
#include "ISubmixBufferListener.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeLock.h"
#include "Misc/App.h"

namespace GardenVideo
{
class FOutput final : public ISubmixBufferListener
{
public:
    FCriticalSection Lock;
    TArray<float> Mixer;
    int32 Channels=0,Rate=0;
    bool Active=false;
    virtual void OnNewSubmixBuffer(const USoundSubmix*,float* Samples,int32 Count,int32 NumChannels,int32 Hz,double) override
    {
        FScopeLock Guard(&Lock);
        if(!Active)return;
        Channels=NumChannels;Rate=Hz;
        Mixer.Append(Samples,Count);
    }
    virtual bool IsRenderingAudio() const override {return true;}
};
static TSharedPtr<FOutput,ESPMode::ThreadSafe> Mix;
static TUniquePtr<FArchive> Video;
static FDelegateHandle Listener;
static FString Folder;
static FString Times;
static double Start=0,Due=0;
static int32 Frames=0;

static void Record(UWorld* World,int32 Wave=0)
{
    Times.Reset();Frames=0;
    Folder=FPaths::ProjectSavedDir()/(Wave?FString::Printf(TEXT("WaveCapture%d"),Wave):FString(TEXT("WaveCapture")));
    IFileManager::Get().MakeDirectory(*Folder,true);
    Video.Reset(IFileManager::Get().CreateFileWriter(*(Folder/TEXT("picture.bgra"))));
    Mix=MakeShared<FOutput,ESPMode::ThreadSafe>();
    Mix->Mixer.Reserve(48000*2*32);
    Mix->Active=true;
    FApp::SetUnfocusedVolumeMultiplier(1.f);
    if(auto* Device=World->GetAudioDeviceRaw())
        Device->RegisterSubmixBufferListener(Mix.ToSharedRef(),Device->GetMainSubmixObject());
    Listener=UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 W,int32 H,const TArray<FColor>& Pixels)
    {
        if(!Video || Pixels.Num()!=W*H)return;
        const double At=FPlatformTime::Seconds()-Start;
        Times+=FString::Printf(TEXT("%.6f %d %d\n"),At,W,H);
        Video->Serialize(const_cast<FColor*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor));
        if(!(Frames++%120))
        {
            FScopeLock Guard(&Mix->Lock);
            UE_LOG(LogTemp,Display,TEXT("GardenMovie frame=%d size=%dx%d time=%.2f audio=%d rate=%d"),Frames,W,H,At,Mix->Mixer.Num(),Mix->Rate);
        }
    });
    Start=Due=FPlatformTime::Seconds();
}
static void Grab()
{
    if(!Video)return;
    const double Now=FPlatformTime::Seconds();
    if(Now>=Due && !FScreenshotRequest::IsScreenshotRequested())
    {
        Due=FMath::Max(Due+1./30.,Now+.001);
        FScreenshotRequest::RequestScreenshot(false);
    }
}
static void Finish(UWorld* World)
{
    if(!Mix)return;
    UGameViewportClient::OnScreenshotCaptured().Remove(Listener);
    if(auto* Device=World->GetAudioDeviceRaw())
        Device->UnregisterSubmixBufferListener(Mix.ToSharedRef(),Device->GetMainSubmixObject());
    {
        FScopeLock Guard(&Mix->Lock);
        Mix->Active=false;
        TUniquePtr<FArchive> Audio(IFileManager::Get().CreateFileWriter(*(Folder/TEXT("mixer.f32"))));
        if(Audio)Audio->Serialize(Mix->Mixer.GetData(),Mix->Mixer.Num()*sizeof(float));
        const double Duration=FPlatformTime::Seconds()-Start;
        FString Info=FString::Printf(TEXT("%d %d %.6f"),Mix->Rate,Mix->Channels,Duration);
        FFileHelper::SaveStringToFile(Info,*(Folder/TEXT("info.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FFileHelper::SaveStringToFile(Times,*(Folder/TEXT("frames.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UE_LOG(LogTemp,Display,TEXT("GardenMovie complete frames=%d audio=%d info=%s"),Frames,Mix->Mixer.Num(),*Info);
    }
    Mix.Reset();
    Video.Reset();
}
}

