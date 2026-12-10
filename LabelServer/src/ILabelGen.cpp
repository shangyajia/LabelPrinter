#include "ILabelGen.h"

#include <memory>
#include <mutex>
#include <unordered_map>

#include "42/Cust42Base.h"
#include "42/CustomerProfile.h"


std::shared_ptr<ILabelGen> LabelGenFac::CreateLabelGen(const std::string& customerId)
{
	// 只做两件事：按客户 ID 查配置、用配置装配唯一的 42 体系实现。
	// 客户差异（支持哪些包装类型、Lot/SN 用哪种策略）全在 CustomerProfile 表里，
	// 这张工厂表不再需要枚举每个客户类，也不会再出现"键写 A、造 B"的错配。
	const auto* profile = FindCustomerProfile(customerId);
	if (nullptr == profile)
	{
		return nullptr;
	}

	// Cust42Base 构造后只读（_itemGenMapper/_pkgTypeParser 无运行期可变状态），
	// genLabel 的可变状态都在每次请求新建的 GenLabelData/ItemGenBase 中，
	// 同一实例可跨请求安全共享。按 customerId 缓存，避免每次请求重复装配策略包。
	static std::mutex mtx;
	static std::unordered_map<std::string, std::shared_ptr<ILabelGen>> cache;
	std::lock_guard<std::mutex> lock(mtx);
	auto it = cache.find(customerId);
	if (it == cache.end())
		it = cache.emplace(customerId, std::make_shared<Cust42Base>(customerId, *profile)).first;
	return it->second;
}
