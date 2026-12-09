// Fill out your copyright notice in the Description page of Project Settings.


#include "Random/RpgRandomSource.h"

FRpgRandomSource::FRpgRandomSource()
{
	Stream.GenerateNewSeed();
}//  RpgRandomSource

FRpgRandomSource::FRpgRandomSource( const int32 Seed ) : Stream( Seed )
{	
}// RpgRandomSource


TOptional<int32> FRpgRandomSource::GenerateInt( int32 Min, int32 Max )
{
	if( Min > Max )
		return {};
	
	const int64 RangeSize = static_cast<int64>( Max )- Min + 1;
	if( RangeSize >= MAX_int32 )
		return {};
	
	return TOptional<int32>( Stream.RandRange( Min, Max ) );	
}// GenerateInt

