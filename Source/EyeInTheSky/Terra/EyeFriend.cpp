#include "Terra/EyeFriend.h"
#include "Terra/EyeSurvivor.h"
#include "Core/EyeAssets.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "IWebSocket.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "WebSocketsModule.h"

namespace
{
	constexpr uint32 FriendMagic = 0x32455945; // "EYE2"

	struct FFriendPacket
	{
		uint32 Magic;
		uint32 Id;
		float X, Y, Z; // piedi
		float Yaw;
	};

	/** Stringa MQTT: due byte di lunghezza e poi il testo. */
	void AddString(TArray<uint8>& Out, const FString& Text)
	{
		const FTCHARToUTF8 Utf8(*Text);
		Out.Add((uint8)(Utf8.Length() >> 8));
		Out.Add((uint8)(Utf8.Length() & 255));
		Out.Append(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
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

	// amico.txt accanto a EyeInTheSky.exe: "stanza=..." (e, se serve, "server=...")
	ServerUrl = TEXT("ws://broker.hivemq.com:8000/mqtt");
	FString Room = TEXT("eyeinthesky-default");
	TArray<FString> Lines;
	FFileHelper::LoadFileToStringArray(Lines, *FPaths::Combine(FPaths::RootDir(), TEXT("amico.txt")));
	for (FString& Line : Lines)
	{
		Line.TrimStartAndEndInline();
		FString Key, Value;
		if (Line.StartsWith(TEXT("#")) || !Line.Split(TEXT("="), &Key, &Value))
		{
			continue;
		}
		Key.TrimStartAndEndInline();
		Value.TrimStartAndEndInline();
		if (Key == TEXT("stanza") && !Value.IsEmpty()) { Room = Value; }
		if (Key == TEXT("server") && !Value.IsEmpty()) { ServerUrl = Value; }
	}
	// niente caratteri speciali nel nome della stanza (# e + in MQTT sono jolly)
	FString Clean;
	for (const TCHAR C : Room.Left(64))
	{
		if (FChar::IsAlnum(C) || C == TEXT('-') || C == TEXT('_')) { Clean.AppendChar(C); }
	}
	Topic = TEXT("eyeinthesky/") + Clean;
	MyId = FGuid::NewGuid().A | 1;
	Connect();
}

void AEyeFriend::EndPlay(const EEndPlayReason::Type Reason)
{
	Disconnect();
	Super::EndPlay(Reason);
}

void AEyeFriend::Connect()
{
	Disconnect();
	FModuleManager::LoadModuleChecked<FWebSocketsModule>(TEXT("WebSockets"));
	Socket = FWebSocketsModule::Get().CreateWebSocket(ServerUrl, TEXT("mqtt"));
	Socket->OnConnected().AddWeakLambda(this, [this]()
	{
		TArray<uint8> Body;
		AddString(Body, TEXT("MQTT"));
		Body.Append({ 4, 2, 0, 60 }); // versione 3.1.1, sessione pulita, 60 s
		AddString(Body, FString::Printf(TEXT("eye-%08x"), MyId));
		SendPacket(0x10, Body);
	});
	Socket->OnRawMessage().AddWeakLambda(this, [this](const void* Data, SIZE_T Size, SIZE_T)
	{
		OnBytes(static_cast<const uint8*>(Data), (int32)Size);
	});
	Socket->Connect();
}

void AEyeFriend::Disconnect()
{
	if (Socket.IsValid())
	{
		Socket->OnConnected().Clear();
		Socket->OnRawMessage().Clear();
		Socket->Close();
		Socket.Reset();
	}
	Inbox.Reset();
	bJoined = false;
}

void AEyeFriend::SendPacket(uint8 Type, const TArray<uint8>& Body)
{
	if (!Socket.IsValid() || !Socket->IsConnected())
	{
		return;
	}
	TArray<uint8> Out;
	Out.Add(Type);
	int32 Length = Body.Num();
	do
	{
		uint8 Byte = Length & 127;
		Length >>= 7;
		Out.Add(Length > 0 ? (Byte | 128) : Byte);
	} while (Length > 0);
	Out.Append(Body);
	Socket->Send(Out.GetData(), Out.Num(), true);
}

void AEyeFriend::OnBytes(const uint8* Data, int32 Size)
{
	Inbox.Append(Data, Size);
	// I pacchetti arrivano anche spezzati o attaccati: si legge finche' ce n'e' uno intero.
	while (Inbox.Num() >= 2)
	{
		int32 Length = 0, Pos = 1, Shift = 0;
		bool bComplete = false;
		while (Pos < Inbox.Num() && Pos <= 4)
		{
			const uint8 Byte = Inbox[Pos++];
			Length |= (Byte & 127) << Shift;
			Shift += 7;
			if (!(Byte & 128)) { bComplete = true; break; }
		}
		if (Length > 4096 || (!bComplete && Pos > 4))
		{
			Inbox.Reset(); // roba che non e' nostra
			return;
		}
		if (!bComplete || Inbox.Num() < Pos + Length)
		{
			return;
		}
		HandlePacket(Inbox[0], Inbox.GetData() + Pos, Length);
		if (Inbox.Num() < Pos + Length)
		{
			return;
		}
		Inbox.RemoveAt(0, Pos + Length);
	}
}

void AEyeFriend::HandlePacket(uint8 Type, const uint8* Body, int32 Size)
{
	if ((Type & 0xF0) == 0x20 && Size >= 2 && Body[1] == 0) // CONNACK: entra nella stanza
	{
		TArray<uint8> Sub = { 0, 1 };
		AddString(Sub, Topic);
		Sub.Add(0);
		SendPacket(0x82, Sub);
	}
	else if ((Type & 0xF0) == 0x90) // SUBACK
	{
		if (!bJoined)
		{
			bJoined = true;
			Say(TEXT("ONLINE: ASPETTO IL TUO AMICO"));
		}
	}
	else if ((Type & 0xF0) == 0x30 && Size >= 2) // PUBLISH
	{
		const int32 Skip = 2 + ((Body[0] << 8) | Body[1]);
		FFriendPacket Packet;
		if (Size - Skip != (int32)sizeof(Packet))
		{
			return;
		}
		FMemory::Memcpy(&Packet, Body + Skip, sizeof(Packet));
		if (Packet.Magic != FriendMagic || Packet.Id == MyId
			|| !FMath::IsFinite(Packet.X) || !FMath::IsFinite(Packet.Y) || !FMath::IsFinite(Packet.Z) || !FMath::IsFinite(Packet.Yaw))
		{
			return;
		}
		if (bHere && Packet.Id != FriendId)
		{
			return; // si segue un amico solo
		}
		FriendId = Packet.Id;
		TargetPos = FVector(Packet.X, Packet.Y, Packet.Z);
		TargetYaw = Packet.Yaw;
		Silence = 0.f;
		if (!bHere)
		{
			bHere = true;
			SetActorHiddenInGame(false);
			SetActorLocation(TargetPos);
			Say(TEXT("IL TUO AMICO E' QUI"));
		}
	}
}

void AEyeFriend::Say(const TCHAR* Text)
{
	if (AEyeSurvivor* Me = Cast<AEyeSurvivor>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Me->ShowMessage(Text, 4.f);
	}
}

void AEyeFriend::SendPosition()
{
	const APawn* Me = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Me)
	{
		return;
	}
	const FVector P = Me->GetActorLocation();
	const FFriendPacket Packet{ FriendMagic, MyId, (float)P.X, (float)P.Y, (float)P.Z, (float)Me->GetActorRotation().Yaw };
	TArray<uint8> Body;
	AddString(Body, Topic);
	Body.Append(reinterpret_cast<const uint8*>(&Packet), sizeof(Packet));
	SendPacket(0x30, Body);
}

void AEyeFriend::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Silence += DeltaSeconds;

	// Caduta la linea (o mai salita): si riprova ogni 10 secondi.
	RetryClock += DeltaSeconds;
	if (Socket.IsValid() && Socket->IsConnected() && bJoined)
	{
		RetryClock = 0.f;
		SendClock += DeltaSeconds;
		if (SendClock >= 0.1f) // 10 volte al secondo
		{
			SendClock = 0.f;
			SendPosition();
		}
		PingClock += DeltaSeconds;
		if (PingClock >= 20.f)
		{
			PingClock = 0.f;
			SendPacket(0xC0, TArray<uint8>());
		}
	}
	else if (RetryClock >= 10.f)
	{
		RetryClock = 0.f;
		Connect();
	}

	if (bHere && Silence > 4.f)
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
	EyeAssets::PutShape(C, Shape);
	C->SetRelativeLocationAndRotation(At, Rot);
	C->SetRelativeScale3D(SizeCm / 100.f); // le forme base sono larghe 100 cm
	EyeAssets::Smooth(C);   // (Claude di Manu) spigoli smussati veri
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
