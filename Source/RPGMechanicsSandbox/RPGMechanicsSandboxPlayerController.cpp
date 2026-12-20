#include "RPGMechanicsSandboxPlayerController.h"

#include "RPGMechanicsSandbox.h"
#include "Interactions/RPGLock.h"
#include "Interactions/RPGPickLockAction.h"

#include "Characters/RPGCharacterBase.h"

#include "Engine/World.h"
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
	
	const ERPGPickLockAccessResult Result = FRPGPickLockAction::CheckAccess( Performer, &Lock );
	const TCHAR* ResultName = FRPGPickLockAction::GetAccessResultName( Result );

	switch( Result )
	{
		case ERPGPickLockAccessResult::Allowed:
			{
				UE_LOG( LogRPGMechanicsSandbox, Log, TEXT( "PickLock: Performer=%s, Target=%s, Access=%s, DC=%d" ),
					*GetNameSafe( Performer ), *GetNameSafe( &Lock ), ResultName, Lock.GetDifficultyClass() );
				break;
			}
		case ERPGPickLockAccessResult::AlreadyUnlocked:
		case ERPGPickLockAccessResult::NotPickable:
		case ERPGPickLockAccessResult::TooFar:
		case ERPGPickLockAccessResult::Obstructed:
			{
				UE_LOG( LogRPGMechanicsSandbox, Log, TEXT( "PickLock rejected: Performer=%s, Target=%s, Reason=%s" ),
					*GetNameSafe( Performer ), *GetNameSafe( &Lock ), ResultName );
				return;
			}
		default:
			{
				UE_LOG( LogRPGMechanicsSandbox, Error, TEXT( "PickLock error: Pawn=%s, Target=%s, Reason=%s" ),
					*GetNameSafe( ControlledPawn ), *GetNameSafe( &Lock ), ResultName );
				return;
			}
	}
	
	
}// HandleLockInteraction