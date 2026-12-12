#include "Random/RPGRandomSource.h"

FRPGRandomSource::FRPGRandomSource()
{
	Stream.GenerateNewSeed();
}//  RpgRandomSource

FRPGRandomSource::FRPGRandomSource( const int32 Seed ) : Stream( Seed )
{	
}// RpgRandomSource


TOptional<int32> FRPGRandomSource::GenerateInt( int32 Min, int32 Max )
{
	if( Min > Max )
		return {};

	if( const int64 RangeSize = static_cast<int64>( Max )- Min + 1; RangeSize > MAX_int32 )
		return {};
	
	return TOptional<int32>( Stream.RandRange( Min, Max ) );	
}// GenerateInt

