#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Artifact.generated.h"

UCLASS()
class LOSTTEMPLE_API AArtifact : public AActor
{
    GENERATED_BODY()

public:
    AArtifact();

protected:
    virtual void BeginPlay() override;

public:
    void Interact(class ALostTempleCharacter* Player);

private:
    UPROPERTY(VisibleAnywhere)
    class USphereComponent* CollisionSphere;

    UPROPERTY(VisibleAnywhere)
    class UStaticMeshComponent* Mesh;

    UPROPERTY(EditAnywhere, Category = "Sound")
    class USoundBase* CollectSound;
};
