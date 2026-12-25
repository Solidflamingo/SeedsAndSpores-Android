// The whole Classic garden sits in one terracotta trough on a craft bench.
// Bench meshes use metres in Blender. Offsets and sizes here are in cells.
const FVector PotCenter((A.X+B.X)*.5,(A.Y+B.Y)*.5,SeedSporeBoard::SoilZ);
auto Bench=[&](int Model,double X,double Y,double Size,double Turn,double Height=.025)
{
    const FVector Site=PotCenter+Unit*FVector(X,Y,Height);
    Scenery[Model]->AddInstance(FTransform(FRotator(0,Turn,0),Site,FVector(Size*Unit/100.)),true);
};
Bench(60,0,0,1.,0,0);
// Hand tools and packets at human scale. Keep the handles and cave in the clear.
Bench(61,-29.6,-10.8,1.12,-65);
Bench(65,-22.7,-23.6,1.28,-28);
Bench(63,-14.4,-22.6,1.02,14);
Bench(64,7.7,-24.4,1.28,-17);
Bench(67,21.8,-23.6,1.36,27);
Bench(62,29.6,-12.,1.28,82);
Bench(65,30.7,-5.,1.12,-32);
Bench(61,29.5,10.3,1.14,76);
Bench(66,22.1,24.2,1.36,-24);
Bench(63,12.6,22.7,1.26,-9);
Bench(67,-4.6,23.8,1.29,16);
Bench(64,-16.9,25.1,1.19,-24);
Bench(62,-29.4,13.9,1.37,-80);
Bench(66,-30.6,6.2,1.11,29);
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
        const int Pattern=(J+3*Edge)%11;
        const double Angle=Moss.FRandRange(-180,180);
        if(Pattern==1 || Pattern==8)
            Detail(7+Moss.RandRange(0,3),PlantSite,Edge==2?.69:.91,Angle);
        else if(Pattern==4 || Pattern==6 || Pattern==3)
        {
            const FVector Offset=(PlantSite-PotCenter)/Unit;
            Bench(68+(Pattern==4),Offset.X,Offset.Y,Moss.FRandRange(.59,.91),Angle,.036);
        }
        else if(Pattern!=10)
            Detail(55+Moss.RandRange(0,3),PlantSite+FVector(0,0,.03*Unit),1.53,Angle);
        if(J%3==1)Detail(11+Moss.RandRange(0,3),EdgePoint+Away*.31*Unit+FVector(0,0,.03*Unit),1.41,Angle);
    }
}
