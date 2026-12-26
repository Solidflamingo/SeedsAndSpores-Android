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
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Bud(TEXT("/Game/Art/Gameplay/Trails/SM_RangerCoat.SM_RangerCoat"));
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
    Limb(TEXT("BootL"),TEXT("Boot"),FVector(0,-16,39));
    Limb(TEXT("BootR"),TEXT("Boot"),FVector(0,16,39));
    Limb(TEXT("Sleeve"),TEXT("Sleeve"),FVector(0,-32,74));
    Limb(TEXT("Spade"),TEXT("Spade"),FVector(0,32,74));
    HeldTool=Limbs[3]->GetStaticMesh();
    LooseTool=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DroppedSpade"));
    LooseTool->SetupAttachment(SceneRoot);
    LooseTool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LooseTool->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Art/Gameplay/Trails/SM_RangerTool.SM_RangerTool")));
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
    if(!MapCamera.IsValid()) MapCamera=GetWorld()->SpawnActor<ACameraActor>();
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
    TravelYaw=68.;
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
    Goal = Destination.GetClampedToMaxSize2D(SeedSporeBoard::PlayRadius);
    if(auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>())
        Goal=Mode->GardenBounds.ExpandBy(-82).GetClosestPointTo(Goal);
    Goal.Z = GetActorLocation().Z;
    bWalking = true;
}

void ASeedSporeDefensePawn::FacePlant(const FVector& Site)
{
    TravelYaw=(Site-GetActorLocation()).Rotation().Yaw;
    Keeper->SetRelativeRotation(FRotator(0,TravelYaw,0));
}

void ASeedSporeDefensePawn::MoveKeeper(float DeltaSeconds)
{
    const FVector Here = GetActorLocation();
    const double Step = SeedSporeBoard::KeeperSpeed * DeltaSeconds;
    FVector Next=Here;
    if(bWalking)
    {
        const FVector Offset=Goal-Here;
        Next+=Offset.GetClampedToMaxSize2D(Step);
        bWalking=Offset.SizeSquared2D()>Step*Step;
        if(Offset.Size2D()>3)
            TravelYaw=Offset.Rotation().Yaw;
    }
    const float Travel=FVector::Dist2D(Here,Next);
    WalkBlend=FMath::FInterpTo(WalkBlend,Travel>0.01f?1.f:0.f,DeltaSeconds,19.f);
    const float OldGait=Gait;
    Gait=FMath::Fmod(Gait+Travel*PI/(88.f*SeedSporeBoard::KeeperScale),2*PI);
    if(FMath::Sin(OldGait)*FMath::Sin(Gait)<0)
        if(auto* Audio=GetWorld()->GetSubsystem<USeedSporeAudioSubsystem>()) Audio->GardenSound(TEXT("Step"));
    Dig=FMath::Max(0.f,Dig-DeltaSeconds);
    const float Stride=WalkBlend*FMath::Cos(Gait), Lift=WalkBlend*FMath::Sin(Gait);
    const float Scoop=FMath::Sin(Dig/.4f*PI);
    const auto* PC=Cast<ASeedSporeDefenseController>(GetController());
    const float Rest=PC && PC->UsesReducedMotion()?0.f:(1.f-WalkBlend)*(1.f-Scoop);
    const double Time=GetWorld()->GetTimeSeconds();
    const float Breath=Rest*(.5f+.5f*FMath::Sin(Time*2.35));
    const float Shift=Rest*FMath::Sin(Time*1.68);
    // Scan both ways, lift the shovel and settle. All poses derive from the travel heading.
    const float Beat=FMath::Fmod(Time,6.8);
    auto Gesture=[&](float A,float B,float C,float D)
    {
        return Rest*FMath::SmoothStep(A,B,Beat)*(1-FMath::SmoothStep(C,D,Beat));
    };
    const float Look=Gesture(.4f,.98f,1.44f,2.f)-.72f*Gesture(1.65f,2.19f,2.57f,3.22f);
    const float Tip=Gesture(3.75f,4.26f,4.70f,5.45f);
    const float Nod=Gesture(4.35f,4.58f,4.62f,4.94f);
    for(int I=0;I<2;++I)
    {
        const float Side=I?1.f:-1.f;
        Limbs[I]->SetRelativeLocation(FVector(0,16*Side,39-3.6f*Breath+FMath::Max(0.f,-Side*Lift)*13-4*FMath::Abs(Stride)));
        Limbs[I]->SetRelativeRotation(FRotator(Side*Stride*40,0,0));
        Limbs[I+2]->SetRelativeRotation(FRotator(-Side*Stride*(I?18:34)+(I?Scoop*39+Tip*56-Nod*14:Look*20)+Side*Breath*5,0,Side*(4+Tip*11)));
    }
    Keeper->SetRelativeLocation(FVector(0,3*Stride,4*FMath::Abs(Lift)+SeedSporeBoard::BuilderWidth*.029*Breath));
    Keeper->SetRelativeRotation(FRotator(-Scoop*19-WalkBlend*5+Breath*3+Tip*5-Nod*11,
        TravelYaw+Look*35+Shift*5,Stride*4+Shift*3+Look*7-Tip*5));
    SetActorLocation(Next);
}

// Temporary cinematic pose. Keep the walking target, gait and facing intact.
void ASeedSporeDefensePawn::ScoopSeed(FVector Feet,float Stride,float Wind,float DigIn,float Throw,float Face,float Jump,float Cast)
{
    SetActorLocation(Feet);
    constexpr double Unit=SeedSporeBoard::Cell;
    const float Lift=FMath::Abs(Stride)*.052f+Throw*.078f+Jump;
    Keeper->SetRelativeLocation(FVector(Unit*(DigIn*.075f-Throw*.032f+Cast*.12f),0,Unit*(Lift-.044f*DigIn)));
    Keeper->SetRelativeRotation(FRotator(-10*DigIn+9*Throw+6*Wind-21*Cast,Face,6*Wind-5*DigIn+3*Stride+12*Jump));
    for(int I=0;I<2;++I)
    {
        const float Side=I?1.f:-1.f;
        Limbs[I]->SetRelativeLocation(FVector(0,16*Side,39+9*FMath::Max(0.f,Stride*Side)));
        Limbs[I]->SetRelativeRotation(FRotator(35*Stride*Side+17*DigIn-Jump*(44+Side*22),0,0));
    }
    Limbs[2]->SetRelativeRotation(FRotator(29*DigIn-22*Throw+17*Stride+Jump*66,0,-9));
    Limbs[3]->SetRelativeRotation(FRotator(61*Wind+57*DigIn+110*Throw-13*Stride+44*Cast,-9*DigIn+17*Jump,4+9*Throw+20*Jump));
}

// Time zero is toe contact. The planted foot carries the weight through the swing.
void ASeedSporeDefensePawn::BootSeed(FVector Feet,FVector Target,float Heading,double Time)
{
    const double Wind=FMath::SmoothStep(-.41,-.15,Time);
    const double Swing=FMath::SmoothStep(-.15,.045,Time);
    const double Follow=Swing*(1.-FMath::SmoothStep(.11,.5,Time));
    const double Back=Wind*(1.-Swing);
    ScoopSeed(Feet,0,0,0,0,Heading);
    Keeper->SetRelativeRotation(FRotator(-14*Back+16*Follow,Heading,-8*Wind+4*Follow));
    Limbs[1]->SetRelativeRotation(FRotator(-62*Back+79*Follow,0,-4));
    Limbs[2]->SetRelativeRotation(FRotator(55*Back-34*Follow,0,-34*Wind));
    Limbs[3]->SetRelativeRotation(FRotator(-28*Back+47*Follow,0,18*Wind));
    const FVector Toe=Limbs[1]->GetComponentTransform().TransformPosition(FVector(12,0,-31));
    const double Lock=FMath::SmoothStep(-.15,0.,Time)*(1.-FMath::SmoothStep(0.,.22,Time));
    Keeper->AddWorldOffset((Target-Toe).GetClampedToMaxSize(.31*SeedSporeBoard::Cell)*Lock);
}

void ASeedSporeDefensePawn::SlamSeed(FVector Site,double Age)
{
    constexpr double Unit=SeedSporeBoard::Cell;
    const double Wind=FMath::SmoothStep(.38,.68,Age);
    const double Strike=FMath::SmoothStep(.68,.83,Age);
    const double Recovery=FMath::SmoothStep(.92,1.28,Age);
    const double Raise=Wind*(1.-Strike);
    const double Hit=Strike*(1.-Recovery);
    const double Hop=.14*sin(PI*FMath::Clamp((Age-.43)/.40,0.,1.));
    const double Rebound=sin(PI*FMath::SmoothStep(.87,1.18,Age));
    ScoopSeed(GetActorLocation(),0,0,Hit,0,-11.-18.*Wind*(1.-Recovery),Hop);
    Keeper->SetRelativeRotation(FRotator(13*Raise-22*Hit+6*Rebound,-11.-18.*Wind*(1.-Recovery),-7*Raise+8*Hit));
    Limbs[2]->SetRelativeRotation(FRotator(81*Raise-28*Hit,0,-18));
    Limbs[3]->SetRelativeRotation(FRotator(139*Raise+24*Hit+19*Rebound,0,4+11*Raise));
    // Align the blade with the soil at contact, including the fitted keeper scale.
    const FVector Blade=Limbs[3]->GetComponentTransform().TransformPosition(FVector(30,18,-72));
    const double Contact=FMath::SmoothStep(.75,.83,Age)*(1.-FMath::SmoothStep(.90,1.14,Age));
    Keeper->AddWorldOffset((Site+FVector(0,0,.045*Unit)-Blade).GetClampedToMaxSize(.27*Unit)*Contact);
}

void ASeedSporeDefensePawn::PanCamera(FVector Direction, float DeltaSeconds)
{
    if(!Direction.IsNearlyZero())
        LookAtPoint(Focus+Direction.GetClampedToMaxSize2D(1.)*GetViewWidth()*.95*FMath::Min(DeltaSeconds,.06f));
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
    CameraComponent->SetWorldLocation(Focus+ShakeOffset+FVector(0,GetViewWidth()*Lift,0)-CameraComponent->GetForwardVector()*Distance);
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

void ASeedSporeDefensePawn::Zoom(float Factor)
{
    CameraComponent->SetOrthoWidth(FMath::Clamp(CameraComponent->OrthoWidth * Factor, SeedSporeBoard::MinViewWidth, SeedSporeBoard::MaxViewWidth));
    LookAtPoint(Focus);
}

void ASeedSporeDefensePawn::Kneel(float Drop,float Bend)
{
    const double Unit=Keeper->GetRelativeScale3D().X;
    Keeper->SetRelativeLocation(FVector(0,0,-25.*Unit*Bend));
    Keeper->SetRelativeRotation(FRotator(-24*Bend,70,0));
    Limbs[3]->SetStaticMesh(Drop>0?Limbs[2]->GetStaticMesh():HeldTool);
    LooseTool->SetVisibility(Drop>0);
    if(Drop>0)
    {
        const FVector Arm=FRotator(0,70,0).RotateVector(FVector(0,32,74))*Unit;
        const FRotator Spin(-92*Drop,70+47*Drop,0);
        const FVector Centre=LooseTool->GetStaticMesh()->GetBounds().Origin;
        const FVector Floor=FVector(-75,37,13)*Unit+FVector(0,0,SeedSporeBoard::SoilTop);
        FVector At=FMath::Lerp(Arm+FRotator(0,70,0).RotateVector(Centre)*Unit,Floor,Drop);
        At.Z+=Unit*26*sin(PI*Drop);
        LooseTool->SetRelativeTransform(FTransform(Spin,At-Spin.RotateVector(Centre)*Unit,FVector(Unit)));
    }
    for(int I=0;I<2;++I)
    {
        Limbs[I]->SetRelativeLocation(FVector(-16*Bend,I?16:-16,39+6*Bend));
        Limbs[I]->SetRelativeRotation(FRotator(-72*Bend,0,0));
        Limbs[I+2]->SetRelativeRotation(FRotator(57*Bend,0,I?8:-8));
    }
}
