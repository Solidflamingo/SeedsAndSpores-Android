#include "SeedSporeDefensePawn.h"
#include "Materials/MaterialInterface.h"

#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
#include "Components/SceneComponent.h"
#include "SeedSporeBoard.h"
#include "SeedSporeDefenseController.h"
#include "SeedSporeDefenseGameMode.h"
#include "Engine/World.h"
#include "SeedSporeAudioSubsystem.h"
#include "UObject/ConstructorHelpers.h"

#include "Components/InstancedStaticMeshComponent.h"

void ASeedSporeGardenCamera::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime,OutResult);
    // Keep depth precision on the board even at the widest mobile view.
    const float Distance=.5f*GetCameraComponent()->OrthoWidth/FMath::Tan(FMath::DegreesToRadians(.5f*SeedSporeBoard::GardenFov));
    OutResult.PerspectiveNearClipPlane=FMath::Max(10.f,.32f*(Distance-1800.f));
}

ASeedSporeDefensePawn::ASeedSporeDefensePawn()
{
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    // Separate the gardener and the view so walking does not drag the cursor.
    Keeper = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GardenKeeper"));
    Keeper->SetupAttachment(SceneRoot);
    Keeper->SetMobility(EComponentMobility::Movable);
    Keeper->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> GroundPlane(TEXT("/Engine/BasicShapes/Plane.Plane"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> ContactMat(TEXT("/Game/Art/Gameplay/Trails/M_KeeperContact.M_KeeperContact"));
    if(GroundPlane.Succeeded() && ContactMat.Succeeded())
    {
        // Separate foot contact and hat silhouette, anchored to the ground even when digging.
        for(int I=0;I<2;++I)
        {
            auto* Shade=CreateDefaultSubobject<UStaticMeshComponent>(I?TEXT("HatShade"):TEXT("KeeperContact"));
            Shade->SetupAttachment(SceneRoot);
            Shade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Shade->SetCastShadow(false);
            Shade->SetCanEverAffectNavigation(false);
            Shade->SetStaticMesh(GroundPlane.Object);
            Shade->SetMaterial(0,ContactMat.Object);
            const double D=SeedSporeBoard::BuilderWidth;
            Shade->SetRelativeLocation(FVector(I?.29:.025,I?.21:.11,0)*D+FVector(0,0,SeedSporeBoard::SoilTop+9+I));
            Shade->SetRelativeScale3D(FVector((I?1.63:1.19)*D*.01,(I?1.18:.81)*D*.01,1));
        }
    }
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Bud(TEXT("/Game/Art/Gameplay/Trails/SM_RangerJacket.SM_RangerJacket"));
    if (Bud.Succeeded())
    {
        Keeper->SetStaticMesh(Bud.Object);
        // Size by the shoulder rig, independent of the length of the trailing scarf.
        Keeper->SetRelativeScale3D(FVector(SeedSporeBoard::BuilderWidth/118.));
    }

    auto Limb=[this](const TCHAR* Name,const TCHAR* Model,FVector Pivot)
    {
        auto* Piece=CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Piece->SetupAttachment(Keeper);
        Piece->SetRelativeLocation(Pivot);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        const FString Path=FString::Printf(TEXT("/Game/Art/Gameplay/Trails/SM_Ranger%s.SM_Ranger%s"),Model,Model);
        Piece->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
        Limbs.Add(Piece);
    };
    Limb(TEXT("BootL"),TEXT("Trouser"),FVector(0,-16,45));
    Limb(TEXT("BootR"),TEXT("Trouser"),FVector(0,16,45));
    Limb(TEXT("Sleeve"),TEXT("Sleeve"),FVector(0,-32,74));
    Limb(TEXT("Spade"),TEXT("Spade"),FVector(0,32,74));
    Limb(TEXT("WardenHead"),TEXT("Face"),FVector(1,0,96));
    Limb(TEXT("WardenHair"),TEXT("Locks"),FVector(-13,0,124));
    // Bone-local pivots mirror OrchardFK. Keep both hands independent of the tools.
    auto Joint=[&](const TCHAR* Name,const TCHAR* Model,int Parent,FVector Offset)
    {
        Limb(Name,Model,Offset);
        Limbs.Last()->SetupAttachment(Limbs[Parent]);
    };
    Joint(TEXT("Elbow_L"),TEXT("BracerL"),2,{7,-6,-19});
    Joint(TEXT("Elbow_R"),TEXT("BracerR"),3,{7,6,-19});
    Joint(TEXT("Glove_L"),TEXT("PalmL"),6,{19,-9,-7});
    Joint(TEXT("Glove_R"),TEXT("PalmR"),7,{19,9,-7});
    Joint(TEXT("Knee_L"),TEXT("Calf"),0,{0,0,-22});
    Joint(TEXT("Knee_R"),TEXT("Calf"),1,{0,0,-22});
    Joint(TEXT("Eyelids"),TEXT("Lids"),4,FVector::ZeroVector);
    Joint(TEXT("Ankle_L"),TEXT("Shoe"),10,{0,0,-15});
    Joint(TEXT("Ankle_R"),TEXT("Shoe"),11,{0,0,-15});
    Limb(TEXT("Coattail_L"),TEXT("TailL"),FVector(-4,-20,59));
    Limb(TEXT("Coattail_R"),TEXT("TailR"),FVector(-4,20,59));
    Limbs[12]->SetVisibility(false);
    Grip=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpadeGrip"));
    Grip->SetupAttachment(Limbs[9]);
    Grip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Grip->SetRelativeLocation(FVector::ZeroVector);
    Grip->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Gameplay/Garden/SM_SunSpade.SM_SunSpade")));
    WaterCan=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlantingCan"));
    WaterCan->SetupAttachment(Limbs[9]);
    WaterCan->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WaterCan->SetRelativeLocation(FVector::ZeroVector);
    WaterCan->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Gameplay/Garden/SM_DewFlask.SM_DewFlask")));
    WaterCan->SetVisibility(false);
    for(int I=0;I<2;++I)
    {
        auto* Jaw=CreateDefaultSubobject<UStaticMeshComponent>(I?TEXT("TrimRight"):TEXT("TrimLeft"));
        Jaw->SetupAttachment(Keeper);
        Jaw->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Gameplay/Garden/SM_TrimBlade.SM_TrimBlade")));
        Jaw->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Jaw->SetVisibility(false);
        Snips.Add(Jaw);
    }
    Drops=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Sprinkle"));
    Drops->SetupAttachment(SceneRoot);
    Drops->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Gameplay/BotanicalFX/SM_Dew.SM_Dew")));
    Drops->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Drops->SetCastShadow(false);
    Drops->SetVisibility(false);
    HeldTool=Limbs[3]->GetStaticMesh();
    Expressions.Add(Limbs[4]->GetStaticMesh());
    for(auto Name:{TEXT("FocusFace"),TEXT("JoyFace"),TEXT("WonderFace"),TEXT("RestFace"),TEXT("RestPalmL"),TEXT("RestPalmR")})
        Expressions.Add(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Art/Gameplay/Trails/SM_Ranger%s.SM_Ranger%s"),Name,Name)));
    for(int I=8;I<=9;++I)Expressions.Add(Limbs[I]->GetStaticMesh());
    LooseTool=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DroppedSpade"));
    LooseTool->SetupAttachment(SceneRoot);
    LooseTool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LooseTool->SetStaticMesh(Grip->GetStaticMesh());
    LooseTool->SetVisibility(false);

    CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));
    CameraComponent->SetupAttachment(SceneRoot);
    const FRotator View(-SeedSporeBoard::CameraDownAngle, -90.0, 0.0);
    CameraComponent->SetRelativeLocationAndRotation(-View.Vector() * 10000.0, View);
    CameraComponent->SetProjectionMode(ECameraProjectionMode::Perspective);
    CameraComponent->SetFieldOfView(SeedSporeBoard::GardenFov);
    CameraComponent->SetOrthoWidth(2020.0f);
    CameraComponent->SetAbsolute(true,true,false);
    CameraComponent->bConstrainAspectRatio = false;

    // SeedSporeArena's Board Sun is a 30,000 lux directional light.
    FPostProcessSettings& Exposure = CameraComponent->PostProcessSettings;
    Exposure.bOverride_AutoExposureMethod = true;
    Exposure.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
    Exposure.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    Exposure.AutoExposureApplyPhysicalCameraExposure = false;
    Exposure.bOverride_AutoExposureBias = true;
    Exposure.AutoExposureBias = -12.64f;
    Exposure.bOverride_VignetteIntensity=true;
    Exposure.VignetteIntensity=.38f;
    Exposure.bOverride_MotionBlurAmount=true;
    Exposure.MotionBlurAmount=0;
    CameraComponent->PostProcessBlendWeight = 1.0f;
}

void ASeedSporeDefensePawn::UseMapCamera(APlayerController* PC)
{
    if(!MapCamera.IsValid()) MapCamera=GetWorld()->SpawnActor<ASeedSporeGardenCamera>();
    if(!MapCamera.IsValid()) return;
    auto* Lens=MapCamera->GetCameraComponent();
    Lens->SetProjectionMode(ECameraProjectionMode::Perspective);
    Lens->SetFieldOfView(SeedSporeBoard::GardenFov);
    Lens->bConstrainAspectRatio=false;
    Lens->PostProcessSettings=CameraComponent->PostProcessSettings;
    Lens->PostProcessBlendWeight=1;
    LookAtPoint(Focus);
    PC->SetViewTarget(MapCamera.Get());
}

void ASeedSporeDefensePawn::FocusRoute(const TArray<FVector>& Route)
{
    if (Route.IsEmpty())
    {
        return;
    }
    const FVector Ahead=Route.Num()>2?(Route[2]-Route[1]).GetSafeNormal2D():FVector::RightVector;
    const FVector Inward=Route.Num()>2?(Route[1]-Route[0]).GetSafeNormal2D():FVector::ForwardVector;
    const auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    const bool ClassicLane=Route.Num()>2 && Rules && Rules->GetActiveRoutePlayer()==1 && Rules->GetModeName()==TEXT("Classic");
    const FVector OpeningView=Route.Num()>2?Route[1]+Ahead*88+Inward*84:Route[0];
    FVector Center=Route.Num()>2?SeedSporeBoard::Snap(Route[1])+Ahead*SeedSporeBoard::Cell*.86-Inward*SeedSporeBoard::Cell*1.08:Route[0];
    if(ClassicLane)Center=Route[1]+(Ahead*3.0+Inward*1.25)*SeedSporeBoard::Cell;
    Center.Z=SeedSporeBoard::SoilZ;
    TravelYaw=68.; RestClock=Gait=WalkBlend=Dig=0;
    Keeper->SetRelativeRotation(FRotator(0,TravelYaw,0));
    bWalking = false;
    SetActorLocationAndRotation(Center, FRotator::ZeroRotator);
    // Leave room above the burrow for its wave badge on wide phones.
    if(ClassicLane)
    {
        int32 W=0,H=0;
        if(auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(W,H);
        const double Aspect=H>0?double(W)/H:1.85;
        CameraComponent->SetOrthoWidth(FMath::Min(double(SeedSporeBoard::MaxViewWidth),
            SeedSporeBoard::FramingUnit*1.08*FMath::Max(13.4,7.0*Aspect)));
        // Leave the cavern portrait a full cell inside the left edge, even on tablets.
        const double Offset=FMath::Max(.72,7.98-.5*GetViewWidth()/SeedSporeBoard::Cell);
        LookAtPoint(Route[1]+(Ahead*.32-Inward*Offset)*SeedSporeBoard::Cell);
    }
    else
    {
        CameraComponent->SetOrthoWidth(float(9.5*SeedSporeBoard::Cell));
        LookAtPoint(OpeningView-Ahead*235-Inward*365);
    }
}

void ASeedSporeDefensePawn::MoveTo(const FVector& Destination)
{
    FreeRun=false;
    Goal = Destination.GetClampedToMaxSize2D(SeedSporeBoard::PlayRadius);
    if(auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
        Goal=Mode->GardenBounds.ExpandBy(-82).GetClosestPointTo(Goal);
    Goal.Z = GetActorLocation().Z;
    bWalking = true;
}

void ASeedSporeDefensePawn::RunTo(FVector Site)
{
    const auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    const auto* OwnerPC=Cast<ASeedSporeDefenseController>(GetController());
    if(!Rules || Rules->IsGameOver() || (OwnerPC && OwnerPC->IsBuilding()))return;
    const FVector Tile=SeedSporeBoard::Snap(Site);
    const double Unit=SeedSporeBoard::Cell;
    const FIntPoint Cell(FMath::RoundToInt(Tile.X/Unit),FMath::RoundToInt(Tile.Y/Unit));
    if(!Rules->GardenBounds.IsInsideXY(Tile) || Rules->Rim.Contains(Cell) || Rules->NoPlant.Contains(Cell))return;
    MoveTo(Site);
    FreeRun=true;
    RunMarker=Goal;
    RunMarkerAt=GetWorld()->GetTimeSeconds();
    if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())Audio->GardenSound(TEXT("Tap"));
}

void ASeedSporeDefensePawn::TrimHedge(float Age)
{
    // Each stroke winds up, snaps shut, then recoils while changing its cutting plane.
    const double U=FMath::Clamp((Age-.065)/.135,0.,3.999);
    const int Stroke=int(U);
    const double Phase=U-Stroke,Sign=Stroke%2?-1.:1.;
    const double Close=FMath::SmoothStep(.24,.55,Phase)*(1.-FMath::SmoothStep(.67,1.,Phase));
    const double Power=FMath::SmoothStep(0.,.075,double(Age))*(1.-FMath::SmoothStep(.58,.70,double(Age)));
    const double Twist=cos(PI*U)*Power;
    SetTools(false,false);
    Keeper->SetRelativeRotation(FRotator(-9*Power-7*Close,TravelYaw+18*Twist,6*Twist));
    Emote(1);
    DetailPose(FRotator(5*Power,-16*Twist,0),FRotator(-6*Close,23*Twist,0),FRotator::ZeroRotator);
    const double Pitch=24+17*Power+9*Close;
    Articulate(-15,-15,FRotator::ZeroRotator,14*Close,8*Power);
    for(int I=0;I<2;++I)
        Limbs[2+I]->SetRelativeRotation(FRotator(Pitch+(I?1:-1)*Twist*12,(I?-1:1)*(24+24*Close),0));
    const FVector A=Limbs[8]->GetComponentLocation(),B=Limbs[9]->GetComponentLocation();
    const FVector Hub=(A+B)*.5+Keeper->GetComponentQuat().RotateVector(FVector(37,-Twist*3,-5+Sign*Twist*7))*Keeper->GetRelativeScale3D().X;
    for(int I=0;I<2;++I)
    {
        const FVector Axis=Hub-(I?B:A);
        const double Scale=Axis.Size()/48.;
        Snips[I]->SetVisibility(true);
        Snips[I]->SetWorldTransform(FTransform(Axis.Rotation(),Hub+FVector(0,0,(I?1:-1)*Scale),FVector(Scale)));
    }
}

void ASeedSporeDefensePawn::SetTools(bool Can,bool Shovel,float Tilt)
{
    for(auto& Jaw:Snips)Jaw->SetVisibility(false);
    Grip->SetRelativeScale3D(FVector::OneVector);
    Grip->SetVisibility(Shovel);
    WaterCan->SetVisibility(Can);
    Drops->SetVisibility(Can && PourLeft>0);
    if(!Can)return;
    const double Heading=PourLeft>0?(WaterSite-WaterCan->GetComponentLocation()).Rotation().Yaw:Keeper->GetComponentRotation().Yaw;
    WaterCan->SetWorldRotation(FRotator(-39*Tilt,Heading,0));
    if(PourLeft<=0)return;
    constexpr int Count=14;
    while(Drops->GetInstanceCount()<Count)Drops->AddInstance(FTransform::Identity);
    const FVector From=WaterCan->GetComponentTransform().TransformPosition(FVector(61,0,-5));
    for(int I=0;I<Count;++I)
    {
        const double Age=.9-PourLeft-.135-.035*I;
        const double T=FMath::Clamp(Age/.29,0.,1.);
        const FVector End=WaterSite+FVector(cos(2.4*I)*.12,sin(2.4*I)*.12,.025)*SeedSporeBoard::Cell;
        FVector P=FMath::Lerp(From,End,T);
        P.Z=FMath::Lerp(From.Z,End.Z,T*T);
        const double Scale=SeedSporeBoard::Cell*.00145*sin(PI*T);
        Drops->UpdateInstanceTransform(I,FTransform(FQuat::Identity,P,FVector(1,1,1.55)*Scale),true,I==Count-1,true);
    }
}

void ASeedSporeDefensePawn::FacePlant(const FVector& Site)
{
    TravelYaw=(Site-GetActorLocation()).Rotation().Yaw;
    Keeper->SetRelativeRotation(FRotator(0,TravelYaw,0));
}

void ASeedSporeDefensePawn::MoveKeeper(float DeltaSeconds)
{
    const FVector Here = GetActorLocation();
    const auto* Rules=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(FreeRun)
    {
        const auto* OwnerPC=Cast<ASeedSporeDefenseController>(GetController());
        if(!Rules || Rules->IsGameOver() || (OwnerPC && OwnerPC->IsBuilding()))StopPlanting();
    }
    const float LastPour=PourLeft;
    PourLeft=FMath::Max(0.f,PourLeft-DeltaSeconds*(1.35f*1.15f*1.11f));
    if(LastPour>.765f && PourLeft<=.765f)
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("CanRain"));
    const float Phase=1-PourLeft/.9f;
    const float Pour=FMath::SmoothStep(0.f,.25f,Phase)*(1-FMath::SmoothStep(.68f,1.f,Phase));
    const double Step = SeedSporeBoard::KeeperSpeed * 1.20 * DeltaSeconds*(FreeRun?1.16:1.);
    FVector Next=Here;
    if(bWalking)
    {
        const FVector Offset=Goal-Here;
        Next+=Offset.GetClampedToMaxSize2D(Step);
        if(FreeRun)
        {
            const double Unit=SeedSporeBoard::Cell;
            auto Blocked=[&](FVector P){return Rules->Rim.Contains(FIntPoint(FMath::RoundToInt(P.X/Unit),FMath::RoundToInt(P.Y/Unit)));};
            // Skirt the planted staircase in the north-east corner.
            if(Blocked(Next))
            {
                Next=Here;
                if(Offset.X<0)Next.X+=FMath::Max(-Step,Offset.X);
                else if(Offset.Y>0)Next.Y+=FMath::Min(Step,Offset.Y);
                if(Blocked(Next)){StopPlanting();Next=Here;}
            }
        }
        bWalking=Offset.SizeSquared2D()>Step*Step;
        if(Offset.Size2D()>3)
            TravelYaw+=FMath::FindDeltaAngleDegrees(double(TravelYaw),(Next-Here).Rotation().Yaw)*(1.-exp(-17.*DeltaSeconds));
    }
    const float Travel=FVector::Dist2D(Here,Next);
    WalkBlend=FMath::FInterpTo(WalkBlend,Travel>0.01f?1.f:0.f,DeltaSeconds,19.f);
    Gait=FMath::Fmod(Gait+Travel*PI/(RunStep*Keeper->GetRelativeScale3D().X),2*PI);
    const float Stride=WalkBlend*FMath::Cos(Gait), Lift=WalkBlend*FMath::Sin(Gait);
    const float Scoop=FMath::Sin(Dig/.4f*PI);
    const auto* PC=Cast<ASeedSporeDefenseController>(GetController());
    const bool Quiet=PC && PC->UsesReducedMotion();
    const float Rest=Quiet?0.f:(1.f-WalkBlend)*(1.f-Scoop);
    const float Time=GetWorld()->GetTimeSeconds();
    // Independent of game RNG, speed and wave simulation. The flip is a rare long idle.
    if(Quiet || PourLeft>0) RestClock=0;
    else if(Travel>.01f || Dig>0)
    {
        // Finish a flip quickly on the way to a new order, without delaying input.
        RestClock=RestClock>18.72f && RestClock<19.39f ? FMath::Min(19.39f,RestClock+DeltaSeconds*3.f) : 0.f;
    }
    else RestClock=FMath::Fmod(RestClock+DeltaSeconds,44.f);
    const float Beat=RestClock;
    auto Window=[Beat](float A,float B,float C,float D)
    {
        return FMath::SmoothStep(A,B,Beat)*(1.f-FMath::SmoothStep(C,D,Beat));
    };
    const float Look=Rest*(Window(1.5f,2.1f,2.54f,3.24f)-.88f*Window(2.86f,3.54f,3.97f,4.52f)
        -.78f*Window(25.9f,26.56f,27.1f,27.8f)+.6f*Window(27.33f,28.2f,28.75f,29.39f));
    const float Tip=Rest*(Window(12.1f,12.6f,13.3f,14.2f)+Window(36.1f,36.6f,37.3f,38.2f));
    const float TwirlAt=Beat>23.f?31.f:7.f;
    const float Wind=Rest*Window(TwirlAt-.47f,TwirlAt-.08f,TwirlAt,TwirlAt+.27f);
    const float Sweep=Rest*Window(TwirlAt-.19f,TwirlAt+.28f,TwirlAt+.78f,TwirlAt+1.38f);
    const float Rotation=FMath::SmoothStep(TwirlAt,TwirlAt+.94f,Beat);
    const float Blade=Quiet?0.f:360.f*Rotation;
    const float Bend=Rest*(Window(18.2f,18.6f,18.63f,18.87f)+.77f*Window(19.27f,19.43f,19.49f,19.82f));
    const float Air=FMath::Clamp((Beat-18.72f)/.67f,0.f,1.f);
    const float Hop=4*Air*(1-Air);
    const float Curl=Window(18.76f,18.97f,19.10f,19.34f);
    const float Breath=Rest*(.5f+.5f*FMath::Sin(Time*2.25f));
    const float Shift=Rest*FMath::Sin(Time*1.62f);
    const float Bob=FMath::Square(Lift);
    const float Run=WalkBlend;
    const float Rise=Run*Bob*3+1.9f*Breath+1.8f*Bob-10*Bend-4*Scoop;
    const float Lean=-10*Pour-9*Run-15*Scoop-7*WalkBlend+1.7f*Breath-16*Bend+6*Tip+7*Wind-4*Sweep;
    // Rotate about his waist in midair, never about his boots or the world origin.
    const FRotator Attitude(Lean+360*FMath::SmoothStep(.035f,.97f,Air),
        TravelYaw+Look*23+Shift*3-24*Wind+27*Sweep,Stride*1.5+Shift*2+Look*4-Tip*4);
    const double Size=Keeper->GetRelativeScale3D().X;
    const FVector Mid(0,0,73);
    const FVector Offset=FVector(0,0,Rise+85*Hop)+(Mid-Attitude.RotateVector(Mid))*Hop;
    Keeper->SetRelativeLocation(Offset*Size);
    Keeper->SetRelativeRotation(Attitude);
    for(int I=0;I<2;++I)
    {
        const float Side=I?1.f:-1.f;
        const float Flex=FMath::Max(0.f,-Side*Lift);
        const float Foot=Side*Stride*37+38*Flex-47*Bend-(63+Side*17)*Curl+9*Scoop;
        const float Toe=FMath::Sin(FMath::DegreesToRadians(Foot+Lean));
        const float Heel=FMath::Cos(FMath::DegreesToRadians(Foot+Lean));
        const float Contact=45*(Heel-1)+FMath::Max(-24*Toe,12*Toe);
        Limbs[I]->SetRelativeLocation(FVector(-6*Bend,16*Side,45-Rise+Run*Bob*3+Contact*(1.-Run)+4*Flex+19*Curl));
        Limbs[I]->SetRelativeRotation(FRotator(Foot,0,Side*Curl*9));
    }
    Limbs[2]->SetRelativeRotation(FRotator(Stride*40+Look*11+Tip*54+Wind*36-26*Sweep-42*Bend+85*Hop-55*Curl,8*Tip,-9-22*Sweep));
    Limbs[3]->SetRelativeRotation(FRotator(-6+44*Pour-Stride*29+WalkBlend*13+Scoop*37+Tip*32-14*Wind+51*Sweep+Breath*4-16*Bend+93*Hop-60*Curl,9*Sweep,4+16*Sweep+13*Hop));
    Emote(PourLeft>0?(Phase>.68f?2:1):Hop>.2f || Tip>.4f?2:Look>.53f?3:WalkBlend>.6f || Sweep>.2f?1:0);
    DetailPose(FRotator(3*Shift-9*Scoop+4*Tip-16*Curl+6*WalkBlend,32*Look-8*Stride+18*Wind-22*Sweep,6*Tip),
        FRotator(-8*Bob-11*WalkBlend-12*Hop-13*Scoop,9*Stride-17*Sweep,4*Shift+7*Stride),
        FRotator(Blade+14*Tip+13*Hop-9*Stride,-9*Sweep,12*Sweep));
    const double Pump=WalkBlend*23;
    const double Carry=FMath::Clamp(double(WalkBlend+Pour+Scoop+Sweep+Hop),0.,1.);
    const double Spin=sin(2*PI*Rotation);
    Articulate(-44+Pump+13*Stride+35*Tip+43*Curl+24*Sweep,
        -29+26*Carry-10*Wind+15*Spin+5*Stride,
        FRotator(Blade+43*(1.-Carry)+37*Carry+8*Tip-8*Stride,6*Spin,16*Sweep-15*(1.-Carry)),
        74*FMath::Max(0.f,Lift)+53*Curl+18*Bend,74*FMath::Max(0.f,-Lift)+53*Curl+18*Bend);
    // Rest with the inside of the free hand facing the thigh. Keep the
    // carrying hand square to the handle and the thumb above the fingers.
    if(PourLeft<=0 && Hop<.001 && Dig<=0)
    {
        const double Ease=FMath::Clamp(1.-Tip-Sweep-Wind-Curl-Bend,0.,1.);
        const auto Relax=[&](int Index,FRotator Angle){
            Limbs[Index]->SetRelativeRotation(FQuat::Slerp(Limbs[Index]->GetRelativeRotation().Quaternion(),Angle.Quaternion(),Ease));
        };
        Relax(2,FRotator(-24.+2.*Breath,0,-12));
        Relax(6,FRotator(-37.,25,10));
        Relax(8,FRotator(3.,-6,-66));
        Relax(3,FRotator(-18.+Breath,0,10));
        Relax(7,FRotator(-24.,-18,-8));
        Relax(9,FRotator(14.,-4,0));
    }
    if(WalkBlend>.001f && Hop<.001 && PourLeft<=0)RunPose(Gait,WalkBlend);
    SetActorLocation(Next);
    const bool Can=PourLeft>0 || (Rules && Rules->InBuildPhase() && Dig<=0 &&
        ((PC && PC->IsBuilding()) || (Rules->GetRollsLeft()>0 && Rules->GetRollsLeft()<5)));
    // Stow the spade for an empty-handed sprint. A planting order
    // still carries the watering can and fusion selects its own tool.
    const float Stow=FreeRun && !Can?FMath::SmoothStep(0.f,.73f,WalkBlend):0.f;
    SetTools(Can,!Can && Hop<=0 && Stow<1.f,Pour);
    if(Stow>0.f && Stow<1.f)Grip->SetRelativeScale3D(FVector(1.f-Stow));
    if(!bWalking && WalkBlend<.01f)FreeRun=false;
}

void ASeedSporeDefensePawn::Emote(int Mood)
{
    if(!Expressions.IsValidIndex(8) || !Expressions[Mood] || Mood==CurrentMood)return;
    const double Now=GetWorld()->GetTimeSeconds();
    if(Mood!=4 && CurrentMood!=4 && Now-LastEmote<.18)return;
    if(Mood==4 || CurrentMood==4)
        for(int I=0;I<2;++I)Limbs[8+I]->SetStaticMesh(Expressions[(Mood==4?5:7)+I]);
    CurrentMood=Mood;
    LastEmote=Now;
    Limbs[4]->SetStaticMesh(Expressions[Mood]);
}

// One step spans half a cycle. Follow the sole through ground contact,
// toe-off, heel recovery, knee drive and the return to contact.
namespace
{
    struct FBootKey
    {
        double Phase, Reach, Height, Pitch;
        double VX, VZ, VPitch;
    };

    FVector AnklePath(double T,double Step)
    {
        const double Speed=2.*Step;
        constexpr double Strike=17., Toe=23.5, Sole=8., Roll=.09, Push=.16;
        const double Back=Strike-Speed*Push;
        const double Lift=FMath::DegreesToRadians(21.);
        const double X=Toe*(1.-cos(Lift))+Sole*sin(Lift);
        const double Z=Toe*sin(Lift)+Sole*cos(Lift);
        if(T<=Push)
        {
            // Freeze the sole during stance, then rotate around the toe.
            const double R=FMath::Clamp((T-Roll)/(Push-Roll),0.,1.);
            const double Angle=Lift*R*R;
            return {Strike-Speed*T+Toe*(1.-cos(Angle))+Sole*sin(Angle),
                Toe*sin(Angle)+Sole*cos(Angle),-FMath::RadiansToDegrees(Angle)};
        }
        // Velocities are in model units per complete gait cycle. Match
        // both position and velocity across the toe-off and landing seams.
        const double Rate=2.*Lift/(Push-Roll);
        const FBootKey Keys[]={
            {Push,Back+X,Z,-21.,-Speed+Rate*Z,Rate*(Toe-X),-FMath::RadiansToDegrees(Rate)},
            {.23,-32.5,27.,-55.,-42.,125.,-364.},
            {.32,-33.,36.,-81.,44.,45.,-177.},
            {.41,-24.,37.,-85.,116.,-90.,313.},
            {.51,-10.,25.,-52.,154.,-127.,380.},
            {.60,5.,17.2,-18.,164.,-14.,195.},
            {.72,22.,22.,-4.,97.,33.,95.},
            {.83,26.,23.,3.,12.,-8.,63.},
            {.92,25.,17.,7.,-45.,-90.,0.},
            {1.,Strike,Sole,0.,-Speed,0.,0.}
        };
        int I=1;
        while(I+1<int(UE_ARRAY_COUNT(Keys)) && T>Keys[I].Phase)++I;
        const auto& A=Keys[I-1];
        const auto& B=Keys[I];
        const double Dt=B.Phase-A.Phase;
        return FMath::CubicInterp(FVector(A.Reach,A.Height,A.Pitch),FVector(A.VX,A.VZ,A.VPitch)*Dt,
            FVector(B.Reach,B.Height,B.Pitch),FVector(B.VX,B.VZ,B.VPitch)*Dt,(T-A.Phase)/Dt);
    }
}

// Animate the mesh only. Plant jobs and the camera remain on the ground.
void ASeedSporeDefensePawn::VisitLeap(float Phase,bool Landing)
{
    if(!Keeper || Limbs.Num()<17)return;
    const double T=FMath::Clamp(Landing?1.f-Phase:Phase,0.f,1.f);
    const double Air=FMath::SmoothStep(.18,1.,T);
    const double Bend=FMath::Sin(PI*FMath::Clamp(T/.34,0.,1.));
    const double Tuck=FMath::SmoothStep(.18,.66,T);
    Keeper->SetRelativeLocation(FVector(0,0,SeedSporeBoard::Cell*(2.65*Air-.11*Bend)));
    Keeper->SetRelativeRotation(FRotator(-18*Bend+9*Tuck,TravelYaw+20*Tuck,6*Tuck));
    Articulate(-33-54*Tuck,-31-44*Tuck,FRotator(15,0,-10),30*Bend+62*Tuck,30*Bend+28*Tuck);
    Limbs[13]->SetRelativeRotation(FRotator(42*Tuck+18*Bend,0,0));
    Limbs[14]->SetRelativeRotation(FRotator(-16*Tuck+18*Bend,0,0));
}

void ASeedSporeDefensePawn::RunPose(double PhaseRadians,double Weight)
{
    const double Cycle=PhaseRadians/(2.*PI);
    const double Phase01=Cycle-FMath::FloorToDouble(Cycle);
    const double Spring=cos(4.*PI*(Phase01-.08));
    const double HipHeight=39.7-5.1*Spring;
    const double Drive=cos(PhaseRadians+.9);
    const int Foot=Phase01<.5?0:1;
    const double Now=GetWorld()->GetTimeSeconds();
    if(Weight>.3 && LastFoot!=Foot && Now-LastFootAt>.108)
    {
        LastFoot=Foot;
        LastFootAt=Now;
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>())
            Audio->GardenSound(Foot?TEXT("BootGrass"):TEXT("BootEarth"));
    }
    auto Blend=[Weight](USceneComponent* Bone,const FQuat& Target)
    {
        Bone->SetRelativeRotation(FQuat::Slerp(Bone->GetRelativeRotation().Quaternion(),Target,Weight));
    };
    const double Scale=Keeper->GetRelativeScale3D().X;
    const double Yaw=Keeper->GetRelativeRotation().Yaw;
    const FQuat Forward=FRotator(0,Yaw,0).Quaternion();
    const FQuat Chest=FRotator(-11.5-1.4*Spring,-10.*Drive,3.*sin(PhaseRadians)).Quaternion();
    // Pivot the lean about the pelvis. Rotating about the soles displaces
    // the hips and makes the foot slip with every change of heading.
    const FVector Root=FVector(0,0,HipHeight)-Chest.RotateVector(FVector(0,0,45));
    Keeper->SetRelativeLocation(FMath::Lerp(Keeper->GetRelativeLocation(),Forward.RotateVector(Root)*Scale,Weight));
    Blend(Keeper,Forward*Chest);
    const auto InChest=Chest.Inverse();
    Blend(Limbs[4],InChest*FRotator(-1.-Spring,-2.*Drive,0.).Quaternion());
    Blend(Limbs[5],FRotator(-13.-4.*sin(PhaseRadians*2.),12.*cos(PhaseRadians+.36),5.*Drive).Quaternion());
    for(int J=0;J<2;++J)
    {
        const double Side=J?1.:-1.;
        const double Phase=FMath::Fmod(Phase01+.5*J,1.);
        const auto Ankle=AnklePath(Phase,RunStep);
        const double Drop=HipHeight-Ankle.Y;
        // Mesh pivots: hip to knee 22 cm, knee to ankle 15, sole 8.
        constexpr double A=22.,B=15.;
        const double Knee=acos(FMath::Clamp((Ankle.X*Ankle.X+Drop*Drop-A*A-B*B)/(2.*A*B),-1.,1.));
        const double Hip=atan2(Ankle.X,Drop)+atan2(B*sin(Knee),A+B*cos(Knee));
        const FVector Pivot=FVector(0,0,45)+InChest.RotateVector(FVector(0,Side*13.5,0));
        Limbs[J]->SetRelativeLocation(FMath::Lerp(Limbs[J]->GetRelativeLocation(),Pivot,Weight));
        Blend(Limbs[J],InChest*FRotator(FMath::RadiansToDegrees(Hip),0,0).Quaternion());
        Blend(Limbs[10+J],FRotator(-FMath::RadiansToDegrees(Knee),0,0).Quaternion());
        Blend(Limbs[13+J],FRotator(Ankle.Z-FMath::RadiansToDegrees(Hip-Knee),0,0).Quaternion());

        // The opposite shoulder leads the knee. The elbow swings behind
        // the ribs and the forearm follows a fraction of a beat later.
        const double Swing=Side*Drive;
        Blend(Limbs[15+J],FRotator(-48.-6.*Side*cos(PhaseRadians+.15),Side*5.,0.).Quaternion());
        const double Trail=Side*cos(PhaseRadians+.66);
        const bool Carry=J && !FreeRun;
        const double Arm=FMath::DegreesToRadians(-15.+(Carry?42.:63.)*Swing);
        const double Forearm=FMath::DegreesToRadians(-15.+(Carry?29.:54.)*Trail);
        const FVector UpperDir(sin(Arm),Side*(.16-.11*Swing),-cos(Arm));
        const FVector LowerDir(cos(Forearm),-Side*(Carry?.06:.28+.16*Trail),sin(Forearm));
        const FQuat Upper=FQuat::FindBetweenNormals(FVector(7,6*Side,-19).GetSafeNormal(),UpperDir.GetSafeNormal());
        const FQuat Lower=FQuat::FindBetweenNormals(FVector(19,9*Side,-7).GetSafeNormal(),LowerDir.GetSafeNormal());
        const FQuat Palm=LowerDir.Rotation().Quaternion()*FRotator(6,0,Side*(Carry?12.:78.)).Quaternion();
        Blend(Limbs[2+J],InChest*Upper);
        Blend(Limbs[6+J],Upper.Inverse()*Lower);
        Blend(Limbs[8+J],Lower.Inverse()*Palm);
        if(Carry)
        {
            const FQuat Spade=FRotator(-58.+8.*Trail,-10.,-8.).Quaternion();
            Blend(Grip,Palm.Inverse()*Spade);
        }
    }
}

void ASeedSporeDefensePawn::Articulate(double L,double R,FRotator Tool,double KL,double KR)
{
    Limbs[6]->SetRelativeRotation(FRotator(L,0,0));
    Limbs[7]->SetRelativeRotation(FRotator(R,0,0));
    Limbs[8]->SetRelativeRotation(FRotator(-.22*L,0,-9));
    // The wrist follows the forearm. The handle rotates inside the grip.
    const FQuat Wrist=FRotator(FMath::Clamp(-R*.22,-14.,14.),0,0).Quaternion();
    Limbs[9]->SetRelativeRotation(Wrist);
    Grip->SetRelativeRotation(Wrist.Inverse()*FRotator(-R,0,0).Quaternion()*Tool.Quaternion());
    Limbs[10]->SetRelativeRotation(FRotator(-KL,0,0));
    Limbs[11]->SetRelativeRotation(FRotator(-KR,0,0));
    Limbs[13]->SetRelativeRotation(FQuat::Identity);
    Limbs[14]->SetRelativeRotation(FQuat::Identity);
    Limbs[15]->SetRelativeRotation(FQuat::Identity);
    Limbs[16]->SetRelativeRotation(FQuat::Identity);
    const double EyeTime=FMath::Fmod(double(GetWorld()->GetTimeSeconds()),7.83);
    const double Blink=FMath::Min(FMath::Abs(EyeTime-2.87),FMath::Abs(EyeTime-6.46));
    const double Change=GetWorld()->GetTimeSeconds()-LastEmote;
    const double Close=1.-FMath::SmoothStep(.022,.102,FMath::Min(Blink,Change));
    Limbs[12]->SetVisibility(Close>.01);
    Limbs[12]->SetRelativeLocation(FVector(0,0,19*(1.-Close)));
    Limbs[12]->SetRelativeScale3D(FVector(1,1,Close+.001));
}

void ASeedSporeDefensePawn::DetailPose(FRotator Head,FRotator Hair,FRotator Handle)
{
    Limbs[4]->SetRelativeRotation(Head);
    Limbs[5]->SetRelativeRotation(FRotator(Head.Pitch*.42,Head.Yaw*.52,Head.Roll*.67)+Hair);
    Articulate(-31,-3,Handle);
}

// Temporary cinematic pose. Keep the walking target, gait and facing intact.
FVector ASeedSporeDefensePawn::SpadeEdge() const
{
    return Grip->GetComponentTransform().TransformPosition(FVector(0,0,-63));
}

void ASeedSporeDefensePawn::ScoopSeed(FVector Feet,float Stride,float Wind,float DigIn,float Throw,float Face,float Jump,float Cast)
{
    RestClock=0;
    SetActorLocation(Feet);
    Emote(Cast>.36f?3:Throw>.32f || Jump>.33f?2:1);
    DetailPose(FRotator(-14*DigIn+12*Throw-11*Cast+4*Stride,11*Wind-14*Throw,7*Jump),
        FRotator(-15*Jump-8*FMath::Abs(Stride)-12*Cast,13*Throw-6*Wind+8*Stride,-6*Stride),
        FRotator(-10*Wind+17*Throw-13*Cast,-6*DigIn,12*Jump));
    constexpr double Unit=SeedSporeBoard::Cell;
    const float Lift=FMath::Abs(Stride)*.052f+Throw*.078f+Jump;
    Keeper->SetRelativeLocation(FVector(Unit*(DigIn*.075f-Throw*.032f+Cast*.12f),0,Unit*(Lift-.044f*DigIn)));
    Keeper->SetRelativeRotation(FRotator(-10*DigIn+9*Throw+6*Wind-21*Cast,Face,6*Wind-5*DigIn+3*Stride+12*Jump));
    for(int I=0;I<2;++I)
    {
        const float Side=I?1.f:-1.f;
        Limbs[I]->SetRelativeLocation(FVector(0,16*Side,45+9*FMath::Max(0.f,Stride*Side)));
        Limbs[I]->SetRelativeRotation(FRotator(35*Stride*Side+17*DigIn-Jump*(44+Side*22),0,0));
    }
    Articulate(-38+24*DigIn+31*Jump+13*Stride,-9+23*Wind+13*DigIn-10*Throw,
        FRotator(35*(1-FMath::Clamp(double(Wind+DigIn+Throw+Cast),0.,1.))-10*Wind+17*Throw-13*Cast,-6*DigIn,12*Jump),
        32*FMath::Max(0.f,Stride)+36*Jump,32*FMath::Max(0.f,-Stride)+36*Jump);
    Limbs[2]->SetRelativeRotation(FRotator(29*DigIn-22*Throw+17*Stride+Jump*66,0,-9));
    Limbs[3]->SetRelativeRotation(FRotator(61*Wind+57*DigIn+110*Throw-13*Stride+44*Cast,-9*DigIn+17*Jump,4+9*Throw+20*Jump));
}

// Time zero is toe contact. The planted foot carries the weight through the swing.
void ASeedSporeDefensePawn::BootSeed(FVector Feet,FVector Target,float Heading,double Time)
{
    const double Wind=FMath::SmoothStep(-.52,-.29,Time);
    const double Swing=FMath::SmoothStep(-.29,.06,Time);
    const double Follow=Swing*(1.-FMath::SmoothStep(.11,.5,Time));
    const double Back=Wind*(1.-Swing);
    const double Jump=sin(PI*FMath::SmoothStep(-.29,.32,Time));
    ScoopSeed(Feet,0,0,0,0,Heading,.24*Jump);
    const double Turn=-76*Back+50*Follow*FMath::SmoothStep(-.03,.13,Time);
    Keeper->SetRelativeRotation(FRotator(-18*Back+21*Follow,Heading+Turn,-12*Back+9*Follow));
    Limbs[0]->SetRelativeRotation(FRotator(-52*Jump,0,10*Jump));
    Limbs[1]->SetRelativeRotation(FRotator(-72*Back+99*Follow,0,-4));
    Limbs[2]->SetRelativeRotation(FRotator(55*Back-34*Follow,0,-34*Wind));
    Limbs[3]->SetRelativeRotation(FRotator(-28*Back+47*Follow,0,18*Wind));
    DetailPose(FRotator(-14*Back-6*Follow,17*Back-13*Follow,7*Follow),
        FRotator(-7*Back+12*Follow,17*Back-19*Follow,-11*Follow),FRotator(26*Back-16*Follow,0,14*Follow));
    Articulate(-29+37*Back,-25+26*Follow,FRotator::ZeroRotator,54*Jump,49*Back);
    const FVector Toe=Limbs[14]->GetComponentTransform().TransformPosition(FVector(18,0,0));
    const double Lock=FMath::SmoothStep(-.15,0.,Time)*(1.-FMath::SmoothStep(0.,.22,Time));
    Keeper->AddWorldOffset((Target-Toe).GetClampedToMaxSize(.31*SeedSporeBoard::Cell)*Lock);
}

void ASeedSporeDefensePawn::SlamSeed(FVector Site,double Age)
{
    constexpr double Unit=SeedSporeBoard::Cell;
    const double Wind=FMath::SmoothStep(.38,.555,Age);
    const double Strike=FMath::Square(FMath::SmoothStep(.50,.83,Age));
    const double Recovery=FMath::SmoothStep(.92,1.28,Age);
    const double Raise=Wind*(1.-Strike);
    const double Hit=Strike*(1.-Recovery);
    const double Hop=.14*sin(PI*FMath::Clamp((Age-.43)/.40,0.,1.));
    const double Rebound=sin(PI*FMath::SmoothStep(.87,1.18,Age));
    ScoopSeed(GetActorLocation(),0,0,Hit,0,-11.-18.*Wind*(1.-Recovery),Hop);
    Keeper->SetRelativeRotation(FRotator(13*Raise-22*Hit+6*Rebound,-11.-18.*Wind*(1.-Recovery),-7*Raise+8*Hit));
    Limbs[2]->SetRelativeRotation(FRotator(81*Raise-28*Hit,0,-9-9*(Raise+Hit)));
    Limbs[3]->SetRelativeRotation(FRotator(139*Raise+24*Hit+19*Rebound,0,4+11*Raise));
    DetailPose(FRotator(12*Raise-7*Hit+8*Rebound,14*Raise,4*Hit),
        FRotator(-20*Raise+12*Hit-15*Rebound,11*Raise,10*Hit),FRotator(18*Raise+7*Rebound,0,7*Raise));
    // Align the blade with the soil at contact, including the fitted keeper scale.
    Articulate(-36+32*Raise+18*Hit,-12+38*Raise-14*Hit,FRotator(18*Raise+7*Rebound,0,7*Raise),13*Hit,19*Hit);
    const FVector Blade=SpadeEdge();
    const double Contact=FMath::SmoothStep(.66,.83,Age)*(1.-FMath::SmoothStep(.90,1.14,Age));
    Keeper->AddWorldOffset((Site+FVector(0,0,.045*Unit)-Blade).GetClampedToMaxSize(.27*Unit)*Contact);
}

void ASeedSporeDefensePawn::PanCamera(FVector Direction, float DeltaSeconds)
{
    if(!Direction.IsNearlyZero())
        LookAtPoint(Focus+Direction.RotateAngleAxis(OrbitYaw,FVector::UpVector).GetClampedToMaxSize2D(1.)*GetViewWidth()*.95*FMath::Min(DeltaSeconds,.06f));
}

void ASeedSporeDefensePawn::LookAtPoint(FVector P)
{
    Focus=P.GetClampedToMaxSize2D(SeedSporeBoard::PlayRadius);
    if(auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
        Focus=(Mode->SceneryBounds.IsValid?Mode->SceneryBounds:Mode->GardenBounds).GetClosestPointTo(Focus);
    Focus.Z=SeedSporeBoard::SoilZ;
    // Width still measures the span at the focus plane. Dolly to zoom without changing the lens.
    const double Distance=.5*GetViewWidth()/FMath::Tan(FMath::DegreesToRadians(.5*SeedSporeBoard::GardenFov));
    const double Lift=FMath::Lerp(.042,.097,FMath::SmoothStep(32.,69.,GetViewWidth()/SeedSporeBoard::Cell));
    CameraComponent->SetWorldRotation(FRotator(-SeedSporeBoard::CameraDownAngle,OrbitYaw-90.,0.));
    CameraComponent->SetWorldLocation(Focus+ShakeOffset+FVector(0,GetViewWidth()*Lift,0).RotateAngleAxis(OrbitYaw,FVector::UpVector)-CameraComponent->GetForwardVector()*Distance);
    if(MapCamera.IsValid())
    {
        MapCamera->SetActorLocationAndRotation(CameraComponent->GetComponentLocation(),CameraComponent->GetComponentRotation());
        MapCamera->GetCameraComponent()->SetOrthoWidth(GetViewWidth());
    }
}

float ASeedSporeDefensePawn::GetViewWidth() const
{
    return CameraComponent->OrthoWidth;
}

void ASeedSporeDefensePawn::TwistZoom(FVector2D From,FVector2D To,FVector2D Size,double Twist,double Scale)
{
    // Touch packets can arrive in pairs before the camera manager refreshes.
    // Intersect the current lens directly so the midpoint holds its soil anchor.
    if(Size.X<=0 || Size.Y<=0)return;
    auto Under=[&](FVector2D Pixel)
    {
        const FVector2D Plane=(Pixel-.5*Size)*(2.*FMath::Tan(FMath::DegreesToRadians(.5*SeedSporeBoard::GardenFov))/Size.X);
        const FVector Ray=CameraComponent->GetForwardVector()+Plane.X*CameraComponent->GetRightVector()-Plane.Y*CameraComponent->GetUpVector();
        const FVector Origin=CameraComponent->GetComponentLocation();
        return Origin+Ray*((SeedSporeBoard::SoilZ-Origin.Z)/Ray.Z);
    };
    const FVector Anchor=Under(From);
    OrbitYaw=FRotator::NormalizeAxis(OrbitYaw-Twist);
    Zoom(Scale);
    LookAtPoint(Focus+Anchor-Under(To));
}

void ASeedSporeDefensePawn::Zoom(float Factor)
{
    CameraComponent->SetOrthoWidth(FMath::Clamp(CameraComponent->OrthoWidth * Factor, SeedSporeBoard::MinViewWidth, SeedSporeBoard::MaxViewWidth));
    LookAtPoint(Focus);
}

void ASeedSporeDefensePawn::Kneel(float Drop,float Bend)
{
    const double Unit=Keeper->GetRelativeScale3D().X;
    Emote(Drop>.45f?4:3);
    const double First=FMath::SmoothStep(0.f,.41f,Bend);
    const double Second=FMath::SmoothStep(.21f,.67f,Bend);
    const double Lift=FMath::SmoothStep(.66f,1.f,Bend);
    const double Sink=First*.42+Second*.58;
    const double Bow=sin(PI*Sink);
    RestClock=0;
    // Fold the shins behind the knees, settle onto the heels and let the arms
    // fall independently before raising the chin. Keep the wrists neutral.
    Keeper->SetRelativeLocation(FVector(-5*Sink,0,-23.*Unit*Sink));
    Keeper->SetRelativeRotation(FRotator(-19*Bow-7*Sink,79,6*(First-Second)));
    DetailPose(FRotator(-26*Sink+44*Lift,-9*Bow,3*Lift),FRotator(8*Sink-12*Lift,0,0),FRotator::ZeroRotator);
    for(int I=0;I<2;++I)
    {
        const double Fold=I?Second:First;
        const double Side=I?1.:-1.;
        Limbs[I]->SetRelativeLocation(FVector(0,Side*16,45+23*Sink-29*Fold));
        Limbs[I]->SetRelativeRotation(FRotator(72*Fold,Side*9*Fold,0));
        const double Settle=I?First:Second;
        Limbs[I+2]->SetRelativeRotation(FRotator(5-16*Settle+7*Bow,-Side*22*Settle,Side*(6+9*Settle)));
    }
    Articulate(-28-9*First,-8-25*Drop-6*Second,FRotator::ZeroRotator,149*First,149*Second);
    Limbs[9]->SetRelativeRotation(FRotator(9*Drop,0,6*Drop));
    if(Bend>.22f && Bend<.91f)
    {
        Limbs[12]->SetVisibility(true);
        Limbs[12]->SetRelativeLocation(FVector::ZeroVector);
        Limbs[12]->SetRelativeScale3D(FVector::OneVector);
    }
    SetTools(false,Drop<=0);
    LooseTool->SetVisibility(Drop>0);
    if(Drop>0)
    {
        const FTransform Hand=Grip->GetComponentTransform().GetRelativeTransform(SceneRoot->GetComponentTransform());
        const FVector Centre=Grip->GetStaticMesh()->GetBounds().Origin;
        const FQuat Spin=FQuat::Slerp(Hand.GetRotation(),FRotator(-90,121,0).Quaternion(),Drop);
        const FVector Floor=FVector(-75,37,10)*Unit+FVector(0,0,SeedSporeBoard::SoilTop);
        FVector At=FMath::Lerp(Hand.TransformPosition(Centre),Floor,Drop);
        At.Z+=Unit*25*sin(PI*Drop);
        LooseTool->SetRelativeTransform(FTransform(Spin,At-Spin.RotateVector(Centre)*Unit,FVector(Unit)));
    }
}
