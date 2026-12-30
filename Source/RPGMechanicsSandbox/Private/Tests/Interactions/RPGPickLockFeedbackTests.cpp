#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/Optional.h"
#include "Misc/TVariant.h"
#include "Misc/AutomationTest.h"

#include "Components/RPGCheckTypes.h"
#include "Interactions/RPGPickLockTypes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockRejectionTest,
    "RPGMechanicsSandbox.Interactions.PickLock.Feedback.Rejections",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockRejectionTest::RunTest( const FString& Parameters )
{
    using EAccess = ERPGPickLockAccessResult;
    using EAction = ERPGPickLockActionError;
    using EReason = ERPGPickLockRejection;

    const auto Verify = [this]( auto Code, TOptional<EReason> Expected = {} )
    {
        const FRPGPickLockError Error( TInPlaceType<decltype( Code )>{}, Code );
        const auto Actual = GetPickLockRejection( Error );
        const bool bMatches = Actual.IsSet() == Expected.IsSet() &&
            ( !Expected.IsSet() || Actual.GetValue() == Expected.GetValue() );

        TestTrue( LexToString( Code ), bMatches );
    };

    // Штатные отказы доступа
    Verify( EAccess::AlreadyUnlocked, EReason::AlreadyUnlocked );
    Verify( EAccess::NotPickable, EReason::NotPickable );
    Verify( EAccess::TooFar, EReason::TooFar );
    Verify( EAccess::Obstructed, EReason::Obstructed );

    // Штатные отказы действия
    Verify( EAction::InsufficientProficiency, EReason::InsufficientProficiency );

    Verify( EAction::ToolkitMissing, EReason::ToolkitMissing );
    Verify( EAction::ToolkitBroken, EReason::ToolkitBroken );

    // Остальные результаты доступа
    Verify( EAccess::Allowed );
    Verify( EAccess::InvalidPerformer );
    Verify( EAccess::InvalidTarget );
    Verify( EAccess::InvalidWorld );
    Verify( EAccess::InvalidLockState );
    Verify( EAccess::InvalidInteractionPoint );
    Verify( EAccess::InvalidPerformerLocation );
    Verify( EAccess::InvalidInteractionLocation );

    // Остальные ошибки действия
    Verify( EAction::WrongSkillDefinition );
    Verify( EAction::MissingCheckComponent );
    Verify( EAction::InvalidDegree );
    Verify( EAction::ProgressApplicationFailed );
    Verify( EAction::DifficultyClassChanged );
    Verify( EAction::InvalidToolkitState );
    Verify( EAction::ToolkitApplicationFailed );

    // Неизвестные значения перечислений
    Verify( static_cast<EAccess>( 255 ) );
    Verify( static_cast<EAction>( 255 ) );

    // Ошибки подготовки, окружения и математического ядра
    Verify( FRPGSkillCheckError( TInPlaceType<ERPGCheckPreparationError>{}, 
        ERPGCheckPreparationError::MissingCharacterStats ) );
    Verify( FRPGSkillCheckError( TInPlaceType<ERPGCheckRuntimeError>{}, 
        ERPGCheckRuntimeError::MissingRandomSource ) );
    Verify( FRPGSkillCheckError( TInPlaceType<PF2e::ECheckResolveError>{},
        PF2e::ECheckResolveError::DiceRollFailed ) );
    
    return true;
}// FRPGPickLockRejectionTest::RunTest

#endif