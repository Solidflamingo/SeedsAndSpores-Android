#include "SeedSporeLocalPlayer.h"
#include "SeedSporeDefensePawn.h"
#include "GameFramework/PlayerController.h"
#include "SceneView.h"

bool USeedSporeLocalPlayer::GetProjectionData(FViewport* Viewport, FSceneViewProjectionData& Data, int32 StereoViewIndex) const
{
    if(!Super::GetProjectionData(Viewport,Data,StereoViewIndex))return false;
    // Use the same scale on both axes. Square world tiles foreshorten with
    // the camera pitch, and touch deprojection uses the very same matrix.
    const auto* Pawn=PlayerController?Cast<ASeedSporeDefensePawn>(PlayerController->GetPawn()):nullptr;
    const auto Area=Data.GetConstrainedViewRect();
    if(Pawn && StereoViewIndex==INDEX_NONE && !Data.IsPerspectiveProjection() && Area.Height()>0)
    {
        const double Scale=2./Pawn->GetViewWidth();
        Data.ProjectionMatrix.M[0][0]=Scale;
        Data.ProjectionMatrix.M[1][1]=Scale*Area.Width()/Area.Height();
    }
    return true;
}
