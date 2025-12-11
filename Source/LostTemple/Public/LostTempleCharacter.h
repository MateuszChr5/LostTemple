#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "LostTempleCharacter.generated.h"

class UCameraComponent;
class UUserWidget;
class UTextBlock;
class UProgressBar;
class AArtifact;
class APortal;

UCLASS()
class LOSTTEMPLE_API ALostTempleCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    ALostTempleCharacter();

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
    virtual void Tick(float DeltaTime) override;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void LookUp(float Value);

    void TryInteract();
    void UpdateHUD();

    UFUNCTION()
    void StartSprinting();

    UFUNCTION()
    void StopSprinting();

    void HandleStamina(float DeltaTime);

    bool bWKeyHeld = false;

public:

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement|Animation")
    float SpeedForward = 0.f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement|Animation")
    float SpeedRight = 0.f;
    void CollectArtifact();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
    TSubclassOf<UUserWidget> PlayerHUDClass;

    UPROPERTY()
    UUserWidget* PlayerHUD;

    UPROPERTY()
    UTextBlock* ArtifactText;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    UCameraComponent* CameraComponent;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
    float TurnRate = 30.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
    float LookUpRate = 30.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artifacts")
    int32 CollectedArtifacts = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artifacts")
    int32 MaxArtifacts = 5;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal")
    TSubclassOf<APortal> PortalBlueprintClass;

    UPROPERTY()
    AArtifact* NearbyArtifact = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
    float MaxStamina = 50.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
    float CurrentStamina = 100.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
    float StaminaDrainRate = 20.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stamina")
    float StaminaRecoveryRate = 10.f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stamina")
    bool bIsSprinting = false;
};
