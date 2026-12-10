#pragma once

/// @brief 显式注册全部 HTTP 控制器路由。
///        必须在 AppData::server() 创建之后、sync_start() 之前调用。
void registerHttpRoutes();
