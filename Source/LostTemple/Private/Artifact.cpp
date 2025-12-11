#include "Artifact.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "LostTempleCharacter.h"
#include "Kismet/GameplayStatics.h"

/**
 * @name AArtifact
 * @param None
 * @description Konstruktor klasy artefaktu. Inicjalizuje komponenty: CollisionSphere i Mesh oraz ustawia odpowiednie parametry kolizji.
 * @author Mateusz Chryc
 */
AArtifact::AArtifact()
{
    PrimaryActorTick.bCanEverTick = false;

    CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
    RootComponent = CollisionSphere;
    CollisionSphere->InitSphereRadius(100.f);
    CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    CollisionSphere->SetCollisionResponseToAllChannels(ECR_Overlap);
    CollisionSphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(RootComponent);
}

/**
 * @name BeginPlay
 * @param None
 * @description Funkcja wywoływana przy rozpoczęciu gry. Obecnie wywołuje tylko wersję nadrzędną.
 * @author Mateusz Chryc
 */
void AArtifact::BeginPlay()
{
    Super::BeginPlay();
}

/**
 * @name Interact
 * @param Player - wskaźnik na gracza klasy ALostTempleCharacter
 * @description Funkcja obsługująca interakcję gracza z artefaktem. Odtwarza dźwięk zbierania, dodaje artefakt do licznika gracza, ukrywa mesh, wyłącza kolizję i usuwa aktora z gry.
 * @author Mateusz Chryc
 */
void AArtifact::Interact(ALostTempleCharacter* Player)
{
    if (!Player)
        return;

    if (CollectSound)
    {
        UGameplayStatics::SpawnSoundAtLocation(
            GetWorld(),
            CollectSound,
            GetActorLocation(),
            FRotator::ZeroRotator,
            0.5f
        );
    }

    Player->CollectArtifact();

    Mesh->SetVisibility(false);
    CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    Destroy();
}
