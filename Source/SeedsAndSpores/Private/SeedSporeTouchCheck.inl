    if(FParse::Param(FCommandLine::Get(),TEXT("GardenTouchCheck")))
    {
        auto* Panel=CastChecked<ASeedSporeDefenseHUD>(GetHUD());
        auto* Cam=CastChecked<ASeedSporeDefensePawn>(GetPawn());
        int32 W,H;
        GetViewportSize(W,H);
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenCardCheck")))
        {
            static const TCHAR* Cases[]={TEXT("h004"),TEXT("h00Y"),TEXT("h00W"),TEXT("h005"),TEXT("h03X"),TEXT("h02O"),TEXT("h04Y"),TEXT("n000"),TEXT("n003"),TEXT("n00E"),TEXT("n005"),TEXT("h02U")};
            if(CaptureTime<.31f)return;
            const int Index=CaptureStage/2;
            if(Index>=int(UE_ARRAY_COUNT(Cases)))
            {
                if(CaptureStage==2*UE_ARRAY_COUNT(Cases)){ClickCommand(17,{});CaptureTime=0;++CaptureStage;}
                else if(!PendingUpgrade.IsEmpty() && CaptureStage==2*UE_ARRAY_COUNT(Cases)+1)Shot(TEXT("CardUpgrade"));
                else FPlatformMisc::RequestExit(false);
                return;
            }
            const FString Id=Cases[Index];
            if(CaptureStage%2==0)
            {
                if(!Index)M->AwardCombatGold(8000);
                if(SelectedWorldTower.IsValid())SelectedWorldTower->Destroy();
                const auto Site=SeedSporeBoard::Snap(Cam->GetFocus());
                auto* Unit=GetWorld()->SpawnActor<ASeedSporeTower>(Site,FRotator::ZeroRotator);
                if(!Unit || !M->SetReviewPlant(Unit,Id)){UE_LOG(LogTemp,Error,TEXT("Card setup failed %s"),*Id);FPlatformMisc::RequestExit(false);return;}
                SelectedWorldTower=Unit;
                CallSeed(Unit);
                M->RunDamage+=Index==0?8:Index==1?175:Index==2?12345:2345678;
                ++CaptureStage;CaptureTime=0;
            }
            else Shot(*(TEXT("Card_")+Id));
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenPotCheck")))
        {
            if(CaptureTime<1.1f)return;
            if(CaptureStage==0)
            {
                Cam->Zoom(SeedSporeBoard::MaxViewWidth/Cam->GetViewWidth());
                Cam->LookAtPoint(M->GardenBounds.GetCenter());
                ++CaptureStage;
                CaptureTime=0;
            }
            else if(CaptureStage==1){Shot(TEXT("PotWide"));}
            else if(CaptureStage==2){bBuilding=true;CaptureTime=0;++CaptureStage;}
            else if(CaptureStage==3)Shot(TEXT("PotGrid"));
            else if(CaptureStage==4){bBuilding=false;M->AwardCombatGold(100);ClickCommand(2,{});CaptureTime=0;++CaptureStage;}
            else if(CaptureStage==5)Shot(TEXT("PotOdds"));
            else if(CaptureStage==6)
            {
                bBuilding=true;
                BadSite=SeedSporeBoard::Snap(Cam->GetFocus()+FVector(SeedSporeBoard::Cell*3,0,0));
                SiteError=TEXT("Keep a path through every hut.");
                SiteErrorUntil=GetWorld()->GetTimeSeconds()+1.8;
                Shot(TEXT("PotBlocked"));
            }
            else if(CaptureStage==8){ClickCommand(75,{});CaptureTime=0;++CaptureStage;}
            else if(CaptureStage==9)Shot(TEXT("PotBadge"));
            else if(CaptureStage==10)
            {
                ShopOpen=false;
                Cam->Zoom(36.*SeedSporeBoard::Cell/Cam->GetViewWidth());
                Cam->LookAtPoint(Cam->GetActorLocation());
                ++CaptureStage;CaptureTime=0;
            }
            else if(CaptureStage==11)Shot(TEXT("KeeperShadow"));
            else if(CaptureStage==12)
            {
                Panel->GuideCommand(36);
                ++CaptureStage;CaptureTime=0;
            }
            else if(CaptureStage==13)
            {
                const FVector2D At=RecipeWindow.GetCenter();
                TouchStartAt(ETouchIndex::Touch1,FVector(At,0));
                TouchEndAt(ETouchIndex::Touch1,FVector(At-FVector2D(0,67*12*RecipeScale),0));
                ++CaptureStage;CaptureTime=0;
            }
            else if(CaptureStage==14)
            {
                if(Panel->WavePage!=12){UE_LOG(LogTemp,Error,TEXT("Wave scrolling mismatch %d"),Panel->WavePage);}
                Panel->GuideCommand(192);
                Shot(TEXT("BookDrag"));
            }
            else if(CaptureStage==7)
            {
                bBuilding=false;
                M->HeartDelta=-1;
                M->HeartChangedAt=GetWorld()->GetTimeSeconds();
                Shot(TEXT("PotLeak"));
            }
            else if(CaptureStage>=15 && CaptureStage<23)
            {
                if(CaptureStage==15)Panel->GuideCommand(31);
                const int Corner=(CaptureStage-15)/2;
                if(CaptureStage%2)
                {
                    Cam->Zoom(SeedSporeBoard::MaxViewWidth/Cam->GetViewWidth());
                    Cam->LookAtPoint(FVector(Corner&1?M->GardenBounds.Max.X:M->GardenBounds.Min.X,
                                             Corner&2?M->GardenBounds.Max.Y:M->GardenBounds.Min.Y,10));
                    CaptureTime=0;
                    ++CaptureStage;
                }
                else Shot(*FString::Printf(TEXT("DiningEdge%d"),Corner));
            }
            else FPlatformMisc::RequestExit(false);
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenFenceCheck")))
        {
            if(CaptureTime<.8f)return;
            if(CaptureStage==0 || CaptureStage==2)
            {
                const double Step=SeedSporeBoard::Cell;
                FVector At=SeedSporeBoard::Snap(M->GetActiveRoute()[0])+FVector(4,2,0)*Step;
                if(CaptureStage==2)At=FVector(0,SeedSporeBoard::Snap(M->GardenBounds.Max).Y-2*Step,SeedSporeBoard::SoilZ);
                Cam->Zoom(16.*Step/Cam->GetViewWidth());
                Cam->LookAtPoint(At);
                bBuilding=true;
                ++CaptureStage;
                CaptureTime=0;
            }
            else if(CaptureStage==1)Shot(TEXT("CavernGrid"));
            else if(CaptureStage==3)Shot(TEXT("SouthGrid"));
            else FPlatformMisc::RequestExit(false);
            return;
        }
        auto Touch=[&](ETouchIndex::Type Index,ETouchType::Type Kind,FVector P)
        {
            auto* Client=GetWorld()->GetGameViewport();
            Client->InputTouch(Client->Viewport,FTouchId(FInputDeviceId::CreateFromInternalId(0),Index),Kind,FVector2D(P),Kind==ETouchType::Ended?0.f:1.f,FPlatformTime::Cycles64());
        };
        auto Down=[&](ETouchIndex::Type I,FVector P){Touch(I,ETouchType::Began,P);};
        auto Up=[&](ETouchIndex::Type I,FVector P){Touch(I,ETouchType::Ended,P);};
        auto Tap=[&](FVector P){Down(ETouchIndex::Touch1,P); Up(ETouchIndex::Touch1,P+FVector(2,1,0));};
        auto Press=[&](int32 Cmd)
        {
            for(int y=10;y<H;y+=10)
                for(int x=10;x<W;x+=10)
                    if(Panel->CommandAt(FVector2D(x,y))==Cmd){Tap(FVector(x,y,0));return true;}
            return false;
        };
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenEdgeCheck")))
        {
            if(CaptureTime<.55f)return;
            if(CaptureStage==0)
            {
                Cam->Zoom(17.*SeedSporeBoard::Cell/Cam->GetViewWidth());
                Cam->LookAtPoint(M->GardenBounds.GetCenter());
                bBuilding=true;
                ++CaptureStage;CaptureTime=0;
            }
            else if(CaptureStage==1)
            {
                // The fixed Sidewinder huts and HUD can occupy an edge. Pick a legal
                // pixel before tapping, then require the exact snapped site on the first try.
                for(int Edge=0;Edge<4;++Edge)
                {
                    bool Found=false;
                    for(int J=0;J<25 && !Found;++J)
                    {
                        const double T=.5+(J%2?1.:-1.)*((J+1)/2)*.032;
                        const FVector2D Point=Edge<2?FVector2D(Edge?W-15:15,H*T):FVector2D(W*T,Edge==2?6:H-6);
                        FVector Soil;
                        if(Panel->CommandAt(Point)!=0 || !ScreenGround(Point,Soil))continue;
                        const auto Expected=SeedSporeBoard::Snap(Soil);
                        FString Why;
                        if(!M->CanPlaceTower({},Expected,Why))continue;
                        Found=true;
                        Down(ETouchIndex::Touch1,FVector(Point,0));
                        Up(ETouchIndex::Touch1,FVector(Point,0));
                        UE_LOG(LogTemp,Display,TEXT("Edge tap %d %s order %d"),Edge,*Point.ToString(),Orders.Contains(Expected));
                        if(!Orders.Contains(Expected))UE_LOG(LogTemp,Error,TEXT("Edge tap failed %s"),*SiteError);
                        ResetPlan();
                    }
                    if(!Found)UE_LOG(LogTemp,Error,TEXT("No accessible candidate on edge %d"),Edge);
                }
                bBuilding=false;
                Panel->GuideCommand(31);
                Panel->GuideCommand(34);
                ++CaptureStage;CaptureTime=0;
            }
            else if(CaptureStage==2){Panel->GuideCommand(50);++CaptureStage;CaptureTime=0;}
            else if(CaptureStage==3)Shot(TEXT("GuideBlueberry"));
            else if(CaptureStage==4){Panel->GuideCommand(49);++CaptureStage;CaptureTime=0;}
            else if(CaptureStage==5)Shot(TEXT("GuideLily"));
            else FPlatformMisc::RequestExit(false);
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenPinsCheck")))
        {
            if(CaptureTime<.42f)return;
            if(CaptureStage==0)
            {
                ToggleInventory();
                for(int J=0;J<M->GetReferenceData()->GetRecipeCount() && PinnedRecipes.Num()<MaxPins;++J)
                {
                    const auto* Record=M->GetReferenceData()->GetRecipeRecord(J);
                    if(Record->GetStringField(TEXT("category"))!=TEXT("Special gem"))continue;
                    PreviewRecipe=J;
                    ClickCommand(187,{});
                }
                const auto Pins=PinnedRecipes;
                PreviewRecipe=999;
                ClickCommand(187,{});
                if(Pins.Num()!=MaxPins || Pins!=PinnedRecipes)UE_LOG(LogTemp,Error,TEXT("Pin limit failed"));
                ToggleInventory();
                ToggleInventory();
                ++CaptureStage;
                CaptureTime=0;
            }
            else if(CaptureStage==1)Shot(TEXT("ThreeRecipes"));
            else if(CaptureStage==2){ToggleInventory();++CaptureStage;CaptureTime=0;}
            else if(CaptureStage==3)Shot(TEXT("ThreePins"));
            else
            {
                ToggleInventory();
                PreviewRecipe=FirstPin();
                ClickCommand(187,{});
                if(PinnedRecipes.Num()!=MaxPins-1 || PinnedRecipes.Contains(PreviewRecipe))UE_LOG(LogTemp,Error,TEXT("Unpin failed"));
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("GardenCombinedMove")))
        {
            if(CaptureTime<.48f)return;
            const auto Origin=M->GetActiveRoute()[1]+FVector(5,5,0)*SeedSporeBoard::Cell;
            const FVector Target=Origin+FVector(1,0,0)*SeedSporeBoard::Cell;
            if(CaptureStage==0)
            {
                M->AwardCombatGold(30);
                auto* Hybrid=GetWorld()->SpawnActor<ASeedSporeTower>(Origin,FRotator::ZeroRotator);
                for(const auto& Key:M->GetReferenceData()->GetTowerIds())
                    if(!M->GetUpgradeTargets(Key).IsEmpty() && M->SetReviewPlant(Hybrid,Key) && Hybrid->IsHybrid())break;
                SelectedWorldTower=Hybrid;
                int N=0;
                for(const TCHAR* Id:{TEXT("n000"),TEXT("n001"),TEXT("n002"),TEXT("n003"),TEXT("n004"),TEXT("n005"),
                    TEXT("n008"),TEXT("n009"),TEXT("n00A"),TEXT("n00C"),TEXT("n00E"),TEXT("n00F")})
                {
                    const FVector P=Origin+FVector(N%6-3,N/6-2,0)*SeedSporeBoard::Cell;
                    auto* Spore=GetWorld()->SpawnActor<ASeedSporeTower>(P,FRotator::ZeroRotator);
                    if(!M->SetReviewPlant(Spore,Id) || !Spore->IsSpore())UE_LOG(LogTemp,Error,TEXT("Spore setup failed"));
                    ++N;
                }
                Cam->LookAtPoint(Origin-FVector(0,SeedSporeBoard::Cell,0));
                Cam->Zoom(10*SeedSporeBoard::Cell/Cam->GetViewWidth());
                CaptureStage=1;
            }
            else if(CaptureStage==1)Shot(TEXT("MovePlantReady"));
            else if(CaptureStage==2)
            {
                bool Upgrade=false;
                for(int y=10;y<H;y+=8)for(int x=10;x<W;x+=8)Upgrade|=Panel->CommandAt(FVector2D(x,y))==17;
                if(!Upgrade || !Press(63) || !bRelocating)UE_LOG(LogTemp,Error,TEXT("Combined move command unavailable"));
                ++CaptureStage;
            }
            else if(CaptureStage==3)
            {
                FVector2D Aim;
                ProjectWorldLocationToScreen(Target,Aim,true);
                Tap(FVector(Aim,0));
                ++CaptureStage;
            }
            else if(CaptureStage==4)
            {
                if(!SelectedWorldTower.IsValid() || FVector::Dist2D(SelectedWorldTower->GetActorLocation(),Target)>1. || M->GetGold()!=25)
                    {UE_LOG(LogTemp,Error,TEXT("Combined move failed %s"),*Feedback);}
                else UE_LOG(LogTemp,Display,TEXT("Combined move verified %s"),*SelectedWorldTower->GetTowerId());
                bBuilding=true;
                ++CaptureStage;
            }
            else if(CaptureStage==5)Shot(TEXT("MovedSporeGrid"));
            else FPlatformMisc::RequestExit(false);
            CaptureTime=0;
            return;
        }
        if(CaptureTime>60)
        {
            UE_LOG(LogTemp,Error,TEXT("GardenCheck touch timeout stage=%d rolls=%d"),CaptureStage,M->GetRollsLeft());
            FPlatformMisc::RequestExit(false);
        }
        if(CaptureStage==0 && CaptureTime>1.8)
        {
            double Error=0;
            for(double Inset:{0.,68.,96.})
                for(double Fraction:{.05,.25,.5,.75,.95})
                {
                    const FVector2D View(W,H),Origin(Inset,0),Size(3120-Inset,1440);
                    const FVector2D Ref(8*FMath::FloorToInt(Size.X/8.),1440);
                    const FVector2D Target(W*Fraction,H*.5);
                    const FVector2D Event=((Target/View)*Size+Origin)*(View-FVector2D(1,1))/Ref;
                    Error=FMath::Max(Error,(GardenSurface::Local(Event,View,Ref,Origin,Size)-Target).Size());
                }
            UE_LOG(LogTemp,Display,TEXT("GardenCheck inset mapping maxError=%.3f"),Error);
            CheckAnchor=FVector2D(Cam->GetActorLocation());
            Tap(FVector(W*.71,H*.58,0));
            CaptureStage=32;CaptureTime=0;
        }
        else if(CaptureStage==32 && CaptureTime>.55)
        {
            UE_LOG(LogTemp,Display,TEXT("GardenCheck automated keeper=%d"),(CheckAnchor-FVector2D(Cam->GetActorLocation())).Size()<1. && !Press(74));
            Shot(TEXT("MobileKeeper"));
        }
        else if(CaptureStage==33 && CaptureTime>.45 && Press(1))
        {
            FVector P(W*.5,H*.46,0),Q(W*.36,H*.46,0),R(W*.65,H*.46,0);
            const auto Start=Cam->GetFocus(),Here=Cam->GetActorLocation();
            const float Initial=Cam->GetViewWidth();
            Down(ETouchIndex::Touch1,P);
            Touch(ETouchIndex::Touch1,ETouchType::Moved,Q);
            Up(ETouchIndex::Touch1,Q);
            const bool Pan=!Cam->GetFocus().Equals(Start,1.);
            Down(ETouchIndex::Touch1,P);
            Down(ETouchIndex::Touch2,R);
            Touch(ETouchIndex::Touch1,ETouchType::Moved,Q);
            Up(ETouchIndex::Touch2,R);
            Up(ETouchIndex::Touch1,Q);
            UE_LOG(LogTemp,Display,TEXT("GardenCheck touch pan=%d zoom=%d safe=%d"),Pan,Cam->GetViewWidth()<Initial,bBuilding && Orders.IsEmpty() && M->GetRollsLeft()==5);
            UE_LOG(LogTemp,Display,TEXT("GardenCheck independent=%d"),Here==Cam->GetActorLocation() && Orders.IsEmpty());
            Cam->Zoom(Initial/Cam->GetViewWidth());
            Cam->LookAtPoint(Start);
            CaptureStage=0;
            Shot(TEXT("MobileBuild"));
        }
        else if(CaptureStage==1 && CaptureTime>.45)
        {
            int EdgeTests=0,Misses=0;
            const FVector Center=SeedSporeBoard::Snap(Cam->GetFocus());
            for(int X=-2;X<=2;++X)
                for(double Offset:{-63.,0.,63.})
                {
                    FVector2D Pixel;
                    FVector Hit;
                    const FVector Site=Center+FVector(X*SeedSporeBoard::Cell,0,0);
                    ++EdgeTests;
                    if(!ProjectWorldLocationToScreen(Site+FVector(Offset,0,0),Pixel,true) ||
                       !ScreenGround(Pixel,Hit) || !SeedSporeBoard::Snap(Hit).Equals(Site,.001)) ++Misses;
                }
            for(const FVector2D Edge:{FVector2D(6,H*.41),FVector2D(W-6,H*.41),
                FVector2D(W*.54,4),FVector2D(W*.54,H-4),FVector2D(W-H*.26,H*.41)})
            {
                FVector GroundEdge;
                FVector2D PixelBack;
                ++EdgeTests;
                if(Panel->CommandAt(Edge)!=0 || !ScreenGround(Edge,GroundEdge) ||
                   !ProjectWorldLocationToScreen(GroundEdge,PixelBack,true) || (PixelBack-Edge).Size()>1.)
                    ++Misses;
            }
            if(Misses)UE_LOG(LogTemp,Error,TEXT("GardenCheck inaccessible edge taps %d"),Misses);
            UE_LOG(LogTemp,Display,TEXT("GardenCheck tile edge checks=%d misses=%d"),EdgeTests,Misses);
            ProjectWorldLocationToScreen(M->GetActiveRoute()[1],CheckAnchor,true);
            Press(64);
            CaptureStage=16;CaptureTime=0;
        }
        else if(CaptureStage==16 && CaptureTime>.35)
        {
            if(!InventoryOpen)UE_LOG(LogTemp,Error,TEXT("Garden failed to open"));
            Press(64);ClickCommand(75,{});CaptureStage=17;CaptureTime=0;
        }
        else if(CaptureStage==17 && CaptureTime>.35)
        {
            if(!ShopOpen)UE_LOG(LogTemp,Error,TEXT("Seed odds failed to open"));
            Press(76);CaptureStage=18;CaptureTime=0;
        }
        else if(CaptureStage==18 && CaptureTime>.35)
        {
            if(InventoryOpen || ShopOpen)UE_LOG(LogTemp,Error,TEXT("Seed odds did not return to board"));
            M->AwardCombatGold(20);CaptureStage=19;CaptureTime=0;
        }
        else if(CaptureStage==19 && CaptureTime>.35)
        {
            Press(2);CaptureStage=20;CaptureTime=0;
        }
        else if(CaptureStage==20 && CaptureTime>.35)
        {
            if(M->GetQualityLevel()!=1)UE_LOG(LogTemp,Error,TEXT("Upgrade failed to change odds"));
            Shot(TEXT("MobileShop"));
        }
        else if(CaptureStage==21 && CaptureTime>.35)
        {
            const int Gold=M->GetGold();
            Press(25);
            UE_LOG(LogTemp,Display,TEXT("GardenCheck shop=%d"),Gold-M->GetGold()==10 && ShopSuccess);
            CaptureStage=22;CaptureTime=0;
        }
        else if((CaptureStage==22 || CaptureStage==24) && CaptureTime>.3 && Orders.IsEmpty() && M->GetRollsLeft())
        {
            for(int y=4;y<=9 && Orders.IsEmpty();++y)
                for(int x=5;x<=16 && Orders.IsEmpty();++x)
                {
                    const FVector P(W*x/20.,H*y/14.,0);
                    FVector GroundPoint;
                    FString SiteProblem;
                    if(Panel->CommandAt(FVector2D(P))==0 && ScreenGround(FVector2D(P),GroundPoint) &&
                       M->CanPlaceTower({},SeedSporeBoard::Snap(GroundPoint),SiteProblem) &&
                       FVector::Dist2D(GroundPoint,Cam->GetActorLocation())>105)
                        Tap(P);
                }
            if(CaptureStage==22 && !Orders.IsEmpty())
            {
                CaptureStage=23;
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/MobilePlantOrder.png")),true,false);
            }
            CaptureTime=0;
        }
        else if(CaptureStage==23 && PlantTime>PlantDuration*.4f)
        {
            FVector2D Target;
            ProjectWorldLocationToScreen(Orders[0],Target,true);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots/FieldGuide/MobilePour.png")),true,false);
            Tap(FVector(Target,0));
            UE_LOG(LogTemp,Display,TEXT("GardenCheck canceled=%d"),Orders.IsEmpty() && M->GetRollsLeft()==5);
            CaptureStage=24;CaptureTime=0;
        }
        else if(CaptureStage==24 && !Orders.Num() && !M->GetRollsLeft()) CaptureStage=2;
        else if(CaptureStage==2 && M->GetRollsLeft()==0 && CaptureTime>1)
        {
            FVector2D After;
            ProjectWorldLocationToScreen(M->GetActiveRoute()[1],After,true);
            UE_LOG(LogTemp,Display,TEXT("GardenCheck rendered drift=%.2f pixels"),(After-CheckAnchor).Size());
            Shot(TEXT("MobileDraft"));
        }
        else if(CaptureStage==3 && CaptureTime>.6)
        {
            const bool Recipe=FParse::Param(FCommandLine::Get(),TEXT("GardenRecipe"));
            const bool Ok=Press(Recipe?9:6);
            UE_LOG(LogTemp,Display,TEXT("GardenCheck special=%d accepted=%d"),Recipe,Ok);
            if(Ok) ++CaptureStage;
        }
        else if(CaptureStage==4 && CaptureTime>1.6 && Press(64)) ++CaptureStage;
        else if(CaptureStage==5 && CaptureTime>2.2) Shot(TEXT("MobileInventory"));
        else if(CaptureStage==6 && CaptureTime>.45 && Press(200))
        {
            // Inspect now stays in Garden. Close explicitly before testing world actions.
            UE_LOG(LogTemp,Display,TEXT("GardenCheck inspect stays open=%d"),InventoryOpen && SelectedWorldTower.IsValid());
            CaptureStage=26;CaptureTime=0;
        }
        else if(CaptureStage==26 && CaptureTime>.45 && Press(64))
        {
            CaptureStage=7;CaptureTime=0;
        }
        else if(CaptureStage==7 && CaptureTime>1.1) Shot(TEXT("MobileSelected"));
        else if(CaptureStage==8 && CaptureTime>.5)
        {
            UE_LOG(LogTemp,Display,TEXT("GardenCheck touch selected=%d wave=%d"),SelectedWorldTower.IsValid(),M->GetCurrentWave());
            if(FParse::Param(FCommandLine::Get(),TEXT("GardenRunCheck")))
            {
                if(M->WaveReady)ClickCommand(96,{});
                CheckAnchor=FVector2D(Cam->GetActorLocation());
                CaptureStage=40;CaptureTime=0;
                return;
            }
            Press(60);Press(60);
            CaptureStage=9;CaptureTime=0;
        }
        else if(CaptureStage==40 && CaptureTime>1.4)
        {
            if(M->InBuildPhase())UE_LOG(LogTemp,Error,TEXT("Keeper test requires combat"));
            Tap(FVector(.67*W,.63*H,0));
            CaptureStage=41;CaptureTime=0;
        }
        else if(CaptureStage==41 && CaptureTime>.28)
        {
            if((CheckAnchor-FVector2D(Cam->GetActorLocation())).Size()<100.)
                {UE_LOG(LogTemp,Error,TEXT("GardenCheck keeper failed to run"));}
            else UE_LOG(LogTemp,Display,TEXT("GardenCheck keeper running"));
            Shot(TEXT("MobileRun"));
        }
        else if(CaptureStage==42 && CaptureTime>.6)FPlatformMisc::RequestExit(false);
        else if(CaptureStage==9 && M->InBuildPhase())
        {
            UE_LOG(LogTemp,Display,TEXT("GardenCheck next wave speed=%d"),M->CombatSpeed);
            Shot(TEXT("MobileNextRound"));
        }
        else if(CaptureStage==10 && CaptureTime>.4)
        {
            if(!Press(63)) return;
            Shot(TEXT("MobileMove"));
        }
        else if(CaptureStage==11 && CaptureTime>.65)
        {
            if(!bRelocating || !Press(63))return;
            CaptureStage=27;CaptureTime=0;
        }
        else if(CaptureStage==27 && CaptureTime>.4)
        {
            if(M->Rocks.Num() && M->Rocks[0].IsValid())
            {
                FVector2D Pixel;
                ProjectWorldLocationToScreen(M->Rocks[0]->GetActorLocation(),Pixel,true);
                Tap(FVector(Pixel,0));
            }
            CaptureStage=12;CaptureTime=0;
        }
        else if(CaptureStage==12 && CaptureTime>.4)
        {
            if(!SelectedRock.IsValid() || !Press(61))return;
            ++CaptureStage;
        }
        else if(CaptureStage==13 && CaptureTime>3)
        {
            UE_LOG(LogTemp,Display,TEXT("GardenCheck remaining rocks=%d"),M->Rocks.Num());
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
