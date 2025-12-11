#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "PlayerSettingsSave.generated.h"

UCLASS()
class LOSTTEMPLE_API UPlayerSettingsSave : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
    float TurnRate = 30.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
    float LookUpRate = 30.f;
};
