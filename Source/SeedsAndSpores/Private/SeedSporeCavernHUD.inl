// Same unit and face as the wave book, including test waves and Extreme overrides.

if(M->IntroLeft<=0 && !GuideOpen && !PC->ShopOpen && !PC->InventoryOpen && !M->IsGameOver() && M->GetReferenceData())
{
    const auto Gate=Screen(SeedSporeBoard::Snap(M->GetActiveRoute()[0]));
    int WaveNo=0;
    bool Test=false;
    if(Gate.X>0 && Gate.X<W && Gate.Y>0 && Gate.Y<H)
    if(const auto* Record=M->CavernUnit(WaveNo,Test))
    {
        if(GateWave!=WaveNo || GateTest!=Test || GatePortrait.IsEmpty())
        {
            GateWave=WaveNo;
            GateTest=Test;
            const FSeedSporeBugStats Bug(*Record);
            float Bonus=0;
            M->GetReferenceData()->TryGetDifficultyArmorBonus(M->GetDifficultyName(),M->GetModeName(),WaveNo,Bonus);
            // Compare effective HP and speed against an ordinary wave at this stage.
            static const double Baseline[]={40,150,420,800,1450,2450,4000,6500,10500,16000,30000,50000,75000};
            const double Pressure=Bug.Health*M->EnemyHealthScale(Test,WaveNo)*(M->RaceBoss(WaveNo)?M->RaceHealth(WaveNo,int(M->GetReferenceData()->GetWaveRecord(WaveNo-1)->GetNumberField(TEXT("per_active_lane")))):1.f)*(1.+.06*FMath::Max(0.,double(Bug.Armor+Bonus)))*
                (Bug.MoveSpeed/300.)*(Record->GetBoolField(TEXT("flies"))?1.4:1.)/Baseline[FMath::Clamp((WaveNo-1)/4,0,12)];
            GateTier=Test || Pressure>=2.15?2:Pressure>=.87?1:0;
            static const struct {const TCHAR* Id;int Index;} Portraits[]={
    #include "SeedSporePestIds.inl"
            };
            const auto Code=Record->GetStringField(TEXT("id"));
            int Pic=0;
            for(const auto& Pair:Portraits)if(Code.Equals(Pair.Id,ESearchCase::CaseSensitive)){Pic=Pair.Index;break;}
            GatePortrait=Pic?FString::Printf(TEXT("PestFace%02d"),Pic):FString(TEXT("Bug"));
        }
        const int Difficulty=GateTier;
        const auto Shade=Difficulty==2?C(TEXT("ff9277")):Difficulty?Gold:Mint;
        const auto Label=Difficulty==2?TEXT("Hard"):Difficulty?TEXT("Medium"):TEXT("Easy");
        const float Pulse=PC->ReducedMotion?0.f:.5f+.5f*FMath::Sin(Now*3.5f);
        // Track the cave mouth even while panning. Never float the portrait over the path.
        const auto Mouth=Screen(M->GetActiveRoute()[0]-FVector(.94,.50,.42)*SeedSporeBoard::Cell);
        const float X=Mouth.X, Y0=Mouth.Y;
        const float R=FMath::Clamp(float(AxisX.Size()*SeedSporeBoard::Cell)*.33f,15.f,24.f)+Pulse;
        if(Y0<112 || Y0>H-18 || X<21 || X>W-21)return;
        const float T=Y0-R-29;
        const bool Over=Hit(2720,X-40,T,80,84);
        MenuRound(X-R-2,Y0-R-2,2*R+4,2*R+4,R+2,Over?Cream:Shade);
        MenuRound(X-R,Y0-R,2*R,2*R,R,Ink);
        Art(GatePortrait,X-R,Y0-R,2*R,2*R);
        MenuRound(X-38,T,76,25,12,Ink);
        Txt(Label,X-36,T+2,72,Shade,.98f+.04f*Pulse,true);
    }
}
