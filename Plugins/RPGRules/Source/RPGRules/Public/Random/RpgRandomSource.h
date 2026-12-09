// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "IRpgRandomSource.h"
#include "Math/RandomStream.h"


class RPGRULES_API  FRpgRandomSource final : public IRpgRandomSource
{
public:
	FRpgRandomSource();
	explicit FRpgRandomSource( const int32 Seed );
	TOptional<int32> GenerateInt( int32 Min, int32 Max ) override;
	
private:
	FRandomStream Stream;
};
