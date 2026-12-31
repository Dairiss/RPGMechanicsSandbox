#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#include "Engine/World.h"
#include "GameplayEffect.h"
#include "AbilitySystemComponent.h"
#include "UObject/UObjectGlobals.h"
#include "Templates/UnrealTemplate.h"

#include "Tests/Helpers/RPGTestCharacter.h"

#include "Components/RPGCheckTypes.h"
#include "Components/RPGCheckComponent.h"
#include "Components/RPGCharacterStatsComponent.h"

#include "Data/RPGCharacterStatsData.h"
#include "Data/Skills/RPGSkillDefinition.h"

#include "Tests/Helpers/FixedCheckRandomSource.h"
#include "Tests/Helpers/RPGTestGameplayEffectFactory.h"

#include "GameplayTags/RPGGameplayTags.h"
#include "GAS/Components/RPGCheckModifiersGEComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGCheckComponentGASIntegrationTest,
    "RPGMechanicsSandbox.CheckComponent.GASIntegration",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGCheckComponentGASIntegrationTest::RunTest(
    const FString& Parameters )
{
    using ERank = ERPGProficiencyRank;
    using EType = ERPGModifierType;
    using EDegree = PF2e::EDegreeOfSuccess;
    using EError = ERPGCheckPreparationError;

    constexpr int32 DifficultyClass = 20;
    constexpr int32 NaturalRoll = 15;
    
    FTestWorldWrapper TestWorld;
    if( !TestTrue( TEXT( "Create test world" ), TestWorld.CreateTestWorld( EWorldType::Game ) ) )
    {
        TestWorld.ForwardErrorMessages( this );
        return false;
    }

    UWorld* World = TestWorld.GetTestWorld();
    if( !TestNotNull( TEXT( "World" ), World ) )
        return false;
    
    auto* Character = World->SpawnActor<ARPGTestCharacter>();
    if( !TestNotNull( TEXT( "Character" ), Character ) )
        return false;

    auto* Stats = Character->FindComponentByClass<URPGCharacterStatsComponent>();
    auto* Check = Character->FindComponentByClass<URPGCheckComponent>();
    auto* ASC = Character->GetAbilitySystemComponent();

    if( !TestNotNull( TEXT( "Stats component" ), Stats ) ||
        !TestNotNull( TEXT( "Check component" ), Check ) ||
        !TestNotNull( TEXT( "Ability system" ), ASC ) )    
        return false;
    
    ASC->InitAbilityActorInfo( Character, Character );

    // Подготовка статов
    FRPGCharacterStatsData Data;
    Data.CharacterLevel = 1;
    Data.AttributeModifiers.Dexterity = 4;
    Data.AttributeModifiers.Strength = 1;
    Data.Proficiencies.Add( RPGTags::Proficiency_Skill_Thievery, ERank::Trained );
    Data.Proficiencies.Add( RPGTags::Proficiency_Skill_Athletics, ERank::Untrained );

    if( !TestTrue( TEXT( "Apply stats" ), Stats->TryApplyStatsData( Data ) ) )    
        return false;

    const auto CreateSkill = [Character]( const FGameplayTag ProficiencyTag, const FGameplayTag CheckTag,
        const ERPGAttribute Attribute )
    {
        auto* Skill = NewObject<URPGSkillDefinition>( Character );

        Skill->ProficiencyTag = ProficiencyTag;
        Skill->CheckTag = CheckTag;
        Skill->DefaultAttribute = Attribute;

        return Skill;
    };

    const auto* Thievery = CreateSkill( RPGTags::Proficiency_Skill_Thievery,
        RPGTags::Check_Skill_Thievery, ERPGAttribute::Dexterity );
    const auto* Athletics = CreateSkill( RPGTags::Proficiency_Skill_Athletics,
        RPGTags::Check_Skill_Athletics, ERPGAttribute::Strength );
    
    const auto ApplyEffect = [ASC]( const FName RuleId, const EType Type, const int32 Value, const FGameplayTagQuery& Query,
    const FText& DisplayName = FText::GetEmpty() )
    {
        using FFactory = FRPGTestGameplayEffectFactory;
        auto Rule = FFactory::CreateRule( RuleId, Type, Value, Query );
        Rule.SourceDisplayName = DisplayName;
        auto* Effect = FFactory::CreateEffect( { Rule } );

        return FFactory::ApplyEffect( *ASC, Effect );
    };
    
    const auto VerifyPreparedCheck = [this, Check, NaturalRoll]( const FString& Name, const FRPGPreparedSkillCheck& Prepared,
        const int32 ExpectedModifierCount, const int32 ExpectedTotalModifier, const int32 ExpectedTotal,
        const EDegree ExpectedDegree )
    {
        const auto& Request = Prepared.Request;
        const auto& Sources = Prepared.ModifierSources;

        if( !TestEqual( Name + TEXT( " - Source count" ), Sources.Num(), ExpectedModifierCount ) )
            return;
        
        TestEqual( Name + TEXT( " - Modifier count" ), Request.Modifiers.Num(), ExpectedModifierCount );

        FFixedCheckRandomSource Source( NaturalRoll );
        const auto Resolved = Check->ResolvePreparedCheck( Request, Source );
        TestEqual( Name + TEXT( " - RNG calls" ), Source.GetCallCount(), 1 );

        if( !TestTrue( Name + TEXT( " - Resolved value" ), Resolved.HasValue() ) )
            return;
        
        const auto& Result = Resolved.GetValue();
        TestEqual( Name + TEXT( " - Natural roll" ), Result.NaturalRoll, NaturalRoll );
        
        const auto& Entries = Result.ModifierResolution.Entries;
        if( !TestEqual( Name + TEXT( " - Resolution entries" ), Entries.Num(), ExpectedModifierCount ) )
            return;

        for( int32 Index = 0; Index < Entries.Num(); ++Index )
        {
            const FString Description = FString::Printf( TEXT( "%s - Modifier source %d" ), *Name, Index );
            TestEqual( Description, Entries[Index].Modifier.Source, Sources[Index].Source );
        }
        
        TestEqual( Name + TEXT( " - Total modifier" ), Result.ModifierResolution.TotalModifier,
            ExpectedTotalModifier );
        TestEqual( Name + TEXT( " - Total result" ), Result.TotalResult, ExpectedTotal );
        TestEqual( Name + TEXT( " - Final degree" ), Result.DegreeOfSuccess.FinalDegree,
            ExpectedDegree );
    };
    
    const auto HasClumsySource = []( const FRPGPreparedSkillCheck& Prepared )
    {
        return Prepared.ModifierSources.ContainsByPredicate( []( const FRPGModifierSourceSnapshot& Source )
            {
                return Source.DisplayName.ToString() == TEXT( "Clumsy" );
            } );
    };

    // Test 1 Проверка без эффектов
    const auto InitialCheck = Check->PrepareSkillCheck( Thievery, DifficultyClass );
    if( !TestTrue( TEXT( "Initial check prepared" ), InitialCheck.HasValue() ) )
        return false;

    VerifyPreparedCheck( TEXT( "Thievery without effects" ), InitialCheck.GetValue(),
        0, 0, 22, EDegree::Success );

    // Test 2 Примернить эффекты
    const auto FrightenedHandle = ApplyEffect( FName( TEXT( "FrightenedPenalty" ) ), EType::Status, -1,
    FGameplayTagQuery::MakeQuery_MatchTag( RPGTags::Check ), FText::FromString( TEXT( "Frightened" ) ) );

    const auto ClumsyHandle = ApplyEffect( FName( TEXT( "ClumsyPenalty" ) ), EType::Status, -2,
        FGameplayTagQuery::MakeQuery_MatchTag( RPGTags::Check_Attribute_Dexterity ), 
        FText::FromString( TEXT( "Clumsy" ) ) );

    const auto ItemHandle = ApplyEffect( FName( TEXT( "ThieveryItemBonus" ) ), EType::Item, 1,
        FGameplayTagQuery::MakeQuery_MatchTag( RPGTags::Check_Skill_Thievery ),
        FText::FromString( TEXT( "Precision tools" ) ) );

    const auto CircumstanceHandle = ApplyEffect( FName( TEXT( "AthleticsBonus" ) ), EType::Circumstance,
        2, FGameplayTagQuery::MakeQuery_MatchTag( RPGTags::Check_Skill_Athletics ),
        FText::FromString( TEXT( "Athletics assistance" ) ) );

    if( !TestTrue( TEXT( "Frightened applied" ), FrightenedHandle.IsValid() ) ||
        !TestTrue( TEXT( "Clumsy applied" ), ClumsyHandle.IsValid() ) ||
        !TestTrue( TEXT( "Item bonus applied" ), ItemHandle.IsValid() ) ||
        !TestTrue( TEXT( "Circumstance bonus applied" ), CircumstanceHandle.IsValid() ) )    
        return false;

    // Test 3 Подготовка проверки с активным эффектом
    const auto PreparedThievery = Check->PrepareSkillCheck( Thievery, DifficultyClass );
    const auto PreparedAthletics = Check->PrepareSkillCheck( Athletics, DifficultyClass );

    if( !TestTrue( TEXT( "Thievery prepared" ), PreparedThievery.HasValue() ) ||
        !TestTrue( TEXT( "Athletics prepared" ), PreparedAthletics.HasValue() ) )    
        return false;

    TestTrue( TEXT( "Clumsy source present for Thievery" ), 
        HasClumsySource( PreparedThievery.GetValue() ) );
    TestFalse( TEXT( "Clumsy source absent for Athletics" ), 
        HasClumsySource( PreparedAthletics.GetValue() ) );
    
    VerifyPreparedCheck( TEXT( "Thievery with all effects" ), PreparedThievery.GetValue(),
        3, -1, 21, EDegree::Success );

    VerifyPreparedCheck( TEXT( "Athletics with all effects" ), PreparedAthletics.GetValue(),
        2, 1, 17, EDegree::Failure );

    // Test 4. Подтверждение не изменение атрибута
    const auto Dexterity = Stats->TryGetAttributeModifier( ERPGAttribute::Dexterity );
    if( TestTrue( TEXT( "Dexterity exists" ), Dexterity.IsSet() ) )    
        TestEqual( TEXT( "Base Dexterity is unchanged" ), Dexterity.GetValue(), 4 );    

    // Test 5 Удалить Clumsy
    TestTrue( TEXT( "Remove Clumsy" ), ASC->RemoveActiveGameplayEffect( ClumsyHandle, -1 ) );

    VerifyPreparedCheck( TEXT( "Old Thievery snapshot" ), PreparedThievery.GetValue(),
        3, -1, 21, EDegree::Success );

    TestTrue( TEXT( "Old snapshot retains Clumsy source" ), HasClumsySource( PreparedThievery.GetValue() ) );
    
    const auto UpdatedThievery = Check->PrepareSkillCheck( Thievery, DifficultyClass );
    if( !TestTrue( TEXT( "Updated Thievery prepared" ), UpdatedThievery.HasValue() ) )    
        return false;  

    VerifyPreparedCheck( TEXT( "New Thievery after Clumsy removal" ), UpdatedThievery.GetValue(),
        2, 0, 22, EDegree::Success );

    TestFalse( TEXT( "New snapshot excludes removed Clumsy source" ), HasClumsySource( UpdatedThievery.GetValue() ) );
    
    // Test 6 Удаленгие оставшихся эффектов
    ASC->RemoveActiveGameplayEffect( FrightenedHandle, -1 );
    ASC->RemoveActiveGameplayEffect( ItemHandle, -1 );
    ASC->RemoveActiveGameplayEffect( CircumstanceHandle, -1 );

    const auto FinalCheck = Check->PrepareSkillCheck( Thievery, DifficultyClass );
    if( !TestTrue( TEXT( "Final check prepared" ), FinalCheck.HasValue() ) )    
        return false;    

    VerifyPreparedCheck( TEXT( "Thievery after all effects removed" ), FinalCheck.GetValue(),
        0, 0, 22, EDegree::Success );

    // Test 7 Неправильный эффект конфигурации
    const auto InvalidHandle = ApplyEffect( FName( TEXT( "InvalidRule" ) ), EType::Status, -1,
        FGameplayTagQuery{} );

    if( !TestTrue( TEXT( "Invalid test effect applied" ), InvalidHandle.IsValid() ) )    
        return false; 

    AddExpectedErrorPlain( TEXT( "Modifier collection failed." ), EAutomationExpectedErrorFlags::Contains,
        1 );

    const auto InvalidCheck = Check->ResolveSkillCheck( Thievery, DifficultyClass );
    TestFalse( TEXT( "Invalid check has no value" ), InvalidCheck.HasValue() );

    if( TestTrue( TEXT( "Invalid check has error" ), InvalidCheck.HasError() ) )
    {
        const auto* Error = InvalidCheck.GetError().TryGet<EError>();
        if( TestNotNull( TEXT( "Preparation error type" ), Error ) )        
            TestEqual( TEXT( "Modifier collection error" ), *Error, 
                EError::ModifierCollectionFailed );        
    }

    ASC->RemoveActiveGameplayEffect( InvalidHandle, -1 );

    return true;
}// RunTest

#endif




