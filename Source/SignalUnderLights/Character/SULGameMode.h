#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SULGameMode.generated.h"

UCLASS()
class SIGNALUNDERLIGHTS_API ASULGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ASULGameMode();

protected:
	virtual void StartPlay() override;
};
