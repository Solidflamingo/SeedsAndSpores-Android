// Editor-only headless games. Use production rolls, economy, pathfinder and 60 Hz combat.
// Skip controller cutscenes, HUD, and the delays between waves.
int32 Series=0;
if(FParse::Value(FCommandLine::Get(),TEXT("GardenSeries="),Series))
{
    int32 Variant=0,Offset=0;
    FParse::Value(FCommandLine::Get(),TEXT("SeriesMode="),Variant);
    FParse::Value(FCommandLine::Get(),TEXT("SeriesOffset="),Offset);
    for(int Trial=0;Trial<FMath::Clamp(Series,1,32);++Trial)
    {
        const bool Race=Variant==2;
        if(Race)StartGardenRace();else StartGarden(Variant==1?EGardenTier::Medium:EGardenTier::Easy);
        ResetRun();
        QuickGuide=false;
        FMath::RandInit(21100+Trial+Offset);
        const auto Hub=SidewinderCrossing();
        const bool Snake=(Trial+Offset)%2==0;
        TArray<FVector> Sites;
        // Crossing walls with alternating end gaps. Compare against a plain column layout.
        if(Snake)
            for(int LineIndex=0;LineIndex<10;++LineIndex)
                for(int K=0;K<11;++K)
                {
                    const int DY=LineIndex<5?LineIndex*2-4:(LineIndex-5)*2-4;
                    const int DX=(LineIndex%2?K-6:5-K)-(LineIndex<5?0:12);
                    Sites.Add(Hub+FVector(DX,DY,0)*SeedSporeBoard::Cell);
                }
        for(int Col=0;Col<30;++Col)
        {
            const int DX=(Col%2?1:-1)*(Col/2+1);
            for(int Row=0;Row<19;++Row)
            {
                const int DY=(Col%4<2?Row-6:12-Row);
                if(Snake && (Col/2)%2!=0)continue;
                Sites.Add(Hub+FVector(DX,DY,0)*SeedSporeBoard::Cell);
            }
        }
        const bool Stress=FParse::Param(FCommandLine::Get(),TEXT("AfterLoss")) || (Trial<2 && FParse::Param(FCommandLine::Get(),TEXT("ProbeTail")));
        int Pos=0,FirstLoss=0,Pairs=0,Specials=0,Improved=0;
        for(int Play=0;Play<65 && !bGameOver && (CurrentWaveNumber<(Race?40:50) || PendingTest!=INDEX_NONE);++Play)
        {
            if(!WaveReady)
            {
                if(GetQualityUpgradeCost()>0 && Gold>=GetQualityUpgradeCost())UpgradeGemQuality();
                while(RollsLeft>0 && Pos<Sites.Num())TryPlaceTower({},Sites[Pos++]);
                if(RollsLeft || Draft.Num()!=5)break;
                ASeedSporeTower* Best=nullptr;
                int BestScore=-100,Merge=0;
                for(auto Candidate:Draft)if(auto* P=Candidate.Get())
                {
                    FString Output;
                    const int Eq=CanMerge(P,4,Output)?4:CanMerge(P,2,Output)?2:0;
                    const int Score=P->GrowthTier()*4+Eq*2+(!MatchingRecipes(P).IsEmpty()?15:0);
                    if(Score>BestScore){Best=P;BestScore=Score;Merge=Eq;}
                }
                if(!Best)break;
                if(!MatchingRecipes(Best).IsEmpty() && Combine(Best))++Specials;
                if(!WaveReady && Merge && TryMergePlacedTowers(Best,Merge))++Pairs;
                if(!WaveReady)Keep(Best);
                if(QualityLevel>=4)
                    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
                        if(It->IsHybrid() && TryUpgradePlacedTower(*It,0)){++Improved;break;}
            }
            const bool IsSink=PendingTest!=INDEX_NONE;
            const int BeforeLives=Lives;
            BeginDefense();
            IntroLeft=0;
            for(int Batch=0;Batch<4000 && !bGameOver && !bIntermission;++Batch)
            {
                if(BankLeft>0){BankLeft=0;FinishWaveIfReady();break;}
                CombatBatch(.5f/PlaySpeed());
            }
            UE_LOG(LogTemp,Display,TEXT("Series row=%d wave=%d sink=%d lives=%d lost=%d gold=%d tier=%d path=%d"),Trial,CurrentWaveNumber,int(IsSink),Lives,BeforeLives-Lives,Gold,QualityLevel,Ground.Num());
            if(bGameOver && !bWon)
            {
                if(!FirstLoss)FirstLoss=CurrentWaveNumber;
                if(Stress && CurrentWaveNumber<(Race?40:50))
                {
                    // Post-defeat probes discard survivors. No kill rewards or wave bonus.
                    for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It)It->Destroy();
                    ActiveCreeps=CreepsToSpawn=0;
                    bGameOver=false;Lives=25;ReturningBossHP=0;
                    PrepareRound();
                }
            }
            if(!bIntermission && !bGameOver){UE_LOG(LogTemp,Error,TEXT("Series exceeded wave time limit"));break;}
        }
        UE_LOG(LogTemp,Display,TEXT("Series result=%d race=%d maze=%d wave=%d cleared=%d lives=%d damage=%.0f firstLoss=%d pairs=%d specials=%d upgrades=%d mode=%d"),Trial+Offset,int(Race),int(Snake),CurrentWaveNumber,ClearedWaves,Lives,double(RunDamage),FirstLoss,Pairs,Specials,Improved,Variant);
    }
    FPlatformMisc::RequestExit(false);
    return;
}
