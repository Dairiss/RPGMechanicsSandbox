#pragma once

#include "IRPGRandomSource.h"
#include "Math/RandomStream.h"


class RPGRULES_API  FRPGRandomSource final : public IRPGRandomSource
{
public:
	FRPGRandomSource();
	explicit FRPGRandomSource( const int32 Seed );
	TOptional<int32> GenerateInt( int32 Min, int32 Max ) override;
	
private:
	FRandomStream Stream;
};
