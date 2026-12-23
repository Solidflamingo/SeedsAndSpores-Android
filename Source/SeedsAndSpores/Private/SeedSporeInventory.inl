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
            {
                const float X=IX,T=GardenY-272;
                const int Sheets=FMath::Max(1,FMath::Max((Stock.Num()+8)/9,(Goals.Num()+2)/3));
                int& P=PC->InventoryPage;
                P%=Sheets;
                Frame(X,T,554,262,C(TEXT("102e2b")),Brass);
                Hit(-1,X,T,554,262);
                Txt(FString::Printf(TEXT("Kept   %d"),Stock.Num()),X+17,T+16,160,Mint,1.18f);
                Rect(X+219,T+15,1,229,Brass);
                Txt(TEXT("Roll for"),X+237,T+16,139,Gold,1.18f);
                if(Sheets>1)
                {
                    const bool Down=Hit(66,X+405,T+3,144,55);
                    Frame(X+408,T+6,137,43,Down?C(TEXT("9c6032")):C(TEXT("286244")),Gold);
                    Txt(FString::Printf(TEXT("Next   %d of %d"),P+1,Sheets),X+413,T+17,127,Cream,1.f,true);
                }
                if(!Stock.Num()) Txt(TEXT("Keep a seed to see its recipes"),X+232,T+133,309,Dim,1.f,true);
                else if(!Goals.Num()) Txt(TEXT("No partial recipes"),X+232,T+133,309,Dim,1.f,true);
                const int FirstPlant=(P%FMath::Max(1,(Stock.Num()+8)/9))*9;
                for(int J=0;J<9;++J)
                {
                    const int N=FirstPlant+J;
                    const float U=X+15+66*(J%3),V=T+58+66*(J/3);
                    if(!Stock.IsValidIndex(N)){Round(U,V,59,59,10,Ink);continue;}
                    auto* Unit=Stock[N].Get();
                    const bool Down=Hit(200+N,U-3,V-3,65,65);
                    SeedTile(Unit->GetTowerId(),U,V,59,false,Down || Unit==Selected);
                    if(Ready.Contains(Unit)) Art(TEXT("Sparkle"),U+42,V-4,22,22);
                }
                auto Lineup=[&](const FSeedGoal& Goal,float U,float V,float D)
                {
                    auto Missing=Goal.Missing;
                    for(const auto& Part:Goal.Parts)
                    {
                        SeedTile(Part,U,V,D,Missing.RemoveSingle(Part)>0);
                        U+=D+7;
                    }
                };
                const int FirstGoal=(P%FMath::Max(1,(Goals.Num()+2)/3))*3;
                for(int J=0;J<3 && Goals.IsValidIndex(FirstGoal+J);++J)
                {
                    const auto& Goal=Goals[FirstGoal+J];
                    const float V=T+56+66*J;
                    const int Pick=80+J;
                    const bool Active=PC->GoalPage==Pick;
                    const bool Down=Hit(Pick,X+226,V,321,65);
                    Round(X+228,V,317,62,11,Active||Down?C(TEXT("38614b")):C(TEXT("1b413a")));
                    Lineup(Goal,X+234,V+6,50);
                    Art(TEXT("Arrow"),X+459,V+18,25,25);
                    Portrait(Goal.Product,X+484,V+1,59);
                    if(Goal.Missing.Num()==1) Art(TEXT("Sparkle"),X+522,V,19,19);
                    if(!Active) continue;
                    const float U=X+563;
                    Frame(U,T,338,262,Ink,Gold);
                    Hit(Pick,U,T,338,262);
                    Portrait(Goal.Product,U+10,T+7,62);
                    Txt(M->GetTowerDisplayName(Goal.Product),U+78,T+13,246,Gold,1.2f);
                    ASeedSporeDefenseGameMode::FWeapon PreviewWeapon{};
                    ASeedSporeTower::FStats ResultStats{};
                    M->ReadWeapon(Goal.Product,PreviewWeapon);
                    Txt(Describe(Goal.Product,PreviewWeapon,ResultStats),U+78,T+41,246,Mint,.99f);
                    auto Missing=Goal.Missing;
                    for(int K=0;K<Goal.Parts.Num();++K)
                    {
                        const auto& Part=Goal.Parts[K];
                        const bool Absent=Missing.RemoveSingle(Part)>0;
                        const float RowT=T+73+46*K;
                        SeedTile(Part,U+15,RowT,40,Absent);
                        Txt(M->GetTowerDisplayName(Part),U+63,RowT+9,188,Absent?Cream:Mint,.98f);
                        Txt(Absent?TEXT("Need"):TEXT("Kept"),U+252,RowT+9,74,Absent?Gold:Mint,.91f,true);
                    }
                }
            }
        }
    }
