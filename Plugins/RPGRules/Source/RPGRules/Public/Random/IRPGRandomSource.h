#pragma once

#include "CoreTypes.h"
#include "Misc/Optional.h"

class RPGRULES_API  IRPGRandomSource
{
public:
	virtual ~IRPGRandomSource() = default;
	
	/*
	 * Генерация числа в пределах [Min,Max], возвращает unset, если не может сгенерировать
	 */
	virtual  TOptional<int32> GenerateInt( int32 Min, int32 Max ) = 0;
};
