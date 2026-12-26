// The whole Classic garden sits in one terracotta trough on a craft bench.
// Bench meshes use metres in Blender. Offsets and sizes here are in cells.
constexpr double BenchPitch=SeedSporeBoard::BenchUnit;
const FVector PotCenter((A.X+B.X)*.5,(A.Y+B.Y)*.5,SeedSporeBoard::SoilZ);
auto Bench=[&](int Model,double X,double Y,double Size,double Turn,double Height=.025)
{
    const FVector Site=PotCenter+BenchPitch*FVector(X,Y,Model>60 && Model<68?-12.14:Height);
    Scenery[Model]->AddInstance(FTransform(FRotator(0,Turn,0),Site,FVector(Size*BenchPitch/100.)),true);
};
Bench(60,0,0,1.,0,0);
// Leave room for the tall foot and a full-size watering can on the bench.
Bench(61,-41.,-2.,4.85,-76);
Bench(83,0,0,1,0,0);
Bench(84,0,0,1,0,0);
Bench(80,-7.,24.55,1.36,-9,-11.87);
Bench(81,11.,24.5,1.65,13,-11.88);
Bench(81,18.,24.,1.14,63,-11.88);
Bench(81,-32.,-22.,1.55,113,-12.07);
Bench(81,41.,-4.,1.68,-30,-11.87);
Bench(62,28.,-19.,1.65,0);
Bench(66,-19.,-22.,1.78,19);
for(int J=0;J<5;++J)Bench(82,-36.+J*2.,21.,1.,J*30.,-12.08);
Bench(65,-31.,16.4,2.1,-28);
Bench(64,39.,5.,3.55,85);
Bench(63,-27.,14.,1.85,14);
Bench(67,28.,18.,1.87,23);
Bench(73,18.7,-12.5,1.05,0,.12);
Bench(74,17.5,-12.,1.38,12,.19);
for(int J=0;J<3;++J) Bench(76+J,0,0,0,0,-15.);
FRandomStream Moss(137);
for(int Edge=0;Edge<4;++Edge)
{
    const FVector Start=Edge<2?A:B;
    const FVector Run=(Edge%2?D:C)-Start;
    const FVector Tangent=Run.GetSafeNormal2D();
    const FVector Away=(Start+Run*.5-PotCenter).GetSafeNormal2D();
    const int Count=FMath::FloorToInt(Run.Size()/Unit);
    for(int J=0;J<Count;++J)
    {
        const auto EdgePoint=Start+Tangent*(Unit*(J+.5));
        const auto PlantSite=EdgePoint+Away*Unit*Moss.FRandRange(.66,1.11);
        if(InClearing(PlantSite,1.94))continue;
        if(Moss.FRand()<.46)continue;
        const int Pattern=Moss.RandRange(0,10);
        const double Angle=Moss.FRandRange(-180,180);
        if(Pattern==1 || Pattern==8)
        {
            const auto Offset=(PlantSite-PotCenter)/BenchPitch;
            Bench(Pattern==1?70:71,Offset.X,Offset.Y,Moss.FRandRange(.69,1.05),Angle,.045);
        }
        else if(Pattern==4 || Pattern==6 || Pattern==3)
        {
            const FVector Offset=(PlantSite-PotCenter)/BenchPitch;
            Bench(68+(Pattern==4),Offset.X,Offset.Y,Moss.FRandRange(.59,.91),Angle,.036);
        }
        else if(Pattern!=10)
            Detail(55+Moss.RandRange(0,3),PlantSite+FVector(0,0,.03*Unit),1.53,Angle);
        if(J%6==1)Detail(11+Moss.RandRange(0,3),EdgePoint+Away*.31*Unit+FVector(0,0,.03*Unit),1.41,Angle);
    }
}

// Irregular pockets of leaf litter along the inside wall.
for(int J=0;J<90;++J)
{
    const double Turn=J*2.*PI/90.;
    const double U=FMath::Cos(Turn),V=FMath::Sin(Turn);
    const double R=FMath::Pow(FMath::Pow(FMath::Abs(U),3.76)+FMath::Pow(FMath::Abs(V),3.76),-1./3.76);
    const double L=R*(24.4+Moss.FRandRange(-.35,.3))*U,T=R*(19.7+Moss.FRandRange(-.33,.28))*V;
    if((L<-20. && FMath::Abs(T+7.)<10.5) || (FMath::Abs(L)<22.95 && FMath::Abs(T)<18.))continue;
    if(J%11==1)Bench(74,L,T,1.08,Turn*180./PI+90,.08);
    else if(J%9<4)Bench(68+J%4,L,T,Moss.FRandRange(.59,1.38),Moss.FRandRange(-175.,175.),.04);
    else Bench(75,L,T,1.,0,.02);
}
