// Same unit and face as the wave book, including test waves and Extreme overrides.

if(!GuideOpen && !PC->ShopOpen && !PC->InventoryOpen && !M->IsGameOver() && M->GetReferenceData())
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
            const double Pressure=Bug.Health*(1.+.06*FMath::Max(0.,double(Bug.Armor+Bonus)))*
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
        const float X=FMath::Clamp(float(Gate.X),62.f,W-62.f);
        const bool Below=Gate.Y<209;
        const float T=FMath::Clamp(float(Gate.Y)+(Below?19.f:-134.f),71.f,H-115.f);
        const float Y0=T+69,R=34+2*Pulse;
        const bool Over=Hit(2720,X-58,T,116,108);

        MenuRound(X-R-3,Y0-R-3,2*R+6,2*R+6,R+3,Over?Cream:Shade);
        MenuRound(X-R,Y0-R,2*R,2*R,R,Ink);
        Art(GatePortrait,X-R,Y0-R,2*R,2*R);
        MenuRound(X-52,T,104,31,14,Ink);
        Txt(Label,X-50,T+3,100,Shade,1.16f+.05f*Pulse,true);
        const float Tail=T+(Below?-3:110),Tip=Tail+(Below?-1:1)*(9+3*Pulse);
        for(int D:{-1,1}){Line({X+D*10,Tail},{X,Tip},Ink,9);Line({X+D*10,Tail},{X,Tip},Shade,5);}
    }
}
