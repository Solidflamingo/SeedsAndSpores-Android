// One pair of reusable BotanicalFX batches per reveal. No gameplay projectiles.
constexpr double Rate=1.20*1.15;
// Start after the crown has cleared the bed. One real second at normal frame rates.
constexpr double FlourishStart=.90, FlourishSpan=1.0*Rate;
constexpr double SecondVolley=.34;
enum class EShow
{
    Peas, Silver, Lily, Vine, Spider, Bats, Bloodroot, Hellebore, Lotus, Passion, Hydrangea, Cereus, Cannon,
    Coral, Cage, Webcap, Turkey, DeathCap, Chanterelle, Ruby, Earthstar, Mane, Puffball, Tooth, Ghost
};
struct FShow { EShow Kind; const TCHAR* Main; const TCHAR* Accent; const TCHAR* Cue; };
static const FShow* Signature(const FString& Product)
{
    static const TMap<FString,FShow> Shows={
        {TEXT("h03X"),{EShow::Peas,TEXT("NectarSap"),TEXT("Puff"),TEXT("CrownHoney")}},
        {TEXT("h01A"),{EShow::Silver,TEXT("Frond"),TEXT("Silver"),TEXT("CrownSilver")}},
        {TEXT("h016"),{EShow::Lily,TEXT("EmberPetal"),TEXT("NectarFire"),TEXT("CrownEmber")}},
        {TEXT("h018"),{EShow::Vine,TEXT("Vine"),TEXT("Leaf"),TEXT("CrownVine")}},
        {TEXT("h029"),{EShow::Spider,TEXT("Root"),TEXT("EmberPetal"),TEXT("CrownSpider")}},
        {TEXT("h015"),{EShow::Bats,TEXT("Wing"),TEXT("Star"),TEXT("CrownBats")}},
        {TEXT("h01O"),{EShow::Bloodroot,TEXT("Root"),TEXT("Sap"),TEXT("CrownRoot")}},
        {TEXT("h01N"),{EShow::Hellebore,TEXT("Fluff"),TEXT("NectarBloom"),TEXT("CrownPetal")}},
        {TEXT("h01B"),{EShow::Lotus,TEXT("Ripple"),TEXT("Dew"),TEXT("CrownLotus")}},
        {TEXT("h040"),{EShow::Passion,TEXT("Chorus"),TEXT("IceBud"),TEXT("CrownZap")}},
        {TEXT("h017"),{EShow::Hydrangea,TEXT("Bloom"),TEXT("Dew"),TEXT("CrownHydrangea")}},
        {TEXT("h019"),{EShow::Cereus,TEXT("Star"),TEXT("Fluff"),TEXT("CrownCereus")}},
        {TEXT("h014"),{EShow::Cannon,TEXT("NectarFire"),TEXT("Leaf"),TEXT("CrownCannon")}},
        {TEXT("n000"),{EShow::Coral,TEXT("Wick"),TEXT("EmberPetal"),TEXT("CrownCoral")}},
        {TEXT("n00C"),{EShow::Cage,TEXT("Root"),TEXT("Sap"),TEXT("CrownCage")}},
        {TEXT("n002"),{EShow::Webcap,TEXT("Ring"),TEXT("NectarBloom"),TEXT("CrownWebcap")}},
        {TEXT("n004"),{EShow::Turkey,TEXT("BloomPetal"),TEXT("Frond"),TEXT("CrownTurkey")}},
        {TEXT("n008"),{EShow::DeathCap,TEXT("Puff"),TEXT("NectarSap"),TEXT("CrownSpore")}},
        {TEXT("n00E"),{EShow::Chanterelle,TEXT("Chime"),TEXT("Corona"),TEXT("CrownChanterelle")}},
        {TEXT("n001"),{EShow::Ruby,TEXT("Sap"),TEXT("NectarBerry"),TEXT("CrownRuby")}},
        {TEXT("n009"),{EShow::Earthstar,TEXT("Star"),TEXT("Corona"),TEXT("CrownEarthstar")}},
        {TEXT("n003"),{EShow::Mane,TEXT("Fluff"),TEXT("Pearl"),TEXT("CrownMane")}},
        {TEXT("n00A"),{EShow::Puffball,TEXT("Pearl"),TEXT("Fluff"),TEXT("CrownPuffball")}},
        {TEXT("n00F"),{EShow::Tooth,TEXT("IceBud"),TEXT("Rime"),TEXT("CrownFrost")}},
        {TEXT("n005"),{EShow::Ghost,TEXT("Cap"),TEXT("Ripple"),TEXT("CrownGhost")}}
    };
    return Shows.Find(Product);
}

static void Perform(FParticles& FX,const FShow& Show,const ASeedSporeTower& Plant,double T)
{
    const double Open=FMath::SmoothStep(0.,.36,T);
    const double Pulse=sin(PI*T);
    const double Fade=1.-FMath::SmoothStep(.58,1.,T);
    const FVector Base=Plant.StemBase();
    const double H=Plant.CrownHeight()/Cell;
    const FVector Top(0,.12,.74*H);
    auto Rad=[](double A,double R,double Z){return FVector(R*cos(A),R*sin(A),Z);};
    auto Place=[&](EPart Piece,FVector P,double Scale,double Yaw=0.,double Pitch=0.,double Roll=0.)
    {
        FX.Add(Piece,Base+P*Cell,Scale,FRotator(Pitch,Yaw,Roll));
    };
    // The vine and root assets have a 50 cm stem running along local +Z.
    auto Stem=[&](FVector P,FVector Q)
    {
        const FVector Delta=Q-P;
        if(Delta.SizeSquared()>.00001)
            FX.Items[MainFX].Emplace(FQuat::FindBetweenNormals(FVector::UpVector,Delta.GetSafeNormal()),
                Base+P*Cell,FVector(.38*Pulse,.38*Pulse,2.*Delta.Size())*Cell/100.);
    };
    switch(Show.Kind)
    {
    case EShow::Peas:
        // Mouths in Tools/kitchen_cast.py. Each face gets a quick double shot.
        for(int J=-1;J<=1;++J)for(int K=0;K<2;++K)
        {
            const double U=(T-SecondVolley*K-.035*abs(J))/.625;
            if(U<=0. || U>=1.)continue;
            const FVector Lip=Plant.CrownPoint(FVector(39,34*J,65-J*15+J*J*9));
            // Fan out beyond the pod. Clear the leaves early and hang at the apex.
            const double Spread=-J*(1.25-.34*K)+.12*(2*K-1);
            auto Arc=[&](double V)
            {
                return Lip+Cell*FVector(Spread*V,.08-.19*V,
                    V*((K?3.76:3.40)-2.02*V));
            };
            const double Size=FMath::SmoothStep(0.,.10,U)*(1.-FMath::SmoothStep(.75,1.,U));
            FX.Add(MainFX,Arc(U),.53*Size,FRotator(0,90,0));
            for(int Trail=1;Trail<=3;++Trail)
            {
                const double V=U-.047*Trail;
                if(V>0.)FX.Add(AccentFX,Arc(V),(.38-.082*Trail)*Size);
            }
        }
        break;
    case EShow::Silver: // A pinwheel of serrated fronds spins off the rosette.
        for(int I=0;I<9;++I)
        {
            const double A=2*PI*I/9+3.8*T;
            Place(MainFX,Top+Rad(A,.18+.59*T,.16*Pulse),.99*Pulse,A*180/PI+52,20);
            if(I%3==0)Place(AccentFX,Top+Rad(A,.38+.64*T,.39*Pulse),.46*Pulse,-380*T);
        }
        break;
    case EShow::Lily:
        for(int I=0;I<8;++I)
        {
            const double A=PI*I/4+.72*T;
            Place(MainFX,Top+Rad(A,.8*Open,.68*Pulse-.4*T),.87*Pulse,45*I,230*T);
            Place(AccentFX,Top+Rad(A,.48*T,(.8+.3*(I%2))*T),.19*Pulse);
        }
        break;
    case EShow::Vine: // Two whips unfurl sideways and curl back into themselves.
        for(int S:{-1,1})
        {
            FVector P=Top;
            for(int I=1;I<=9;++I)
            {
                const double A=I*.48;
                const FVector Q=Top+Pulse*FVector(S*(.16*I+.38*sin(A)),.14*sin(2*A),-.4*cos(A)+.32);
                Stem(P,Q);
                if(I%2)Place(AccentFX,Q,.68*Pulse,90+S*I*32,25);
                P=Q;
            }
        }
        break;
    case EShow::Spider:
    case EShow::Bloodroot:
    case EShow::Cage:
    {
        const bool Spider=Show.Kind==EShow::Spider, Cage=Show.Kind==EShow::Cage;
        for(int I=0;I<8;++I)
        {
            const double A=I*PI/4;
            FVector P=Spider?Top:Rad(A,.36,.03);
            for(int J=1;J<=6;++J)
            {
                const double U=J/6.;
                const FVector Q=Spider?Top+Rad(A+.5*U,.99*U*Pulse,.42*Pulse*sin(PI*U)-.29*U*Pulse):
                    Cage?Rad(A+.55*U,.36+Pulse*(.49*sin(PI*U)-.32*U),.03+1.29*Pulse*U):
                    Rad(A+.28*sin(7*U),.36+.77*U*Pulse,.03+.43*Pulse*U*U);
                Stem(P,Q); P=Q;
            }
            Place(AccentFX,P+FVector(0,0,Spider?.05:Cage?0.:T*T*.68),.48*Pulse,45*I,90*T);
        }
        break;
    }
    case EShow::Bats:
        for(int I=0;I<5;++I)
        {
            const int S=I%2?1:-1;
            const FVector P=Top+FVector(S*T*(.72+.23*I),.22*cos(5*T+I),T*(1.2-.16*I)+.09*sin(14*T+I));
            Place(MainFX,P,.71*Pulse,S*60,0,38*sin(18*T+I));
            Place(AccentFX,P-FVector(.15*S,0,.15),.34*Pulse,250*T);
        }
        break;
    case EShow::Hellebore:
        for(int I=0;I<6;++I)
        {
            const double A=I*PI/3-2.2*T;
            Place(MainFX,Top+Rad(A,.79*Pulse,.23*Open),.57*Pulse,330*T);
            Place(AccentFX,Top+Rad(A+.52,.54*Pulse,.45*Open),.31*Pulse);
        }
        break;
    case EShow::Lotus:
        for(int I=0;I<3;++I)Place(MainFX,FVector(0,0,.06+.06*I),FMath::Max(0.,T-.15*I)*4.5*Fade);
        for(int I=0;I<10;++I)Place(AccentFX,Top+Rad(I*PI/5,T*1.12,Pulse*.6-T*H*.57),.39*Pulse,0,180*T);
        break;
    case EShow::Passion:
        for(int S:{-1,1})Place(MainFX,Top,2.64*Pulse,180*T*S,42*S);
        for(int I=0;I<7;++I)Place(AccentFX,Top+Rad(2*PI*I/7+5*T,.89*Pulse,.31*sin(4*T+I)),.39*Pulse,51*I+290*T);
        break;
    case EShow::Hydrangea:
        for(int I=0;I<12;++I)
        {
            const double U=FMath::Clamp((T-.08*(I%4))/.76,0.,1.);
            const double A=I*2.4;
            Place(MainFX,Top+Rad(A,.71*sqrt(U),.32*sin(PI*U)),.56*sin(PI*U),120*U+I*61);
            Place(AccentFX,Top+Rad(A,.87*sqrt(U),-.65*U*U),.31*sin(PI*U));
        }
        break;
    case EShow::Cereus:
        for(int I=0;I<9;++I)
        {
            const double A=PI*(I/8.+.08*T);
            Place(MainFX,Top+FVector(cos(A)*.96,.1,sin(A)*.71)*Open,.63*Pulse,270*T);
            Place(AccentFX,Top+Rad(2*A,.52*Pulse,.53*T),.36*Pulse,32*I-190*T);
        }
        break;
    case EShow::Cannon:
        for(int I=0;I<3;++I)
        {
            const double U=FMath::Clamp((T-.18*I)/.64,0.,1.);
            const FVector P=Top+FVector((I-1)*.86*U,.19,U*(1.98-.85*U));
            Place(MainFX,P,.51*sin(PI*U),0,120*U);
            for(int S:{-1,1})Place(AccentFX,P-FVector(0,0,.09),.45*sin(PI*U),90+S*58,-49);
        }
        break;
    case EShow::Coral:
        for(int I=0;I<7;++I)
        {
            const double A=I*2*PI/7;
            Place(MainFX,Rad(A,.48,.08+.27*Pulse),.70*Pulse,75*I,14*sin(8*T+I));
            Place(AccentFX,Rad(A,.46+.36*T,(.64+.23*(I%3))*T),.37*Pulse,80*I,360*T);
        }
        break;
    case EShow::Webcap:
        for(int I=0;I<3;++I)
        {
            const double A=PI*I/3+T*PI;
            Place(MainFX,Top,2.3*Pulse,A*180/PI,65);
            Place(AccentFX,Top+Rad(A,.56*Pulse,.22*sin(6*T+I)),.32*Pulse);
        }
        break;
    case EShow::Turkey:
        for(int I=-5;I<=5;++I)
        {
            const double A=I*.30*Open;
            Place(MainFX,Top+FVector(.78*sin(A),-.22,.73*cos(A))*Pulse,.91*Pulse,90,-A*180/PI);
            Place(AccentFX,Top+FVector(.51*sin(A),-.05,.48*cos(A))*Pulse,.92*Pulse,90,68-A*180/PI);
        }
        break;
    case EShow::DeathCap:
        for(int I=0;I<16;++I)
        {
            const double A=I*2.4+1.2*T;
            Place(I%4?MainFX:AccentFX,Rad(A,.32+.44*Open,.09+T*(.43+.22*(I%4))),(.64-.08*(I%4))*Pulse,I*55,110*T);
        }
        break;
    case EShow::Chanterelle:
        for(int I=-1;I<=1;++I)
        {
            const double U=FMath::Clamp((T-.13*(I+1))/.74,0.,1.);
            const FVector P=Top+FVector(.57*I,.1,.64*sin(PI*U));
            Place(MainFX,P,.74*sin(PI*U),0,32*sin(11*U));
            Place(AccentFX,P-FVector(0,0,.37*U),1.36*sin(PI*U));
        }
        break;
    case EShow::Ruby:
        for(int I=0;I<9;++I)Place(MainFX,Top+Rad(I*2*PI/9,.73*T,.65*Pulse-.22*T),.45*Pulse,0,180*T);
        Place(AccentFX,Top+FVector(0,0,.96*Pulse),.84*Pulse,270*T);
        break;
    case EShow::Earthstar:
        Place(AccentFX,Top,3.4*Pulse,300*T);
        for(int I=0;I<5;++I)Place(MainFX,Top+Rad(I*.4*PI+2.6*T,.75*Open,.22*Pulse),.78*Pulse,360*T);
        break;
    case EShow::Mane:
        for(int I=-6;I<=6;++I)
        {
            const FVector P=Top+FVector(.13*I*Open,.26,.58*Pulse-.057*abs(I)*T);
            Place(MainFX,P,.51*Pulse,98*I+120*T);
            Place(AccentFX,P-FVector(0,0,.48*T),.26*Pulse);
        }
        break;
    case EShow::Puffball:
        for(int I=0;I<19;++I)
        {
            const double R=sqrt((I+.5)/19.);
            Place(I%3?MainFX:AccentFX,Top+Rad(2.4*I,R*Open,(1.26-.77*R)*T),(.63-.27*R)*Pulse,230*T+I*51);
        }
        break;
    case EShow::Tooth:
        for(int I=0;I<8;++I)
        {
            const double U=FMath::Clamp((T-.04*I)/.72,0.,1.);
            const FVector P=Rad(I*PI/4,.64,0);
            Place(MainFX,P+FVector(0,0,.12+.77*(1.-U*U)),.47*sin(PI*U),45*I,180);
            Place(AccentFX,P+FVector(0,0,.06),.74*FMath::SmoothStep(.55,.81,U)*Fade,45*I);
        }
        break;
    case EShow::Ghost:
        for(int S:{-1,1})
        {
            const FVector P=Top+FVector(S*.54*sin(5*T),S*.33*cos(5*T),.92*T);
            Place(MainFX,P,.74*Pulse,280*T*S,16*S);
            Place(AccentFX,P-FVector(0,0,.24),1.17*Pulse);
        }
        break;
    }
}
