#include "RPGRandomSubsystem.h"
#include "Random/RPGRandomSource.h"


void URPGRandomSubsystem::Initialize( FSubsystemCollectionBase& Collection )
{
    Super::Initialize( Collection );
    
    RandomSource = MakeUnique<FRPGRandomSource>();
}// Initialize

void URPGRandomSubsystem::Deinitialize()
{
    RandomSource.Reset();
    
    Super::Deinitialize();    
}// Deinitialize

IRPGRandomSource* URPGRandomSubsystem::GetRandomSource() const
{
    return RandomSource.Get();
}// GetRandomSource
