#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/Optional.h"
#include "Misc/TVariant.h"
#include "Misc/AutomationTest.h"
#include "Containers/UnrealString.h"
#include "Internationalization/Text.h"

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockNamesTest,
    "RPGMechanicsSandbox.Interactions.PickLock.Feedback.Names",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGPickLockNamesTest::RunTest( const FString& Parameters )
{
    FText Performer = FText::FromString( TEXT( "CharName" ) );
    FText Target = FText::FromString( TEXT( "Chest lock" ) );

    // Test 1 Сохранение заданных имён
    const auto Snapshot = MakePickLockNames( Performer, Target );
    TestEqual( TEXT( "Performer name" ), Snapshot.PerformerName.ToString(),
        FString( TEXT( "CharName" ) ) );
    TestEqual( TEXT( "Target name" ), Snapshot.TargetName.ToString(), 
        FString( TEXT( "Chest lock" ) ) );

    // Test 2 Изменение исходных значений
    Performer = FText::FromString( TEXT( "AnotherCharName" ) );
    Target = FText::FromString( TEXT( "Door lock" ) );
    TestEqual( TEXT( "Previous performer preserved" ),  Snapshot.PerformerName.ToString(),
        FString( TEXT( "CharName" ) ) );
    TestEqual( TEXT( "Previous target preserved" ), Snapshot.TargetName.ToString(),
        FString( TEXT( "Chest lock" ) ) );

    const auto Fresh = MakePickLockNames( Performer, Target );
    TestEqual( TEXT( "New performer" ), Fresh.PerformerName.ToString(), 
        FString( TEXT( "AnotherCharName" ) ) );
    TestEqual( TEXT( "New target" ), Fresh.TargetName.ToString(), 
        FString( TEXT( "Door lock" ) ) );

    // Test 3 Оба имени отсутствуют
    const auto Empty = MakePickLockNames( FText::GetEmpty(), FText::GetEmpty() );
    TestFalse( TEXT( "Default performer is not empty" ), Empty.PerformerName.IsEmptyOrWhitespace() );
    TestFalse( TEXT( "Default target is not empty" ), Empty.TargetName.IsEmptyOrWhitespace() );

    // Test 4 Имя исполнителя содержит только пробелы
    const auto MissingPerformer = MakePickLockNames( FText::FromString( TEXT( "   " ) ), 
        Target );
    TestTrue( TEXT( "Whitespace performer uses default" ), 
        MissingPerformer.PerformerName.EqualTo( Empty.PerformerName ) );
    TestTrue( TEXT( "Valid target preserved" ), MissingPerformer.TargetName.EqualTo( Target ) );

    // Test 5 Название цели содержит только пробельные символы
    const auto MissingTarget = MakePickLockNames( Performer, FText::FromString( TEXT( " \t " ) ) );
    TestTrue( TEXT( "Valid performer preserved" ),MissingTarget.PerformerName.EqualTo( Performer ) );
    TestTrue( TEXT( "Whitespace target uses default" ), MissingTarget.TargetName.EqualTo( Empty.TargetName ) );

    return true;
}// FRPGPickLockNamesTest::RunTest

#endif