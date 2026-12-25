#ifndef UTIL_BASE_BASE_HPP
#define UTIL_BASE_BASE_HPP

//base include
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <sstream>
#include <utility>
#include <exception>

#include <stdint.h>

#include <memory>
#include <functional>

using namespace std::placeholders;

#ifdef DISALLOW_COPY_AND_ASSIGN
#undef DISALLOW_COPY_AND_ASSIGN
#endif
#define DISALLOW_COPY_AND_ASSIGN(TypeName) TypeName(const TypeName&); TypeName& operator=(const TypeName&);

#ifdef SINGLETON
#undef SINGLETON
#endif
#define SINGLETON(TypeName) static TypeName& getInstance() { static TypeName s_instance; return s_instance; }

//base classes & functions
#include "constants.hpp"
#include "baseclass.hpp"
#include "memory.hpp"
#include "in.hpp"
#include "out.hpp"
#include "string.hpp"
#include "time.hpp"
#include "platform.hpp"

#endif // UTIL_BASE_BASE_HPP
