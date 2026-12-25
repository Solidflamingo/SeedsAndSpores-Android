// Layered around the existing species-specific flourish. One instanced batch per mesh.
static void CrownShower(FParticles& FX,FVector Centre,double Age,int Power,int Style,bool Water,double Height)
{
    const double Phase=Style*2.399963;
    const double Hand=Style%2?1.:-1.;
    const int Arms=3+Style%4;
    if(Water || Power>=3)
    {
        const int Count=Power>=4?6:Water?4:3;
        for(int J=0;J<Count;++J)
        {
            const double T=Age-.054*(J%3);
            const double Open=FMath::SmoothStep(.04,.55,T);
            const double Fold=FMath::SmoothStep(.80,1.51,T);
            const double A=Phase+J*2.*PI/Count;
            const double Scale=(.93+.104*Power+.1*(J%3))*Open*(1.-Fold);
            FX.Add(Fern,Centre+FVector(cos(A),sin(A),-.055)*Cell*.36,Scale,
                FRotator(16*(1.-Open),FMath::RadiansToDegrees(A)+Hand*(36*Open-19*Fold),0));
        }
    }
    // A spiral opening like a flower. Stagger each tip so the crown stays readable.
    if(Power>=2)
    {
        for(int Arm=0;Arm<Arms;++Arm)for(int J=0;J<Power+1;++J)
        {
            const double T=(Age-.14-J*.072)/1.09;
            if(T<=0. || T>=1.)continue;
            const double A=Phase+2*PI*Arm/Arms+Hand*(.55+.57*Power)*T;
            const double R=.41+(.62+.12*Power)*sin(T*PI*.79);
            const double Z=(.55+.29*Power+.26*(Arm%2))*T;
            const FVector Site=Centre+FVector(R*cos(A),R*sin(A),Z)*Cell;
            const double Scale=(.56-.055*J)*sin(PI*T);
            FX.Add(J==0?Star:Water?Dew:Petal,Site,Scale,FRotator(0,180*A/PI,360*T));
        }
    }
    // Separate fireworks to the sides of the plant after it springs out of the soil.
    const int Jets=Power>=5?3:Power>=3?2:1;
    for(int J=0;J<Jets;++J)
    {
        const double Start=.48+.32*J;
        const double Time=Age-Start;
        if(Time<=0. || Time>=1.26)continue;
        const int N=5+2*Power;
        const double Side=Jets==1 || J==2?0.:J==0?-1.:1.;
        const auto Base=Centre+Cell*FVector(Side*1.08,-.22,FMath::Clamp(.42*Height,.38,1.25));
        for(int I=0;I<N;++I)
        {
            const double T=(Time-.022*(I%4))/1.15;
            if(T<=0. || T>=1.)continue;
            const double A=Phase+2*PI*I/N+T*Hand*.52;
            const double Radius=T*(1.25+.26*(I%4)+.13*Power);
            const double Z=T*(1.-T)*(2.76+.30*Power+.35*(I%3))-.33*T;
            const auto Site=Base+Cell*FVector(cos(A)*Radius+.26*Side*T,.61*sin(A)*Radius,Z);
            const double Pulse=FMath::SmoothStep(0.,.09,T)*(1.-FMath::SmoothStep(.42,1.,T));
            FX.Add(I%3==0?Star:Water?Dew:Petal,Site,(.32+.037*Power)*Pulse,FRotator(150*T,I*36+200*T,270*T));
            if(Power>=4 && I%3==0)FX.Add(Dew,FMath::Lerp(Base,Site,.88),.25*Pulse);
        }
    }
}
