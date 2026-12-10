#include "SupplierCodeService.h"

#include <stdexcept>

#include "connection_pool.hpp"

#include "mysql.hpp"

#include "dbng.hpp"

using namespace ormpp;

#pragma execution_character_set("utf-8")

SupplierCodeServiceFac supplierCodeServiceFac;



