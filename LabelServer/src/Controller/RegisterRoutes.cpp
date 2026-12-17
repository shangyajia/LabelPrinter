#include "Controller/RegisterRoutes.h"

#include "Controller/LabelGenController.hpp"
#include "Controller/OpenWoListController.hpp"
#include "Controller/OpenWoPOController.hpp"
#include "Controller/WoDetailController.hpp"
#include "Controller/LabelPwdController.hpp"
#include "Controller/LabelFieldController.hpp"
#include "Controller/PkgTypeController.hpp"
#include "Controller/LabelPrintRecordController.hpp"
#include "Controller/LabelFmtController.hpp"

void registerHttpRoutes()
{
	// 函数内静态：首次调用时构造并完成路由注册，生命周期延续到进程退出。
	// 不再依赖头文件末尾的全局对象，避免头文件被多个 TU 包含时重复定义。
	static LabelGenController labelGen;
	static OpenWoListController openWoList;
	static OpenWoPOController openWoPO;
	static WoDetailController woDetail;
	static LabelPwdController labelPwdController;
	static LabelFieldController labelFieldController;
	static PkgTypeController pkgTypeController;
	static LabelPrintRecordController labelPrintRecordController;
	static LabelFmtController labelFmtController;

	(void)labelGen;
	(void)openWoList;
	(void)openWoPO;
	(void)woDetail;
	(void)labelPwdController;
	(void)labelFieldController;
	(void)pkgTypeController;
	(void)labelPrintRecordController;
	(void)labelFmtController;
}
