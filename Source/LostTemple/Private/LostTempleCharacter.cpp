#include "LostTempleCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Controller.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Components/ProgressBar.h"
#include "Artifact.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Portal.h"
#include "PlayerSettingsSave.h"

/**
 * @name ALostTempleCharacter
 * @param None
 * @description Konstruktor klasy gracza. Inicjalizuje komponenty gracza, kamerę, ustawienia ruchu, zmienne związane z artefaktami i parametry skoku oraz sprintu.
 * @author Mateusz Chryc
 */
ALostTempleCharacter::ALostTempleCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

    CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    CameraComponent->SetupAttachment(GetCapsuleComponent());
    CameraComponent->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
    CameraComponent->bUsePawnControlRotation = true;

    AutoPossessPlayer = EAutoReceiveInput::Player0;

    CollectedArtifacts = 0;
    MaxArtifacts = 5;

    GetCharacterMovement()->JumpZVelocity = 500.f;
    GetCharacterMovement()->AirControl = 0.5f;
    GetCharacterMovement()->GravityScale = 1.f;
}

/**
 * @name BeginPlay
 * @param None
 * @description Funkcja wywoływana przy rozpoczęciu gry. Tworzy HUD gracza i inicjalizuje wyświetlanie liczby artefaktów.
 * @author Mateusz Chryc
 */
void ALostTempleCharacter::BeginPlay()
{
    Super::BeginPlay();

    if (PlayerHUDClass)
    {
        PlayerHUD = CreateWidget<UUserWidget>(GetWorld(), PlayerHUDClass);
        if (PlayerHUD)
        {
            PlayerHUD->AddToViewport();
            ArtifactText = Cast<UTextBlock>(PlayerHUD->GetWidgetFromName(TEXT("ArtifactText")));
            UpdateHUD();
        }
    }
}

/**
 * @name SetupPlayerInputComponent
 * @param PlayerInputComponent - komponent wejścia gracza
 * @description Konfiguruje mapowanie osi i akcji gracza, w tym ruch, interakcję, skok i sprint.
 * @author Mateusz Chryc
 */
void ALostTempleCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    PlayerInputComponent->BindAxis("MoveForward", this, &ALostTempleCharacter::MoveForward);
    PlayerInputComponent->BindAxis("MoveRight", this, &ALostTempleCharacter::MoveRight);
    PlayerInputComponent->BindAxis("Turn", this, &ALostTempleCharacter::Turn);
    PlayerInputComponent->BindAxis("LookUp", this, &ALostTempleCharacter::LookUp);

    PlayerInputComponent->BindAction("Interact", IE_Pressed, this, &ALostTempleCharacter::TryInteract);

    PlayerInputComponent->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
    PlayerInputComponent->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);

    PlayerInputComponent->BindAction("Sprint", IE_Pressed, this, &ALostTempleCharacter::StartSprinting);
    PlayerInputComponent->BindAction("Sprint", IE_Released, this, &ALostTempleCharacter::StopSprinting);
}

/**
 * @name Tick
 * @param DeltaTime - czas w sekundach od ostatniego wywołania Tick
 * @description Funkcja wywoływana co klatkę. Obsługuje wykrywanie artefaktów, aktualizację HUD-u, system staminy i prędkości gracza dla animacji.
 * @author Mateusz Chryc
 */
void ALostTempleCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    NearbyArtifact = nullptr;
    FVector Start = CameraComponent->GetComponentLocation();
    FVector End = Start + CameraComponent->GetForwardVector() * 200.f;

    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);

    bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

    if (bHit)
    {
        NearbyArtifact = Cast<AArtifact>(Hit.GetActor());
        if (NearbyArtifact)
        {
            UE_LOG(LogTemp, Warning, TEXT("Nearby artifact detected: %s"), *NearbyArtifact->GetName());
        }
    }

    if (PlayerHUD)
    {
        UTextBlock* EText = Cast<UTextBlock>(PlayerHUD->GetWidgetFromName(TEXT("EToCollect")));
        if (EText)
        {
            EText->SetVisibility(NearbyArtifact ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
            if (NearbyArtifact)
            {
                EText->SetText(FText::FromString("Press E to collect"));
            }
        }
    }

    if (bIsSprinting)
    {
        if (!GetCharacterMovement()->IsMovingOnGround() || GetInputAxisValue("MoveForward") <= 0.f)
        {
            StopSprinting();
        }

        CurrentStamina -= StaminaDrainRate * DeltaTime;
        if (CurrentStamina <= 0.f)
        {
            CurrentStamina = 0.f;
            StopSprinting();
        }
    }
    else
    {
        CurrentStamina = FMath::Min(CurrentStamina + StaminaRecoveryRate * DeltaTime, MaxStamina);
    }

    if (PlayerHUD)
    {
        UProgressBar* StaminaBar = Cast<UProgressBar>(PlayerHUD->GetWidgetFromName(TEXT("StaminaBar")));
        if (StaminaBar)
        {
            float Percent = CurrentStamina / MaxStamina;
            StaminaBar->SetPercent(Percent);
        }
    }

    FVector Velocity = GetVelocity();
    FVector Forward = GetActorForwardVector();
    FVector Right = GetActorRightVector();

    SpeedForward = FVector::DotProduct(Velocity, Forward);
    SpeedRight = FVector::DotProduct(Velocity, Right);
}

/**
 * @name MoveForward
 * @param Value - siła ruchu do przodu/tyłu
 * @description Obsługuje ruch gracza do przodu i tyłu.
 * @author Mateusz Chryc
 */
void ALostTempleCharacter::MoveForward(float Value)
{
    if (Controller && Value != 0.f)
    {
        const FRotator Rotation = Controller->GetControlRotation();
        const FVector Direction = FRotationMatrix(FRotator(0, Rotation.Yaw, 0)).GetUnitAxis(EAxis::X);
        AddMovementInput(Direction, Value);
    }
}

/**
 * @name MoveRight
 * @param Value - siła ruchu w prawo/lewo
 * @description Obsługuje ruch gracza w prawo i lewo.
 * @author Mateusz Chryc
 */
void ALostTempleCharacter::MoveRight(float Value)
{
    if (Controller && Value != 0.f)
    {
        const FRotator Rotation = Controller->GetControlRotation();
        const FVector Direction = FRotationMatrix(FRotator(0, Rotation.Yaw, 0)).GetUnitAxis(EAxis::Y);
        AddMovementInput(Direction, Value);
    }
}

/**
 * @name Turn
 * @param Value - wartość obrotu
 * @description Obraca gracza wokół osi Yaw.
 * @author Mateusz Chryc
 */
void ALostTempleCharacter::Turn(float Value)
{
    AddControllerYawInput(Value * TurnRate * GetWorld()->GetDeltaSeconds());
}

/**
 * @name LookUp
 * @param Value - wartość obrotu
 * @description Obraca kamerę gracza wokół osi Pitch.
 * @author Mateusz Chryc
 */
void ALostTempleCharacter::LookUp(float Value)
{
    AddControllerPitchInput(Value * LookUpRate * GetWorld()->GetDeltaSeconds());
}

/**
 * @name TryInteract
 * @param None
 * @description Próbuje wejść w interakcję z pobliskim artefaktem.
 * @author Mateusz Chryc
 */
void ALostTempleCharacter::TryInteract()
{
    if (NearbyArtifact)
    {
        UE_LOG(LogTemp, Warning, TEXT("Interacting with artifact: %s"), *NearbyArtifact->GetName());
        NearbyArtifact->Interact(this);
        NearbyArtifact = nullptr;
    }
}

/**
 * @name CollectArtifact
 * @param None
 * @description Zwiększa licznik zebranych artefaktów i aktualizuje HUD. Jeśli osiągnięto maksymalną liczbę, dynamicznie spawnuje portal.
 * @author Mateusz Chryc
 */
void ALostTempleCharacter::CollectArtifact()
{
    CollectedArtifacts = FMath::Clamp(CollectedArtifacts + 1, 0, MaxArtifacts);
    UpdateHUD();

    UE_LOG(LogTemp, Warning, TEXT("CollectedArtifacts: %d / %d"), CollectedArtifacts, MaxArtifacts);

    if (CollectedArtifacts >= MaxArtifacts)
    {
        if (PortalBlueprintClass)
        {
            FVector SpawnLocation(0.f, 3800.f, 150.f);
            FRotator SpawnRotation = FRotator::ZeroRotator;
            FActorSpawnParameters SpawnParams;
            SpawnParams.Owner = this;
            SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

            APortal* SpawnedPortal = GetWorld()->SpawnActor<APortal>(PortalBlueprintClass, SpawnLocation, SpawnRotation, SpawnParams);
            if (SpawnedPortal)
            {
                SpawnedPortal->ShowPortal();
                UE_LOG(LogTemp, Warning, TEXT("Portal spawned dynamically from Blueprint!"));
            }
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("PortalBlueprintClass not assigned in editor!"));
        }
    }
}

/**
 * @name UpdateHUD
 * @param None
 * @description Aktualizuje wyświetlanie liczby zebranych artefaktów w HUD.
 * @author Mateusz Chryc
 */
void ALostTempleCharacter::UpdateHUD()
{
    if (ArtifactText)
    {
        ArtifactText->SetText(FText::FromString(FString::Printf(TEXT("Artifacts: %d / %d"), CollectedArtifacts, MaxArtifacts)));
    }
}

/**
 * @name StartSprinting
 * @param None
 * @description Rozpoczyna sprint gracza, jeśli jest wystarczająca stamina i gracz porusza się do przodu po ziemi.
 * @author Mateusz Chryc
 */
void ALostTempleCharacter::StartSprinting()
{
    if (CurrentStamina > 0.f &&
        GetCharacterMovement()->IsMovingOnGround() &&
        GetInputAxisValue("MoveForward") > 0.f)
    {
        bIsSprinting = true;
        GetCharacterMovement()->MaxWalkSpeed = 800.f;
    }
}

/**
 * @name StopSprinting
 * @param None
 * @description Kończy sprint gracza i przywraca domyślną prędkość chodzenia.
 * @author Mateusz Chryc
 */
void ALostTempleCharacter::StopSprinting()
{
    bIsSprinting = false;
    GetCharacterMovement()->MaxWalkSpeed = 500.f;
}
