#pragma once

#include <string_view>

/// 全局兜底行标识：udePn/pkgType 为 "ALL" 时表示该客户走全局兜底模式。
inline constexpr std::string_view ALL = "ALL";


/// snRule=SELF 时每张标签从 1 开始，不读库。与 GenLabelData::snRule 注释一致。
inline constexpr const char* SEQ_INIT_SELF = "SELF";

/// 单次请求最多生成张数上限（含尾数行）。Service 前置估算与 Cust42Base 最终校验共用。
inline constexpr int MAX_LABEL_COUNT = 20000;
