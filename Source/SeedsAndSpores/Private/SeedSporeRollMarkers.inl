// Keep recipe hints off the enamel. The symbols are depth-tested, non-interactive
// meshes in the world. Reuse components even when recipes overlap or change.
if(!GuideOpen && !PC->InventoryOpen && !PC->ShopOpen && !M->ExhibitionWave &&
   !M->IsGameOver() && !Gardener->IsHidden() && !PC->Fusing() && PC->TourTime<0)
{
    const double Tile=SeedSporeBoard::Cell;
    const double PixelSize=FMath::Clamp(Tile*AxisX.Size()*.29,14.,27.);
    auto ShowCue=[&](ASeedSporeTower* Plant,bool Spore,bool Bloom,bool Pair)
    {
        if(!Plant || Plant->IsHidden())return;
        const int Count=int(Spore)+int(Bloom)+int(Pair);
        if(!Count)return;
        const auto Base=Plant->GetActorLocation();
        const auto Root=Screen(Base);
        if(Root.X< -50 || Root.X>W+50 || Root.Y<0 || Root.Y>H+240)return;
        // Match the bar even when this seed is selected. Keep the enamel
        // and diamonds inside a separate, depth-tested outer band.
        if(!HaloPlane)HaloPlane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
        if(!RecipeHalo)RecipeHalo=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Gameplay/Garden/M_RecipeHalo.M_RecipeHalo"));
        if(HaloPlane && RecipeHalo)
        {
            auto* Halo=TakeMarker(HaloPlane.Get());
            auto* Glow=Cast<UMaterialInstanceDynamic>(Halo->GetMaterial(0));
            if(!Glow)Glow=Halo->CreateDynamicMaterialInstance(0,RecipeHalo.Get());
            const double Y=SeedSporeBoard::SoilTop/FMath::Tan(FMath::DegreesToRadians(SeedSporeBoard::CameraDownAngle));
            const double Diameter=Tile*(.01383+.00019*DrawPulse);
            Halo->SetWorldTransform(FTransform(FQuat::Identity,Base+FVector(0,Y,Tile*.104),FVector(Diameter,Diameter,1.)));
            // The highest-priority recipe gets the ring. Keep all matching
            // symbols above the crown for a seed that can be used twice.
            const auto Hue=Spore?SporeTint:Bloom?OneShotPurple:Gold;
            if(Glow)Glow->SetVectorParameterValue(TEXT("CueTint"),Hue*(6800.f+4100.f*DrawPulse));
        }
        if(Plant==Selected)return; // The selected seed has its own overhead arrow.
        const double Size=PixelSize*(Count>1?.87:Bloom?1.22:1.07);
        const double TimeFX=PC->ReducedMotion?0.:double(Now);
        const double Top=Plant->RollLift+Plant->CrownHeight()+Plant->CrownWidth()*.18*AxisY.Size()/AxisZ.Size();
        const double Height=Top+(.52*Size+2.+1.1*sin(TimeFX*3.4))/AxisZ.Size();
        FVector Anchor=Base+FVector(0,0,Height);
        // Stacked tiles can project the cue onto the seed in the row above.
        // Tuck it beside its own crown instead, keeping the pair together.
        {
            const auto Tip=Screen(Anchor);
            const auto& Nearby=M->Draft.Contains(Plant)?M->Draft:Ready;
            for(const auto& Other:Nearby)
            {
                if(!Other.IsValid() || Other.Get()==Plant)continue;
                const auto Foot=Screen(Other->GetActorLocation());
                if(FMath::Abs(Foot.X-Tip.X)>.45*Tile*AxisX.Size() || Foot.Y>=Root.Y)continue;
                if(Tip.Y>Foot.Y+.45*Tile*AxisY.Size() || Tip.Y<Foot.Y-Other->CrownHeight()*AxisZ.Size()-Size)continue;
                Anchor.X+=Tile*(Count>1?.34:.41);
                Anchor.Z=Base.Z+Height*.65;
                break;
            }
        }
        int Index=0;
        auto Place=[&](int Kind)
        {
            if(!MarkerMeshes.Num())
            {
                for(const TCHAR* Label:{TEXT("Spore"),TEXT("Bloom"),TEXT("Twins")})
                {
                    const auto Path=FString::Printf(TEXT("/Game/Art/Gameplay/BotanicalFX/SM_Roll%s.SM_Roll%s"),Label,Label);
                    MarkerMeshes.Add(LoadObject<UStaticMesh>(nullptr,*Path));
                }
            }
            auto* Asset=MarkerMeshes[Kind].Get();
            if(!Asset)return;
            auto* Marker=TakeMarker(Asset);
            // Rock the twins side to side so they never turn edge-on into one seed.
            const double Yaw=Kind==2?29.*sin(TimeFX*2.5):TimeFX*(Kind==0?74.:56.);
            const double Scale=Size*UnitPerPixel/(2.*Asset->GetBounds().BoxExtent.X);
            const double Offset=(Index++-.5*(Count-1))*Size*UnitPerPixel;
            const FQuat Spin=FRotator(0,Yaw,0).Quaternion();
            Marker->SetWorldTransform(FTransform(Spin,Anchor+FVector(Offset,0,0)-
                Spin.RotateVector(Asset->GetBounds().Origin*Scale),FVector(Scale)));
            Marker->SetVisibility(true);
        };
        if(Spore)Place(0);
        if(Bloom)Place(1);
        if(Pair)Place(2);
    };
    for(const auto& DraftSeed:M->Draft)
        if(auto* Seed=DraftSeed.Get())
            ShowCue(Seed,SporeSeeds.Contains(Seed),BloomSeeds.Contains(Seed),PairSeeds.Contains(Seed));
    for(const auto& Kept:Ready)
        if(auto* Plant=Kept.Get();Plant && !M->Draft.Contains(Plant))
            ShowCue(Plant,Plant->IsSpore(),!Plant->IsSpore(),false);
}
