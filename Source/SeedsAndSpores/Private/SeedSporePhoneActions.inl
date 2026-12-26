    constexpr float PlantWidth=244.f*.92f, PlantHeight=106.f*.92f;
    if(PC->bRelocating && !GuideOpen && Selected)
    {
        const float CancelX=W-22-PlantWidth,CancelY=GardenY+GardenHeight-PlantHeight;
        const bool Pressed=Hit(63,CancelX,CancelY,PlantWidth,PlantHeight);
        LeafKey(8,CancelX,CancelY,PlantWidth,PlantHeight,Pressed);
        ButtonText(TEXT("Cancel"),CancelX+12,CancelY+PlantHeight*.5f-16,PlantWidth-24,Cream,1.78f,true);
    }
    else if(DraftSeed && !M->GetRollsLeft() && !PhoneActions.IsEmpty() && !GuideOpen)
    {
        const int Count=PhoneActions.Num();
        const float Start=Left+628+CardShift,End=W-20;
        const bool HasSpecial=PhoneActions.ContainsByPredicate([](const FPhoneAction& A){return A.Id==9;});
        const float Space=End-Start-16*(Count-1);
        const float Unit=FMath::Min(254.f,Space/(Count+(HasSpecial?.07f:0.f)));
        float NextX=Start;
        for(int I=0;I<Count;++I)
        {
            const auto& A=PhoneActions[I];
            const bool Keep=A.Id==6,Special=A.Id==9,Merge=A.Id==7 || A.Id==8;
            const bool Spore=Special && A.Picture.StartsWith(TEXT("n00"));
            const float Width=Unit*(Special?1.07f:1.f),X=NextX;
            NextX+=Width+16;
            const bool Hot=Hit(A.Id,X,GardenY+GardenHeight-105,Width,105);
            const bool GuidedCombine=LessonTarget==A.Id && (Merge || Special);
            if(GuidedCombine)
            {
                const FLinearColor Halo=Spore?SporeTint:Special?Lavender:Gold;
                MenuRound(X-10,Y-13,Width+20,123,27,Halo.CopyWithNewOpacity(.13f+.37f*LessonPulse));
                MenuRound(X-5,Y-9,Width+10,115,24,Halo.CopyWithNewOpacity(.42f+.55f*LessonPulse));
            }
            if(CoachDecision || GuidedCombine)LiftControl(X+Width*.5f,Y+48,GuidedCombine?.083f:.035f);
            ON_SCOPE_EXIT {if(CoachDecision || GuidedCombine)Canvas->Canvas->PopTransform();};
            const bool Held=PC->bContact[0] && !PC->bGesture && PC->TouchCommand==A.Id;
            const float T=GardenY+GardenHeight-105+(Held?4:Hot?-2:0);
            if(A.Id==30)
            {
                const bool Confirm=A.Bright && PC->LowerSeed.Get()==Selected && MotionClock<PC->LowerUntil;
                const auto Color=A.Bright?Gold:Dim;
                LeafKey(Confirm?1:A.Bright?6:7,X,T,Width,105,Hot);
                ButtonText(Confirm?TEXT("Confirm keep"):TEXT("Downgrade"),X+12,T+14,Width-24,A.Bright?Cream:Dim,1.24f,true);
                const float D=FMath::Min(48.f,Width*.30f);
                Portrait(A.Picture,X+9,T+68-D*.5f,D);
                ButtonText(SeedSporeGrades::Labels[Selected->GrowthTier()-1],X+D+9,T+43,Width-D-17,Color,1.f,true);
                ButtonText(A.Name,X+D+9,T+68,Width-D-17,Color,1.12f,true);
                continue;
            }
            if(Special)
            {
                MenuRound(X-7,T-6,Width+14,119,28,(Spore?SporeTint:OneShotPurple).CopyWithNewOpacity(.34f*DrawPulse));
                MenuRound(X-4,T-3,Width+8,113,26,Spore?SporeTint:OneShotPurple);
            }
            LeafKey(Spore?4:Special?5:Keep?3:Merge?4:6,X,T,Width,105,Hot||Held);
            if(Special)
            {
                Art(TEXT("Glint"),X-6,T+6,92,92,Lavender.CopyWithNewOpacity(.48f*DrawPulse));
                Motion(EFx::Leaves,{X+12,T+94},35,LoopFX);
            }
            const bool TextOnly=Special || Merge;
            const float D=FMath::Min(66.f,Width*.26f);
            if(Keep) Portrait(Selected->GetTowerId(),X+10,T+52-D*.5f,D);
            else if(!TextOnly) Art(*A.Picture,X+10,T+52-D*.5f,D,D);
            const float LabelX=TextOnly?X+13:X+D+15,SpanFX=TextOnly?Width-26:Width-D-29;
            if(Merge || Special)
            {
                FString Result=M->GetTowerDisplayName(A.Picture);
                if(Merge)
                {
                    const auto* EntryFX=M->GetReferenceData()->FindTowerRecord(A.Picture);
                    const int GradeFX=EntryFX?SeedSporeGrades::Keys.IndexOfByKey(EntryFX->GetStringField(TEXT("grade"))):INDEX_NONE;
                    if(GradeFX>=0)Result=SeedSporeGrades::Labels[GradeFX];
                }
                if(Merge && (A.Name.Len()>15 || Width<212))
                {
                    FString Verb,Number,Species,Tail;
                    A.Name.Split(TEXT(" "),&Verb,&Tail);
                    Tail.Split(TEXT(" "),&Number,&Species);
                    Species.RemoveFromStart(TEXT("Amethyst "));
                    ButtonText(Verb+TEXT(" ")+Number,LabelX,T+12,SpanFX,Cream,1.1f,true);
                    ButtonText(Species,LabelX,T+39,SpanFX,Cream,1.08f,true);
                    ButtonText(Result,LabelX,T+66,SpanFX,Gold,1.18f,true);
                    continue;
                }
                ButtonText(A.Name,LabelX,T+21,SpanFX,Spore?SporeTint:Special?Lavender:Cream,Special?1.52f:1.34f,true);
                ButtonText(Result,LabelX,T+58,SpanFX,Gold,Special?1.35f:1.27f,true);
            }
            else if(Keep)
            {
                ButtonText(TEXT("Keep"),LabelX,T+16,SpanFX,Ink,1.65f,true);
                ButtonText(SeedSporeGrades::Labels[FMath::Clamp(Selected->GrowthTier(),0,5)],LabelX,T+59,SpanFX,Ink,1.25f,true);
            }
            else ButtonText(A.Name,LabelX,T+35,SpanFX,Keep?Ink:Cream,Keep?1.55f:1.22f,true);
        }
    }
    else if(UseBar && PhoneActions.Num() && !GuideOpen && (Selected || Stone || PhoneActions.ContainsByPredicate([](const FPhoneAction& A){return A.Id==1;})))
    {
        auto Priority=[](int Id){return Id==63?0:Id==17?1:Id==18?2:Id==30?3:Id==9?4:Id==72?5:6;};
        PhoneActions.StableSort([&](const FPhoneAction& A,const FPhoneAction& B){return Priority(A.Id)<Priority(B.Id);});
        auto Span=[](int Id){return Id==9 || Id==1?217.f:Id==17?164.f:Id==63?106.f:128.f;};
        // Plant has its own fixed touch target even when inspecting a draft seed.
        const float PlantX=W-22-PlantWidth;
        const bool HasPlant=PhoneActions.ContainsByPredicate([](const FPhoneAction& A){return A.Id==1;});
        float Total=0;
        for(const auto& A:PhoneActions)if(A.Id!=1)Total+=Span(A.Id)+10;
        const float End=HasPlant?PlantX-4:W-(M->CanBeginDefense()?276.f:14.f);
        float X=Stone?Left+484+CardShift:Selected?Left+620+CardShift:End-Total;
        const float Factor=FMath::Clamp((End-X)/FMath::Max(1.f,Total),.1f,1.f);
        for(auto& A:PhoneActions)
        {
            const bool Big=A.Id==1 || A.Id==9;
            const float Width=A.Id==1?PlantWidth:Span(A.Id)*Factor,Height=PlantHeight;
            const float T=GardenY+GardenHeight-Height;
            if(A.Id==1)X=PlantX;
            const bool Breathe=A.Id==1 && !CoachPlant && !PC->IsBuilding() && !PC->ReducedMotion;
            if(Breathe)LiftControl(X+Width*.5f,T+Height*.5f,.029f);
            const bool Hot=Hit(A.Id,X,T,Width,Height);
            if(A.Id==1 && CoachPlant)
            {
                DimBoard();
                LiftControl(X+Width*.5f,T+Height*.5f,.06f);
            }
            const bool CoachUpgrade=A.Id==17 && LessonTarget==17;
            if(CoachUpgrade)LiftControl(X+Width*.5f,T+Height*.5f,.055f);
            if(A.Name==TEXT("Cancel"))LeafKey(8,X,T,Width,Height,Hot);
            else if(A.Id==17)
                LeafKey(3,X,T,Width,Height,Hot,1.f,FLinearColor(1.f,.81f,.48f));
            else if(A.Id==1)LeafKey(2,X,T,Width,Height,Hot,1.f,FLinearColor(1.62f,1.58f,.94f));
            else LeafKey(A.Id==9?5:A.Id==63?2:6,X,T,Width,Height,Hot);
            const float D=Big?49:FMath::Min(48.f,Width-8);
            if(A.Id==63)
            {
                ButtonText(A.Name,X+8,T+Height*.5f-14,Width-16,Cream,1.26f,true);
            }
            else if(A.Id==1)
            {
                ButtonText(A.Name,X+12,T+Height*.5f-16,Width-24,Gold,1.78f,true);
                if(CoachPlant || Breathe)Canvas->Canvas->PopTransform();
                continue;
            }
            else if(A.Id==9)
            {
                ButtonText(A.Name,X+9,T+15,Width-18,Cream,1.38f,true);
                ButtonText(M->GetTowerDisplayName(A.Picture),X+9,T+53,Width-18,Gold,1.19f,true);
            }
            else if(A.Id==7 || A.Id==8)
            {
                ButtonText(A.Name,X+12,T+Height*.5f-16,Width-24,Gold,1.52f,true);
            }
            else
            {
                if(A.Id==17) Portrait(A.Picture,X+(Width-D)*.5f,T+8,D);
                else Art(A.Picture,X+(Width-D)*.5f,T+8,D,D);
                ButtonText(A.Name,X+11,T+D+11,Width-22,A.Id==17?Ink:Big?Gold:Cream,Big?1.52f:1.13f,true);
            }
            if(CoachUpgrade)Canvas->Canvas->PopTransform();
            X+=Width+10*Factor;
        }
    }
    else if(Mobile && PhoneActions.Num() && !GuideOpen)
    {
        const int Count=PhoneActions.Num();
        const int Main=PhoneActions.IndexOfByPredicate([](const FPhoneAction& A){return A.Id==1 || A.Id==6;});
        if(Main!=INDEX_NONE) PhoneActions.Swap(Main,Count-1);
        const float Right=Left+1268-(M->CanBeginDefense()?252.f:0.f);
        // The selected unit and recipe occupy the left and middle of the dock.
        const float Start=Left+(M->CanBeginDefense()?560:ShowUnit?997:785);
        const int Rows=Count>3 && Planting && ShowUnit?2:1;
        const int Cols=(Count+Rows-1)/Rows;
        const float Step=FMath::Min(Count==1?174.f:147.f,(Right-Start+9)/Cols);
        const float Width=Step-9;
        const float Height=Rows==1?86:55;
        const float Top=Y+(Rows==1?13:-9);
        Hit(-1,Right-Step*Cols,Top,Step*Cols,Rows*Height+5);
        for(int I=0;I<Count;++I)
        {
            const auto& A=PhoneActions[I];
            const int Row=I/Cols;
            const float X=Right-Width-Step*((Count-1-I)%Cols);
            const float BaseT=Top+Row*(Height+6);
            const bool Shop=A.Id==75,Keep=A.Id==6,Merge=A.Id==7 || A.Id==8;
            const bool Down=Hit(A.Id,X,BaseT,Width,Height);
            const bool Held=PC->bContact[0] && !PC->bGesture && PC->TouchCommand==A.Id;
            const float Spring=A.Id==PC->FlashCommand?FMath::Clamp(float((PC->FlashUntil-FPlatformTime::Seconds())/.19),0.f,1.f):0.f;
            const float T=BaseT+(Held?3.f:-3.f*FMath::Sin(PI*Spring));
            LeafKey(A.Id==17?5:Shop?1:Merge?5:Keep||A.Id==1?2:0,X,T,Width,Height,Down);
            if(A.Id==9)
            {
                ButtonText(A.Name,X+5,T+Height*.13f,Width-10,Cream,Rows==2?.94f:1.18f,true);
                ButtonText(M->GetTowerDisplayName(A.Picture),X+5,T+Height*.54f,Width-10,Gold,Rows==2?.84f:1.06f,true);
                continue;
            }
            if(Rows==2)
            {
                ButtonText(A.Name,X+6,T+17,Width-12,Cream,1.12f,true);
                continue;
            }
            if(Merge && Selected)
            {
                FString First,Species;
                A.Name.Split(TEXT(" "),&First,&Species);
                ButtonText(First,X+4,T+15,Width-8,Cream,1.19f,true);
                ButtonText(Species,X+4,T+43,Width-8,Gold,1.23f,true);
            }
            else
            {
                if(Keep && Selected) Icon(Selected,X+Width*.5f-23,T+6,46);
                else Art(Shop?TEXT("Gold"):A.Picture,X+Width*.5f-18,T+8,36,36);
                if(Shop || Keep)
                {
                    Motion(EFx::Leaves,{X+Width*.72f,T+19},33,LoopFX);
                }
                ButtonText(A.Name,X+7,T+(Keep?53:51),Width-14,Cream,Keep?1.52f:1.2f,true);
            }
        }
    }
