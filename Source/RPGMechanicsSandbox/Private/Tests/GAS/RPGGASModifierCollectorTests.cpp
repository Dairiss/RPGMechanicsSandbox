#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#include "Engine/World.h"
#include "GameplayEffect.h"
#include "GameFramework/Actor.h"
#include "AbilitySystemComponent.h"
#include "UObject/UObjectGlobals.h"

#include "Checks/RPGCheckContext.h"
#include "GAS/RPGGASModifierCollector.h"
#include "GAS/Components/RPGCheckModifiersGEComponent.h"

#include "GameplayTags/RPGGameplayTags.h"
#include "Rulesets/PF2e/Modifiers/ModifierResolver.h"


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGGASModifierCollectorTest, "RPGMechanicsSandbox.GAS.ModifierCollector",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGGASModifierCollectorTest::RunTest( const FString& Parameters )
{
    using EType = ERPGModifierType;

    // Создание тестового мира
    FTestWorldWrapper TestWorld;
    if( !TestTrue( TEXT( "Create test world" ), TestWorld.CreateTestWorld( EWorldType::Game ) ) )
    {
        TestWorld.ForwardErrorMessages( this );
        return false;
    }

    UWorld* World = TestWorld.GetTestWorld();
    if( !TestNotNull( TEXT( "World" ), World ) )
        return false;

    AActor* Actor = World->SpawnActor<AActor>();
    if( !TestNotNull( TEXT( "Actor" ), Actor ) )
        return false;

    // Создание ASC
    auto* ASC = NewObject<UAbilitySystemComponent>( Actor );
    Actor->AddInstanceComponent( ASC );
    ASC->RegisterComponent();
    ASC->InitAbilityActorInfo( Actor, Actor );

    // Создание проверок
    FRPGCheckContext ThieveryContext;
    ThieveryContext.ProficiencyTag = RPGTags::Proficiency_Skill_Thievery;
    ThieveryContext.PrimaryCheckTag = RPGTags::Check_Skill_Thievery;
    ThieveryContext.Attribute = ERPGAttribute::Dexterity;
    ThieveryContext.CheckTags.AddTag( RPGTags::Check_Skill_Thievery );
    ThieveryContext.CheckTags.AddTag(RPGTags::Check_Attribute_Dexterity );

    FRPGCheckContext AthleticsContext;
    AthleticsContext.ProficiencyTag = RPGTags::Proficiency_Skill_Athletics;
    AthleticsContext.PrimaryCheckTag = RPGTags::Check_Skill_Athletics;
    AthleticsContext.Attribute = ERPGAttribute::Strength;
    AthleticsContext.CheckTags.AddTag( RPGTags::Check_Skill_Athletics );
    AthleticsContext.CheckTags.AddTag( RPGTags::Check_Attribute_Strength );

    // Для принятия тестовых эффектов
    const auto ApplyEffect = [ASC]( const FName RuleId, const EType Type, const int32 Value, 
        const FGameplayTag QueryTag )
    {
        auto* Effect = NewObject<UGameplayEffect>( GetTransientPackage() );

        Effect->DurationPolicy = EGameplayEffectDurationType::Infinite;
        Effect->StackingType = EGameplayEffectStackingType::None;

        auto& Component = Effect->AddComponent<URPGCheckModifiersGEComponent>();

        FRPGCheckModifierRule Rule;
        Rule.RuleId = RuleId;
        Rule.Type = Type;
        Rule.Value = Value;
        Rule.ApplicabilityQuery = FGameplayTagQuery::MakeQuery_MatchTag( QueryTag );

        Component.Rules.Add( MoveTemp( Rule ) );
        return ASC->ApplyGameplayEffectToSelf( Effect, 1.0f, ASC->MakeEffectContext() );
    };

    // Для проверки модификаторов
    const auto VerifyModifiers = [this, ASC]( const FString& Name, const FRPGCheckContext& Context,
        const int32 ExpectedCount, const int32 ExpectedTotal )
    {
        const auto Collected = RPGChecks::CollectGASModifiers( *ASC, Context );

        if( !TestTrue( Name + TEXT( " - Collection succeeded" ), Collected.HasValue() ) )        
            return;
        
        const auto& Modifiers = Collected.GetValue();
        TestEqual( Name + TEXT( " - Modifier count" ), Modifiers.Num(), ExpectedCount );
        
        const auto Resolved = PF2e::FModifierResolver::TryResolve( Modifiers );
        if( !TestTrue( Name + TEXT( " - Resolution succeeded" ), Resolved.IsSet() ) )        
            return;        

        TestEqual( Name + TEXT( " - Total modifier" ), Resolved->TotalModifier, ExpectedTotal );
    };


    // Test 1 Нет активных эффектов
    VerifyModifiers( TEXT( "No effects" ), ThieveryContext, 0, 0 );

    // Test 2 Принять Frightened
    const auto FrightenedHandle = ApplyEffect( FName( TEXT( "FrightenedPenalty" ) ), EType::Status,
        -1, RPGTags::Check );

    if( !TestTrue( TEXT( "Frightened applied" ), FrightenedHandle.IsValid() ) )    
        return false;  

    VerifyModifiers( TEXT( "Thievery with Frightened" ), ThieveryContext, 1, -1 );
    VerifyModifiers( TEXT( "Athletics with Frightened" ), AthleticsContext, 1, -1 );

    // Test 3 Принять Clumsy
    const auto ClumsyHandle = ApplyEffect( FName( TEXT( "ClumsyPenalty" ) ), EType::Status,
        -2, RPGTags::Check_Attribute_Dexterity );

    if( !TestTrue( TEXT( "Clumsy applied" ), ClumsyHandle.IsValid() ) )    
        return false;

    VerifyModifiers( TEXT( "Thievery with Frightened and Clumsy" ), ThieveryContext,
        2, -2 );
    VerifyModifiers( TEXT( "Athletics ignores Clumsy" ), AthleticsContext, 1, -1 );

    // Test 4 Принять Item и Circumstance бонусы
    const auto ItemHandle = ApplyEffect( FName( TEXT( "ThieveryItemBonus" ) ), EType::Item,
        1, RPGTags::Check_Skill_Thievery );
    const auto CircumstanceHandle = ApplyEffect( FName( TEXT( "AthleticsBonus" ) ), EType::Circumstance,
        2, RPGTags::Check_Skill_Athletics );

    TestTrue( TEXT( "Item bonus applied" ), ItemHandle.IsValid() );
    TestTrue( TEXT( "Circumstance bonus applied" ), CircumstanceHandle.IsValid() );

    VerifyModifiers(TEXT( "Thievery with all effects" ), ThieveryContext, 3, -1 );
    VerifyModifiers( TEXT( "Athletics with all effects" ), AthleticsContext, 2, 1 );

    // Test 5 Удалить Clumsy
    TestTrue( TEXT( "Remove Clumsy" ), ASC->RemoveActiveGameplayEffect( ClumsyHandle, -1 ) );
    VerifyModifiers( TEXT( "Thievery after Clumsy removal" ), ThieveryContext, 2, 0 );
    VerifyModifiers( TEXT( "Athletics after Clumsy removal" ), AthleticsContext, 2, 1 );

    // Test 6 Удалить оставшиеся эффекты
    ASC->RemoveActiveGameplayEffect( FrightenedHandle, -1 );
    ASC->RemoveActiveGameplayEffect( ItemHandle, -1 );
    ASC->RemoveActiveGameplayEffect( CircumstanceHandle, -1 );

    VerifyModifiers( TEXT( "Thievery after all effects removed" ), ThieveryContext,
        0, 0 );
    VerifyModifiers( TEXT( "Athletics after all effects removed" ), AthleticsContext,
        0, 0 );

    return true;
}// RunTest

#endif