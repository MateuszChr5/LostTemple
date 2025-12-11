#include "Portal.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "LostTempleCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

/**
 * @name APortal
 * @param None
 * @description Konstruktor klasy portalu. Tworzy komponenty: Mesh, CollisionBox, PortalSound. Ustawia początkową widoczność i kolizję portalu oraz konfigurację dźwięku.
 * @author Mateusz Chryc
 */
APortal::APortal()
{
    PrimaryActorTick.bCanEverTick = true;

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    RootComponent = Mesh;

    CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
    CollisionBox->SetupAttachment(RootComponent);
    CollisionBox->SetBoxExtent(FVector(100.f, 20.f, 150.f));
    CollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    CollisionBox->SetCollisionResponseToAllChannels(ECR_Overlap);
    CollisionBox->OnComponentBeginOverlap.AddDynamic(this, &APortal::OnOverlapBegin);

    PortalSound = CreateDefaultSubobject<UAudioComponent>(TEXT("PortalSound"));
    PortalSound->SetupAttachment(RootComponent);
    PortalSound->bAutoActivate = false;
    PortalSound->bAllowSpatialization = true;
    PortalSound->bOverrideAttenuation = true;
    PortalSound->SetVolumeMultiplier(0.0f);
    PortalSound->bIsUISound = false;

    PortalSound->AttenuationOverrides.AttenuationShape = EAttenuationShape::Sphere;
    PortalSound->AttenuationOverrides.AttenuationShapeExtents = FVector(500.f);
    PortalSound->AttenuationOverrides.FalloffDistance = 3000.f;
    PortalSound->AttenuationOverrides.DistanceAlgorithm = EAttenuationDistanceModel::Logarithmic;

    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);
}

/**
 * @name Tick
 * @param DeltaTime - czas od ostatniej klatki
 * @description Dynamicznie ustawia głośność portalu w zależności od odległości gracza.
 * @author Mateusz Chryc
 */
void APortal::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!PortalSound || !PortalSoundAsset) return;

    APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    if (!PC) return;

    APawn* PlayerPawn = PC->GetPawn();
    if (!PlayerPawn) return;

    float Distance = FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation());
    const float MaxDistance = 3000.f;
    const float MinDistance = 200.f;

    float VolumeMultiplier = FMath::Clamp(1.0f - (Distance - MinDistance) / (MaxDistance - MinDistance), 0.f, 1.f);
    PortalSound->SetVolumeMultiplier(VolumeMultiplier);

    if (!PortalSound->IsPlaying() && VolumeMultiplier > 0.f)
    {
        PortalSound->Play();
    }
}


/**
 * @name BeginPlay
 * @param None
 * @description Funkcja wywoływana przy rozpoczęciu gry. Przypisuje dźwięk portalu ustawiony w edytorze, jeśli jest dostępny.
 * @author Mateusz Chryc
 */
void APortal::BeginPlay()
{
    Super::BeginPlay();

    if (PortalSound && PortalSoundAsset)
    {
        PortalSound->SetSound(PortalSoundAsset);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("PortalSoundAsset nie jest przypisany w edytorze!"));
    }
}

/**
 * @name ShowPortal
 * @param None
 * @description Pokazuje portal, włącza kolizję i odtwarza dźwięk portalu. Ustawia portal jako widoczny w grze.
 * @author Mateusz Chryc
 */
void APortal::ShowPortal()
{
    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);

    if (PortalSound && PortalSoundAsset)
    {
        PortalSound->Activate(true);
        PortalSound->Play();
        UE_LOG(LogTemp, Warning, TEXT("PortalSound odtworzony."));
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("PortalSound nie odtworzony — brak przypisanego dźwięku."));
    }

    UE_LOG(LogTemp, Warning, TEXT("Portal jest teraz widoczny!"));
}

/**
 * @name OnOverlapBegin
 * @param OverlappedComp - komponent, który został nałożony
 * @param OtherActor - aktor wchodzący w kolizję
 * @param OtherComp - komponent wchodzący w kolizję
 * @param OtherBodyIndex - indeks ciała
 * @param bFromSweep - czy overlap wynika ze sweep
 * @param SweepResult - wynik trace
 * @description Funkcja wywoływana, gdy gracz wchodzi do portalu. Zatrzymuje grę, pokazuje HUD wygranej i ustawia kursor gracza.
 * @author Mateusz Chryc
 */
void APortal::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
    bool bFromSweep, const FHitResult& SweepResult)
{
    if (OtherActor && OtherActor->IsA(ALostTempleCharacter::StaticClass()))
    {
        UE_LOG(LogTemp, Warning, TEXT("Gracz wszedł do portalu — koniec gry!"));

        APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
        if (PC)
        {
            PC->SetPause(true);

            FInputModeUIOnly InputMode;
            PC->SetInputMode(InputMode);
            PC->bShowMouseCursor = true;

            if (WinWidgetClass)
            {
                UUserWidget* WinWidget = CreateWidget<UUserWidget>(PC, WinWidgetClass);
                if (WinWidget)
                {
                    WinWidget->AddToViewport();
                }
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("WinWidgetClass nie jest ustawiony w Blueprint!"));
            }
        }
    }
}
