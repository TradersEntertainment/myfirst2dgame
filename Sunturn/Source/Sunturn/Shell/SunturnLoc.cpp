// SunturnLoc.cpp - see SunturnLoc.h.
#include "Shell/SunturnLoc.h"

namespace
{
	int32 GSunturnLanguage = 0;
}

namespace SunturnLoc
{
	int32 GetLanguage()
	{
		return GSunturnLanguage;
	}

	void SetLanguage(int32 Language)
	{
		GSunturnLanguage = (Language == 1) ? 1 : 0;
	}
}
