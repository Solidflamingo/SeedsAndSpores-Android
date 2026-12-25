#include "SeedSporeDefenseActors.h"
#include "SeedSporeBoard.h"
#include "SeedSporeDefenseGameMode.h"
#include "SeedSporeDataSubsystem.h"
#include "Dom/JsonObject.h"
#include "EngineUtils.h"

namespace
{
float SpellField(const FJsonObject* Record,const TCHAR* FieldName,int Rank,float Default=0)
{
    if(!Record) return Default;
    double Value=0;
    if(Rank>1 && Record->TryGetNumberField(FString::Printf(TEXT("%s_%d"),FieldName,Rank),Value)) return float(Value);
    return Record->TryGetNumberField(FieldName,Value)?float(Value):Default;
}
}

void ASeedSporeTower::UpdateRank()
{
    const int Rank=FMath::Min(10,Kills/10);
    if(LastRank==Rank) return;
    LastRank=Rank;
    auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    const auto* Data=Mode?Mode->GetReferenceData():nullptr;
    if(!Data) return;
    if(BurnId==TEXT("A00H") || BurnId==TEXT("A015") || BurnId==TEXT("A075"))
    {
        auto* A=Data->FindAbilityOverride(BurnId);
        BurnPerSecond=SpellField(A,TEXT("Eim1"),Rank+1,10)/FMath::Max(.05f,SpellField(A,TEXT("adur"),Rank+1,.25f));
    }
    if(TowerId==TEXT("n00F") && Auras.Num())
        Auras[0].Damage=SpellField(Data->FindAbilityOverride(TEXT("A076")),TEXT("Cac1"),Rank+1,.1f);
    if(TowerId==TEXT("h02U") && Criticals.Num())
        Criticals[0].Scale=SpellField(Data->FindAbilityOverride(TEXT("A019")),TEXT("Ocr2"),Rank+1,10);
}

void ASeedSporeTower::Mark(const FString& Effect,FVector Point,FLinearColor Tint,float Radius)
{
    EffectAge=0;
    EffectText=Effect;
    EffectColor=Tint;
    EffectCenter=Point;
    EffectRadius=Radius*SeedSporeBoard::ModelScale;
    Arcs.Reset();
}

void ASeedSporeTower::SpellDamage(ASeedSporeCreep* Victim,float Power,FName Area)
{
    auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    if(Mode && IsValid(Victim) && Victim->IsAlive())
    {
        const float Amount=Mode->CalculateTowerDamage(Power,TEXT("spells"),Victim->GetArmorType(),Victim->GetArmor());
        if(!Area.IsNone())Victim->RecordArea(this,Area,Amount);
        Victim->ReceiveHit(Amount,this);
    }
}

// v7.9 attack events, script lines 9793 to 10918. One mutually exclusive roll per shot.
void ASeedSporeTower::Trigger(ASeedSporeCreep* Target,int Roll)
{
    if(!IsValid(Target) || !Target->IsAlive()) return;
    auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    auto* Data=Mode?Mode->GetReferenceData():nullptr;
    if(!Data) return;
    const int Rank=1+FMath::Min(10,Kills/10);
    const auto At=Target->GetActorLocation();
    const auto Green=FLinearColor(.45f,1.f,.17f);
    const auto Amber=FLinearColor(1.f,.7f,.12f);
    auto Grant=[&](int Amount)
    {
        Mode->AwardCombatGold(Amount);
        Mark(FString::Printf(TEXT("+%d gold"),Amount),GetActorLocation(),Amber,85);
    };
    if(TowerId==TEXT("n005"))
    {
        const auto* A=Data->FindAbilityOverride(TEXT("A02V"));
        Target->FlameOwner=this;
        Target->FlameLeft=SpellField(A,TEXT("adur"),1,5);
        Target->FlamePower=SpellField(A,TEXT("Nic2"),1,500);
        Target->FlameRadius=SpellField(A,TEXT("Nic3"),1,750);
        SpellDamage(Target,SpellField(A,TEXT("Nic1"),1,350)*++Target->FlameCount);
    }
    else if(TowerId==TEXT("n001") && Roll<=20)
    {
        Haste=SpellField(Data->FindAbilityOverride(TEXT("A03O")),TEXT("adur"),1,5);
        Mark(TEXT("Haste"),GetActorLocation(),Green,95);
    }
    else if((TowerId==TEXT("h01N") || TowerId==TEXT("h02V")) && Roll==1 && Target->CanHold())
    {
        Target->Slow(0,1.5f,this);
        Mark(TEXT("Rooted"),At,Green,66);
    }
    else if(TowerId==TEXT("h035"))
    {
        if(Roll==1) Grant(Mode->GetCurrentWave()/2);
        if(Roll==2 && Target->CanHold())
        {
            Target->Slow(0,Target->UnitCode==TEXT("h02S") || Target->UnitCode==TEXT("h02T")?1.f:2.f,this);
            Mark(TEXT("Stunned"),At,Amber,65);
        }
    }
    else if((TowerId==TEXT("h040") || TowerId==TEXT("h041")) && Roll<=20 && Mana>=5)
    {
        Mana-=5;
        Cast(TowerId==TEXT("h040")?TEXT("A03J"):TEXT("A03N"),Target,1);
    }
    else if(TowerId==TEXT("h02U") && Roll<=10) Cast(TEXT("A07A"),Target,Rank);
    else if(TowerId==TEXT("n008")) Cast(TEXT("A05N"),Target,Rank);
    else if(TowerId==TEXT("n009"))
    {
        static const TCHAR* Spells[]={TEXT("A05R"),TEXT("A05S"),TEXT("A05Q"),TEXT("A05U"),TEXT("A05T")};
        if(Roll<=25) Cast(Spells[(Roll-1)/5],Target,1);
        else if(Roll<=30) Grant(3);
    }
    else if(TowerId==TEXT("n00A"))
    {
        if(Roll<=5) Cast(TEXT("A05Z"),Target,Rank);
        else if(Roll<=13) Cast(TEXT("A05Y"),Target,Rank);
        else if(Roll<=18) Cast(TEXT("A05X"),Target,Rank);
        else if(Roll<=25) Cast(TEXT("A05W"),Target,Rank);
        else if(Roll<=30) Cast(TEXT("A060"),Target,Rank);
        else if(Roll<=35) Grant(5+Kills/10);
        else if(Roll<=40) Cast(TEXT("A062"),Target,Rank);
        else if(Roll<=45) Cast(TEXT("A063"),Target,Rank);
    }
}

void ASeedSporeTower::Cast(const FString& Id,ASeedSporeCreep* Target,int Level)
{
    const auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    const auto* Data=Mode?Mode->GetReferenceData():nullptr;
    const auto* Spell=Data?Data->FindAbilityOverride(Id):nullptr;
    if(!Spell || !IsValid(Target) || !Target->IsAlive()) return;
    const auto Base=Spell->GetStringField(TEXT("base"));
    auto Stat=[&](const TCHAR* Key,float Fallback=0.f){return SpellField(Spell,Key,Level,Fallback);};
    const float Cost=Stat(TEXT("amcs"));
    if(Mana<Cost) return;
    const FVector Here=GetActorLocation(), At=Target->GetActorLocation();
    const bool Line=Base==TEXT("AUcs") || Base==TEXT("AOsh");
    if(Line && Target->IsFlying()) return;
    Mana-=Cost;
    const FLinearColor Blue(.12f,.8f,1), Violet(.8f,.4f,1), Gold(1,.65f,.12f);
    if(Base==TEXT("ACfa"))
    {
        Target->ReduceArmor(-Stat(TEXT("Ufa2")),Stat(TEXT("adur")),false,this);
        Mark(TEXT("Armor break"),At,Violet,75);
        return;
    }
    if(Base==TEXT("AEsh"))
    {
        const float Seconds=Stat(TEXT("adur")),Interval=FMath::Max(.1f,Stat(TEXT("Esh4"),2));
        if(Target->VenomLeft<=0 || Target->VenomPower<=Stat(TEXT("Esh1")))
        {
            if(Target->VenomLeft<=0) Target->VenomTick=Interval;
            Target->VenomLeft=Seconds;
            Target->VenomInterval=Interval;
            Target->VenomOwner=this;
            Target->VenomPower=Stat(TEXT("Esh1"));
            Target->Slow(1-Stat(TEXT("Esh2")),Seconds,this);
        }
        SpellDamage(Target,Stat(TEXT("Esh5")));
        Mark(TEXT("Venom"),At,FLinearColor(.5f,1,.12f),58);
        return;
    }
    const bool Frost=Base==TEXT("AUfn"), Fork=Base==TEXT("ANfl"), Fan=Base==TEXT("AEfk");
    const FVector Center=(Frost||Fork)?At:Here;
    const float Radius=Fork?Stat(TEXT("Ucs4"),600):Stat(TEXT("aare"),Frost?200:350);
    const auto Ray=(At-Here).GetSafeNormal2D();
    const float Width=Line?Stat(TEXT("aare"),125):0.f;
    const float Reach=Line?Stat(TEXT("aran"),800):Radius;
    const float Power=Stat(Fork?TEXT("Ocl1"):Frost?TEXT("Ufn1"):Fan?TEXT("Efk1"):Line?
        (Base==TEXT("AOsh")?TEXT("Osh1"):TEXT("Ucs1")):TEXT("Htc1"));
    Mark(Fork?TEXT("Lightning"):Frost?TEXT("Frost"):Fan?TEXT("Thorns"):Line?TEXT("Shockwave"):TEXT("Quake"),
        Center,Fork?Violet:Frost?Blue:Gold,(Fork||Line)?0.f:Radius);
    if(Line) Arcs.Add(Here+Ray*Reach*SeedSporeBoard::ModelScale);
    TArray<ASeedSporeCreep*,TInlineAllocator<16>> Victims;
    for(TActorIterator<ASeedSporeCreep> It(GetWorld());It;++It)
    {
        if(!It->IsAlive()) continue;
        const FVector Delta=(It->GetActorLocation()-Center)/SeedSporeBoard::ModelScale;
        if(Line)
        {
            const float Along=FVector::DotProduct(Delta,Ray);
            if(It->IsFlying() || Along<0 || Along>Reach || (Delta-Ray*Along).SizeSquared2D()>Width*Width) continue;
        }
        else if(Delta.SizeSquared2D()>FMath::Square(Radius)) continue;
        Victims.Add(*It);
    }
    Victims.Sort([Center](const ASeedSporeCreep& A,const ASeedSporeCreep& B){
        return FVector::DistSquared2D(A.GetActorLocation(),Center)<FVector::DistSquared2D(B.GetActorLocation(),Center);
    });
    if(int32 I=Victims.IndexOfByKey(Target); I>0) Victims.Swap(0,I);
    float Budget=Fan?Stat(TEXT("Efk2"),MAX_flt):Line?Stat(TEXT("Osh2"),MAX_flt):MAX_flt;
    int Remaining=Fork?int32(Stat(TEXT("Ocl2"),9)):MAX_int32;
    for(auto* Enemy:Victims)
    {
        if(!IsValid(Enemy) || !Enemy->IsAlive()) continue;
        if(Remaining--<=0 || Budget<=0) break;
        if(Fork) Arcs.Add(Enemy->GetActorLocation());
        if(Frost) Enemy->Slow(.8f,Stat(TEXT("adur"),4),this);
        if(Base==TEXT("AHtc")) Enemy->Slow(.5f,Stat(TEXT("adur"),3),this);
        const float Hit=FMath::Min(Budget,Power+(Frost && Enemy==Target?Stat(TEXT("Ufn2")):0.f));
        Budget-=Hit;
        PetalPulse=Enemy->AreaFlash=.32f;
        PetalHue=Enemy->AreaHue=Frost?Blue:Fork?Violet:Fan?FLinearColor(.43f,1.f,.12f):Gold;
        SpellDamage(Enemy,Hit,Fork?TEXT("Lightning"):Frost?TEXT("Frost"):Fan?TEXT("Thorns"):Line?TEXT("Shockwave"):TEXT("Quake"));
    }
}

ASeedSporeTower::FStats ASeedSporeTower::CombatStats(bool SignalAura) const
{
    // Inspection may happen between combat steps, including after a move.
    TArray<ASeedSporeTower*,TInlineAllocator<16>> Sources;
    for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
        if(!It->Auras.IsEmpty())Sources.Add(*It);
    return StatsFromSources(SignalAura,Sources);
}

ASeedSporeTower::FStats ASeedSporeTower::StatsFromSources(bool SignalAura,TConstArrayView<ASeedSporeTower*> Sources) const
{
    FStats S;
    const auto* Mode=GetWorld()->GetAuthGameMode<ASeedSporeDefenseGameMode>();
    const int Wave=Mode?FMath::Min(Mode->GetFinalWave(),Mode->GetCurrentWave()+int(Mode->InBuildPhase())):1;
    for(auto* It:Sources)
    {
        if(!IsValid(It) || (Mode && Mode->Draft.Contains(It) && It!=this)) continue;
        const float Dist=SeedSporeBoard::CombatDistanceSquared(GetActorLocation(),It->GetActorLocation());
        for(const auto& Aura:It->Auras)
        {
            if(Dist>FMath::Square(Aura.Radius)) continue;
            if(SignalAura && (Aura.Speed>0 || Aura.Damage>0))
            {
                It->PetalPulse=.30f;
                It->PetalHue=Aura.Speed>0?FLinearColor(.26f,1.f,.5f):FLinearColor(1.f,.65f,.15f);
            }
            if(Aura.Speed>S.Speed){S.Speed=Aura.Speed;S.SpeedSource=It;}
            if(Aura.Damage>S.Boost){S.Boost=Aura.Damage;S.DamageSource=It;}
        }
    }
    S.SpeedAura=S.Speed;
    S.DamageAura=S.Boost;
    S.HasteLeft=Haste;
    S.Speed+=Haste>0?1.f:0.f;
    S.Boost+=.1f*(PlantLevel()-1);
    S.Interval=Cooldown/(1.f+S.Speed);
    S.BaseLow=Damage+(DamageSides>0?DamageDice:0);
    S.BaseHigh=Damage+DamageSides*DamageDice;
    S.Low=S.BaseLow*(1.f+S.Boost);
    S.High=S.BaseHigh*(1.f+S.Boost);
    if(TowerId==TEXT("n002") || TowerId==TEXT("n003") || TowerId==TEXT("n00C"))
    {
        S.Speed=S.Boost=0;
        if(TowerId==TEXT("n002")) {S.Interval=3.52f; S.Low=S.High=160+20*Kills;}
        else if(TowerId==TEXT("n003")) {S.Interval=5.02f; S.Low=50*Wave+5*Kills; S.High=50*Wave+120*Kills;}
        else {S.Interval=1.f; S.Low=S.High=10*Kills+20*Wave;}
    }
    if(TowerId==TEXT("n008")) {S.Interval=.3f; S.Speed=0;}
    S.Type=AttackType;
    if(S.Type.Len()) S.Type[0]=FChar::ToUpper(S.Type[0]);
    const bool Air=Targets.Contains(TEXT("air")),Ground=Targets.Contains(TEXT("ground"));
    S.Target=Air==Ground?TEXT("Attacks ground + air"):Air?TEXT("Attacks air"):TEXT("Attacks ground");
    if(!bAttackEnabled)
    {
        S.Speed=S.Boost=0;
        S.Interval=0;
        S.Low=S.High=BurnPerSecond;
        S.Type.Reset();
        S.Target=BurnPerSecond>0?TEXT("Area burn"):TEXT("Support");
    }
    if(S.Speed<=0){S.SpeedSource=nullptr;S.SpeedAura=S.HasteLeft=0;}
    if(S.Boost<=0)
    {
        S.DamageSource=nullptr;
        S.DamageAura=0;
        // A weapon's natural damage roll is not a level bonus.
        S.BaseLow=S.Low;
        S.BaseHigh=S.High;
        if(bAttackEnabled)
        {
            if(TowerId==TEXT("n002"))S.BaseLow=S.BaseHigh=160.f;
            if(TowerId==TEXT("n003"))S.BaseLow=S.BaseHigh=50.f*Wave;
            if(TowerId==TEXT("n00C"))S.BaseLow=S.BaseHigh=20.f*Wave;
        }
    }
    if(S.Interval>0)S.BaseRate=1.f/(S.Interval*(1.f+S.Speed));
    return S;
}

FString ASeedSporeTower::Signature(const FString& Id)
{
    static const TMap<FString,FString> Info={
        {TEXT("h01N"),TEXT("12.5% chance to trap for 1.5s")},
        {TEXT("h02V"),TEXT("12.5% chance to trap for 1.5s")},
        {TEXT("h035"),TEXT("1% chance for gold    1% chance to stun for up to 2s")},
        {TEXT("h040"),TEXT("20% chance of frost blast    Deals 250 damage at the centre")},
        {TEXT("h041"),TEXT("20% chance of frost blast    Deals 350 damage at the centre")},
        {TEXT("h02U"),TEXT("10% chance to shock up to 9 bugs")},
        {TEXT("n001"),TEXT("Slows bugs by 15%    20% chance to fire twice as fast for 5s")},
        {TEXT("n002"),TEXT("Stops bugs for 1.5s    +20 damage per kill")},
        {TEXT("n003"),TEXT("Stops bugs for 2.5s    Removes 12 armour")},
        {TEXT("n00C"),TEXT("Damage grows by 10 per kill and 20 per wave")},
        {TEXT("n005"),TEXT("Each hit burns more    Burning bugs explode on death")},
        {TEXT("n008"),TEXT("Poisons bugs every 2s for 20s")},
        {TEXT("n009"),TEXT("25% chance to cast a random spell    5% chance to earn 3 gold")},
        {TEXT("n00A"),TEXT("40% chance to cast a random spell    5% chance to earn gold")},
        {TEXT("n000"),TEXT("Range of 130 on land and 850 in the air")}
    };
    return Info.FindRef(Id);
}

FString ASeedSporeTower::TraitText() const
{
    TArray<FString> Parts;
    FString Unique=Signature(TowerId);
    if(!Unique.IsEmpty()) Parts.Add(Unique);
    if(PoisonRate>0) Parts.Add(FString::Printf(TEXT("Poison deals %g damage per second"),PoisonRate));
    if(SlowSeconds>0 && TowerId!=TEXT("n001")) Parts.Add(FString::Printf(TEXT("Slows bugs by %.0f%%"),(1-SlowFactor)*100));
    if(BurnPerSecond>0) Parts.Add(FString::Printf(TEXT("Burns bugs for %g damage per second"),BurnPerSecond));
    if(Splash>0 && !bSpore) Parts.Add(FString::Printf(TEXT("Hits all bugs within %g of impact"),Splash));
    for(auto Crit:Criticals)
        if(Crit.Scale>1) Parts.Add(FString::Printf(TEXT("%g%% chance of %gx damage"),Crit.Chance,Crit.Scale));
    if(MaxTargets>1) Parts.Add(MaxTargets==MAX_int32?FString(TEXT("Hits all bugs in range")):FString::Printf(TEXT("Hits %d bugs"),MaxTargets));
    if(ArmorPenalty>0) Parts.Add(FString::Printf(TEXT("Removes %g armour"),ArmorPenalty));
    float DamageAura=0,SpeedAura=0,ArmorAura=0,SlowAura=0;
    for(const auto& A:Auras)
    {
        DamageAura=FMath::Max(DamageAura,A.Damage);
        SpeedAura=FMath::Max(SpeedAura,A.Speed);
        ArmorAura=FMath::Max(ArmorAura,A.Armor);
        SlowAura=FMath::Max(SlowAura,A.Slow);
    }
    if(DamageAura) Parts.Add(FString::Printf(TEXT("Nearby allies deal %.0f%% more damage"),100*DamageAura));
    if(SpeedAura) Parts.Add(FString::Printf(TEXT("Nearby allies attack %.0f%% faster"),100*SpeedAura));
    if(ArmorAura) Parts.Add(FString::Printf(TEXT("Nearby bugs lose %g armour"),ArmorAura));
    if(SlowAura) Parts.Add(FString::Printf(TEXT("Slows nearby bugs by %.0f%%"),100*SlowAura));
    if(!Parts.Num()) return bSpore?TEXT("Bugs can walk over this spore"):TEXT("");
    return FString::Join(Parts,TEXT("    "));
}

