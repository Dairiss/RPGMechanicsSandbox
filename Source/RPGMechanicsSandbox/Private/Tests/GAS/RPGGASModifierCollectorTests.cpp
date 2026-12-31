#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#include "Engine/World.h"
#include "GameplayEffect.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "AbilitySystemComponent.h"
#include "UObject/UObjectGlobals.h"
#include "Templates/UnrealTemplate.h"

#include "Checks/RPGCheckContext.h"
#include "Checks/RPGCheckModifierValidation.h"

#include "GAS/RPGGASModifierCollector.h"
#include "GAS/Components/RPGCheckModifiersGEComponent.h"

#include "GameplayTags/RPGGameplayTags.h"
#include "Rulesets/PF2e/Modifiers/ModifierTypes.h"
#include "Rulesets/PF2e/Modifiers/ModifierResolver.h"
#include "Tests/Helpers/RPGTestGameplayEffectFactory.h"


namespace 
{
    class FRPGTestAbilitySystemFixture final
    {
    public:
        FRPGTestAbilitySystemFixture() = default;
        FRPGTestAbilitySystemFixture( FRPGTestAbilitySystemFixture& ) = delete;
        FRPGTestAbilitySystemFixture( FRPGTestAbilitySystemFixture&& ) = delete;
        FRPGTestAbilitySystemFixture& operator=( FRPGTestAbilitySystemFixture& ) = delete;
        FRPGTestAbilitySystemFixture& operator=( FRPGTestAbilitySystemFixture&& ) = delete;
        
        bool Initialize( FAutomationTestBase& Test )
        {
            if( !Test.TestTrue( TEXT( "Create test world" ),  
                TestWorld.CreateTestWorld( EWorldType::Game ) ) )
            {
                TestWorld.ForwardErrorMessages( &Test );
                return false;
            }
            
            auto* World = TestWorld.GetTestWorld();
            if( !Test.TestNotNull( TEXT( "World" ), World ) )
                return false;
            
            auto* Actor = World->SpawnActor<AActor>();
            if( !Test.TestNotNull( TEXT( "Actor" ), Actor ) )
                return false;
            
            ASC = NewObject<UAbilitySystemComponent>( Actor );
            
            Actor->AddInstanceComponent( ASC );
            ASC->RegisterComponent();
            ASC->InitAbilityActorInfo( Actor, Actor );
            
            return true;
        }// Initialize
        
        UAbilitySystemComponent& GetAbilitySystem() const
        {
            check( ASC );
            return *ASC;
        }// GetAbilitySystem
        
    private:
        FTestWorldWrapper TestWorld;
        UAbilitySystemComponent* ASC = nullptr;
    };

    struct FExpectedModifier
    {
        PF2e::EModifierType Type;
        int32 Value;
    };    
    
    bool VerifyModifiers( FAutomationTestBase& Test, const FString& Name, const UAbilitySystemComponent& ASC, 
        const FRPGCheckContext& Context, const TArray<FExpectedModifier>& ExpectedModifiers, const int32 ExpectedTotal )
    {
        const auto Collected = RPGChecks::CollectGASModifiers( ASC, Context );
        if( !Test.TestTrue( Name + TEXT( " - Collection succeeded" ), Collected.HasValue() ) )
            return false;
        
        const auto& Collection = Collected.GetValue();
        const auto& Modifiers = Collection.Modifiers;
        const auto& Sources = Collection.Sources;
        
        if( !Test.TestEqual( Name + TEXT( " - Source count" ), Sources.Num(), Modifiers.Num() ) )
            return false;
        
        for( int32 Index = 0; Index < Modifiers.Num(); ++Index )
        {
            const FString Description = FString::Printf( TEXT( "%s - Source at index %d" ), *Name, Index );
            if( !Test.TestEqual( Description, Sources[Index].Source, Modifiers[Index].Source ) )
                return false;
        }
        
        bool bSuccess = Test.TestEqual( Name + TEXT( " - Modifier count" ), Modifiers.Num(), 
            ExpectedModifiers.Num() );
        
        // Сравнение содержимое модификаторов, игнорируется порядок
        auto UnmatchedModifiers = Modifiers;
        
        for( const auto& Expected : ExpectedModifiers )
        {
            const int32 Index = UnmatchedModifiers.IndexOfByPredicate( [&Expected]( const PF2e::FModifier& Modifier )
            {
            return Modifier.Type == Expected.Type && Modifier.Value == Expected.Value;
            } );
            
            const FString Description = FString::Printf( TEXT( "%s - Expected modifier Type=%d, Value=%d" ),
            *Name, static_cast<int32>( Expected.Type ), Expected.Value );
            
            if( Test.TestTrue( Description, Index != INDEX_NONE ) )
                UnmatchedModifiers.RemoveAtSwap( Index );
            else 
                bSuccess = false;            
        }
        
        
        if( !Test.TestEqual( Name + TEXT( " - Unexpected modifier count" ), 
            UnmatchedModifiers.Num(), 0 ) )
            bSuccess = false;
        
        // Подтверждение правил с RPGRules
        const auto Resolved = PF2e::FModifierResolver::TryResolve( Modifiers );
        if( !Test.TestTrue( Name + TEXT( " - Resolution succeeded" ), Resolved.IsSet() ) )
            return false;
        
        if( !Test.TestEqual( Name + TEXT( " - Total modifier" ), Resolved->TotalModifier, ExpectedTotal ) )
            bSuccess = false;
        
        return bSuccess;
    }// VerifyModifiers
    
    FRPGCheckContext MakeCollectorTestContext( const FGameplayTag ProficiencyTag, const FGameplayTag CheckTag,
        const FGameplayTag AttributeTag, const ERPGAttribute Attribute )
    {
        FRPGCheckContext Context;
        Context.ProficiencyTag = ProficiencyTag;
        Context.PrimaryCheckTag = CheckTag;
        Context.Attribute = Attribute;
        
        Context.CheckTags.AddTag( CheckTag );
        Context.CheckTags.AddTag( AttributeTag );
        return Context;
    }// MakeCollectorTestContext
    
    FRPGCheckContext MakeThieveryContext()
    {
        using namespace RPGTags;
        return MakeCollectorTestContext( Proficiency_Skill_Thievery, Check_Skill_Thievery, 
            Check_Attribute_Dexterity, ERPGAttribute::Dexterity );
    }//MakeThieveryContext
    
    FRPGCheckContext MakeAthleticsContext()
    {
        using namespace RPGTags;
        return MakeCollectorTestContext( Proficiency_Skill_Athletics, Check_Skill_Athletics, 
            Check_Attribute_Strength, ERPGAttribute::Strength );
    }//MakeThieveryContext
    
    bool VerifyCollectionError( FAutomationTestBase& Test, const FString& Name, const UAbilitySystemComponent& ASC,
        const FRPGCheckContext& Context, const FString& ExpectedEffectName, 
        const ERPGCheckModifierValidationError ExpectedError, const int32 ExpectedRuleIndex )
    {
        const auto Collected = RPGChecks::CollectGASModifiers( ASC, Context );

        bool bSuccess = Test.TestFalse( Name + TEXT( " - Has value" ), Collected.HasValue() );

        if( !Test.TestTrue( Name + TEXT( " - Has error" ), Collected.HasError() ) )        
            return false;
        
        const auto& Error = Collected.GetError();

        if( !Test.TestEqual( Name + TEXT( " - Effect name" ), Error.EffectName, ExpectedEffectName ) )
            bSuccess = false;
        
        if( !Test.TestEqual( Name + TEXT( " - Error type" ), Error.Failure.Error, ExpectedError ) )
            bSuccess = false;
        
        if( !Test.TestEqual( Name + TEXT( " - Rule index" ), Error.Failure.RuleIndex, ExpectedRuleIndex ))
            bSuccess = false;

        return bSuccess;
    }// VerifyCollectionError
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGGASModifierCollectorTest, "RPGMechanicsSandbox.GAS.ModifierCollector.Basic",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGGASModifierCollectorTest::RunTest( const FString& Parameters )
{
    using FFactory = FRPGTestGameplayEffectFactory;
    using EGameType = ERPGModifierType;
    using ECoreType = PF2e::EModifierType;

    FRPGTestAbilitySystemFixture Fixture;

    if( !Fixture.Initialize( *this ) )
        return false;

    auto& ASC = Fixture.GetAbilitySystem();

    const auto ThieveryContext = MakeThieveryContext();
    const auto AthleticsContext = MakeAthleticsContext();

    const auto ApplyEffect = [&ASC]( const FName RuleId, const EGameType Type, const int32 Value, 
        const FGameplayTag QueryTag )
    {
        auto* Effect = FFactory::CreateEffect( { FFactory::CreateRule( RuleId, Type, Value, QueryTag ) } );
        return FFactory::ApplyEffect( ASC, Effect );
    };


    // Test 1 Нет активных эффектов
    VerifyModifiers( *this, TEXT( "No effects - Thievery" ),
        ASC, ThieveryContext, {}, 0 );
    VerifyModifiers( *this, TEXT( "No effects - Athletics" ), 
        ASC, AthleticsContext, {}, 0 );

    // Test 2 Применить Frightened
    const auto FrightenedHandle = ApplyEffect( FName( TEXT( "FrightenedPenalty" ) ),
        EGameType::Status, -1, RPGTags::Check );

    if( !TestTrue( TEXT( "Frightened applied" ), FrightenedHandle.IsValid() ) )    
        return false;
    
    VerifyModifiers( *this, TEXT( "Thievery with Frightened" ), ASC, ThieveryContext,
        { { ECoreType::Status, -1 } }, -1 );
    VerifyModifiers( *this, TEXT( "Athletics with Frightened" ), ASC, AthleticsContext,
        { { ECoreType::Status, -1 } }, -1 );

    // Test 3 Применить Clumsy
    const auto ClumsyHandle = ApplyEffect( FName( TEXT( "ClumsyPenalty" ) ), EGameType::Status, -2,
        RPGTags::Check_Attribute_Dexterity );

    if( !TestTrue( TEXT( "Clumsy applied" ), ClumsyHandle.IsValid() ) )
        return false;
    
    VerifyModifiers( *this, TEXT( "Thievery with Frightened and Clumsy" ), ASC, ThieveryContext,
        { { ECoreType::Status, -1 }, { ECoreType::Status, -2 } },
        -2 );
    VerifyModifiers( *this, TEXT( "Athletics ignores Clumsy" ), ASC, AthleticsContext,
        { { ECoreType::Status, -1 } }, -1 );

    // Test 4 Применить Item и Circumstance бонусы
    const auto ItemHandle = ApplyEffect( FName( TEXT( "ThieveryItemBonus" ) ), EGameType::Item, 1,
        RPGTags::Check_Skill_Thievery );

    const auto CircumstanceHandle = ApplyEffect( FName( TEXT( "AthleticsBonus" ) ), EGameType::Circumstance, 
        2, RPGTags::Check_Skill_Athletics );

    if( !TestTrue( TEXT( "Item bonus applied" ), ItemHandle.IsValid() ) )    
        return false;
    
    if( !TestTrue( TEXT( "Circumstance bonus applied" ), CircumstanceHandle.IsValid() ) )    
        return false;
    
    VerifyModifiers( *this, TEXT( "Thievery with all effects" ), ASC, ThieveryContext,
        { { ECoreType::Status, -1 }, { ECoreType::Status, -2 },
            { ECoreType::Item, 1 } }, -1 );
    VerifyModifiers( *this, TEXT( "Athletics with all effects" ), ASC, AthleticsContext,
        { { ECoreType::Status, -1 }, { ECoreType::Circumstance, 2 } }, 
        1 );

    // Test 5 убрать Clumsy
    if( !TestTrue( TEXT( "Remove Clumsy" ), 
        ASC.RemoveActiveGameplayEffect( ClumsyHandle, -1 ) ) )    
        return false;    

    VerifyModifiers( *this, TEXT( "Thievery after Clumsy removal" ), ASC, ThieveryContext,
        { { ECoreType::Status, -1 }, { ECoreType::Item, 1 } }, 
        0 );
    VerifyModifiers( *this, TEXT( "Athletics after Clumsy removal" ), ASC, AthleticsContext,
        { { ECoreType::Status, -1 }, { ECoreType::Circumstance, 2 } },
        1 );

    // Test 6 Удалить оставшиеся эффекты
    TestTrue( TEXT( "Remove Frightened" ), 
        ASC.RemoveActiveGameplayEffect( FrightenedHandle, -1 ) );
    TestTrue( TEXT( "Remove Item bonus" ),
        ASC.RemoveActiveGameplayEffect( ItemHandle, -1 ) );
    TestTrue( TEXT( "Remove Circumstance bonus" ),
        ASC.RemoveActiveGameplayEffect( CircumstanceHandle, -1 ) );
    VerifyModifiers( *this, TEXT( "All effects removed - Thievery" ),
        ASC, ThieveryContext, {}, 0 );
    VerifyModifiers( *this, TEXT( "All effects removed - Athletics" ),
        ASC, AthleticsContext, {}, 0 );

    return true;
}// FRPGGASModifierCollectorTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGGASModifierCollectorInhibitionTest, "RPGMechanicsSandbox.GAS.ModifierCollector.Inhibition",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )


bool FRPGGASModifierCollectorInhibitionTest::RunTest( const FString& Parameters )
{
    using FFactory = FRPGTestGameplayEffectFactory;
    using EGameType = ERPGModifierType;
    using ECoreType = PF2e::EModifierType;

    FRPGTestAbilitySystemFixture Fixture;

    if( !Fixture.Initialize( *this ) )
        return false;

    auto& ASC = Fixture.GetAbilitySystem();

    FRPGCheckContext Context = MakeThieveryContext();
    auto* Effect = FFactory::CreateEffect(
    { FFactory::CreateRule( FName( TEXT( "DexterityPenalty" ) ), EGameType::Status, 
            -2, RPGTags::Check_Attribute_Dexterity ) } );

    const TArray<FExpectedModifier> ExpectedModifiers { { ECoreType::Status, -2 } };

    VerifyModifiers( *this, TEXT( "Initial state" ), ASC, Context, {}, 0 );
    
    auto Handle = FFactory::ApplyEffect( ASC, Effect );

    if( !TestTrue( TEXT( "Effect applied" ), Handle.IsValid() ) )
        return false;

    VerifyModifiers( *this, TEXT( "Active effect" ), ASC, Context, ExpectedModifiers, -2 );

    // Подавление
    Handle = ASC.SetActiveGameplayEffectInhibit( MoveTemp( Handle ), true, false );

    if( !TestTrue( TEXT( "Inhibited handle is valid" ), Handle.IsValid() ) )
        return false;

    {
        const auto* ActiveEffect = ASC.GetActiveGameplayEffect( Handle );
        if( !TestNotNull( TEXT( "Inhibited effect exists" ), ActiveEffect ) )
            return false;

        TestTrue( TEXT( "Effect is inhibited" ), ActiveEffect->bIsInhibited );
    }

    VerifyModifiers( *this, TEXT( "Inhibited effect" ), ASC, Context, {}, 0 );


    // Реактивируем
    Handle = ASC.SetActiveGameplayEffectInhibit( MoveTemp( Handle ), false, false );

    if( !TestTrue( TEXT( "Reactivated handle is valid" ), Handle.IsValid() ) )
        return false;

    {
        const auto* ActiveEffect = ASC.GetActiveGameplayEffect( Handle );
        if( !TestNotNull( TEXT( "Reactivated effect exists" ), ActiveEffect ) )
            return false;

        TestFalse( TEXT( "Effect is no longer inhibited" ), ActiveEffect->bIsInhibited );
    }

    VerifyModifiers( *this, TEXT( "Reactivated effect" ), ASC, Context, ExpectedModifiers, -2 );


    // Удаление
    TestTrue( TEXT( "Remove effect" ), ASC.RemoveActiveGameplayEffect( Handle, -1 ) );
    TestNull( TEXT( "Removed effect no longer exists" ), ASC.GetActiveGameplayEffect( Handle ) );

    VerifyModifiers(*this, TEXT( "Removed effect" ), ASC, Context, {}, 0 );

    return true;
}// FRPGGASModifierCollectorInhibitionTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGGASModifierCollectorMultipleRulesTest, "RPGMechanicsSandbox.GAS.ModifierCollector.MultipleRules",
    EAutomationTestFlags::EditorContext | 
    EAutomationTestFlags::ProductFilter )

bool FRPGGASModifierCollectorMultipleRulesTest::RunTest(
    const FString& Parameters )
{
    using FFactory = FRPGTestGameplayEffectFactory;
    using EGameType = ERPGModifierType;
    using ECoreType = PF2e::EModifierType;

    FRPGTestAbilitySystemFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    auto& ASC = Fixture.GetAbilitySystem();
    const auto ThieveryContext = MakeThieveryContext();
    const auto AthleticsContext = MakeAthleticsContext();

    // Создаем один эффект содержащий правила
    auto DexterityRule = FFactory::CreateRule( FName( TEXT( "DexterityPenalty" ) ), EGameType::Status, -2,
    RPGTags::Check_Attribute_Dexterity );
    DexterityRule.SourceDisplayName = FText::FromString( TEXT( "Clumsy" ) );

    auto AthleticsRule = FFactory::CreateRule( FName( TEXT( "AthleticsBonus" ) ), EGameType::Circumstance,2,
        RPGTags::Check_Skill_Athletics );
    AthleticsRule.SourceDisplayName = FText::FromString( TEXT( "Athletics assistance" ) );

    auto ThieveryRule = FFactory::CreateRule( FName( TEXT( "ThieveryBonus" ) ), EGameType::Item, 1,
        RPGTags::Check_Skill_Thievery );
    ThieveryRule.SourceDisplayName = FText::FromString( TEXT( "Precision tools" ) );

    auto* Effect = FFactory::CreateEffect( { DexterityRule, AthleticsRule, ThieveryRule } );

    const auto Handle = FFactory::ApplyEffect( ASC, Effect );
    if( !TestTrue( TEXT( "Effect applied" ), Handle.IsValid() ) )
        return false;

    // Ожидаемые модификаторы
    const TArray<FExpectedModifier> ExpectedThieveryModifiers
    {
        { ECoreType::Status, -2 },
        { ECoreType::Item, 1 }
    };

    const TArray<FExpectedModifier> ExpectedAthleticsModifiers { { ECoreType::Circumstance, 2 } };


    // Test 1 подтверждение фильтрации скилов
    VerifyModifiers( *this, TEXT( "Multiple rules - Thievery" ), ASC, ThieveryContext,
        ExpectedThieveryModifiers, -1 );
    VerifyModifiers( *this, TEXT( "Multiple rules - Athletics" ), ASC, AthleticsContext,
        ExpectedAthleticsModifiers, 2 );

    // Test 2 Опять собираем без изменения ASC
    VerifyModifiers( *this, TEXT( "Repeated Thievery collection" ), ASC, ThieveryContext,
        ExpectedThieveryModifiers, -1 );
    VerifyModifiers( *this, TEXT( "Repeated Athletics collection" ), ASC, AthleticsContext,
        ExpectedAthleticsModifiers, 2 );

    // Test 3 Подтверждение источника модификаторов
    const auto Collected = RPGChecks::CollectGASModifiers( ASC, ThieveryContext );
    if( !TestTrue( TEXT( "Collection for source validation succeeded" ), Collected.HasValue() ) )    
        return false;
    
    const auto& Collection = Collected.GetValue();
    const auto* DexterityPenalty = Collection.Modifiers.FindByPredicate(
            []( const PF2e::FModifier& Modifier )
            {
                return Modifier.Type == ECoreType::Status &&
                       Modifier.Value == -2;
            } );

    if( TestNotNull( TEXT( "Dexterity penalty exists" ), DexterityPenalty ) )
    {
        const FString ExpectedSource = Effect->GetName() + TEXT( ":DexterityPenalty" );
        TestEqual( TEXT( "Dexterity penalty source" ), DexterityPenalty->Source, ExpectedSource );
    }

    const auto& Sources = Collection.Sources;
    if( !TestEqual( TEXT( "Thievery source count" ), Sources.Num(), 2 ) )
        return false;
    
    TestEqual( TEXT( "Dexterity penalty display name" ), Sources[0].DisplayName.ToString(),
        FString( TEXT( "Clumsy" ) ) );
    TestEqual( TEXT( "Thievery bonus display name" ), Sources[1].DisplayName.ToString(),
        FString( TEXT( "Precision tools" ) ) );

    // Test 4 Удаление эффекта
    TestTrue( TEXT( "Remove multi-rule effect" ), 
        ASC.RemoveActiveGameplayEffect( Handle, -1 ) );
    VerifyModifiers( *this, TEXT( "Thievery after removal" ),
        ASC, ThieveryContext, {}, 0 );
    VerifyModifiers( *this, TEXT( "Athletics after removal" ),
        ASC, AthleticsContext, {}, 0 );
    TestEqual( TEXT( "Snapshot after effect removal" ), Sources[1].DisplayName.ToString(),
    FString( TEXT( "Precision tools" ) ) );

    return true;
}// FRPGGASModifierCollectorMultipleRulesTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGGASModifierCollectorMultipleInstancesTest, "RPGMechanicsSandbox.GAS.ModifierCollector.MultipleInstances",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGGASModifierCollectorMultipleInstancesTest::RunTest(
    const FString& Parameters )
{
    using FFactory = FRPGTestGameplayEffectFactory;
    using EGameType = ERPGModifierType;
    using ECoreType = PF2e::EModifierType;

    FRPGTestAbilitySystemFixture Fixture;

    if( !Fixture.Initialize( *this ) )
        return false;

    auto& ASC = Fixture.GetAbilitySystem();
    const auto Context = MakeThieveryContext();
    
    // Создать один общий эффект
    auto* Effect = FFactory::CreateEffect(
    {
        FFactory::CreateRule( FName( TEXT( "DexterityPenalty" ) ), EGameType::Status, -2,
            RPGTags::Check_Attribute_Dexterity ),
        FFactory::CreateRule( FName( TEXT( "ThieveryBonus" ) ), EGameType::Item, 1, 
            RPGTags::Check_Skill_Thievery )
    } );


    const TArray<FExpectedModifier> SingleInstanceModifiers
    {
        { ECoreType::Status, -2 },
        { ECoreType::Item, 1 }
    };

    const TArray<FExpectedModifier> TwoInstanceModifiers
    {
        { ECoreType::Status, -2 },
        { ECoreType::Item, 1 },
        { ECoreType::Status, -2 },
        { ECoreType::Item, 1 }
    };
    
    // Test 1 Применить первый эффект
    auto FirstHandle = FFactory::ApplyEffect( ASC, Effect );
    if( !TestTrue( TEXT( "First instance applied" ), FirstHandle.IsValid() ) )
        return false;
    
    VerifyModifiers( *this, TEXT( "First instance" ), ASC, Context, SingleInstanceModifiers, -1 );

    // Test 2 Применить второй эффект к такому же определению
    const auto SecondHandle = FFactory::ApplyEffect( ASC, Effect );
    if( !TestTrue( TEXT( "Second instance applied" ), SecondHandle.IsValid() ) )
        return false;

    if( !TestTrue( TEXT( "Independent effect handles" ), !( FirstHandle == SecondHandle ) ) )
        return false;
        
    // Оба эффекта должны ссылаться на одинаковое определение.
    {
        const auto* FirstEffect = ASC.GetActiveGameplayEffect( FirstHandle );
        const auto* SecondEffect = ASC.GetActiveGameplayEffect( SecondHandle );

        if( !TestNotNull( TEXT( "First instance exists" ), FirstEffect ) ||
            !TestNotNull( TEXT( "Second instance exists" ), SecondEffect ) )
            return false;

        TestTrue( TEXT( "First instance uses shared definition" ), FirstEffect->Spec.Def.Get() == Effect );
        TestTrue( TEXT( "Second instance uses shared definition" ), SecondEffect->Spec.Def.Get() == Effect );
        TestFalse( TEXT( "First instance initially active" ), FirstEffect->bIsInhibited );
        TestFalse( TEXT( "Second instance initially active" ), SecondEffect->bIsInhibited );
    }

    VerifyModifiers( *this, TEXT( "Two independent instances" ), ASC, Context, TwoInstanceModifiers, -1 );
    
    // Test 3 Скрыть только первый эффект
    FirstHandle = ASC.SetActiveGameplayEffectInhibit( MoveTemp( FirstHandle ), true, false );
    if( !TestTrue( TEXT( "Inhibited handle is valid" ), FirstHandle.IsValid() ) )
        return false;
    
    {
        const auto* FirstEffect = ASC.GetActiveGameplayEffect( FirstHandle );
        const auto* SecondEffect = ASC.GetActiveGameplayEffect( SecondHandle );
        if( !TestNotNull( TEXT( "Inhibited first instance exists" ), FirstEffect ) ||
            !TestNotNull( TEXT( "Second instance still exists" ), SecondEffect ) )
            return false;
        

        TestTrue( TEXT( "First instance is inhibited" ), FirstEffect->bIsInhibited );

        TestFalse( TEXT( "Second instance remains active" ), SecondEffect->bIsInhibited );
    }

    VerifyModifiers( *this, TEXT( "First instance inhibited" ), 
        ASC, Context, SingleInstanceModifiers, -1 );

    // Test 4 Реактивировать первый эффект
    FirstHandle = ASC.SetActiveGameplayEffectInhibit( MoveTemp( FirstHandle ), false, false );

    if( !TestTrue( TEXT( "Reactivated handle is valid" ), FirstHandle.IsValid() ) )
        return false;
    
    {
        const auto* FirstEffect = ASC.GetActiveGameplayEffect( FirstHandle );
        const auto* SecondEffect = ASC.GetActiveGameplayEffect( SecondHandle );

        if( !TestNotNull( TEXT( "Reactivated first instance exists" ), FirstEffect ) ||
            !TestNotNull( TEXT( "Second instance still exists" ), SecondEffect ) )        
            return false;
        
        TestFalse( TEXT( "First instance is active again" ), FirstEffect->bIsInhibited );
        TestFalse( TEXT( "Second instance remains active" ), SecondEffect->bIsInhibited );
    }

    VerifyModifiers( *this, TEXT( "Both instances active again" ), 
        ASC, Context, TwoInstanceModifiers, -1 );

    // Test 5 Удаление первого эффекта
    if( !TestTrue( TEXT( "Remove first instance" ), 
        ASC.RemoveActiveGameplayEffect( FirstHandle, -1 ) ) )
        return false;
    
    TestNull( TEXT( "First instance was removed" ), ASC.GetActiveGameplayEffect( FirstHandle ) );
    {
        const auto* SecondEffect = ASC.GetActiveGameplayEffect( SecondHandle );
        if( !TestNotNull( TEXT( "Second instance remains" ), SecondEffect ) )
            return false;
        
        TestFalse( TEXT( "Remaining instance is active" ), SecondEffect->bIsInhibited );
    }

    VerifyModifiers( *this, TEXT( "Only second instance remains" ),
        ASC, Context, SingleInstanceModifiers, -1 );

    // Test 6 Удаление второго эффекта
    TestTrue( TEXT( "Remove second instance" ), 
        ASC.RemoveActiveGameplayEffect( SecondHandle, -1 ) );
    TestNull( TEXT( "Second instance was removed" ), ASC.GetActiveGameplayEffect( SecondHandle ) );
    VerifyModifiers( *this, TEXT( "Both instances removed" ), 
        ASC, Context, {}, 0 );

    return true;
}// FRPGGASModifierCollectorMultipleInstancesTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGGASModifierCollectorUnrelatedEffectTest, "RPGMechanicsSandbox.GAS.ModifierCollector.UnrelatedEffect",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGGASModifierCollectorUnrelatedEffectTest::RunTest(
    const FString& Parameters )
{
    using FFactory = FRPGTestGameplayEffectFactory;
    using EGameType = ERPGModifierType;
    using ECoreType = PF2e::EModifierType;

    FRPGTestAbilitySystemFixture Fixture;

    if( !Fixture.Initialize( *this ) )
        return false;

    auto& ASC = Fixture.GetAbilitySystem();
    const auto Context = MakeThieveryContext();

    // Test 1 Создать эффект без компонента модификатора
    auto* UnrelatedEffect = NewObject<UGameplayEffect>( GetTransientPackage() );
    UnrelatedEffect->DurationPolicy = EGameplayEffectDurationType::Infinite;
    const auto UnrelatedHandle = FFactory::ApplyEffect( ASC, UnrelatedEffect );

    if( !TestTrue( TEXT( "Unrelated effect applied" ), UnrelatedHandle.IsValid() ) )
        return false;
    
    if( !TestNotNull( TEXT( "Unrelated effect exists" ), ASC.GetActiveGameplayEffect( UnrelatedHandle ) ) )
        return false;
    
    VerifyModifiers( *this, TEXT( "Unrelated effect is ignored" ),
        ASC, Context, {}, 0 );
    
    // Test 2 Применить валидный эффект 
    auto* RPGEffect = FFactory::CreateEffect( { FFactory::CreateRule( FName( TEXT( "ThieveryBonus" ) ),
            EGameType::Item, 1, RPGTags::Check_Skill_Thievery ) } );

    const auto RPGHandle = FFactory::ApplyEffect( ASC, RPGEffect );
    if( !TestTrue( TEXT( "RPG effect applied" ), RPGHandle.IsValid() ) )
        return false;

    const TArray<FExpectedModifier> ExpectedModifiers { { ECoreType::Item, 1 } };
    VerifyModifiers( *this, TEXT( "Unrelated and RPG effects coexist" ),
        ASC, Context, ExpectedModifiers, 1 );
    
    // Test 3 Удалить только ненужные эффекты
    TestTrue( TEXT( "Remove unrelated effect" ),
        ASC.RemoveActiveGameplayEffect( UnrelatedHandle, -1 ) );

    VerifyModifiers( *this, TEXT( "RPG effect remains unchanged" ),
        ASC, Context, ExpectedModifiers, 1 );

    // Test 4 Удалить эффекты
    TestTrue( TEXT( "Remove RPG effect" ), ASC.RemoveActiveGameplayEffect( RPGHandle, -1 ) );
    VerifyModifiers( *this, TEXT( "All effects removed" ), 
        ASC, Context, {}, 0 );

    return true;
}// FRPGGASModifierCollectorUnrelatedEffectTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGGASModifierCollectorInvalidRuleTest, "RPGMechanicsSandbox.GAS.ModifierCollector.InvalidRule",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGGASModifierCollectorInvalidRuleTest::RunTest(
    const FString& Parameters )
{
    using FFactory = FRPGTestGameplayEffectFactory;
    using EGameType = ERPGModifierType;
    using EError = ERPGCheckModifierValidationError;

    FRPGTestAbilitySystemFixture Fixture;

    if( !Fixture.Initialize( *this ) )
        return false;

    auto& ASC = Fixture.GetAbilitySystem();
    const auto Context = MakeThieveryContext();
    const auto ValidRule = FFactory::CreateRule( FName( TEXT( "ValidRule" ) ), EGameType::Status, -2,
        RPGTags::Check_Attribute_Dexterity );
    
    // Описание невалидной конфигурации
    struct FTestCase
    {
        FString Name;
        FRPGCheckModifierRule InvalidRule;
        EError ExpectedError;
    };

    const TArray<FTestCase> Cases
    {
        { TEXT( "Empty applicability query" ),
            FFactory::CreateRule( FName( TEXT( "InvalidRule" ) ), EGameType::Status, -3, FGameplayTagQuery{} ),
            EError::EmptyApplicabilityQuery },
        { TEXT( "Invalid non-applicable rule" ),
            FFactory::CreateRule( FName( TEXT( "InvalidAthleticsBonus" ) ), EGameType::Untyped, 3,
                RPGTags::Check_Skill_Athletics ), EError::PositiveUntypedModifier }
    };

    // Подтверждаем, что второе невалидное правило не соответствует Thievery
    TestFalse( TEXT( "Athletics rule does not match Thievery context" ),
        Cases[1].InvalidRule.ApplicabilityQuery.Matches( Context.CheckTags ) );
    
    // Независимые тесты каждой невалидной конфигурации 
    for( const auto& TestCase : Cases )
    {
        auto* Effect = FFactory::CreateEffect( { ValidRule, TestCase.InvalidRule } );

        const auto Handle = FFactory::ApplyEffect( ASC, Effect );
        if( !TestTrue( TestCase.Name + TEXT( " - Effect applied" ), Handle.IsValid() ) )
            return false;
        
        VerifyCollectionError( *this, TestCase.Name, ASC, Context, Effect->GetName(), 
            TestCase.ExpectedError, 1 );

        if( !TestTrue( TestCase.Name + TEXT( " - Remove invalid effect" ),
            ASC.RemoveActiveGameplayEffect( Handle, -1 ) ) )
            return false;

        TestNull( TestCase.Name + TEXT( " - Effect removed" ), ASC.GetActiveGameplayEffect( Handle ) );
        VerifyModifiers( *this, TestCase.Name + TEXT( " - Collection after removal" ),
            ASC, Context, {}, 0 );
    }

    return true;
}// FRPGGASModifierCollectorInvalidRuleTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGGASModifierCollectorInhibitedInvalidRuleTest,
    "RPGMechanicsSandbox.GAS.ModifierCollector.InhibitedInvalidRule",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGGASModifierCollectorInhibitedInvalidRuleTest::RunTest(
    const FString& Parameters )
{
    using FFactory = FRPGTestGameplayEffectFactory;
    using EGameType = ERPGModifierType;
    using EError = ERPGCheckModifierValidationError;

    FRPGTestAbilitySystemFixture Fixture;

    if( !Fixture.Initialize( *this ) )
        return false;

    auto& ASC = Fixture.GetAbilitySystem();
    const auto Context = MakeThieveryContext();

    // Создание невалидного эффекта
    auto* Effect = FFactory::CreateEffect( { FFactory::CreateRule( FName( TEXT( "InvalidRule" ) ), 
        EGameType::Status, -2, FGameplayTagQuery{} ) } );

    const FString EffectName = Effect->GetName();

    // Test 1 Применить невалидный эффект
    auto Handle = FFactory::ApplyEffect( ASC, Effect );

    if( !TestTrue( TEXT( "Invalid effect applied" ), Handle.IsValid() ) )
        return false;

    VerifyCollectionError( *this, TEXT( "Active invalid effect" ), ASC, Context, EffectName,
        EError::EmptyApplicabilityQuery, 0 );

    // Test 2 Скрыть невалидный эффект
    Handle = ASC.SetActiveGameplayEffectInhibit( MoveTemp( Handle ), true, false );

    if( !TestTrue( TEXT( "Inhibited handle is valid" ), Handle.IsValid() ) )
        return false;

    {
        const auto* ActiveEffect = ASC.GetActiveGameplayEffect( Handle );
        if( !TestNotNull( TEXT( "Inhibited invalid effect exists" ), ActiveEffect ) )
            return false;
        
        TestTrue( TEXT( "Invalid effect is inhibited" ), ActiveEffect->bIsInhibited );
    }

    VerifyModifiers( *this, TEXT( "Inhibited invalid effect is ignored" ),
        ASC, Context, {}, 0 );

    // Test 3 Реактивировать невалидный эффект
    Handle = ASC.SetActiveGameplayEffectInhibit( MoveTemp( Handle ), false, false );
    if( !TestTrue( TEXT( "Reactivated handle is valid" ), Handle.IsValid() ) )
        return false;

    {
        const auto* ActiveEffect = ASC.GetActiveGameplayEffect( Handle );

        if( !TestNotNull( TEXT( "Reactivated invalid effect exists" ), ActiveEffect ) )
            return false;
        
        TestFalse( TEXT( "Invalid effect is no longer inhibited" ), ActiveEffect->bIsInhibited );
    }

    VerifyCollectionError( *this, TEXT( "Reactivated invalid effect" ), ASC, Context, EffectName,
        EError::EmptyApplicabilityQuery, 0 );
    
    // Test 4 Удалить невалидный эффект
    TestTrue( TEXT( "Remove invalid effect" ), ASC.RemoveActiveGameplayEffect( Handle, -1 ) );
    TestNull( TEXT( "Invalid effect was removed" ), ASC.GetActiveGameplayEffect( Handle ) );
    VerifyModifiers( *this, TEXT( "Collection after invalid effect removal" ), 
        ASC, Context, {}, 0 );

    return true;
}// RunTest

#endif