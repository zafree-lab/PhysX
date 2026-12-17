// missing 64 bit bitscan intrinsics on 32 bit MSVC
#pragma once
#if defined( _MSC_VER ) && !defined( _WIN64 )
#include <intrin.h>

static __forceinline unsigned char _BitScanReverse64( unsigned long *index, unsigned __int64 mask )
{
	unsigned long hi = (unsigned long)( mask >> 32 );
	if( hi )
	{
		unsigned char r = _BitScanReverse( index, hi );
		*index += 32;
		return r;
	}
	return _BitScanReverse( index, (unsigned long)mask );
}

static __forceinline unsigned char _BitScanForward64( unsigned long *index, unsigned __int64 mask )
{
	unsigned long lo = (unsigned long)mask;
	if( lo )
		return _BitScanForward( index, lo );
	unsigned char r = _BitScanForward( index, (unsigned long)( mask >> 32 ));
	if( r )
		*index += 32;
	return r;
}
#endif
