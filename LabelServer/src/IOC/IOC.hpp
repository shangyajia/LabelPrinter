#pragma once
#include <string>
#include <unordered_map>
#include <memory>
#include <functional>
#include <any>
#include <stdexcept>
#include <typeinfo>
#include <mutex>

/// @brief 极简 IOC 容器。
/// @note 两张表和两把锁都用函数内静态(Meyers Singleton)：各 Service .cpp 里的
///       XxxFac 全局对象会在静态初始化期调用 RegisterSimple()，若容器是 inline static
///       数据成员，跨 TU 动态初始化顺序不保证，可能往尚未构造的 map 里插入。
///       函数内静态保证首次访问时已构造完成。加锁顺序恒为 objMutex -> creatorMutex。
class IocContainer
{
public:
	IocContainer() = default;
	~IocContainer() = default;

	template <class T, typename Depend, typename... Args>
	static typename std::enable_if<!std::is_base_of<T, Depend>::value>::type RegisterType(const std::string& strKey)
	{
		std::function<T*(Args && ...)> function = [](Args&&... args) {
			auto depend = std::make_unique<Depend>(std::forward<Args>(args)...);
			// 先构造 T，成功后再释放 depend，避免 T 构造抛异常时泄漏
			T* obj = new T(depend.get());
			depend.release();
			return obj;
		}; // 通过闭包擦除了参数类型
		RegisterType(strKey, std::move(function));
	}

	template <class T, typename Depend, typename... Args>
	static typename std::enable_if<std::is_base_of<T, Depend>::value>::type RegisterType(const std::string& strKey)
	{
		std::function<T*(Args && ...)> function = [](Args&&... args) {
			return new Depend(std::forward<Args>(args)...);
		};
		RegisterType(strKey, std::move(function));
	}

	template <class T, typename... Args> static void RegisterSimple()
	{
		const std::string strKey = typeid(T).name();
		std::function<T*(Args && ...)> function = [](Args&&... args) { return new T(std::forward<Args>(args)...); };
		RegisterType(strKey, std::move(function));
	}

	template <class T, typename... Args> static T* Resolve(const std::string& strKey, Args&&... args)
	{
		std::lock_guard<std::mutex> lock(creatorMutex());
		auto it = creators().find(strKey);
		if (it == creators().end())
			return nullptr;

		try
		{
			std::function<T*(Args && ...)> function = std::any_cast<std::function<T*(Args && ...)>>(it->second);
			return function(std::forward<Args>(args)...);
		}
		catch (const std::bad_any_cast&)
		{
			throw std::runtime_error("IOC 注册签名不匹配: " + strKey);
		}
	}

	template <class T, typename... Args>
	static std::shared_ptr<T> ResolveShared(const std::string& strKey, Args&&... args)
	{
		T* t = Resolve<T>(strKey, std::forward<Args>(args)...);
		return std::shared_ptr<T>(t);
	}

	/// @brief 获取(或首次创建)T 的共享单例。多线程安全：在同一临界区内完成查找与创建，杜绝并发插入。
	template <class T, typename... Args> static std::shared_ptr<T> Obj(Args&&... args)
	{
		std::string strKey = typeid(T).name();
		std::lock_guard<std::mutex> lock(objMutex());
		auto it = objs().find(strKey);
		if (it == objs().end())
			it = objs().emplace(strKey, ResolveShared<T>(strKey, std::forward<Args>(args)...)).first;
		try
		{
			return std::any_cast<std::shared_ptr<T>>(it->second);
		}
		catch (const std::bad_any_cast&)
		{
			throw std::runtime_error("IOC 对象类型不匹配: " + strKey);
		}
	}

private:
	static void RegisterType(const std::string& strKey, std::any&& constructor)
	{
		std::lock_guard<std::mutex> lock(creatorMutex());
		if (creators().find(strKey) != creators().end())
			throw std::invalid_argument("this key has already exist!");

		// 通过Any擦除了不同类型的构造器
		creators().emplace(strKey, std::move(constructor));
	}

	using Map = std::unordered_map<std::string, std::any>;
	static Map& creators()
	{
		static Map m;
		return m;
	}
	static Map& objs()
	{
		static Map m;
		return m;
	}
	static std::mutex& creatorMutex()
	{
		static std::mutex m;
		return m;
	}
	static std::mutex& objMutex()
	{
		static std::mutex m;
		return m;
	}
};
