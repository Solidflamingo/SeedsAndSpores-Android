    if(!GuideOpen && !M->IsGameOver())
    {
        const float IX=GardenX, IY=GardenY;
        if(Mobile)
        {
            const float BX=GardenX,BY=GardenY;
            const bool Hot=Hit(64,BX,BY,125,57);
            Frame(BX,BY,125,57,Hot?C(TEXT("946737")):PC->InventoryOpen?C(TEXT("276344")):Ink,Gold);
            Art(TEXT("Sprig"),BX+10,BY+14,28,28);
            Txt(PC->InventoryOpen?TEXT("Close"):TEXT("Garden"),BX+41,BY+18,74,Cream,1.08f,true);
        }
        else Button(64,PC->InventoryOpen?TEXT("Close    K"):TEXT("Garden    K"),IX,IY,133,PC->InventoryOpen);
        const bool CanAfford=M->GetQualityUpgradeCost()>0 && M->GetGold()>=M->GetQualityUpgradeCost();
        const bool ShopHover=Hit(75,GardenX,GardenY-66,125,55);
        Frame(GardenX,GardenY-66,125,55,ShopHover?C(TEXT("a7692a")):C(TEXT("653c24")),CanAfford?Gold:Brass);
        Art(TEXT("Gold"),GardenX+10,GardenY-53,29,29);
        Txt(TEXT("Shop"),GardenX+42,GardenY-50,69,Cream,1.11f,true);
        if(CanAfford) Spark(FVector2D(GardenX+114,GardenY-59),9,Gold);
        if(PC->InventoryOpen)
        {
            auto& Stock=PC->InventorySlots;
            Stock.Reset();
            for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
                if(!M->Draft.Contains(*It)) Stock.Add(*It);
            Stock.StableSort([](const auto& A,const auto& B)
            {
                if(A->IsSpore()!=B->IsSpore()) return !A->IsSpore();
                if(A->IsHybrid()!=B->IsHybrid()) return !A->IsHybrid();
                return A->GetBotanicalDisplayName()<B->GetBotanicalDisplayName();
            });
            const float X=W*.5f-561,T=H*.5f-284;
            Rect(-SafeOrigin.X/S,-SafeOrigin.Y/S,Canvas->SizeX/S,Canvas->SizeY/S,Ink.CopyWithNewOpacity(.8f));
            Hit(64,0,0,W,H);
            Hit(-1,X,T,1122,568);
            MenuRound(X,T,1122,568,28,Brass);
            MenuRound(X+3,T+3,1116,562,26,C(TEXT("102e2b")));
            Art(TEXT("Sprig"),X+26,T+17,39,39);
            Txt(TEXT("Your garden"),X+77,T+19,289,Gold,1.6f);
            Button(64,TEXT("Close"),X+967,T+16,126);
            Txt(TEXT("What to roll for"),X+459,T+18,254,Gold,1.45f);
            Txt(TEXT("Dim seeds are missing"),X+710,T+23,236,Dim,1.f);
            Rect(X+437,T+23,1,424,Brass);
            if(!Stock.Num())Txt(TEXT("Keep a seed to start your garden"),X+24,T+230,389,Mint,1.13f,true);
            if(!Goals.Num())Txt(TEXT("Partial recipes will appear here"),X+467,T+230,611,Dim,1.12f,true);
            const int Cols=Stock.Num()>56?10:8;
            const float Step=FMath::Min(50.f,385.f/FMath::Max(1,FMath::DivideAndRoundUp(Stock.Num(),Cols)));
            for(int N=0;N<Stock.Num();++N)
            {
                const float U=X+23+400.f/Cols*(N%Cols),V=T+74+Step*(N/Cols);
                auto* Unit=Stock[N].Get();
                const bool Down=Hit(200+N,U,V,400.f/Cols,Step);
                SeedTile(Unit->GetTowerId(),U+2,V+2,FMath::Min(400.f/Cols,Step)-5,false,Down||Selected==Unit);
                if(Ready.Contains(Unit))Spark(FVector2D(U+35,V+7),7,Gold);
            }
            for(int J=0;J<Goals.Num();++J)
            {
                const auto& Goal=Goals[J];
                const float U=X+455+323*(J%2),V=T+68+56*(J/2);
                const bool Down=Hit(80+J,U,V,316,54);
                MenuRound(U,V,316,52,12,Down||PC->GoalPage==80+J?C(TEXT("39684c")):C(TEXT("193e37")));
                auto Missing=Goal.Missing;
                float L=U+7;
                for(const auto& Part:Goal.Parts)
                {
                    SeedTile(Part,L,V+4,44,Missing.RemoveSingle(Part)>0);
                    L+=50;
                }
                Art(TEXT("Arrow"),U+212,V+13,26,26);
                Portrait(Goal.Product,U+252,V+1,50);
                if(Goal.Missing.Num()==1)Spark(FVector2D(U+299,V+9),7,Gold);
            }
            MenuRound(X+19,T+471,1084,79,17,Ink);
            if(Goals.IsValidIndex(PC->GoalPage-80))
            {
                const auto& Goal=Goals[PC->GoalPage-80];
                Portrait(Goal.Product,X+34,T+478,64);
                Txt(M->GetTowerDisplayName(Goal.Product),X+111,T+481,324,Gold,1.2f);
                ASeedSporeDefenseGameMode::FWeapon PreviewWeapon{};
                ASeedSporeTower::FStats ResultStats{};
                M->ReadWeapon(Goal.Product,PreviewWeapon);
                Txt(Describe(Goal.Product,PreviewWeapon,ResultStats),X+111,T+514,324,Mint,1.f);
                Txt(TEXT("Missing"),X+467,T+496,96,Dim,1.f);
                for(int J=0;J<Goal.Missing.Num();++J)
                {
                    const float L=X+565+174*J;
                    SeedTile(Goal.Missing[J],L+49,T+475,44);
                    Txt(M->GetTowerDisplayName(Goal.Missing[J]),L-8,T+522,160,Cream,.95f,true);
                }
            }
            else if(Selected && !M->Draft.Contains(Selected))
            {
                SeedTile(Selected->GetTowerId(),X+33,T+479,62);
                Txt(Selected->GetBotanicalDisplayName(),X+110,T+482,346,Gold,1.21f);
                Txt(Selected->TraitText(),X+110,T+515,346,Mint,1.f);
                Txt(FString::Printf(TEXT("%d kills"),Selected->GetKills()),X+505,T+495,137,Cream,1.18f);
                Txt(TEXT("Every 10 kills boosts attack power"),X+663,T+497,410,Mint,1.06f);
            }
            else Txt(TEXT("Select a plant or recipe for details"),X+45,T+495,1032,Cream,1.16f,true);
            return;
        }
    }
