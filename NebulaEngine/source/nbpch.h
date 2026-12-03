#pragma once

#include <algorithm>
#include <functional>
#include <iostream>
#include <memory>
#include <utility>

#include <array>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Core/Nebula/CoreSystems/Core/Ref.h"
#include "Core/Nebula/CoreSystems/Core/Log.h"
#include "Core/Nebula/Debug/Instrumentor.h"

#ifdef NB_PLATFORM_WINDOWS
	#include <Windows.h>
#endif