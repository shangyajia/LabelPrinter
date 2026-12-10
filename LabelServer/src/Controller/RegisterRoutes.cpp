#include "Controller/RegisterRoutes.h"

#include "Controller/LabelGenController.hpp"
#include "Controller/OpenWoListController.hpp"
#include "Controller/OpenWoPOController.hpp"
#include "Controller/WoDetailController.hpp"

void registerHttpRoutes()
{
	// 函数内静态：首次调用时构造并完成路由注册，生命周期延续到进程退出。
	// 不再依赖头文件末尾的全局对象，避免头文件被多个 TU 包含时重复定义。
	static LabelGenController labelGen;
	static OpenWoListController openWoList;
	static OpenWoPOController openWoPO;
	static WoDetailController woDetail;

	(void)labelGen;
	(void)openWoList;
	(void)openWoPO;
	(void)woDetail;
}
