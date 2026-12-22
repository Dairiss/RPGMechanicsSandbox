#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RPGMechanicsSandboxPlayerController.generated.h"

class ARPGLock;
class UInputAction;
class UNiagaraSystem;
class URPGSkillDefinition;
class UInputMappingContext;
class UPathFollowingComponent;

DECLARE_LOG_CATEGORY_EXTERN( LogTemplateCharacter, Log, All );

UCLASS(abstract)
class ARPGMechanicsSandboxPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	UPROPERTY(VisibleDefaultsOnly, Category = AI)
	TObjectPtr<UPathFollowingComponent> PathFollowingComponent;

	UPROPERTY(EditAnywhere, Category="Input", meta = (ClampMin = "0.0"))
	float ShortPressThreshold;

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UNiagaraSystem> FXCursor;

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;
	
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> SetDestinationClickAction;

	FVector CachedDestination;
	float FollowTime = 0.0f;

public:
	ARPGMechanicsSandboxPlayerController();

protected:
	virtual void SetupInputComponent() override;
	
private:
	
	UPROPERTY( EditDefaultsOnly, Category = "RPG|Interaction" )
	TObjectPtr<URPGSkillDefinition> ThieverySkillDefinition = nullptr;
	
	enum class EPointerInputMode : uint8
	{
		None,
		Movement, 
		Interaction
	};
	
	EPointerInputMode PointerInputMode = EPointerInputMode::None;
	
	bool bHasValidDestination = false;
	
	void OnMouseInputStarted();
	void OnSetDestinationTriggered();
	void OnSetDestinationReleased();
	void OnPointerInputCanceled();
	
	void ResetPointerInput();
	
	bool TryGetPointerHit( FHitResult& OutHit ) const;
	bool TryUpdateMovementDestination();
	
	void HandleLockInteraction( ARPGLock& Lock );
};


