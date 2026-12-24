namespace
{
struct FPestClip
{
    TArray<int32> Meshes;
    TArray<FTransform> Keys;
};
int32 PestForUnit(const FString& Code)
{
    static const struct {const TCHAR* Id;int32 Index;} Rows[]={
#include "SeedSporePestIds.inl"
    };
    for(const auto& Row:Rows)if(Code.Equals(Row.Id,ESearchCase::CaseSensitive))return Row.Index;
    return 0;
}
const FPestClip& PestClip(int32 Index)
{
    static const auto Bank=[](){
        TArray<FPestClip> Clips;
        Clips.SetNum(46);
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Data/Pests.bin"))))return Clips;
        FMemoryReader Read(Bytes);
        for(int32 I=1;I<=45;++I)
        {
            int32 Id=0,N=0;
            Read<<Id<<N;
            if(Id!=I || N<1 || N>64 || Read.TotalSize()-Read.Tell()<N*964)break;
            auto& Clip=Clips[I];
            Clip.Meshes.SetNum(N);
            for(auto& Part:Clip.Meshes)Read<<Part;
            for(int32 J=0;J<N*24;++J)
            {
                float V[10];
                Read.Serialize(V,sizeof(V));
                Clip.Keys.Emplace(FQuat(V[3],V[4],V[5],V[6]).GetNormalized(),FVector(V[0],V[1],V[2]),FVector(V[7],V[8],V[9]));
            }
        }
        return Clips;
    }();
    return Bank[Index];
}
}
bool ASeedSporeCreep::BuildPest(int32 Index)
{
    if(!Index)return false;
    const auto& Clip=PestClip(Index);
    if(Clip.Meshes.IsEmpty())return false;
    TArray<UStaticMesh*> Assets;
    for(int32 Part:Clip.Meshes)
    {
        auto* Asset=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Art/Gameplay/GrovePests/SM_Critter%03d.SM_Critter%03d"),Part,Part));
        if(!Asset)return false;
        Assets.Add(Asset);
    }
    MeshComponent->SetStaticMesh(nullptr);
    MeshComponent->SetRelativeScale3D(FVector(SeedSporeBoard::PestScale));
    PestIndex=Index;
    PestTime=(GetUniqueID()%23)/24.f;
    NextChirp=PestTime+.1f;
    for(auto* Asset:Assets)
    {
        auto* Piece=NewObject<UStaticMeshComponent>(this);
        Piece->SetupAttachment(MeshComponent);
        Piece->SetMobility(EComponentMobility::Movable);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetStaticMesh(Asset);
        Piece->RegisterComponent();
        PestPieces.Add(Piece);
    }
    PosePest();
    return true;
}
void ASeedSporeCreep::PosePest()
{
    const auto& Keys=PestClip(PestIndex).Keys;
    const int32 N=PestPieces.Num();
    const float Frame=FMath::Frac(PestTime)*24.f;
    const int32 K=int32(Frame);
    for(int32 I=0;I<N;++I)
    {
        FTransform Pose;
        Pose.Blend(Keys[K*N+I],Keys[((K+1)%24)*N+I],Frame-K);
        if(PassageScale<1.)
        {
            Pose.SetScale3D(Pose.GetScale3D()*PassageScale);
            Pose.SetTranslation(Pose.GetTranslation()*PassageScale);
        }
        Pose.AddToTranslation(PoseOffset);
        PestPieces[I]->SetRelativeTransform(Pose);
    }
}
