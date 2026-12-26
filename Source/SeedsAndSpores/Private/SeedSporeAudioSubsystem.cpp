#include "SeedSporeAudioSubsystem.h"

#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"

namespace
{
    struct FAudioCueAsset
    {
        FName Name;
        const TCHAR* ObjectPath;
    };

    const FAudioCueAsset AudioCueAssets[] =
    {
        {TEXT("Music"), TEXT("/Game/Audio/Music/BrambleWaltz.BrambleWaltz")},
        {TEXT("GrovePeep"), TEXT("/Game/Audio/SFX/GrovePeep.GrovePeep")},
        {TEXT("GroveChick"), TEXT("/Game/Audio/SFX/GroveChick.GroveChick")},
        {TEXT("GroveDuck"), TEXT("/Game/Audio/SFX/GroveDuck.GroveDuck")},
        {TEXT("GrovePiglet"), TEXT("/Game/Audio/SFX/GrovePiglet.GrovePiglet")},
        {TEXT("GroveLamb"), TEXT("/Game/Audio/SFX/GroveLamb.GroveLamb")},
        {TEXT("GroveReturn"), TEXT("/Game/Audio/SFX/GroveReturn.GroveReturn")},
        {TEXT("GroveLeave"), TEXT("/Game/Audio/SFX/GroveLeave.GroveLeave")},
        {TEXT("CoinCatch"), TEXT("/Game/Audio/SFX/CoinCatch.CoinCatch")},
        {TEXT("GroveFinaleFX"), TEXT("/Game/Audio/SFX/GroveFinaleFX.GroveFinaleFX")},
        {TEXT("FlamingoHello"), TEXT("/Game/Audio/SFX/FlamingoHello.FlamingoHello")},
        {TEXT("LogoBloom"), TEXT("/Game/Audio/SFX/LogoBloom.LogoBloom")},
        {TEXT("HedgeBrush"), TEXT("/Game/Audio/SFX/HedgeBrush.HedgeBrush")},
        {TEXT("HedgeRise"), TEXT("/Game/Audio/SFX/HedgeRise.HedgeRise")},
        {TEXT("LuckyBloom"), TEXT("/Game/Audio/SFX/LuckyBloom.LuckyBloom")},
        {TEXT("PlantSurge"), TEXT("/Game/Audio/SFX/PlantSurge.PlantSurge")},
        {TEXT("RareBud"), TEXT("/Game/Audio/SFX/RareBud.RareBud")},
        {TEXT("WildFusion"), TEXT("/Game/Audio/SFX/WildFusion.WildFusion")},
        {TEXT("LeafJournal"), TEXT("/Game/Audio/SFX/LeafJournal.LeafJournal")},
        {TEXT("RecipeBud"), TEXT("/Game/Audio/SFX/RecipeBud.RecipeBud")},
        {TEXT("SeedPouch"), TEXT("/Game/Audio/SFX/SeedPouch.SeedPouch")},
        {TEXT("GrowthDew"), TEXT("/Game/Audio/SFX/GrowthDew.GrowthDew")},
        {TEXT("PullEpic"), TEXT("/Game/Audio/SFX/PullEpic.PullEpic")},
        {TEXT("PullMythic"), TEXT("/Game/Audio/SFX/PullMythic.PullMythic")},
        {TEXT("WavePress"), TEXT("/Game/Audio/SFX/WavePress.WavePress")},
        {TEXT("EpicSprout"), TEXT("/Game/Audio/SFX/EpicSprout.EpicSprout")},
        {TEXT("MythicBloom"), TEXT("/Game/Audio/SFX/MythicBloom.MythicBloom")},
        {TEXT("SpadeSlam"), TEXT("/Game/Audio/SFX/SpadeSlam.SpadeSlam")},
        {TEXT("SpadeWhip"), TEXT("/Game/Audio/SFX/SpadeWhip.SpadeWhip")},
        {TEXT("MouldRise"), TEXT("/Game/Audio/SFX/MouldRise.MouldRise")},
        {TEXT("SeedSurge"), TEXT("/Game/Audio/SFX/SeedSurge.SeedSurge")},
        {TEXT("PickAmethyst"), TEXT("/Game/Audio/SFX/PickAmethyst.PickAmethyst")},
        {TEXT("FuseAmethyst"), TEXT("/Game/Audio/SFX/FuseAmethyst.FuseAmethyst")},
        {TEXT("PickAquamarine"), TEXT("/Game/Audio/SFX/PickAquamarine.PickAquamarine")},
        {TEXT("FuseAquamarine"), TEXT("/Game/Audio/SFX/FuseAquamarine.FuseAquamarine")},
        {TEXT("PickDiamond"), TEXT("/Game/Audio/SFX/PickDiamond.PickDiamond")},
        {TEXT("FuseDiamond"), TEXT("/Game/Audio/SFX/FuseDiamond.FuseDiamond")},
        {TEXT("PickEmerald"), TEXT("/Game/Audio/SFX/PickEmerald.PickEmerald")},
        {TEXT("FuseEmerald"), TEXT("/Game/Audio/SFX/FuseEmerald.FuseEmerald")},
        {TEXT("PickOpal"), TEXT("/Game/Audio/SFX/PickOpal.PickOpal")},
        {TEXT("FuseOpal"), TEXT("/Game/Audio/SFX/FuseOpal.FuseOpal")},
        {TEXT("PickRuby"), TEXT("/Game/Audio/SFX/PickRuby.PickRuby")},
        {TEXT("FuseRuby"), TEXT("/Game/Audio/SFX/FuseRuby.FuseRuby")},
        {TEXT("PickSapphire"), TEXT("/Game/Audio/SFX/PickSapphire.PickSapphire")},
        {TEXT("FuseSapphire"), TEXT("/Game/Audio/SFX/FuseSapphire.FuseSapphire")},
        {TEXT("PickTopaz"), TEXT("/Game/Audio/SFX/PickTopaz.PickTopaz")},
        {TEXT("FuseTopaz"), TEXT("/Game/Audio/SFX/FuseTopaz.FuseTopaz")},
        {TEXT("SeedHappy"), TEXT("/Game/Audio/SFX/SeedHappy.SeedHappy")},
        {TEXT("GardenFlourish"), TEXT("/Game/Audio/SFX/GardenFlourish.GardenFlourish")},
        {TEXT("KeeperLeap"), TEXT("/Game/Audio/SFX/KeeperLeap.KeeperLeap")},
        {TEXT("KeeperTouchdown"), TEXT("/Game/Audio/SFX/KeeperTouchdown.KeeperTouchdown")},
        {TEXT("CanRain"), TEXT("/Game/Audio/SFX/CanRain.CanRain")},
        {TEXT("HeelPop"), TEXT("/Game/Audio/SFX/HeelPop.HeelPop")},
        {TEXT("ForgeStrike"), TEXT("/Game/Audio/SFX/ForgeStrike.ForgeStrike")},
        {TEXT("LeafFlick"), TEXT("/Game/Audio/SFX/LeafFlick.LeafFlick")},
        {TEXT("OrchardEnter"), TEXT("/Game/Audio/SFX/OrchardEnter.OrchardEnter")},
        {TEXT("BootEarth"), TEXT("/Game/Audio/SFX/BootEarth.BootEarth")},
        {TEXT("BootGrass"), TEXT("/Game/Audio/SFX/BootGrass.BootGrass")},
        {TEXT("BootThock"), TEXT("/Game/Audio/SFX/BootThock.BootThock")},
        {TEXT("PollenPoof"), TEXT("/Game/Audio/SFX/PollenPoof.PollenPoof")},
        {TEXT("CrownGoal"), TEXT("/Game/Audio/SFX/CrownGoal.CrownGoal")},
        {TEXT("BudShiver"), TEXT("/Game/Audio/SFX/BudShiver.BudShiver")},
        {TEXT("BudBreak"), TEXT("/Game/Audio/SFX/BudBreak.BudBreak")},
        {TEXT("CrownBreak"), TEXT("/Game/Audio/SFX/CrownBreak.CrownBreak")},
        {TEXT("BudSparkle"), TEXT("/Game/Audio/SFX/BudSparkle.BudSparkle")},
        {TEXT("CrownSplash"), TEXT("/Game/Audio/SFX/CrownSplash.CrownSplash")},
        {TEXT("CrownNova"), TEXT("/Game/Audio/SFX/CrownNova.CrownNova")},
        {TEXT("CrownBurst"), TEXT("/Game/Audio/SFX/CrownBurst.CrownBurst")},
        {TEXT("CrownTumble"), TEXT("/Game/Audio/SFX/CrownTumble.CrownTumble")},
        {TEXT("CrownHoney"), TEXT("/Game/Audio/SFX/CrownHoney.CrownHoney")},
        {TEXT("CrownSilver"), TEXT("/Game/Audio/SFX/CrownSilver.CrownSilver")},
        {TEXT("CrownEmber"), TEXT("/Game/Audio/SFX/CrownEmber.CrownEmber")},
        {TEXT("CrownVine"), TEXT("/Game/Audio/SFX/CrownVine.CrownVine")},
        {TEXT("CrownSpider"), TEXT("/Game/Audio/SFX/CrownSpider.CrownSpider")},
        {TEXT("CrownBats"), TEXT("/Game/Audio/SFX/CrownBats.CrownBats")},
        {TEXT("CrownRoot"), TEXT("/Game/Audio/SFX/CrownRoot.CrownRoot")},
        {TEXT("CrownPetal"), TEXT("/Game/Audio/SFX/CrownPetal.CrownPetal")},
        {TEXT("CrownLotus"), TEXT("/Game/Audio/SFX/CrownLotus.CrownLotus")},
        {TEXT("CrownZap"), TEXT("/Game/Audio/SFX/CrownZap.CrownZap")},
        {TEXT("CrownHydrangea"), TEXT("/Game/Audio/SFX/CrownHydrangea.CrownHydrangea")},
        {TEXT("CrownCereus"), TEXT("/Game/Audio/SFX/CrownCereus.CrownCereus")},
        {TEXT("CrownCannon"), TEXT("/Game/Audio/SFX/CrownCannon.CrownCannon")},
        {TEXT("CrownCoral"), TEXT("/Game/Audio/SFX/CrownCoral.CrownCoral")},
        {TEXT("CrownCage"), TEXT("/Game/Audio/SFX/CrownCage.CrownCage")},
        {TEXT("CrownWebcap"), TEXT("/Game/Audio/SFX/CrownWebcap.CrownWebcap")},
        {TEXT("CrownTurkey"), TEXT("/Game/Audio/SFX/CrownTurkey.CrownTurkey")},
        {TEXT("CrownSpore"), TEXT("/Game/Audio/SFX/CrownSpore.CrownSpore")},
        {TEXT("CrownChanterelle"), TEXT("/Game/Audio/SFX/CrownChanterelle.CrownChanterelle")},
        {TEXT("CrownRuby"), TEXT("/Game/Audio/SFX/CrownRuby.CrownRuby")},
        {TEXT("CrownEarthstar"), TEXT("/Game/Audio/SFX/CrownEarthstar.CrownEarthstar")},
        {TEXT("CrownMane"), TEXT("/Game/Audio/SFX/CrownMane.CrownMane")},
        {TEXT("CrownPuffball"), TEXT("/Game/Audio/SFX/CrownPuffball.CrownPuffball")},
        {TEXT("CrownFrost"), TEXT("/Game/Audio/SFX/CrownFrost.CrownFrost")},
        {TEXT("CrownGhost"), TEXT("/Game/Audio/SFX/CrownGhost.CrownGhost")},
        {TEXT("CrownRush"), TEXT("/Game/Audio/SFX/CrownRush.CrownRush")},
        {TEXT("PullAncient"), TEXT("/Game/Audio/SFX/PullAncient.PullAncient")},
        {TEXT("RoyalBloom"), TEXT("/Game/Audio/SFX/RoyalBloom.RoyalBloom")},
        {TEXT("LeafRise"), TEXT("/Game/Audio/SFX/LeafRise.LeafRise")},
        {TEXT("GardenStart"), TEXT("/Game/Audio/SFX/GardenStart.GardenStart")},
        {TEXT("SoilThump"), TEXT("/Game/Audio/SFX/SoilThump.SoilThump")},
        {TEXT("SpadeTwang"), TEXT("/Game/Audio/SFX/SpadeTwang.SpadeTwang")},
        {TEXT("GroveStart"), TEXT("/Game/Audio/SFX/GroveStart.GroveStart")},
        {TEXT("LeafPress"), TEXT("/Game/Audio/SFX/LeafPress.LeafPress")},
        {TEXT("DewSelect"), TEXT("/Game/Audio/SFX/DewSelect.DewSelect")},
        {TEXT("Purse"), TEXT("/Game/Audio/SFX/Purse.Purse")},
        {TEXT("VineFusion"), TEXT("/Game/Audio/SFX/VineFusion.VineFusion")},
        {TEXT("SproutAscend"), TEXT("/Game/Audio/SFX/SproutAscend.SproutAscend")},
        {TEXT("KeepCommon"), TEXT("/Game/Audio/SFX/KeepCommon.KeepCommon")},
        {TEXT("KeepUncommon"), TEXT("/Game/Audio/SFX/KeepUncommon.KeepUncommon")},
        {TEXT("KeepRare"), TEXT("/Game/Audio/SFX/KeepRare.KeepRare")},
        {TEXT("KeepEpic"), TEXT("/Game/Audio/SFX/KeepEpic.KeepEpic")},
        {TEXT("KeepMythic"), TEXT("/Game/Audio/SFX/KeepMythic.KeepMythic")},
        {TEXT("KeepAncient"), TEXT("/Game/Audio/SFX/KeepAncient.KeepAncient")},
        {TEXT("MergeUncommon"), TEXT("/Game/Audio/SFX/MergeUncommon.MergeUncommon")},
        {TEXT("MergeRare"), TEXT("/Game/Audio/SFX/MergeRare.MergeRare")},
        {TEXT("MergeEpic"), TEXT("/Game/Audio/SFX/MergeEpic.MergeEpic")},
        {TEXT("MergeMythic"), TEXT("/Game/Audio/SFX/MergeMythic.MergeMythic")},
        {TEXT("MergeAncient"), TEXT("/Game/Audio/SFX/MergeAncient.MergeAncient")},
        {TEXT("VineLift"), TEXT("/Game/Audio/SFX/VineLift.VineLift")},
        {TEXT("CapTamp"), TEXT("/Game/Audio/SFX/CapTamp.CapTamp")},
        {TEXT("CapBurrow"), TEXT("/Game/Audio/SFX/CapBurrow.CapBurrow")},
        {TEXT("CapThread"), TEXT("/Game/Audio/SFX/CapThread.CapThread")},
        {TEXT("CapCrown"), TEXT("/Game/Audio/SFX/CapCrown.CapCrown")},
        {TEXT("CapCoral"), TEXT("/Game/Audio/SFX/CapCoral.CapCoral")},
        {TEXT("CapCage"), TEXT("/Game/Audio/SFX/CapCage.CapCage")},
        {TEXT("CapWeb"), TEXT("/Game/Audio/SFX/CapWeb.CapWeb")},
        {TEXT("CapFan"), TEXT("/Game/Audio/SFX/CapFan.CapFan")},
        {TEXT("CapVenom"), TEXT("/Game/Audio/SFX/CapVenom.CapVenom")},
        {TEXT("CapFlute"), TEXT("/Game/Audio/SFX/CapFlute.CapFlute")},
        {TEXT("CapRuby"), TEXT("/Game/Audio/SFX/CapRuby.CapRuby")},
        {TEXT("CapStar"), TEXT("/Game/Audio/SFX/CapStar.CapStar")},
        {TEXT("CapMane"), TEXT("/Game/Audio/SFX/CapMane.CapMane")},
        {TEXT("CapPuff"), TEXT("/Game/Audio/SFX/CapPuff.CapPuff")},
        {TEXT("CapFrost"), TEXT("/Game/Audio/SFX/CapFrost.CapFrost")},
        {TEXT("CapSpirit"), TEXT("/Game/Audio/SFX/CapSpirit.CapSpirit")},
        {TEXT("SpadeBite"), TEXT("/Game/Audio/SFX/SpadeBite.SpadeBite")},
        {TEXT("RootVault"), TEXT("/Game/Audio/SFX/RootVault.RootVault")},
        {TEXT("SeedRecall"), TEXT("/Game/Audio/SFX/SeedRecall.SeedRecall")},
        {TEXT("SoilBurst"), TEXT("/Game/Audio/SFX/SoilBurst.SoilBurst")},
        {TEXT("CanopyOpen"), TEXT("/Game/Audio/SFX/CanopyOpen.CanopyOpen")},
        {TEXT("SpadeDrop"), TEXT("/Game/Audio/SFX/SpadeDrop.SpadeDrop")},
        {TEXT("Dusk"), TEXT("/Game/Audio/Music/DuskAtTheGrove.DuskAtTheGrove")},
        {TEXT("GroveLost"), TEXT("/Game/Audio/SFX/GroveLost.GroveLost")},
        {TEXT("LastPaws"), TEXT("/Game/Audio/SFX/LastPaws.LastPaws")},
        {TEXT("KeeperUp"), TEXT("/Game/Audio/SFX/KeeperUp.KeeperUp")},
        {TEXT("GroveReady"), TEXT("/Game/Audio/SFX/GroveReady.GroveReady")},
        {TEXT("ShovelCast"), TEXT("/Game/Audio/SFX/ShovelCast.ShovelCast")},
        {TEXT("PetalVolley"), TEXT("/Game/Audio/SFX/PetalVolley.PetalVolley")},
        {TEXT("AncientAwaken"), TEXT("/Game/Audio/SFX/AncientAwaken.AncientAwaken")},
        {TEXT("BudSpring"), TEXT("/Game/Audio/SFX/BudSpring.BudSpring")},
        {TEXT("HutRattle"), TEXT("/Game/Audio/SFX/HutRattle.HutRattle")},
        {TEXT("VineLand"), TEXT("/Game/Audio/SFX/VineLand.VineLand")},
        {TEXT("RootPop"), TEXT("/Game/Audio/SFX/RootPop.RootPop")},
        {TEXT("SunSeed"), TEXT("/Game/Audio/SFX/SunSeed.SunSeed")},
        {TEXT("WaveClear"), TEXT("/Game/Audio/SFX/WaveClear.WaveClear")},
        {TEXT("BudClick"), TEXT("/Game/Audio/SFX/BudClick.BudClick")},
        {TEXT("Ambience"), TEXT("/Game/Audio/Ambience/AMB_Forest_Spores.AMB_Forest_Spores")},
        {TEXT("BuildSeed"), TEXT("/Game/Audio/SFX/SFX_Build_Seed.SFX_Build_Seed")},
        {TEXT("BuildSpore"), TEXT("/Game/Audio/SFX/SFX_Build_Spore.SFX_Build_Spore")},
        {TEXT("SeedMerge"), TEXT("/Game/Audio/SFX/SFX_Merge_Seeds.SFX_Merge_Seeds")},
        {TEXT("SeedAttack"), TEXT("/Game/Audio/SFX/SFX_Attack_Seed_Projectile.SFX_Attack_Seed_Projectile")},
        {TEXT("SporeAttack"), TEXT("/Game/Audio/SFX/SFX_Attack_Spore_Pulse.SFX_Attack_Spore_Pulse")},
        {TEXT("HitLight"), TEXT("/Game/Audio/SFX/SFX_Hit_Organic.SFX_Hit_Organic")},
        {TEXT("HitHeavy"), TEXT("/Game/Audio/SFX/SFX_Hit_Heavy.SFX_Hit_Heavy")},
        {TEXT("WaveStart"), TEXT("/Game/Audio/SFX/SFX_Wave_Start.SFX_Wave_Start")},
        {TEXT("CreepLeak"), TEXT("/Game/Audio/SFX/SFX_Creep_Leak.SFX_Creep_Leak")}
    };
}

void USeedSporeAudioSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);

    if (InWorld.WorldType != EWorldType::Game && InWorld.WorldType != EWorldType::PIE)
    {
        return;
    }

    LoadSounds();
    GConfig->GetInt(TEXT("Garden"),TEXT("Music"),MusicLevel,GGameUserSettingsIni);
    GConfig->GetInt(TEXT("Garden"),TEXT("Effects"),EffectsLevel,GGameUserSettingsIni);
    MusicLevel=FMath::Clamp(MusicLevel,0,5);
    EffectsLevel=FMath::Clamp(EffectsLevel,0,5);
    const TCHAR* SpeciesIds[]={
#define GROVE_CALL(Id) TEXT(#Id),
#include "SeedSporeCalls.inl"
#undef GROVE_CALL
    };
    for(const TCHAR* Id:SpeciesIds)
    {
        for(const TCHAR* Prefix:{TEXT("Call_"),TEXT("Strike_")})
        {
        const FString Key=FString(Prefix)+Id;
        const FString Path=FString::Printf(TEXT("/Game/Art/Gameplay/SpeciesCalls/SFX_%s.SFX_%s"),*Key,*Key);
        if(auto* Sound=LoadObject<USoundWave>(nullptr,*Path)) Sounds.Add(FName(*Key),Sound);
        else UE_LOG(LogTemp,Error,TEXT("Missing species audio %s"),*Key);
        }
    }
    const TCHAR* Styles[]={
#define BOTANICAL_STYLE(Name) TEXT(#Name),
#define BOTANICAL_CAST(Key,Name,Head,Part,Index)
#include "SeedSporeAttackCast.inl"
#undef BOTANICAL_STYLE
#undef BOTANICAL_CAST
        TEXT("FadeBug"),TEXT("FadeGrub"),TEXT("FadeWing")
    };
    for(auto* Style:Styles)
    {
        const bool Defeat=FString(Style).StartsWith(TEXT("Fade"));
        for(int32 I=0;I<(Defeat?2:4);++I)
        {
            const FString Key=FString::Printf(TEXT("%s%s%d"),Style,I>1?TEXT("Hit"):TEXT("Cast"),I%2);
            const FString Path=FString::Printf(TEXT("/Game/Art/Gameplay/BotanicalFX/SFX_%s.SFX_%s"),*Key,*Key);
            if(auto* Sound=LoadObject<USoundWave>(nullptr,*Path)) Sounds.Add(FName(*Key),Sound);
            else UE_LOG(LogTemp,Error,TEXT("Missing botanical cue %s"),*Key);
        }
    }
    for(auto Key:{TEXT("Choose"),TEXT("Clear"),TEXT("Tap"),TEXT("Step"),TEXT("Ready")})
    {
        auto Path=FString::Printf(TEXT("/Game/Art/Gameplay/Edging/SFX_Garden%s.SFX_Garden%s"),Key,Key);
        if(auto* Wave=LoadObject<USoundBase>(nullptr,*Path)) Sounds.Add(FName(Key),Wave);
    }

    // Prepare the forest silently. The title and gameplay own their respective fades.
    if (const TObjectPtr<USoundBase>* Ambience = Sounds.Find(TEXT("Ambience")))
    {
        if(auto* Loop=Cast<USoundWave>(Ambience->Get())) Loop->bLooping=true;
        AmbienceComponent = UGameplayStatics::CreateSound2D(
            &InWorld,
            Ambience->Get(),
            3.6f,
            1.0f,
            0.0f,
            nullptr,
            false,
            false);
    }
    if(AmbienceComponent) AmbienceComponent->bIsUISound=true;
    PlantTracks.Reset();
    for(const TCHAR* Track:{TEXT("DewdropHollow"),TEXT("BrambleWaltz"),TEXT("DewdropLane"),TEXT("Lilypond")})
    {
        const FString Path=FString::Printf(TEXT("/Game/Audio/Music/%s.%s"),Track,Track);
        if(auto* Theme=LoadObject<USoundWave>(nullptr,*Path))
        {
            Theme->bLooping=true;
            PlantTracks.Add(Theme);
        }
    }
    BattleTracks.Reset();
    PlantQueue.Reset();
    BattleQueue.Reset();
    PlantTrack=LastBattle=INDEX_NONE;
    MusicRandom.Initialize(int32(FPlatformTime::Cycles()));
    for(const TCHAR* Track:{TEXT("BriarRush"),TEXT("ThistleDash"),TEXT("AcornGuard"),TEXT("BrambleBrigade"),TEXT("HornetHop"),TEXT("RootRally")})
    {
        const FString Path=FString::Printf(TEXT("/Game/Audio/Music/%s.%s"),Track,Track);
        if(auto* Theme=LoadObject<USoundWave>(nullptr,*Path))
        {
            Theme->bLooping=true;
            BattleTracks.Add(Theme);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Grove battle tracks loaded %d, planting tracks loaded %d"),BattleTracks.Num(),PlantTracks.Num());
    if(!BattleTracks.IsEmpty())
    {
        BossComponent=UGameplayStatics::CreateSound2D(&InWorld,BattleTracks[0],1.f,1.f,0.f,nullptr,false,false);
        if(BossComponent) BossComponent->bIsUISound=true;
    }
#if !UE_BUILD_SHIPPING
    for(const TCHAR* Flag:{TEXT("GardenCheck"),TEXT("GardenAudit"),TEXT("GardenCast"),TEXT("GardenFilm")})
        if(FParse::Param(FCommandLine::Get(),Flag)){ SetMenuMusic(false); break; }
#endif
}

void USeedSporeAudioSubsystem::ApplyLevels()
{
    if(BossComponent) BossComponent->SetVolumeMultiplier(.83f*MusicLevel/5.f);
    if(MusicComponent) MusicComponent->SetVolumeMultiplier((TitleMusic?.47f:.83f)*MusicLevel/5.f);
    if(AmbienceComponent) AmbienceComponent->SetVolumeMultiplier((TitleMusic?.48f:1.52f)*EffectsLevel/5.f);
}

void USeedSporeAudioSubsystem::FadeMenuMusic()
{
    if(MusicComponent) MusicComponent->FadeOut(1.32f,0.f,EAudioFaderCurve::SCurve);
    if(AmbienceComponent) AmbienceComponent->FadeOut(1.32f,0.f,EAudioFaderCurve::SCurve);
}

// Each phase has its own shuffle. Keep the last track across refills so the
// boundary between two passes sounds as varied as the rest of the game.
int32 USeedSporeAudioSubsystem::NextTrack(TArray<int32>& Queue,int32 Count,int32 Previous)
{
    if(Count<=0)return INDEX_NONE;
    if(Queue.IsEmpty())
    {
        for(int32 I=0;I<Count;++I)Queue.Add(I);
        for(int32 I=Count-1;I>0;--I)Queue.Swap(I,MusicRandom.RandRange(0,I));
        if(Count>1 && Queue.Last()==Previous)Queue.Swap(Count-1,MusicRandom.RandRange(0,Count-2));
    }
    return Queue.Pop(EAllowShrinking::No);
}

void USeedSporeAudioSubsystem::SetBossMusic(bool Active)
{
    if(TitleMusic || !BossComponent || !MusicComponent || BossPlaying==Active) return;
    BossPlaying=Active;
    if(AmbienceComponent)AmbienceComponent->AdjustVolume(1.35f,Active?.64f:1.f,EAudioFaderCurve::SCurve);
    if(Active && BattleTracks.Num())
    {
        // A separate random stream keeps music choices independent of seed rolls.
        LastBattle=NextTrack(BattleQueue,BattleTracks.Num(),LastBattle);
        MusicComponent->FadeOut(2.2f,0.f,EAudioFaderCurve::SCurve);
        BossComponent->SetSound(BattleTracks[LastBattle]);
        BossComponent->FadeIn(2.2f,1.f,0.f,EAudioFaderCurve::SCurve);
        UE_LOG(LogTemp,Display,TEXT("Grove battle music %s"),*BattleTracks[LastBattle]->GetName());
    }
    else
    {
        BossComponent->FadeOut(2.f,0.f,EAudioFaderCurve::SCurve);
        StartPlantTrack(2.f);
    }
}

void USeedSporeAudioSubsystem::StartPlantTrack(float FadeSeconds)
{
    if(!MusicComponent || TitleMusic)return;
    PlantTrack=NextTrack(PlantQueue,PlantTracks.Num(),PlantTrack);
    if(PlantTracks.IsValidIndex(PlantTrack))
    {
        MusicComponent->SetSound(PlantTracks[PlantTrack]);
        UE_LOG(LogTemp,Display,TEXT("Grove planting music %s"),*PlantTracks[PlantTrack]->GetName());
    }
    MusicComponent->FadeIn(FadeSeconds,1.f,0.f,EAudioFaderCurve::SCurve);
}

void USeedSporeAudioSubsystem::SetMenuMusic(bool Title)
{
    if(BossComponent) BossComponent->Stop();
    BossPlaying=false;
    TitleMusic=Title;
    OpeningFilter=false;
    if(MusicComponent) MusicComponent->Stop();
    auto* Song=LoadObject<USoundWave>(nullptr,Title?TEXT("/Game/Audio/Music/PocketSiege.PocketSiege"):TEXT("/Game/Audio/Music/BrambleWaltz.BrambleWaltz"));
    if(Song)
    {
        Song->bLooping=true;
        MusicComponent=UGameplayStatics::CreateSound2D(GetWorld(),Song,1.f,1.f,0.f,nullptr,false,false);
        if(MusicComponent) MusicComponent->bIsUISound=true;
    }
    ApplyLevels();
    if(!Title) StartPlantTrack(1.6f);
    if(!Title && AmbienceComponent){AmbienceComponent->bIsUISound=false;AmbienceComponent->FadeIn(1.1f,1.f,0.f,EAudioFaderCurve::SCurve);}
}

void USeedSporeAudioSubsystem::BeginTitleTrack()
{
    if(!TitleMusic)return;
    if(AmbienceComponent) AmbienceComponent->FadeIn(.95f,1.f,0.f,EAudioFaderCurve::SCurve);
    if(!MusicComponent)return;
    OpeningFilter=true;
    MusicComponent->SetLowPassFilterEnabled(true);
    MusicComponent->SetLowPassFilterFrequency(3600.f);
    MusicComponent->FadeIn(1.12f,1.f,0.f,EAudioFaderCurve::SCurve);
}

void USeedSporeAudioSubsystem::UpdateTitleIntro(float Seconds)
{
    if(!OpeningFilter || !MusicComponent || !TitleMusic)return;
    const float Open=FMath::SmoothStep(.0f,1.12f,Seconds);
    MusicComponent->SetLowPassFilterFrequency(3600.f*FMath::Pow(20000.f/3600.f,Open));
    if(Open>=1.f)
    {
        MusicComponent->SetLowPassFilterEnabled(false);
        OpeningFilter=false;
    }
}

void USeedSporeAudioSubsystem::LoadSounds()
{
    for (const FAudioCueAsset& Cue : AudioCueAssets)
    {
        USoundBase* Sound = LoadObject<USoundBase>(nullptr, Cue.ObjectPath);
        if (Sound == nullptr)
        {
            UE_LOG(LogTemp, Warning, TEXT("Audio cue asset is missing: %s"), Cue.ObjectPath);
            continue;
        }

        Sounds.Add(Cue.Name, Sound);
    }
}

void USeedSporeAudioSubsystem::PlayGold()
{
    static const FName Cue(TEXT("CoinCatch"));
    const double Now=FPlatformTime::Seconds();
    if(!EffectsLevel || NextCue.FindRef(Cue)>Now)return;
    if(const auto* Sound=Sounds.Find(Cue))
    {
        NextCue.Add(Cue,Now+.105);
        UGameplayStatics::PlaySound2D(GetWorld(),Sound->Get(),.22f*EffectsLevel/5.f,1.f+.045f*FMath::Sin(Now*9.));
    }
}

void USeedSporeAudioSubsystem::PlayFinale()
{
    if(const auto* Sound=Sounds.Find(TEXT("GroveFinaleFX")))
        UGameplayStatics::PlaySound2D(GetWorld(),Sound->Get(),.78f*EffectsLevel/5.f);
}

void USeedSporeAudioSubsystem::Play2D(FName CueName)
{
    const TObjectPtr<USoundBase>* Sound = Sounds.Find(CueName);
    if (Sound == nullptr)
    {
        UE_LOG(LogTemp, Warning, TEXT("Cannot play missing 2D audio cue: %s"), *CueName.ToString());
        return;
    }

    if (UWorld* World = GetWorld())
    {
        UGameplayStatics::PlaySound2D(World, Sound->Get(),.95f*EffectsLevel/5.f,FMath::FRandRange(.97f,1.03f));
    }
}

void USeedSporeAudioSubsystem::PlayAtLocation(FName CueName, const FVector& Location)
{
    const TObjectPtr<USoundBase>* Sound = Sounds.Find(CueName);
    if (Sound == nullptr)
    {
        UE_LOG(LogTemp, Warning, TEXT("Cannot play missing spatial audio cue: %s"), *CueName.ToString());
        return;
    }

    if (UWorld* World = GetWorld())
    {
        const double Now=FPlatformTime::Seconds();
        const bool Leak=CueName==TEXT("CreepLeak");
        if(NextCue.FindRef(CueName)>Now) return;
        NextCue.Add(CueName,Now+(Leak?.28:.13));
        UGameplayStatics::PlaySoundAtLocation(World, Sound->Get(), Location,(Leak?1.15f:.28f)*EffectsLevel/5.f,FMath::FRandRange(.91f,1.1f));
    }
}

bool USeedSporeAudioSubsystem::HasBotanicalSounds(FName Style) const
{
    for(const TCHAR* Part:{TEXT("Cast0"),TEXT("Cast1"),TEXT("Hit0"),TEXT("Hit1")})
        if(!Sounds.Contains(FName(*(Style.ToString()+Part))))return false;
    return true;
}

bool USeedSporeAudioSubsystem::HasSpeciesCall(FName Species) const
{
    return Sounds.Contains(FName(*(TEXT("Call_")+Species.ToString()))) && Sounds.Contains(FName(*(TEXT("Strike_")+Species.ToString())));
}

void USeedSporeAudioSubsystem::BotanicalSound(FName Style, FVector Location, bool Impact, float Pitch, bool Defeat, FName Species)
{
    UWorld* World=GetWorld();
    if(!World)return;
    const double Now=FPlatformTime::Seconds();
    double& Budget=Defeat?NextDefeat:Impact?NextImpact:NextCast;
    if(Now<Budget)return;
    const FString Part=Style.ToString()+(Impact?TEXT("Hit"):TEXT("Cast"));
    const FName Bank=Species.IsNone()?FName(*Part):FName(*((Impact?TEXT("Strike_"):TEXT("Call_"))+Species.ToString()));
    if(NextCue.FindRef(Bank)>Now)return;
    const int32 Take=Alternates.FindOrAdd(Bank)++%2;
    auto* Clip=Species.IsNone()?nullptr:Sounds.Find(Bank);
    if(!Clip)Clip=Sounds.Find(FName(*(Part+FString::FromInt(Take))));
    if(!Clip || !Clip->Get())return;
    // A whole pack disappearing gets a single soft punctuation.
    const bool Bed=Style==TEXT("Puff") || Style==TEXT("Ring");
    const float Weight=Bed?.49f:Style==TEXT("Dew")?.63f:Style==TEXT("Silver")?.71f:1.f;
    Budget=Now+(Defeat?.42:Impact?.082:.075);
    NextCue.Add(Bank,Now+(Defeat?.52:Bed?.46:.26));
    const float Gain=Defeat?.16f:Weight*(Impact?.30f:.30f);
    const float Frequency=Pitch*FMath::FRandRange(.955f,1.045f);
#if WITH_EDITOR
    if(FParse::Param(FCommandLine::Get(),TEXT("GardenGraduation")))
        UE_LOG(LogTemp,Display,TEXT("FilmCue %.6f %s %.3f %.3f"),World->GetTimeSeconds(),*Clip->Get()->GetName(),Gain,Frequency);
#endif
    UGameplayStatics::PlaySoundAtLocation(World,Clip->Get(),Location,Gain*EffectsLevel/5.f,Frequency);
}

void USeedSporeAudioSubsystem::PlayBuildSeed()
{
    GardenSound(TEXT("RootPop"));
}

void USeedSporeAudioSubsystem::PestSound(int32 Index,FVector Location,bool Defeat)
{
    auto* World=GetWorld();
    if(!World || !EffectsLevel || !Index)return;
    const double Now=FPlatformTime::Seconds();
    const FName Gate(Defeat?TEXT("PestPop"):TEXT("PestMove"));
    if(NextCue.FindRef(Gate)>Now)return;
    NextCue.Add(Gate,Now+(Defeat?.34:1.95));
    const FString Id=FString::Printf(TEXT("SFX_Pest%02d%s"),Index,Defeat?TEXT("Pop"):TEXT("Move"));
    auto& Sound=Sounds.FindOrAdd(FName(*Id));
    if(!Sound)Sound=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Art/Gameplay/GrovePests/%s.%s"),*Id,*Id));
#if WITH_EDITOR
    if(Sound && FParse::Param(FCommandLine::Get(),TEXT("GardenGraduation")))
        UE_LOG(LogTemp,Display,TEXT("FilmCue %.6f %s %.3f 1.0"),World->GetTimeSeconds(),*Id,Defeat?.28f:.145f);
#endif
    if(Sound)UGameplayStatics::PlaySoundAtLocation(World,Sound.Get(),Location,(Defeat?.28f:.145f)*EffectsLevel/5.f,FMath::FRandRange(.96f,1.04f));
}

void USeedSporeAudioSubsystem::PlayBuildSpore()
{
    Play2D(TEXT("BuildSpore"));
}

void USeedSporeAudioSubsystem::PlaySeedReward(int32 Tier,bool Combined)
{
    static const FName Keep[]={TEXT("KeepCommon"),TEXT("KeepUncommon"),TEXT("KeepRare"),TEXT("KeepEpic"),TEXT("KeepMythic"),TEXT("KeepAncient")};
    static const FName Merge[]={TEXT("MergeUncommon"),TEXT("MergeRare"),TEXT("MergeEpic"),TEXT("MergeMythic"),TEXT("MergeAncient")};
    const int Rank=FMath::Clamp(Tier,Combined?1:0,5);
    const FName Cue=Combined?Merge[Rank-1]:Keep[Rank];
    if(!Combined && EffectsLevel && GetWorld())
        if(auto* Pop=Sounds.Find(TEXT("SeedHappy")); Pop && Pop->Get())
            UGameplayStatics::PlaySound2D(GetWorld(),Pop->Get(),.86f*EffectsLevel/5.f,.97f+.032f*Rank);
    if(auto* Sound=Sounds.Find(Cue);Sound && Sound->Get())
    {
        const float Gain=(Combined?.65f:.46f)+.093f*Rank;
        UGameplayStatics::PlaySound2D(GetWorld(),Sound->Get(),Gain*EffectsLevel/5.f,.95f+.025f*Rank);
        UE_LOG(LogTemp,Verbose,TEXT("Seed reward %s"),*Cue.ToString());
    }
}

void USeedSporeAudioSubsystem::PlaySeedAttack(FVector Location)
{
    PlayAtLocation(TEXT("SeedAttack"), Location);
}

void USeedSporeAudioSubsystem::PlaySporeAttack(FVector Location)
{
    PlayAtLocation(TEXT("SporeAttack"), Location);
}

void USeedSporeAudioSubsystem::PlayHit(FVector Location, bool bHeavy)
{
    PlayAtLocation(bHeavy ? TEXT("HitHeavy") : TEXT("HitLight"), Location);
}

void USeedSporeAudioSubsystem::PlayWaveStart()
{
    Play2D(TEXT("WaveStart"));
}

void USeedSporeAudioSubsystem::GroveCue(FName Name,float Gain,float Pitch)
{
    if(EffectsLevel<=0 || !GetWorld())return;
    if(const auto* Sound=Sounds.Find(Name))
        UGameplayStatics::PlaySound2D(GetWorld(),Sound->Get(),Gain*EffectsLevel/5.f,Pitch);
}

void USeedSporeAudioSubsystem::PlayCreepLeak(FVector Location)
{
    if(Sounds.Contains(TEXT("GroveLeave")))GroveCue(TEXT("GroveLeave"),.60f);
    else PlayAtLocation(TEXT("CreepLeak"), Location);
}

void USeedSporeAudioSubsystem::SeedChirp(const FString& Family,int32 Tier,bool Merge)
{
    if(!EffectsLevel || Family.IsEmpty())return;
    const FName Cue(*(FString(Merge?TEXT("Fuse"):TEXT("Pick"))+Family));
    const FName Channel=Merge?TEXT("SeedMergeCall"):TEXT("SeedSelectCall");
    const double Now=FPlatformTime::Seconds();
    if(Now<NextCue.FindRef(Channel))return;
    if(auto* Entry=Sounds.Find(Cue))
    {
        NextCue.Add(Channel,Now+(Merge?.27:.19));
        const float Pitch=.98f+.027f*FMath::Clamp(Tier,0,5)+FMath::FRandRange(-.032f,.032f);
        UGameplayStatics::PlaySound2D(GetWorld(),Entry->Get(),(Merge?.50f:.35f)*EffectsLevel/5.f,Pitch);
    }
}

void USeedSporeAudioSubsystem::GardenSound(FName Name)
{
    if(Name==TEXT("Snip0") || Name==TEXT("Snip1") || Name==TEXT("Snip2") || Name==TEXT("Snip3"))
    {
        const int I=Name==TEXT("Snip0")?0:Name==TEXT("Snip1")?1:Name==TEXT("Snip2")?2:3;
        for(const auto Cue:{TEXT("SpadeWhip"),TEXT("HedgeBrush")})
            if(const auto* Wave=Sounds.Find(Cue))
                UGameplayStatics::PlaySound2D(GetWorld(),Wave->Get(),(FStringView(Cue)==TEXT("SpadeWhip")?.62f+.07f*I:.23f)*EffectsLevel/5.f,1.38f+.16f*I);
        return;
    }
    if(Name==TEXT("GroveLost"))
    {
        // Leave battle mode armed so RestartGrove crossfades back to planting.
        if(BossComponent && MusicComponent)
        {
            BossPlaying=true;
            BossComponent->FadeOut(.45f,0.f);
            MusicComponent->Stop();
            if(const auto* Cue=Sounds.Find(TEXT("Dusk")))
            {
                MusicComponent->SetSound(Cue->Get());
                MusicComponent->FadeIn(.32f,1.f);
            }
        }
        if(const auto* Collapse=Sounds.Find(Name))
            UGameplayStatics::PlaySound2D(GetWorld(),Collapse->Get(),.94f*EffectsLevel/5.f);
        return;
    }
    // Use the dry leaf flutter from the ElevenLabs Silver cast bank.
    // Play it in menu space, independently of the combat voice budget.
    if(Name==TEXT("OrchardEnter") && EffectsLevel && GetWorld())
        if(const auto* Leaves=Sounds.Find(TEXT("LeafFlick")); Leaves && Leaves->Get())
            UGameplayStatics::PlaySound2D(GetWorld(),Leaves->Get(),.66f*EffectsLevel/5.f,1.f);
    if(Name==TEXT("BootThock") && EffectsLevel && GetWorld())
    {
        if(auto* Hit=Sounds.Find(TEXT("HeelPop")))
            UGameplayStatics::PlaySound2D(GetWorld(),Hit->Get(),.88f*EffectsLevel/5.f,1.f);
    }
    if(Name==TEXT("SpadeSlam") && EffectsLevel && GetWorld())
        if(const auto* Strike=Sounds.Find(TEXT("ForgeStrike")); Strike && Strike->Get())
            UGameplayStatics::PlaySound2D(GetWorld(),Strike->Get(),.74f*EffectsLevel/5.f,.97f);
    if(Name==TEXT("BlockedPlot"))
    {
        const double At=FPlatformTime::Seconds();
        if(EffectsLevel && At>=NextCue.FindRef(Name))
            if(const auto* Thud=Sounds.Find(TEXT("BootThock")))
            {
                NextCue.Add(Name,At+.22);
                UGameplayStatics::PlaySound2D(GetWorld(),Thud->Get(),.78f*EffectsLevel/5.f,.72f);
            }
        return;
    }
    if(Name==TEXT("HedgeBrush"))
    {
        const double At=FPlatformTime::Seconds();
        if(EffectsLevel && At>=NextCue.FindRef(Name))
            if(const auto* Rustle=Sounds.Find(Name))
            {
                NextCue.Add(Name,At+.20);
                UGameplayStatics::PlaySound2D(GetWorld(),Rustle->Get(),.34f*EffectsLevel/5.f,1.f+.10f*FMath::Sin(At*8.));
            }
        return;
    }
    if(Name==TEXT("Tap"))Name=TEXT("LeafPress");
    if(Name==TEXT("Choose"))Name=TEXT("DewSelect");
    const bool Epic=Name==TEXT("EpicReveal") || Name==TEXT("AncientReveal") || Name==TEXT("PrimordialReveal"),Rare=Name==TEXT("RareReveal");
    const bool Green=Name==TEXT("GreenReveal");
    const bool Reveal=Name==TEXT("Reveal") || Green || Epic || Rare;
    const bool Highest=Name==TEXT("PrimordialReveal"),Mythic=Name==TEXT("AncientReveal");
    const FName Bloom=Highest?TEXT("PullAncient"):Mythic?TEXT("PullMythic"):TEXT("PullEpic");
    if(auto* Entry=Sounds.Find(Epic?Bloom:Rare?FName(TEXT("RareBud")):Green?FName(TEXT("GrowthDew")):Reveal?FName(TEXT("DewSelect")):Name))
    {
        auto* World=GetWorld();
        if(!World)return;
        const double UiTime=FPlatformTime::Seconds();
        if(Name!=TEXT("BudClick") && NextCue.FindRef(Name)>UiTime)return;
        if(Name==TEXT("HutRattle"))
        {
            NextCue.Add(Name,UiTime+.51);
            UGameplayStatics::PlaySound2D(World,Entry->Get(),.29f*EffectsLevel/5.f,1.f+.055f*FMath::Sin(UiTime*7.));
            return;
        }
        NextCue.Add(Name,UiTime+(Name==TEXT("GrowthDew")?.85:.075));
        if(Name==TEXT("SpadeSlam") || Name==TEXT("SpadeWhip") || Name==TEXT("MouldRise") || Name==TEXT("SeedSurge"))
        {
            const float Gain=Name==TEXT("SpadeSlam")?.97f:Name==TEXT("SpadeWhip")?.41f:Name==TEXT("MouldRise")?.77f:.62f;
            UGameplayStatics::PlaySound2D(World,Entry->Get(),Gain*EffectsLevel/5.f,FMath::FRandRange(.94f,1.05f));
            return;
        }
        if(Name==TEXT("BudBreak") || Name==TEXT("CrownBreak") || Name==TEXT("BudShiver") || Name==TEXT("BudSparkle"))
        {
            const float Gain=Name==TEXT("BudShiver")?.45f:Name==TEXT("BudSparkle")?.32f:.86f;
            UGameplayStatics::PlaySound2D(World,Entry->Get(),Gain*EffectsLevel/5.f,FMath::FRandRange(.98f,1.02f));
            return;
        }
        // These are layered over the reveal impact and the species' own sound.
        if(Name.ToString().StartsWith(TEXT("Crown")))
        {
            const float Volume=Name==TEXT("CrownSplash") || Name==TEXT("CrownRush") ? .64f :
                Name==TEXT("CrownBurst") || Name==TEXT("CrownNova") ? .42f : .54f;
            UGameplayStatics::PlaySound2D(World,Entry->Get(),Volume*EffectsLevel/5.f,FMath::FRandRange(.97f,1.03f));
            return;
        }
        UGameplayStatics::PlaySound2D(World,Entry->Get(),(Name==TEXT("CanRain")?.94f:Name==TEXT("FlamingoHello")?.66f:Name==TEXT("HedgeRise")?.22f:Name==TEXT("VineLift")?.91f:Name==TEXT("VineLand")?.97f:Name==TEXT("LuckyBloom")?.82f:Name==TEXT("VineFusion")?.81f:Name==TEXT("SproutAscend")?.76f:Name==TEXT("PlantSurge")?.78f:Name==TEXT("GrowthDew")?.58f:Name==TEXT("RecipeBud")?.68f:Name==TEXT("LeafJournal")?1.08f:Name==TEXT("SeedPouch")?1.25f:Name==TEXT("WavePress")?.84f:Name==TEXT("OrchardEnter")?.85f:Name==TEXT("BootThock")?1.18f:Name==TEXT("BudClick")?.88f:Name==TEXT("LogoBloom")?.38f:Highest?1.12f:Mythic?1.02f:Epic?.86f:Rare?.62f:Green?.45f:Reveal?.31f:Name==TEXT("BootEarth")?.49f:Name==TEXT("Step")?.39f:.62f)*EffectsLevel/5.f,Reveal?(Epic?1.f:Rare?1.12f:Green?1.08f:1.f):FMath::FRandRange(.95f,1.04f));
    }
}
