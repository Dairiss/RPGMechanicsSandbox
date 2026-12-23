#include "RPGMechanicsSandboxPlayerController.h"

#include "RPGMechanicsSandbox.h"
#include "Interactions/RPGLock.h"
#include "Interactions/RPGPickLockTypes.h"
#include "Interactions/RPGPickLockAction.h"

#include "Components/RPGCheckTypes.h"
#include "Characters/RPGCharacterBase.h"
#include "Data/Skills/RPGSkillDefinition.h"
#include "Rulesets/PF2e/Checks/CheckTypes.h"

#include "Math/Color.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "Engine/EngineTypes.h"

#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"

#include "GameFramework/Pawn.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Navigation/PathFollowingComponent.h"


namespace 
{
	const TCHAR* PickLockDegreeName( PF2e::EDegreeOfSuccess Degree )
	{
		using enum PF2e::EDegreeOfSuccess;
		switch( Degree )
		{
			case CriticalFailure:
				return TEXT( "CriticalFailure" );
			case Failure:
				return TEXT( "Failure" );
			case Success:
				return TEXT( "Success" );
			case CriticalSuccess:
				return TEXT( "CriticalSuccess" );
		}
		return TEXT( "UnknownDegree" );
	}
	
	void ShowPickLockMessage( const FString& Message, const FColor Color )
	{
		if( GEngine )
			GEngine->AddOnScreenDebugMessage( INDEX_NONE, 4.0f, Color, Message );
	}
	
	void LogPickLockError( const FString& Context, const FRPGPickLockError& Error )
	{
		FString Reason;
		bool bRejected = false;
		
		if( const auto* Access = Error.TryGet<ERPGPickLockAccessResult>() )
		{
			using EAccess = ERPGPickLockAccessResult;
			bRejected = *Access == EAccess::AlreadyUnlocked || *Access == EAccess::NotPickable || 
				*Access == EAccess::TooFar || *Access == EAccess::Obstructed;
			
			Reason = FString::Printf( TEXT( "Access: %s" ), LexToString( *Access ) );
		}
		else if( const auto* Action = Error.TryGet<ERPGPickLockActionError>() )
		{
			bRejected = *Action == ERPGPickLockActionError::InsufficientProficiency;
			Reason = FString::Printf( TEXT( "Action: %s" ), LexToString( *Action) );
		}
		else if( const auto* Skill = Error.TryGet<FRPGSkillCheckError>() )
			Reason = LexToString( *Skill );
		else
			Reason = TEXT( "UnknownPickingError" );
		
		if( bRejected )
		{
			UE_LOG( LogRPGMechanicsSandbox, Log, TEXT( "PickLock rejected: %s, %s" ), *Context, *Reason );
		}
		else
			UE_LOG( LogRPGMechanicsSandbox, Error, TEXT( "PickLock error: %s, %s" ), *Context, *Reason );
		
		ShowPickLockMessage( Reason, bRejected ? FColor::Yellow : FColor::Red );
	}
}


ARPGMechanicsSandboxPlayerController::ARPGMechanicsSandboxPlayerController()
{
	PathFollowingComponent = CreateDefaultSubobject<UPathFollowingComponent>( TEXT( "Path Following Component" ) );

	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
}// ARPGMechanicsSandboxPlayerController

void ARPGMechanicsSandboxPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if( !IsLocalPlayerController() )
		return;
	
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>( GetLocalPlayer() );
	
	if( !Subsystem )
	{
		UE_LOG( LogRPGMechanicsSandbox, Error, TEXT( "%s: Enhanced Input subsystem is unavailable" ), 
			*GetNameSafe( this ) );
		return;		
	}
	
	if( !DefaultMappingContext )
	{
		UE_LOG( LogRPGMechanicsSandbox, Error, TEXT( "%s: DefaultMappingContext is not configured" ), 
			*GetNameSafe( this ) );
		return;	
	}
	
	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>( InputComponent );
	if( !EnhancedInputComponent )
	{
		UE_LOG( LogRPGMechanicsSandbox, Error, TEXT( "%s: Enhanced Input component is unavailable" ), 
			*GetNameSafe( this ) );
		return;	
	}
	
	Subsystem->AddMappingContext(DefaultMappingContext, 0);
	
	if( SetDestinationClickAction )
	{
		EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Started, this, 
			&ARPGMechanicsSandboxPlayerController::OnMouseInputStarted );
		EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Triggered, this, 
			&ARPGMechanicsSandboxPlayerController::OnSetDestinationTriggered );
		EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Completed, this, 
			&ARPGMechanicsSandboxPlayerController::OnSetDestinationReleased );
		EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Canceled, this, 
			&ARPGMechanicsSandboxPlayerController::OnPointerInputCanceled );
	}
	else		
		UE_LOG(LogRPGMechanicsSandbox, Error, TEXT("%s: SetDestinationClickAction is not configured"), *GetNameSafe(this));
	
}// SetupInputComponent

void ARPGMechanicsSandboxPlayerController::OnMouseInputStarted()
{
	ResetPointerInput();
	StopMovement();
	
	FHitResult Hit;
	if( !TryGetPointerHit( Hit ) )
		return;
	
	if( ARPGLock* Lock = Cast<ARPGLock>( Hit.GetActor() ) )
	{
		PointerInputMode = EPointerInputMode::Interaction;
		HandleLockInteraction( *Lock );
		return;
	}
	
	PointerInputMode = EPointerInputMode::Movement;
	CachedDestination = Hit.Location;
	bHasValidDestination = true;	
}// OnMouseInputStarted

void ARPGMechanicsSandboxPlayerController::OnSetDestinationTriggered()
{
	if( PointerInputMode != EPointerInputMode::Movement )
		return;
	
	FollowTime += GetWorld()->GetDeltaSeconds();
	
	if( !TryUpdateMovementDestination() )
		return;
	
	APawn* ControlledPawn = GetPawn();
	
	if( !IsValid( ControlledPawn ) )
		return;
	
	const FVector WorldDirection = ( CachedDestination - ControlledPawn->GetActorLocation() ).GetSafeNormal();
	
	ControlledPawn->AddMovementInput( WorldDirection, 1.0f, false );
}// OnSetDestinationTriggered

void ARPGMechanicsSandboxPlayerController::OnSetDestinationReleased()
{
	if( PointerInputMode == EPointerInputMode::Movement &&
		FollowTime <= ShortPressThreshold && bHasValidDestination && IsValid( GetPawn() ) )
	{
		UAIBlueprintHelperLibrary::SimpleMoveToLocation( this, CachedDestination );
		
		if( FXCursor )
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation( this, FXCursor, 
				CachedDestination, FRotator::ZeroRotator, FVector::OneVector, true,
				true, ENCPoolMethod::None, true );
		}
	}
	
	ResetPointerInput();
}// OnSetDestinationReleased

void ARPGMechanicsSandboxPlayerController::OnPointerInputCanceled()
{
	ResetPointerInput();
}// OnPointerInputCanceled

void ARPGMechanicsSandboxPlayerController::ResetPointerInput()
{
	PointerInputMode = EPointerInputMode::None;
	bHasValidDestination = false;
	
	FollowTime = 0.0f;
	CachedDestination = FVector::ZeroVector;
}// ResetPointerInput

bool ARPGMechanicsSandboxPlayerController::TryGetPointerHit( FHitResult& OutHit ) const
{
	return GetHitResultUnderCursorByChannel( UEngineTypes::ConvertToTraceType( ECC_Visibility ), 
		true, OutHit );
}// TryGetPointerHit

bool ARPGMechanicsSandboxPlayerController::TryUpdateMovementDestination()
{
	FHitResult Hit;
	
	if( !TryGetPointerHit( Hit ) )
	{
		bHasValidDestination = false;
		return false;
	}
	
	CachedDestination = Hit.Location;
	bHasValidDestination = true;
	
	return true;
}// TryUpdateMovementDestination

void ARPGMechanicsSandboxPlayerController::HandleLockInteraction( ARPGLock& Lock )
{
	const APawn* ControlledPawn = GetPawn();
	const ARPGCharacterBase* Performer = Cast<ARPGCharacterBase>( ControlledPawn );
	
	// После Execute объект мог измениться или быть уничтожен из Blueprint
	const FString Context = FString::Printf( TEXT( "Pawn = %s, Target = %s" ),
		*GetNameSafe( ControlledPawn ), *GetNameSafe( &Lock ) );
	
	const auto Result = FRPGPickLockAction::Execute( Performer, &Lock, ThieverySkillDefinition.Get() );
	if( Result.HasError() )
	{
		LogPickLockError( Context, Result.GetError() );
		return;		
	}
	
	const auto& Outcome = Result.GetValue();
	const auto& Roll = Outcome.CheckResult;
	const auto& State = Outcome.StateAfter;
	const TCHAR* Final = PickLockDegreeName( Roll.DegreeOfSuccess.FinalDegree );
	
	UE_LOG( LogRPGMechanicsSandbox, Log,
		TEXT( "PickLock: %s, d20=%d DEX=%d Prof=%d Mods=%d Total=%d DC=%d Base=%s Final=%s "
			  "Award=%d Applied=%d Progress=%d->%d/%d Unlocked=%d" ),
		*Context, Roll.NaturalRoll, Roll.AttributeModifier, Roll.ProficiencyBonus,
		Roll.ModifierResolution.TotalModifier, Roll.TotalResult, Roll.DifficultyClass,
		PickLockDegreeName( Roll.DegreeOfSuccess.BaseDegree ), Final, Outcome.SuccessesToAdd, 
		Outcome.GetAppliedSuccesses(), Outcome.PreviousSuccesses, State.GetCurrentSuccesses(), 
		State.GetRequiredSuccesses(), int32( State.IsUnlocked() ) );

	const FString Message = FString::Printf( TEXT( "%s | d20 %d | %d vs DC %d | %d/%d%s" ),
		Final, Roll.NaturalRoll, Roll.TotalResult, Roll.DifficultyClass, State.GetCurrentSuccesses(), 
		State.GetRequiredSuccesses(), State.IsUnlocked() ? TEXT( " | OPEN" ) : TEXT( "" ) );
	ShowPickLockMessage( Message, Outcome.GetAppliedSuccesses() > 0 ? FColor::Green : FColor::Yellow );
}// HandleLockInteraction