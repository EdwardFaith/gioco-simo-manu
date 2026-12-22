#include "Terra/EyeRoad.h"
#include "Terra/EyeRoadRules.h"
namespace EyeRoad
{
enum class Type { Market, Lost, Patrol, Roof, Ambush, Relief };
struct Group
{
    Type Kind=Type::Patrol;
    FVector Site=FVector::ZeroVector, Base=FVector::ZeroVector, Goal=FVector::ZeroVector;
    int32 Side=0, Point=-1, Leg=0;
    float Age=0, Order=0, Away=0;
    bool Joined=false, Done=false;
    TArray<TWeakObjectPtr<AEyeTerraEnemy>> Sentries;
    TArray<TWeakObjectPtr<AEyeTerraEnemy>> Units;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Props;
    TArray<FVector> Trail;
    void Clear()
    {
        for (auto E:Units) { if (E.IsValid()) { E->Destroy(); } }
        for (auto E:Sentries) { if (E.IsValid()) { E->Destroy(); } }
        for (auto M:Props) { if (M.IsValid()) { M->DestroyComponent(); } }
    }
};
struct Region
{
    TArray<Group> Groups;
    TArray<Type> Deck;
    float Pulse=0, Next=6, Roof=4;
    int32 Planet=-1;
};
static TMap<TWeakObjectPtr<AEyeSurvivor>,Region> Regions;
static bool Ground(AEyeVoxelWorld* W,FVector& At,float Clearance=38.f)
{
    if (!W->IsGeneratedAt(At)) { return false; }
    const float Z=W->GroundZ(At);
    if (Z<(WaterLevel+1)*VoxelSize || Z>W->SampleAt(At).Height*VoxelSize+350.f) { return false; }
    At.Z=Z+3;
    return !W->BoxBlocked(At,FVector(Clearance,Clearance,190));
}
static void Prop(AEyeTerraDirector* D,Group& G,FVector Pos,FVector Size,FLinearColor Color,float Glow=0,float Pitch=0)
{
    auto* M=NewObject<UStaticMeshComponent>(D);
    M->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
    M->SetMaterial(0,EyeAssets::Material(TEXT("M_TerraBody")));
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetWorldLocationAndRotation(Pos,FRotator(Pitch,0,0));
    M->SetWorldScale3D(Size/100.);
    M->SetCustomPrimitiveDataVector4(0,FVector4(Color.R,Color.G,Color.B,Glow));
    M->RegisterComponent();
    G.Props.Add(M);
}
static void Stall(AEyeTerraDirector* D,Group& G,FVector P,int32 K)
{
    const FLinearColor Iron(.055f,.065f,.08f),Canvas=K==0?FLinearColor(.71f,.14f,.035f):K==1?FLinearColor(.025f,.4f,.42f):FLinearColor(.54f,.39f,.08f);
    for (int32 Side:{-1,1})
    {
        Prop(D,G,P+FVector(-95,Side*142,145),FVector(10,10,290),Iron);
        Prop(D,G,P+FVector(0,Side*142,260),FVector(305,10,10),Iron,0,-9);
    }
    for (int32 B=-3;B<=3;++B)
    {
        Prop(D,G,P+FVector(0,B*46,270),FVector(315,46,6),B%2?Canvas:FLinearColor(.78f,.66f,.44f),0,-9);
    }
    Prop(D,G,P+FVector(146,0,238),FVector(6,310,9),Canvas,4);
    Prop(D,G,P+FVector(-92,0,58),FVector(54,270,115),Iron);
    for (int32 J=-2;J<=2;++J) { Prop(D,G,P+FVector(-89,J*47,133),FVector(43,38,34),J%2?Canvas:Iron); }
}
static AEyeTerraEnemy* Recruit(AEyeTerraDirector* D,Group& G,const FVector& At,int32 Side)
{
    auto* E=D->SpawnEnemy(EEyeEnemyKind::Bandit,At);
    if (E)
    {
        E->MakeSoldier(Side,false);
        E->Tags.AddUnique(TEXT("FieldUnit"));
        E->SetPost(At,0,true);
        G.Units.Add(E);
    }
    return E;
}
static bool AwayFromPoints(AEyeTerraDirector* D,const FVector& Site)
{
    if (auto* L=EyeConquest::Get(D))
    {
        for (const auto& Pt:L->Points) { if (FVector::DistSquared2D(Pt.Feet(),Site)<FMath::Square(6500.f)) { return false; } }
    }
    return true;
}
static bool Place(AEyeTerraDirector* D,AEyeVoxelWorld* W,AEyeSurvivor* P,Region& R,Type Kind,bool Safe)
{
    const FVector Here=P->GetActorLocation();
    const int32 Friend=P->GetFaction(), Rival=(Friend+FMath::RandRange(1,2))%3;
    const int32 Owner=EyeConquest::PlanetOwner(D,R.Planet);
    const int32 Local=Safe?Friend:((Owner>=0 && Owner<3 && FMath::FRand()<.62f)?Owner:FMath::RandRange(0,2));
    Group G;
    G.Kind=Kind;
    G.Side=Kind==Type::Lost || Kind==Type::Relief ? Friend : Local;
    for (int32 Attempt=0;Attempt<24;++Attempt)
    {
        const bool High=Kind==Type::Roof;
        const double A=P->GetAnyView().Yaw+FMath::FRandRange(-108.f,108.f);
        FVector Site=Here+FRotator(0,A,0).Vector()*FMath::FRandRange(High?4800.f:3250.f,High?10500.f:7200.f);
        if (!W->IsGeneratedAt(Site) || D->IsSafeZone(Site,900.f) || PlanetAtWorld(Site.X)!=R.Planet) { continue; }
        bool Close=false;
        for (const Group& Existing:R.Groups) { if (FVector::Dist2D(Existing.Site,Site)<3700.f) { Close=true; break; } }
        if (Close) { continue; }
        if (High)
        {
            Site.Z=W->GroundZ(Site)+3.f;
            const float Above=Site.Z-W->SampleAt(Site).Height*VoxelSize;
            int32 Supports=0;
            for (int32 Sign:{-1,1})
            {
                for (const FVector& Axis:{FVector(155,0,0),FVector(0,155,0)})
                {
                    if (FMath::Abs(W->GroundZ(Site+Axis*Sign)-Site.Z)<60) { ++Supports; }
                }
            }
            if (Supports<3 || Above<1050 || Above>8600 || Site.Z<Here.Z+800 || W->BoxBlocked(Site,FVector(40,40,190))) { continue; }
            const FVector Toward=(Here-Site).GetSafeNormal2D();
            for (int32 Step=0;Step<16;++Step)
            {
                const FVector Test=Site+Toward*65;
                if (!W->IsGeneratedAt(Test) || FMath::Abs(W->GroundZ(Test)-Site.Z)>32 || W->BoxBlocked(Test,FVector(38,38,190))) { break; }
                Site=Test;
            }
            if (!W->LineOfSight(Site+FVector(0,0,155),Here+FVector(0,0,115))) { continue; }
            auto* E=Recruit(D,G,Site,Local);
            if (!E) { return false; }
            E->Tags.AddUnique(TEXT("RoofScout"));
            E->SetPost(Site,Toward.Rotation().Yaw,true);
        }
        else
        {
            if (!Ground(W,Site) || FMath::Abs(Site.Z-Here.Z)>1800) { continue; }
            if ((Kind==Type::Patrol || Kind==Type::Ambush) && !AwayFromPoints(D,Site)) { continue; }
            if (Kind==Type::Market)
            {
                TArray<FVector> Spots;
                for (int32 J=-1;J<=1;++J)
                {
                    FVector Q=Site+FVector(0,J*395,0);
                    if (!Ground(W,Q,165) || FMath::Abs(Q.Z-Site.Z)>65) { break; }
                    Spots.Add(Q);
                }
                if (Spots.Num()!=3) { continue; }
                for (int32 K=0;K<3;++K)
                {
                    if (auto* E=D->SpawnEnemy(EEyeEnemyKind::Trader,Spots[K]))
                    {
                        E->SetTeam(EyeTeam::Bandits,false); E->SetArmed(false);
                        E->TraderKind=K==0?0:K+1;
                        E->NpcName=K==0?TEXT("Ruggine"):K==1?TEXT("Ottone"):TEXT("Scintilla");
                        E->SetPost(Spots[K],0,true);
                        G.Units.Add(E); Stall(D,G,Spots[K],K);
                    }
                }
            }
            else
            {
                const int32 Count=Kind==Type::Ambush?6:Kind==Type::Patrol?4:3;
                for (int32 K=0;K<Count;++K)
                {
                    const bool Foe=Kind==Type::Ambush && K>=3;
                    FVector Q=Site+FVector(Foe?1900:-(K%2)*145,((K%3)-1)*195,0);
                    if (!Ground(W,Q) || FMath::Abs(Q.Z-Site.Z)>240) { continue; }
                    const int32 Side=Kind==Type::Ambush?(Foe?Rival:Friend):G.Side;
                    if (auto* E=Recruit(D,G,Q,Side))
                    {
                        if (Kind==Type::Ambush) { E->ClearPost(); E->SetHome(Site,3000); E->Alert(Site+FVector(Foe?0:1900,0,0)); }
                    }
                }
            }
        }
        if (G.Units.IsEmpty() || (Kind==Type::Lost && G.Units.Num()<2) || (Kind==Type::Ambush && G.Units.Num()<4))
        { G.Clear(); return false; }
        G.Site=Site; G.Goal=Site;
        if (Kind==Type::Lost)
        {
            float Best=19500.f;
            if (auto* L=EyeConquest::Get(D))
            {
                for (int32 I=0;I<L->Points.Num();++I)
                {
                    const FVector Q=L->Points[I].Feet();
                    const float Dist=FVector::Dist2D(Q,Site);
                    if (Dist>5500 && Dist<Best && EyeConquest::PointOwner(D,I)==Friend)
                    { Best=Dist; G.Base=Q; G.Point=I; }
                }
            }
            FPlace Home;
            if (W->GetGen().HomeBunker(Home))
            {
                FVector Q((Home.Center.X+.5)*VoxelSize,(Home.Center.Y+.5)*VoxelSize,Here.Z);
                if (FVector::Dist2D(Q,Site)<Best && W->IsGeneratedAt(Q)) { G.Base=Q; G.Point=-2; }
            }
            if (G.Point==-1)
            {
                bool Found=false;
                for (int32 I=0;I<16;++I)
                {
                    FVector Q=Here+(Here-Site).GetSafeNormal2D().RotateAngleAxis(I*17,FVector::UpVector)*FMath::FRandRange(3200.f,6200.f);
                    if (FVector::Dist2D(Q,Site)<6100 || !Ground(W,Q,85)) { continue; }
                    G.Base=Q; Found=true; break;
                }
                if (!Found) { G.Clear(); return false; }
                Prop(D,G,G.Base+FVector(0,0,235),FVector(14,14,470),FLinearColor(.12f,.16f,.2f));
                Prop(D,G,G.Base+FVector(0,90,405),FVector(15,180,90),FLinearColor(.08f,.96f,.75f),3);
                Stall(D,G,G.Base+FVector(0,-195,0),1);
                for (int32 Sign:{-1,1})
                {
                    FVector Post=G.Base+FVector(Sign*365,190,0);
                    if (Ground(W,Post))
                    {
                        if (auto* Guard=D->SpawnEnemy(EEyeEnemyKind::Bandit,Post))
                        {
                            Guard->MakeSoldier(Friend,true);
                            Guard->SetPost(Post,Sign>0?0:180,true);
                            Guard->Tags.AddUnique(TEXT("FieldUnit"));
                            G.Sentries.Add(Guard);
                        }
                    }
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("EyeRoad planet=%d type=%d units=%d"),R.Planet,int32(Kind),G.Units.Num());
        R.Groups.Add(MoveTemp(G)); return true;
    }
    return false;
}
static bool Step(AEyeTerraDirector* D,AEyeVoxelWorld* W,AEyeSurvivor* P,Group& G,float Dt)
{
    G.Age+=Dt; G.Order-=Dt;
    const FVector Here=P->GetActorLocation();
    G.Units.RemoveAll([](const auto& Unit){return !Unit.IsValid() || Unit->IsDead();});
    if (G.Units.IsEmpty())
    {
        if (G.Joined && !G.Done) { P->ShowMessage(TEXT("Segnale perso | Nessun superstite"),3.f,true); }
        return false;
    }
    const float Distance=FVector::Dist2D(Here,G.Site);
    if (!G.Joined && (Distance>21000 || (G.Age>185 && Distance>9000))) { return false; }
    if (G.Done) { return G.Age<45 && Distance<13500; }
    if (G.Kind==Type::Patrol && G.Order<=0)
    {
        G.Order=3.f;
        if (FVector::Dist2D(G.Units[0]->GetActorLocation(),G.Goal)<460)
        {
            // la ronda: un giro vero attorno al posto, una tappa dopo l'altra (prima erano punti a caso)
            ++G.Leg;
            for (int32 K=0;K<8;++K)
            {
                FVector Q=G.Site+FRotator(0,G.Leg*50.f+K*45.f,0).Vector()*(2600.f-K*170.f);
                if (Ground(W,Q) && !D->IsSafeZone(Q) && W->LineOfSight(G.Units[0]->GetHeadLocation(),Q+FVector(0,0,130))) { G.Goal=Q; break; }
            }
        }
        const FVector Axis=(G.Goal-G.Units[0]->GetActorLocation()).GetSafeNormal2D();
        for (int32 I=0;I<G.Units.Num();++I)
        {
            FVector Q=G.Goal-Axis*(I*165)+FVector(-Axis.Y,Axis.X,0)*((I%2)*210);
            if (Ground(W,Q)) { G.Units[I]->SetPost(Q,Axis.Rotation().Yaw,false); }
        }
    }
    if (G.Kind==Type::Relief && Distance<460)
    {
        D->SpawnItem(Here+FVector(0,0,60),EyeItems::Teeth,12);
        P->ShowMessage(TEXT("Rifornimenti della pattuglia | 12 denti"),3.f,true);
        G.Done=true; G.Age=0;
    }
    if (G.Kind!=Type::Lost) { return true; }
    if (P->GetFaction()!=G.Side) { return false; }
    if (!G.Joined)
    {
        if (Distance>560 || !W->LineOfSight(Here+FVector(0,0,145),G.Units[0]->GetHeadLocation())) { return true; }
        G.Joined=true;

        P->ShowMessage(TEXT("Squadra recuperata | Rientra con i superstiti"),4.f,true);
    }
    if (G.Point>=0 && EyeConquest::PointOwner(D,G.Point)!=G.Side)
    {
        G.Base=G.Site; G.Point=-1;
        Prop(D,G,G.Base+FVector(0,0,210),FVector(16,16,420),FLinearColor(.06f,.9f,.65f),2);
        P->ShowMessage(TEXT("Base perduta | Ripiega sul punto di recupero"),4.f,true);
    }
    if (P->IsRiding()) { G.Away+=Dt; return G.Away<24.f; }
    if (G.Trail.IsEmpty() || FVector::Dist2D(G.Trail.Last(),Here)>160)
    {
        G.Trail.Add(Here);
        if (G.Trail.Num()>90) { G.Trail.RemoveAt(0); }
    }
    int32 Arrived=0;
    float Far=0;
    const float Radius=G.Point==-2?2300.f:1150.f;
    for (int32 I=0;I<G.Units.Num();++I)
    {
        auto* E=G.Units[I].Get();
        const FVector Feet=E->GetActorLocation();
        const float Gap=FVector::Dist(Feet,Here);
        Far=FMath::Max(Far,Gap);
        if (FVector::Dist2D(Feet,G.Base)<Radius && (G.Point==-2 || FMath::Abs(Feet.Z-G.Base.Z)<650)) { ++Arrived; }
        if (Gap<330+I*90) { E->SetPost(Feet,(Here-Feet).Rotation().Yaw,true); continue; }
        FVector Goal=G.Trail[0];
        double Closest=1.e30;
        int32 Anchor=0;
        for (int32 J=0;J<G.Trail.Num();++J)
        {
            const double GapSq=FVector::DistSquared(Feet,G.Trail[J]);
            if (GapSq<Closest) { Closest=GapSq; Anchor=J; }
        }
        Goal=G.Trail[FMath::Min(Anchor+2,G.Trail.Num()-1)];
        for (int32 J=FMath::Min(Anchor+14,G.Trail.Num()-1);J>=Anchor+2;--J)
        {
            const FVector Q=G.Trail[J];
            if (W->LineOfSight(Feet+FVector(0,0,85),Q+FVector(0,0,85)) && W->LineOfSight(Feet+FVector(0,0,155),Q+FVector(0,0,155))) { Goal=Q; break; }
        }
        E->SetPost(Goal,(Goal-Feet).Rotation().Yaw,false);
    }
    G.Away=Far>13000?G.Away+Dt:0;
    const auto Status=EyeRoadRules::Escort(G.Units.Num(),Arrived,Far,G.Away,FVector::Dist2D(Here,G.Base),Radius);
    if (Status==EyeRoadRules::Outcome::Lost) { P->ShowMessage(TEXT("Scorta interrotta | Squadra fuori portata"),3.f,true); return false; }
    if (Status==EyeRoadRules::Outcome::Complete)
    {
        G.Done=true; G.Age=0; G.Site=G.Base;
        const int32 Prize=EyeRoadRules::Reward(Arrived);
        D->SpawnItem(Here+FVector(0,0,60),EyeItems::Teeth,Prize);
        P->ShowMessage(FString::Printf(TEXT("Rientro completato | %d salvati | %d denti"),Arrived,Prize),5.f,true);
        for (auto E:G.Units) { E->ClearPost(); E->SetHome(G.Base,950); }
    }
    return true;
}
static void Tick(AEyeTerraDirector* D,AEyeSurvivor* P,float Dt,bool HomePlanet)
{
    for (auto It=Regions.CreateIterator();It;++It)
    {
        if (!It.Key().IsValid()) { for (auto& G:It.Value().Groups) { G.Clear(); } It.RemoveCurrent(); }
    }
    auto& R=Regions.FindOrAdd(P);
    R.Pulse+=Dt;
    if (R.Pulse<.32f) { return; }
    const float Delta=R.Pulse; R.Pulse=0;
    auto* W=AEyeVoxelWorld::Get(D);
    if (!W) { return; }
    const FVector Here=P->GetActorLocation();
    const int32 Pl=PlanetAtWorld(Here.X);
    if (Pl!=R.Planet)
    {
        for (auto& G:R.Groups) { G.Clear(); }
        R=Region(); R.Planet=Pl;
    }
    for (int32 I=R.Groups.Num()-1;I>=0;--I)
    {
        auto& G=R.Groups[I];
        if (!Step(D,W,P,G,Delta)) { G.Clear(); R.Groups.RemoveAtSwap(I); }
    }
    if (P->IsRiding() || P->IsInEditor() || P->IsInMenu() || D->IsSafeZone(Here) ||
        !W->IsGeneratedAt(Here) || FMath::Abs(Here.Z-W->GroundNear(Here,130))>500) { return; }
    const bool Safe=HomePlanet || D->IsGrace();
    static const bool Preview=FParse::Param(FCommandLine::Get(),TEXT("EyeRoadTest"));
    R.Next-=Delta; R.Roof-=Delta;
    auto Active=[&](Type K){return R.Groups.ContainsByPredicate([K](const Group& G){return G.Kind==K;});};
    if (R.Roof<=0 && !Active(Type::Roof) && R.Groups.Num()<5)
    {
        R.Roof=Place(D,W,P,R,Type::Roof,Safe)?55.f:8.f;
    }
    if (R.Next>0 || R.Groups.Num()>=4) { return; }
    if (R.Deck.IsEmpty())
    {
        R.Deck={Type::Market,Type::Lost,Type::Patrol,Type::Relief,Type::Ambush};
        if (Preview) { R.Deck={Type::Ambush,Type::Relief,Type::Patrol,Type::Lost,Type::Market}; }
        else { for (int32 I=4;I>0;--I) { R.Deck.Swap(I,FMath::RandRange(0,I)); } }
    }
    const Type K=R.Deck.Pop();
    R.Next=3.f;
    if (!EyeRoadRules::Eligible(Safe,K==Type::Ambush,R.Groups.Num(),Active(K))) { return; }
    if (Place(D,W,P,R,K,Safe)) { R.Next=Preview?7.f:FMath::FRandRange(22.f,40.f); }
}
bool Marker(AEyeSurvivor* P,FVector& At,FString& Label,FLinearColor& Tint)
{
    const Region* R=Regions.Find(P);
    if (!R) { return false; }
    float Best=8200;
    for (const auto& G:R->Groups)
    {
        if (G.Kind==Type::Ambush && !G.Units.ContainsByPredicate([P](const auto& E){return E.IsValid() && E->IsHostileTo(P);})) { continue; }
        if (G.Done || G.Units.IsEmpty() || G.Kind==Type::Roof || G.Kind==Type::Patrol) { continue; }
        const float Dist=FVector::Dist2D(P->GetActorLocation(),G.Site);
        if (Dist>Best && !G.Joined) { continue; }
        Tint=FLinearColor(.23f,1,.78f);
        At=G.Site;
        Best=Dist;
        if (G.Joined)
        {
            At=G.Base;
            Label=FString::Printf(TEXT("%s  |  %d in scorta"),G.Point==-1?TEXT("Campo alleato"):TEXT("Base alleata"),G.Units.Num());
            float Far=2400;
            for (auto E:G.Units)
            {
                if (!E.IsValid()) { continue; }
                const float Gap=FVector::Dist(P->GetActorLocation(),E->GetActorLocation());
                if (Gap>Far) { At=E->GetActorLocation(); Far=Gap; Label=TEXT("Attendi la squadra"); Tint=FLinearColor(1,.63f,.25f); }
            }
            return true;
        }
        if (G.Kind==Type::Market) { Label=TEXT("Mercato bandito  |  F per scambiare"); Tint=FLinearColor(1,.71f,.26f); }
        else if (G.Kind==Type::Lost) { Label=TEXT("SOS  |  Squadra dispersa"); }
        else if (G.Kind==Type::Relief) { Label=TEXT("Rifornimenti alleati"); }
        else { Label=TEXT("Scontro tra pattuglie"); Tint=FLinearColor(1,.45f,.24f); }
    }
    return !Label.IsEmpty();
}
}
