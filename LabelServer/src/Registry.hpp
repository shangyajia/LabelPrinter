#pragma once

#include <functional>
#include <initializer_list>
#include <map>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

/// @brief 键 -> 值的注册表。配置期注册、运行期只读查找。
///
/// 项目里原先有 7 处 "std::map + find/end 判空 + 各自的错误处理"，语义相同但
/// 失败方式各不相同（抛异常 / 返回空串 / 返回 nullptr / 返回全 0 串）。统一到
/// 这里后，只有两种明确语义：
///   - find()  未命中返回 nullptr，由调用方给出该场景的错误文案；
///   - add()   重复键直接抛，配置错误在首次使用时暴露，不再被 std::map 静默吞掉。
template<typename Key, typename Value>
class Registry
{
public:
	using Map = std::map<Key, Value>;

	Registry() = default;

	/// 静态注册表用：重复键抛 std::invalid_argument
	Registry(std::initializer_list<std::pair<Key, Value>> init)
	{
		for (const auto& kv : init)
			add(kv.first, kv.second);
	}

	/// 注册新键。重复键视为配置错误（原先 std::map 静默保留第一条，
	/// 曾导致客户工厂表键写错后长期不被发现）。
	void add(const Key& key, Value value)
	{
		if (!_map.emplace(key, std::move(value)).second)
			throw std::invalid_argument("重复注册: " + describe(key));
	}

	/// 覆盖已有键（用于运行期替换，如标签项重绑定）
	void set(const Key& key, Value value)
	{
		_map.insert_or_assign(key, std::move(value));
	}

	const Value* find(const Key& key) const
	{
		const auto it = _map.find(key);
		return it == _map.end() ? nullptr : &it->second;
	}

	Value* find(const Key& key)
	{
		const auto it = _map.find(key);
		return it == _map.end() ? nullptr : &it->second;
	}

	/// 不存在时用 factory 创建（策略包懒初始化）
	Value& getOrCreate(const Key& key, const std::function<Value()>& factory)
	{
		auto it = _map.find(key);
		if (it == _map.end())
			it = _map.emplace(key, factory()).first;
		return it->second;
	}

	bool contains(const Key& key) const { return _map.find(key) != _map.end(); }
	bool empty() const { return _map.empty(); }
	std::size_t size() const { return _map.size(); }
	const Map& items() const { return _map; }

private:
	static std::string describe(const Key& key)
	{
		if constexpr (std::is_enum_v<Key>)
			return std::to_string(static_cast<long long>(key));
		else if constexpr (std::is_arithmetic_v<Key>)
			return std::to_string(key);
		else
			return std::string(key);
	}

	Map _map;
};
