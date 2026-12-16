#include "Terra/EyeFriend.h"
#include "Terra/EyeSurvivor.h"
#include "Core/EyeAssets.h"

#include "Common/UdpSocketBuilder.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

namespace
{
	constexpr int32 FriendPort = 7777;
	constexpr uint32 FriendMagic = 0x31455945; // "EYE1"

	struct FFriendPacket
	{
		uint32 Magic;
		float X, Y, Z; // piedi
		float Yaw;
	};

	/** L'IP di chi ospita: da -amico= o dalla prima riga utile di amico.txt. Vuoto = ospiti tu. */
	FString ReadHostAddress()
	{
		FString Address;
		if (FParse::Value(FCommandLine::Get(), TEXT("amico="), Address))
		{
			return Address;
		}
		TArray<FString> Lines;
		FFileHelper::LoadFileToStringArray(Lines, *FPaths::Combine(FPaths::RootDir(), TEXT("amico.txt")));
		for (FString& Line : Lines)
		{
			Line.TrimStartAndEndInline();
			if (!Line.IsEmpty() && !Line.StartsWith(TEXT("#")))
			{
				return Line;
			}
		}
		return FString();
	}
}

AEyeFriend::AEyeFriend()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Feet"));
}

void AEyeFriend::BeginPlay()
{
	Super::BeginPlay();
	BuildBody();
	SetActorHiddenInGame(true);
	OpenSocket();
}

void AEyeFriend::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Socket)
	{
		Socket->Close();
		ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(Socket);
		Socket = nullptr;
	}
	Super::EndPlay(Reason);
}

void AEyeFriend::OpenSocket()
{
	const FString HostAddress = ReadHostAddress();
	bHost = HostAddress.IsEmpty();
	if (!bHost)
	{
		FIPv4Address Ip;
		if (!FIPv4Address::Parse(HostAddress, Ip))
		{
			UE_LOG(LogTemp, Warning, TEXT("amico.txt: '%s' non e' un indirizzo IP."), *HostAddress);
			return;
		}
		Peer = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr();
		Peer->SetIp(Ip.Value);
		Peer->SetPort(FriendPort);
	}
	Socket = FUdpSocketBuilder(TEXT("EyeFriend")).AsNonBlocking().BoundToPort(bHost ? FriendPort : 0).Build();
}

void AEyeFriend::Send()
{
	const APawn* Me = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Socket || !Peer.IsValid() || !Me)
	{
		return;
	}
	const FVector P = Me->GetActorLocation();
	const FFriendPacket Packet{ FriendMagic, (float)P.X, (float)P.Y, (float)P.Z, (float)Me->GetActorRotation().Yaw };
	int32 Sent = 0;
	Socket->SendTo(reinterpret_cast<const uint8*>(&Packet), sizeof(Packet), Sent, *Peer);
}

void AEyeFriend::Receive()
{
	if (!Socket)
	{
		return;
	}
	TSharedRef<FInternetAddr> From = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr();
	uint8 Data[64];
	int32 Read = 0;
	// Al massimo 32 pacchetti a fotogramma.
	for (int32 i = 0; i < 32 && Socket->RecvFrom(Data, sizeof(Data), Read, *From); ++i)
	{
		FFriendPacket Packet;
		if (Read != sizeof(Packet))
		{
			continue;
		}
		FMemory::Memcpy(&Packet, Data, sizeof(Packet));
		if (Packet.Magic != FriendMagic || !FMath::IsFinite(Packet.X) || !FMath::IsFinite(Packet.Y) || !FMath::IsFinite(Packet.Z) || !FMath::IsFinite(Packet.Yaw))
		{
			continue;
		}
		if (bHost)
		{
			// Si risponde a chi ha scritto per primo; un altro entra solo se quello tace.
			if (Peer.IsValid() && !(*Peer == *From) && bHere)
			{
				continue;
			}
			Peer = From->Clone();
		}
		TargetPos = FVector(Packet.X, Packet.Y, Packet.Z);
		TargetYaw = Packet.Yaw;
		Silence = 0.f;
		if (!bHere)
		{
			bHere = true;
			SetActorHiddenInGame(false);
			SetActorLocation(TargetPos);
			if (AEyeSurvivor* Me = Cast<AEyeSurvivor>(UGameplayStatics::GetPlayerPawn(this, 0)))
			{
				Me->ShowMessage(TEXT("IL TUO AMICO E' QUI"), 4.f);
			}
		}
	}
}

void AEyeFriend::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Silence += DeltaSeconds;
	Receive();

	SendClock += DeltaSeconds;
	if (SendClock >= 0.05f) // 20 volte al secondo
	{
		SendClock = 0.f;
		Send();
	}

	if (bHere && Silence > 3.f)
	{
		bHere = false;
		SetActorHiddenInGame(true);
	}
	if (bHere)
	{
		Animate(DeltaSeconds);
	}
}

void AEyeFriend::Animate(float Dt)
{
	const FVector Old = GetActorLocation();
	// Un salto lungo (morte, teletrasporto) non si interpola.
	const FVector New = FVector::Dist(Old, TargetPos) > 1500.f ? TargetPos : FMath::VInterpTo(Old, TargetPos, Dt, 14.f);
	SetActorLocationAndRotation(New, FMath::RInterpTo(GetActorRotation(), FRotator(0.f, TargetYaw, 0.f), Dt, 12.f));

	const float Speed = FVector::Dist2D(Old, New) / FMath::Max(Dt, 0.001f);
	WalkAmount = FMath::FInterpTo(WalkAmount, FMath::Clamp(Speed / 300.f, 0.f, 1.3f), Dt, 8.f);
	WalkPhase += FMath::Min(Speed, 1200.f) / 75.f * PI * Dt;

	for (int32 i = 0; i < Hips.Num(); ++i)
	{
		const float F = WalkPhase + i * PI;
		const float Swing = FMath::Sin(F) * 28.f * WalkAmount; // gradi, positivo = gamba avanti
		Hips[i]->SetRelativeRotation(FRotator(Swing, 0.f, 0.f));
		Knees[i]->SetRelativeRotation(FRotator(-FMath::Max(0.f, FMath::Cos(F)) * 50.f * WalkAmount, 0.f, 0.f));
		Shoulders[i]->SetRelativeRotation(FRotator(-Swing * 0.8f, 0.f, 0.f));
		Tails[i]->SetRelativeRotation(FRotator(Swing * 0.5f, 0.f, 0.f));
	}
}

USceneComponent* AEyeFriend::Joint(USceneComponent* Parent, const FVector& At)
{
	USceneComponent* C = NewObject<USceneComponent>(this);
	C->SetupAttachment(Parent);
	C->SetRelativeLocation(At);
	C->RegisterComponent();
	AddInstanceComponent(C);
	return C;
}

UStaticMeshComponent* AEyeFriend::Part(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, uint32 Hex, float Rough, float Metal, const FRotator& Rot)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(Parent);
	C->SetStaticMesh(EyeAssets::Shape(Shape));
	C->SetRelativeLocationAndRotation(At, Rot);
	C->SetRelativeScale3D(SizeCm / 100.f); // le forme base sono larghe 100 cm
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->RegisterComponent();
	AddInstanceComponent(C);
	const FColor Color((Hex >> 16) & 255, (Hex >> 8) & 255, Hex & 255);
	EyeAssets::ApplySurface(C, FLinearColor(Color), Rough, Metal);
	return C;
}

// Il corpo del sito 3D (portfolio, kaoss3d/corpo.js): spolverino aperto, camicia
// rossa, cintura con le cartucce, pantaloni e scarponi. Stessi colori e misure.
// La' si vede solo da dentro: testa, spalle e braccia sono aggiunte per l'amico.
void AEyeFriend::BuildBody()
{
	const uint32 Coat = 0x221d18, Lining = 0x3a0c0c, Shirt = 0x5a1512, Trousers = 0x18191b, Leather = 0x120e0b,
		Sole = 0x050505, Belt = 0x2c1d12, Steel = 0x8a8272, Cartridge = 0x9a1410, Brass = 0xb08a3a, Lapel = 0x2e2720,
		Skin = 0xc49070, Hair = 0x1a120c;
	const TCHAR* Cube = TEXT("Cube");
	const TCHAR* Cyl = TEXT("Cylinder");
	const TCHAR* Ball = TEXT("Sphere");
	USceneComponent* Root = RootComponent;

	// busto: camicia, spolverino (dietro e ai fianchi), baveri, bottoni
	Part(Root, Cube, FVector(0, 0, 124), FVector(19, 27, 50), Shirt);
	Part(Root, Cube, FVector(-11, 0, 126), FVector(4, 39, 52), Coat);
	for (const float Side : { -1.f, 1.f })
	{
		Part(Root, Cube, FVector(-1, Side * 16.5f, 126), FVector(21, 6, 52), Coat);
		Part(Root, Cube, FVector(10, Side * 11.f, 126), FVector(2, 7, 50), Coat);
		Part(Root, Cube, FVector(11, Side * 9.f, 134), FVector(1.5f, 4, 29), Lapel, 0.9f, 0.f, FRotator(0, 0, Side * 6.f));
	}
	for (int32 i = 0; i < 3; ++i)
	{
		Part(Root, Ball, FVector(10, 0, 109 + i * 10), FVector(2), Brass, 0.3f, 0.9f);
	}

	// cintura, fibbia e le cartucce del fucile nei passanti
	Part(Root, Cube, FVector(0, 0, 100), FVector(22, 37, 5), Belt, 0.55f);
	Part(Root, Cube, FVector(11.5f, 0, 100), FVector(2, 6, 5), Steel, 0.3f, 0.9f);
	for (int32 i = 0; i < 7; ++i)
	{
		const float Y = 5.f + i * 2.4f;
		Part(Root, Cyl, FVector(12, Y, 101), FVector(1.9f, 1.9f, 5), Cartridge, 0.45f);
		Part(Root, Cyl, FVector(12, Y, 98), FVector(2.1f, 2.1f, 1.3f), Brass, 0.3f, 0.9f);
	}

	// spalle, collo, testa
	Part(Root, Cube, FVector(-1, 0, 150), FVector(22, 43, 9), Coat);
	Part(Root, Cyl, FVector(0, 0, 157), FVector(9, 9, 8), Skin);
	Part(Root, Ball, FVector(0, 0, 170), FVector(22, 21, 24), Skin, 0.7f);
	Part(Root, Ball, FVector(-2, 0, 175), FVector(23, 22, 18), Hair);
	for (const float Side : { -1.f, 1.f })
	{
		Part(Root, Ball, FVector(10, Side * 4.f, 171), FVector(2), Sole, 0.4f);
	}

	// bacino
	Part(Root, Cube, FVector(0, 0, 96), FVector(19, 30, 14), Trousers);

	for (const float Side : { -1.f, 1.f })
	{
		// braccia
		USceneComponent* Shoulder = Joint(Root, FVector(0, Side * 24.f, 148));
		Shoulders.Add(Shoulder);
		Part(Shoulder, Cyl, FVector(0, 0, -15), FVector(10, 10, 32), Coat);
		Part(Shoulder, Ball, FVector(0, 0, -30), FVector(9), Coat);
		Part(Shoulder, Cyl, FVector(0, 0, -43), FVector(8.5f, 8.5f, 27), Coat);
		Part(Shoulder, Ball, FVector(0, 0, -59), FVector(8, 6, 10), Leather, 0.5f);

		// falde dello spolverino, dietro e ai fianchi (davanti resta aperto)
		USceneComponent* Tail = Joint(Root, FVector(0, Side * 10.f, 100));
		Tails.Add(Tail);
		Part(Tail, Cube, FVector(-13, Side * 1.f, -31), FVector(3, 20, 62), Coat);
		Part(Tail, Cube, FVector(-4, Side * 11.f, -31), FVector(17, 3, 62), Coat);
		Part(Tail, Cube, FVector(-11, 0, -31), FVector(1, 18, 61), Lining, 0.8f);

		// gambe: coscia, ginocchio, stinco, scarpone
		USceneComponent* Hip = Joint(Root, FVector(0, Side * 9.5f, 95));
		Hips.Add(Hip);
		Part(Hip, Cyl, FVector(0, 0, -22), FVector(16.5f, 16.5f, 44), Trousers);
		USceneComponent* Knee = Joint(Hip, FVector(0, 0, -44));
		Knees.Add(Knee);
		Part(Knee, Ball, FVector(0, 0, 0), FVector(14.5f), Trousers);
		Part(Knee, Cyl, FVector(0, 0, -15), FVector(13.5f, 13.5f, 30), Trousers);
		Part(Knee, Cyl, FVector(0, 0, -36), FVector(14.5f, 14.5f, 17), Leather, 0.48f);
		Part(Knee, Cube, FVector(5.5f, 0, -44.5f), FVector(27, 13, 9), Leather, 0.48f);
		Part(Knee, Cube, FVector(5.8f, 0, -49), FVector(29, 14, 2.8f), Sole, 0.85f);
		Part(Knee, Ball, FVector(16.5f, 0, -45), FVector(11, 13, 9), Leather, 0.48f);
	}
}
