// Trusted LAN playtests. Each device simulates its own garden. The host owns
// membership, race start and finish order and forwards only requested boards.
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "IPAddress.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"

struct FGardenLocalRoom
{
    static FLinearColor Colour(int I)
    {
        static const TCHAR* Hex[]={TEXT("ffffff"),TEXT("ffae27"),TEXT("32dfff"),TEXT("fc528e"),TEXT("99ec47"),TEXT("bb86ff"),TEXT("ff6542"),TEXT("3cf2b4"),TEXT("fff2b5")};
        return FLinearColor::FromSRGBColor(FColor::FromHex(Hex[FMath::Clamp(I,0,8)]));
    }
    struct FPiece
    {
        uint32 Asset;
        FVector3f Pos,Scale;
        float X,Y,Z,W;
    };
    // All supported platforms are little endian. No pointers, strings, asset
    // paths or native-sized integers ever come from another machine.
    struct FHeader
    {
        uint32 Magic;
        int32 Seat,View,Wave,Lives,Count,Hedges,Bugs;
        FVector3f Feet,Guest;
        int32 Assigned,Started,Winner,Won,Ready,Watching;
    };
    static_assert(sizeof(FPiece)==44 && sizeof(FHeader)==80);
    static constexpr int MaxPieces=2048, Port=39860;
    static constexpr uint32 Magic=0x53532101;
    struct FFrame : FHeader { FPiece Pieces[MaxPieces]; };
    struct FLink
    {
        FSocket* S=nullptr;
        TArray<uint8> In,Out;
        double Last=0;
        void Close()
        {
            if(S){S->Close();ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(S);S=nullptr;}
            In.Reset();Out.Reset();
        }
        ~FLink(){Close();}
        void Open(FSocket* Socket)
        {
            Close();S=Socket;Last=FPlatformTime::Seconds();
            if(S){S->SetNonBlocking(true);S->SetNoDelay(true);}
        }
        void Queue(const FFrame& Frame,int To,bool Detail)
        {
            if(!S || Out.Num()>300000)return;
            FHeader H=Frame; H.Assigned=To;
            if(!Detail)H.Count=0;
            Out.Append((const uint8*)&H,sizeof(H));
            Out.Append((const uint8*)Frame.Pieces,H.Count*sizeof(FPiece));
        }
        void Flush()
        {
            if(!S || Out.IsEmpty())return;
            int N=0;
            if(S->Send(Out.GetData(),Out.Num(),N) && N>0)Out.RemoveAt(0,N,EAllowShrinking::No);
        }
    };
    FLink Listener,Links[9],Beacon;
    int Seat=0,Showing=0,Winner=0,Destination=0;
    double JumpAt=-1, DecorStamp=-1;
    bool SentVictory=false;
    int SentWinner=0;
    bool Swapped=false,Landed=false;
    TWeakObjectPtr<ASeedSporeDefensePawn> Jumper;
    bool Hosting=false,Started=false,Launched=false,Looking=false,Ready=false;
    double Sent=-1,Seen[9]={},Ping=-1;
    FString Address,Problem,Digits;
    TArray<FString> Found;
    TUniquePtr<FFrame> Peers[9];
    TMap<uint32,FString> Catalog;
    TWeakObjectPtr<ASeedSporeDefensePawn> Avatars[9],Owner;
    TWeakObjectPtr<AActor> Stage;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Decor;
    TArray<TWeakObjectPtr<AActor>> Mask;
    FVector HomeFocus=FVector::ZeroVector;
    double HomeYaw=0.;
    float HomeWidth=0;
    static bool Local(uint32 IP)
    {
        return IP>>24==10 || IP>>24==127 || IP>>16==0xc0a8 || IP>>20==0xac1 || IP>>16==0xa9fe;
    }
    static ISocketSubsystem* Net(){return ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);}
    static TSharedRef<FInternetAddr> Endpoint(int P)
    {
        auto A=Net()->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
        A->SetAnyAddress();A->SetPort(P);return A;
    }
    static FSocket* Make(bool Datagram)
    {
        return Net()->CreateSocket(Datagram?NAME_DGram:NAME_Stream,TEXT("Garden LAN"),FNetworkProtocolTypes::IPv4);
    }
    bool Live(int I) const { return I>=1 && I<=8 && I!=Seat && Peers[I] && FPlatformTime::Seconds()-Seen[I]<5.; }
    int Players() const {int N=1;for(int I=1;I<=8;++I)if(Live(I))++N;return N;}
    bool CanStart() const
    {
        if(!Hosting || Players()<2)return false;
        for(int I=2;I<=8;++I)if(Links[I].S && (!Live(I)||!Peers[I]->Ready))return false;
        return true;
    }
    void Host()
    {
        Hosting=true;Seat=1;Ready=true;
        auto A=Endpoint(Port);
        Listener.Open(Make(false));
        if(!Listener.S || !Listener.S->Bind(*A) || !Listener.S->Listen(8))
        {Problem=TEXT("Cannot host. Check for another room.");return;}
        TArray<TSharedPtr<FInternetAddr>> Adapters;
        Net()->GetLocalAdapterAddresses(Adapters);
        for(auto IP:Adapters)if(IP && IP->GetProtocolType()==FNetworkProtocolTypes::IPv4)
        {
            uint32 V=0;IP->GetIp(V);
            if(Local(V) && V>>24!=127){Address=IP->ToString(false);break;}
        }
        if(Address.IsEmpty())Address=TEXT("Local network");
        Beacon.Open(Make(true));
        if(Beacon.S && !Beacon.S->Bind(*A))Beacon.Close();
    }
    void Search()
    {
        Looking=true;
        Beacon.Open(Make(true));
        if(Beacon.S){Beacon.S->SetBroadcast(true);Beacon.S->Bind(*Endpoint(0));}
    }
    void Discover(double Now)
    {
        if(!Beacon.S || Started)return;
        auto A=Endpoint(Port);
        uint32 Query=Magic^0xff00, Reply=Magic^0xff;
        int N=0;
        if(Looking && Now-Ping>1.)
        {
            Ping=Now;A->SetIp(0xffffffffu);
            Beacon.S->SendTo((uint8*)&Query,4,N,*A);
        }
        uint32 Msg=0;
        for(int J=0;J<16 && Beacon.S->RecvFrom((uint8*)&Msg,4,N,*A);++J)
        {
            uint32 IP=0;A->GetIp(IP);
            if(N!=4 || !Local(IP))continue;
            if(Hosting && Msg==Query && Players()<8)Beacon.S->SendTo((uint8*)&Reply,4,N,*A);
            if(Looking && Msg==Reply && Found.Num()<4)Found.AddUnique(A->ToString(false));
        }
    }
    void Join(FString HostIP)
    {
        auto A=Endpoint(Port);
        TArray<FString> Octets;HostIP.ParseIntoArray(Octets,TEXT("."),false);
        if(Octets.Num()!=4)return;
        uint32 IP=0;
        for(const FString& Part:Octets)
        {
            if(!Part.IsNumeric() || Part.Len()>3 || FCString::Atoi(*Part)>255)return;
            IP=(IP<<8)|FCString::Atoi(*Part);
        }
        if(!Local(IP)){Problem=TEXT("Enter a local network address.");return;}
        A->SetIp(IP); Looking=false;Address=HostIP;Beacon.Close();
        Links[1].Open(Make(false));
        if(!Links[1].S){Problem=TEXT("Cannot open connection.");return;}
        Links[1].S->Connect(*A);
    }
    void Poll(double Now)
    {
        Discover(Now);
        if(Looking || !Problem.IsEmpty())return;
        if(Hosting && !Started && Listener.S)
        {
            bool Pending=false;
            if(Listener.S->HasPendingConnection(Pending) && Pending)
            {
                auto Addr=Endpoint(0);
                FLink New;
                New.Open(Listener.S->Accept(*Addr,TEXT("Race guest")));
                uint32 IP=0;Addr->GetIp(IP);
                if(New.S && Local(IP))for(int I=2;I<=8;++I)if(!Links[I].S)
                {Links[I].Open(New.S);New.S=nullptr;break;}
            }
        }
        for(int I=1;I<=8;++I)
        {
            auto& L=Links[I];if(!L.S)continue;
            L.Flush();
            bool Bad=false;
            uint32 Pending=0;
            for(int J=0;J<16 && L.S->HasPendingData(Pending) && Pending;++J)
            {
                uint8 Buffer[16384];int N=0;
                if(!L.S->Recv(Buffer,sizeof(Buffer),N) || N<=0)break;
                L.In.Append(Buffer,N);
            }
            int Offset=0;
            while(L.In.Num()-Offset>=int(sizeof(FHeader)))
            {
                FHeader H;FMemory::Memcpy(&H,L.In.GetData()+Offset,sizeof(H));
                if(H.Magic!=Magic || H.Count<0 || H.Count>MaxPieces || H.View<0 || H.View>8 ||
                   H.Wave<0 || H.Wave>40 || H.Lives<0 || H.Lives>10000 || H.Winner<0 || H.Winner>8 ||
                   H.Feet.ContainsNaN() || H.Guest.ContainsNaN() || H.Feet.SizeSquared()>1.e12 || H.Guest.SizeSquared()>1.e12 ||
                   (!Hosting && (H.Assigned<2 || H.Assigned>8 || H.Seat<1 || H.Seat>8 || H.Seat==H.Assigned)))
                {Bad=true;break;}
                const int Bytes=sizeof(H)+H.Count*sizeof(FPiece);
                if(L.In.Num()-Offset<Bytes)break;
                if(Hosting)H.Seat=I;
                else
                {
                    Seat=H.Assigned;
                    if(H.Seat==1){Started=H.Started!=0;Winner=H.Winner;}
                }
                const int ID=H.Seat;
                if(!Peers[ID]){Peers[ID]=MakeUnique<FFrame>();UE_LOG(LogTemp,Display,TEXT("Race connected seat %d"),ID);}
                auto& D=*Peers[ID];
                static_cast<FHeader&>(D)=H;
                FMemory::Memcpy(D.Pieces,L.In.GetData()+Offset+sizeof(H),Bytes-sizeof(H));
                Seen[ID]=L.Last=Now;
                if(Hosting && Started && !Winner && H.Won && H.Wave==40)Winner=ID;
                Offset+=Bytes;
            }
            if(Offset)L.In.RemoveAt(0,Offset,EAllowShrinking::No);
            if(Bad || Now-L.Last>9. || L.S->GetConnectionState()==ESocketConnectionState::SCS_ConnectionError)
            {
                L.Close();Peers[I].Reset();
                if(!Hosting)Problem=Started?TEXT("Host disconnected"):TEXT("Could not join. Check the host and Wi-Fi.");
            }
        }
    }
    void Exchange(ASeedSporeDefenseHUD* HUD,ASeedSporeDefenseGameMode* M,ASeedSporeDefensePawn* K)
    {
        const double Now=FPlatformTime::Seconds();
        if(Hosting && Started && !Winner && M->HasWon())Winner=Seat;
        Poll(Now);
        const bool FinishChanged=Winner!=SentWinner || M->HasWon()!=SentVictory;
        if(!Problem.IsEmpty() || Looking || (!FinishChanged && Now-Sent<(Started?.1:.3)))return;
        SentVictory=M->HasWon();SentWinner=Winner;
        Sent=Now;
        auto Packet=MakeUnique<FFrame>();
        auto& P=*Packet;
        P.Magic=Magic;P.Seat=Seat;P.View=HUD->Visiting;
        P.Started=Started;P.Ready=Ready;P.Won=M->HasWon();

        P.Winner=Winner;
        P.Wave=FMath::Clamp(M->GetCurrentWave(),0,40);P.Lives=FMath::Max(0,M->GetLives());P.Hedges=M->Rocks.Num();P.Bugs=0;P.Count=0;
        P.Feet=FVector3f(K->GetActorLocation());P.Guest=FVector3f(HUD->VisitorGoal);
        bool Watched=false;
        for(int I=1;I<=8;++I)if(Live(I)&&Peers[I]->View==Seat)Watched=true;
        auto Add=[&](AActor* Actor){
            if(Actor->IsHidden())return;
            TInlineComponentArray<UStaticMeshComponent*> Parts(Actor);
            for(auto* Part:Parts)
            {
                if(P.Count>=MaxPieces || !Part->GetStaticMesh() || !Part->IsVisible() || Part->bHiddenInGame || Part->IsA<UInstancedStaticMeshComponent>())continue;
                const auto Path=Part->GetStaticMesh()->GetPathName();
                if(!Path.StartsWith(TEXT("/Game/Art/")))continue;
                auto& Item=P.Pieces[P.Count++];
                Item.Asset=FCrc::StrCrc32(*Path);
                Item.Pos=FVector3f(Part->GetComponentLocation());
                Item.Scale=FVector3f(Part->GetComponentScale());
                const auto Q=Part->GetComponentQuat(); Item.X=Q.X;Item.Y=Q.Y;Item.Z=Q.Z;Item.W=Q.W;
            }
        };
        if(Started && Watched)
        {
            for(auto R:M->Rocks)if(R.IsValid())Add(R.Get());
            for(TActorIterator<ASeedSporeTower> It(M->GetWorld());It;++It)Add(*It);
            for(TActorIterator<ASeedSporeCreep> It(M->GetWorld());It;++It){++P.Bugs;Add(*It);}
        }
        if(!Hosting){Links[1].Queue(P,0,true);Links[1].Flush();return;}
        for(int I=2;I<=8;++I)if(Links[I].S)
        {
            const int Target=Live(I)?Peers[I]->View:0;
            Links[I].Queue(P,I,Target==1);
            for(int J=2;J<=8;++J)if(J!=I && Live(J))Links[I].Queue(*Peers[J],I,Target==J);
            Links[I].Flush();
        }
    }
    struct FEdge
    {
        TWeakObjectPtr<UMaterialInstanceDynamic> Dye;
        TArray<TWeakObjectPtr<UStaticMeshComponent>> Sources,Hulls;
    };
    TMap<TWeakObjectPtr<ASeedSporeDefensePawn>,FEdge> Edges;
    void Outline(ASeedSporeDefensePawn* A,int I,float Width)
    {
        if(!A || A->IsHidden() || I<1)return;
        auto& E=Edges.FindOrAdd(A);
        if(!E.Dye.IsValid())
        {
            auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Gameplay/Garden/M_KeeperEdge.M_KeeperEdge"));
            if(!Mat)return;
            E.Dye=UMaterialInstanceDynamic::Create(Mat,A);
            TInlineComponentArray<UStaticMeshComponent*> Parts(A);
            for(auto* Base:Parts)
            {
                if(!Base->GetStaticMesh() || Base->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Engine/")))continue;
                auto* Shell=NewObject<UStaticMeshComponent>(A);
                Shell->SetupAttachment(Base);
                Shell->SetStaticMesh(Base->GetStaticMesh());
                Shell->SetMobility(EComponentMobility::Movable);
                Shell->SetCanEverAffectNavigation(false);
                Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Shell->SetCastShadow(false);
                Shell->SetReverseCulling(true);
                for(int J=0;J<Shell->GetNumMaterials();++J)Shell->SetMaterial(J,E.Dye.Get());
                Shell->RegisterComponent();
                E.Sources.Add(Base);E.Hulls.Add(Shell);
            }
        }
        E.Dye->SetVectorParameterValue(TEXT("SeatTint"),Colour(I)*8500.f);
        E.Dye->SetScalarParameterValue(TEXT("EdgeWidth"),FMath::Clamp(Width,3.f,14.f));
        for(int J=0;J<E.Sources.Num();++J)if(auto* H=E.Hulls[J].Get())
            H->SetVisibility(E.Sources[J].IsValid() && E.Sources[J]->IsVisible() && !E.Sources[J]->bHiddenInGame);
    }
    void Tick(ASeedSporeDefenseHUD* HUD,ASeedSporeDefenseController* PC,ASeedSporeDefenseGameMode* M,ASeedSporeDefensePawn* K)
    {

        if(!Live(HUD->Visiting) || M->IsGameOver())HUD->Visiting=0;
        const double Age=FPlatformTime::Seconds()-JumpAt;
        if(JumpAt>=0 && !Swapped && Age>=.34)
        {
            Swapped=true;
            if(Jumper.IsValid())Jumper->VisitLeap(0,false);
            HUD->Visiting=Live(Destination)?Destination:0;
        }
        int V=HUD->Visiting;
        const int Board=V?V:Seat;
        const bool Changed=Showing!=V;
        if(Changed)
        {
            if(!Showing){HomeYaw=K->OrbitYaw;HomeFocus=K->GetFocus();HomeWidth=K->GetViewWidth();}
            if(!V){K->OrbitYaw=HomeYaw;K->Zoom(HomeWidth/K->GetViewWidth());K->LookAtPoint(HomeFocus);}
            else { HUD->VisitorGoal=M->SidewinderCrossing()+FVector(2,1,0)*SeedSporeBoard::Cell; K->LookAtPoint(M->SidewinderCrossing()); }
            Showing=V;
            UE_LOG(LogTemp,Display,TEXT("Visit seat=%d viewing=%d homeHedges=%d"),Seat,Board,M->Rocks.Num());
        }
        auto Hide=[&](AActor* A){if(A && !PC->HiddenActors.Contains(A)){PC->HiddenActors.Add(A);Mask.Add(A);}};
        if(V)
        {
            Hide(K);
            for(auto R:M->Rocks)Hide(R.Get());
            for(TActorIterator<ASeedSporeTower> It(M->GetWorld());It;++It)Hide(*It);
            for(TActorIterator<ASeedSporeCreep> It(M->GetWorld());It;++It)Hide(*It);
        }
        else if(Mask.Num())
        {
            for(auto A:Mask)if(A.IsValid())PC->HiddenActors.Remove(A.Get());
            Mask.Reset();
        }
        if(Changed)
        {
            if(M->PlantShade)M->PlantShade->SetVisibility(!V);
            for(auto& Rim:M->RarityRims)if(Rim)Rim->SetVisibility(!V);
        }
        if(Changed || (V && DecorStamp!=Seen[V]))
        {
            DecorStamp=V?Seen[V]:-1.;
            const int N=V?Peers[V]->Count:0;
            while(Decor.Num()<N)
            {
                if(!Stage.IsValid())Stage=PC->GetWorld()->SpawnActor<AActor>();
                auto* C=NewObject<UStaticMeshComponent>(Stage.Get());
                C->SetMobility(EComponentMobility::Movable);
                C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                C->SetCanEverAffectNavigation(false);
                C->RegisterComponent();Decor.Add(C);
            }
            for(int J=0;J<Decor.Num();++J)
            {
                auto* C=Decor[J].Get();if(!C)continue;
                if(J>=N){C->SetVisibility(false);continue;}
                auto& B=Peers[V]->Pieces[J];
                if(Catalog.IsEmpty())
                {
                    TArray<FAssetData> Assets;
                    auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
                    Registry.GetAssetsByPath(TEXT("/Game/Art"),Assets,true);
                    for(auto& Data:Assets)if(Data.AssetClassPath==UStaticMesh::StaticClass()->GetClassPathName())
                    {
                        auto Name=Data.GetObjectPathString();
                        Catalog.Add(FCrc::StrCrc32(*Name),Name);
                    }
                }
                const FString* Known=Catalog.Find(B.Asset);
                if(!Known || B.Pos.ContainsNaN() || B.Scale.ContainsNaN() || !FQuat(B.X,B.Y,B.Z,B.W).IsNormalized() ||
                    B.Pos.SizeSquared()>1.e12 || B.Scale.SizeSquared()>1.e8){C->SetVisibility(false);continue;}
                const FString& Path=*Known;
                if(!C->GetStaticMesh() || C->GetStaticMesh()->GetPathName()!=Path)
                    C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
                C->SetWorldTransform(FTransform(FQuat(B.X,B.Y,B.Z,B.W),FVector(B.Pos),FVector(B.Scale)));
                C->SetVisibility(true);
            }
        }
        auto Pose=[&](TWeakObjectPtr<ASeedSporeDefensePawn>& Slot,bool Active,FVector At,bool Small){
            auto* A=Slot.Get();
            if(!Active){if(A)A->SetActorHiddenInGame(true);return;}
            At.Z=K->GetActorLocation().Z;
            if(!A)
            {
                A=PC->GetWorld()->SpawnActor<ASeedSporeDefensePawn>(At,FRotator::ZeroRotator);
                if(!A)return;
                Slot=A; A->SetActorEnableCollision(false);
                A->SetActorScale3D(FVector(Small?.5:1.));
                TInlineComponentArray<UPrimitiveComponent*> Parts(A);
                for(auto* C:Parts){C->SetCanEverAffectNavigation(false);if(Small)C->SetCastShadow(false);}
            }
            if(A->IsHidden() && FVector::Dist2D(A->GetActorLocation(),At)>10*SeedSporeBoard::Cell)A->SetActorLocation(At);
            A->SetActorHiddenInGame(false);
            A->MoveTo(At);A->MoveKeeper(FApp::GetDeltaTime());
            if(Small)
            {
                // Keep the full-sized keeper readable when guests cross the same spot.
                const FVector Host=V?FVector(Peers[V]->Feet):K->GetActorLocation();
                const bool Near=FVector::Dist2D(A->GetActorLocation(),Host)<.57*SeedSporeBoard::Cell;
                if(Near)A->SetActorHiddenInGame(true);
            }
        };
        const float Width=K->GetViewWidth()*.00135f;
        Outline(K,Seat,Width);
        Pose(Owner,V!=0,V?FVector(Peers[V]->Feet):FVector::ZeroVector,false);
        for(int I=1;I<=8;++I)
        {
            const bool Active=I==Seat?V!=0:Live(I)&&Peers[I]->View==Board;
            Pose(Avatars[I],Active,I==Seat?HUD->VisitorGoal:(Active?FVector(Peers[I]->Guest):FVector::ZeroVector),true);
            if(Active)Outline(Avatars[I].Get(),I,Width*.72f);
        }
        if(V)Outline(Owner.Get(),V,Width);
        if(JumpAt>=0)
        {
            auto* Travel=V?Avatars[Seat].Get():K;
            Jumper=Travel;
            if(Travel)Travel->VisitLeap(float((Age-(Swapped?.34:0.))/.34),Swapped);
            if(!Landed && Age>=.56)
            {
                Landed=true;
                if(auto* Audio=PC->GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("KeeperTouchdown"));
            }
            if(Age>=.68)JumpAt=-1;
        }
    }
};

bool ASeedSporeDefenseHUD::LobbyKey(int Key)
{
    if(Key==3040 || Key==3041)
    {
        LocalRoom=MakeShared<FGardenLocalRoom>();
        if(Key==3040)LocalRoom->Host();else LocalRoom->Search();
        return true;
    }
    if(!LocalRoom)return false;
    auto& R=*LocalRoom;
    if(Key==3049)
    {
        LocalRoom.Reset();
        if(RaceRoster)RaceRoster=false;
        return true;
    }
    if(Key==3048){UGameplayStatics::SetGamePaused(this,false);UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Maps/SeedSporeArena")));return true;}
    if(R.Launched)
    {
        if(R.JumpAt>=0)return true;
        if(Key>=2960 && Key<=2968)
        {
            if(Key!=2960 && !R.Live(Key-2960))return true;
            R.JumpAt=FPlatformTime::Seconds();R.Destination=Key-2960;
            R.Swapped=R.Landed=RaceRoster=false;
            if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("KeeperLeap"));
            return true;
        }
        return false;
    }
    if(Key==3004){LocalRoom.Reset();return true;}
    if(Key==3042 && R.CanStart()){R.Started=true;R.Listener.Close();R.Beacon.Close();}
    if(Key==3043 && !R.Hosting && R.Seat)R.Ready=!R.Ready;
    if(Key>=3050 && Key<=3053 && R.Looking && R.Found.IsValidIndex(Key-3050))R.Join(R.Found[Key-3050]);
    if(Key>=3060 && Key<=3072 && R.Looking)
    {
        if(Key==3072)R.Join(R.Digits);
        else if(Key==3071){if(R.Digits.Len())R.Digits.LeftChopInline(1);}
        else if(R.Digits.Len()<15)R.Digits+=Key==3070?TEXT("."):FString::FromInt(Key-3060);
    }
    return Key>=3000;
}
