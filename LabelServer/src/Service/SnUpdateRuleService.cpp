#include "SnUpdateRuleService.h"


#include "connection_pool.hpp"

#include "dbng.hpp"
#include "mysql.hpp"

#pragma execution_character_set("utf-8")

using namespace ormpp;

SnUpdateRuleServiceFac snUpdateRuleServiceFac;