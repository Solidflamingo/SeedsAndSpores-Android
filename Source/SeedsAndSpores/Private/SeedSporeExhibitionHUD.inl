auto DrawExhibition=[&]()
{
    const bool Opening=PC->TourTime>=0;
    const float Age=Opening?PC->TourTime:PC->FinaleTime;
    const float Left=-SafeOrigin.X/S, Top=-SafeOrigin.Y/S;
    Buttons.Reset();
    Hit(-1,Left,Top,ShadeWidth,ShadeHeight);
    const float Fade=Opening?1.f-FMath::SmoothStep(0.f,.42f,Age):
        FMath::SmoothStep(.0f,.65f,Age)*(1.f-FMath::SmoothStep(1.f,1.6f,Age));
    if(Fade>0)Rect(Left,Top,ShadeWidth,ShadeHeight,Ink.CopyWithNewOpacity(Fade));
    if(!Opening && Age<1.6f)
    {
        Txt(TEXT("You did it, Gardener!"),0,H*.5f-31,W,Gold.CopyWithNewOpacity(Fade),2.5f,true);
        return;
    }
    const float Foot=H-120;
    // Feather the caption into the scene without borders or overlapping strips.
    TArray<FCanvasUVTri> Shade;
    Shade.Reserve(12);
    auto TintAt=[&](float U){return Ink.CopyWithNewOpacity(.92f*FMath::SmoothStep(0.f,.83f,U));};
    for(int J=0;J<6;++J)
    {
        const float U=J/6.f,V=(J+1)/6.f;
        const float A0=(Foot-64+U*184)*S,A1=(Foot-64+V*184)*S;
        FCanvasUVTri A{},B{};
        A.V0_Pos={Left*S,A0}; A.V1_Pos={(Left+ShadeWidth)*S,A0}; A.V2_Pos={Left*S,A1};
        B.V0_Pos=A.V2_Pos; B.V1_Pos=A.V1_Pos; B.V2_Pos={(Left+ShadeWidth)*S,A1};
        A.V0_Color=A.V1_Color=B.V1_Color=TintAt(U);
        A.V2_Color=B.V0_Color=B.V2_Color=TintAt(V);
        Shade.Add(A); Shade.Add(B);
    }
    FCanvasTileItem WhiteTile(FVector2D::ZeroVector,FVector2D(1,1),FLinearColor::White);
    FCanvasTriangleItem Gradient(Shade,WhiteTile.Texture);
    Gradient.BlendMode=SE_BLEND_Translucent;
    Canvas->DrawItem(Gradient);
#include "SeedSporeFirstRollHUD.inl"
    const float Span=W-316;
    Txt(Opening?TEXT("Welcome to Seeds and Spores TD!"):TEXT("There's so much to learn!"),
        38,Foot+15,Span,Gold,2.05f);
    Txt(Opening?TEXT("Plant seeds and combine them into powerful plants to protect your grove!"):
        TEXT("The best way to learn is to play. See you in the garden, and good luck!"),38,Foot+66,Span,Cream,1.44f);
    const float BX=W-246,BY=Foot+23;
    const bool Over=PC->TourFade<0.f && PC->MenuReturnFade<0.f && Hit(Opening?97+PC->TourPage:2703,BX,BY,219,72);
    LeafKey(3,BX,BY,219,72,Over);
    ButtonText(Opening?TEXT("Next"):TEXT("Main menu"),BX+5,BY+20,209,Ink,Opening?1.64f:1.35f,true);
    if(PC->MenuReturnFade>=0.f)Rect(Left,Top,ShadeWidth,ShadeHeight,FLinearColor::Black.CopyWithNewOpacity(FMath::SmoothStep(0.f,.62f,PC->MenuReturnFade)));
    if(PC->TourFade>=0.f)Rect(Left,Top,ShadeWidth,ShadeHeight,Ink.CopyWithNewOpacity(FMath::SmoothStep(0.f,.32f,PC->TourFade)));
};
DrawExhibition();
