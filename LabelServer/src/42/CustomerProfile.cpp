#include "42/CustomerProfile.h"

#include "Registry.hpp"

#include "Strategy/Lot/Lot36.h"
#include "Strategy/Lot/LotYYMMDD.h"
#include "Strategy/Sn/SupplierCodeYYMM.h"
#include "Strategy/Sn/SupplierCodeYY3601.h"
#include "Strategy/Sn/SupplierCodeYY3602.h"
#include "Strategy/Sn/SupplierCodeYYMMDD36.h"
#include "Strategy/Sn/SupplierCodeYY.h"
#include "Strategy/Sn/SupplierCodeYYMMDD.h"

namespace
{
	// 可替换策略的工厂。写成普通函数而非 lambda，让配置表读起来像纯数据。
	std::unique_ptr<ILot> lot36() { return std::make_unique<Lot36>(); }
	std::unique_ptr<ILot> lotYYMMDD() { return std::make_unique<LotYYMMDD>(); }

	std::unique_ptr<ISn> snYY() { return std::make_unique<SupplierCodeYY>(); }
	std::unique_ptr<ISn> snYYMM() { return std::make_unique<SupplierCodeYYMM>(); }
	std::unique_ptr<ISn> snYYMMDD() { return std::make_unique<SupplierCodeYYMMDD>(); }
	std::unique_ptr<ISn> snYYMMDD36() { return std::make_unique<SupplierCodeYYMMDD36>(); }
	std::unique_ptr<ISn> snYY3601() { return std::make_unique<SupplierCodeYY3601>(); }
	std::unique_ptr<ISn> snYY3602() { return std::make_unique<SupplierCodeYY3602>(); }

	// 4211/4212/4251/4256/4266：
	const CustomerProfile k_11_12_51_56_66_Profile{
		{ PkgType::LargeBox },
		{ PkgType::Reel },
		{ PkgType::SmallBox },
		{ PkgType::SoftTray },
		{ PkgType::Tray },
		{ PkgType::VacuumPack, {}, snYYMM },
	};

	// 4210/57：
	const CustomerProfile k_10_57_Profile{
		{ PkgType::LargeBox,lotYYMMDD,snYYMMDD36 },
		{ PkgType::Reel,lotYYMMDD,snYYMMDD36 },
		{ PkgType::SmallBox,lotYYMMDD,snYYMMDD36 },
		{ PkgType::SoftTray,lotYYMMDD,snYYMMDD36 },
		{ PkgType::Tray,lotYYMMDD,snYYMMDD36 },
		{ PkgType::VacuumPack, {}, snYYMM},
	};

	// 429/18/48/64：
	const CustomerProfile k_9_18_48_64_Profile{
		{ PkgType::LargeBox,   lot36, snYY3601 },
		{ PkgType::Reel,       lot36, snYY3601 },
		{ PkgType::SmallBox,   lot36, snYY3601 },
		{ PkgType::PEBag,   lot36, snYY3601 },
		{ PkgType::SoftTray,   lot36, snYY3601 }
	};

	//21/63
	const CustomerProfile k_21_63_Profile{
	{ PkgType::LargeBox ,lotYYMMDD,snYYMMDD36},
	{ PkgType::Reel ,lotYYMMDD,snYYMMDD36},
	{ PkgType::SmallBox,lotYYMMDD,snYYMMDD36},
	{ PkgType::SoftTray ,lotYYMMDD,snYYMMDD36},
	{ PkgType::Tray ,lotYYMMDD,snYYMMDD36},
	{ PkgType::VacuumPack, lotYYMMDD, snYYMMDD},
	};



	// 4224/4230/4258/4268：
	const CustomerProfile k_24_30_58_68_Profile{
		{ PkgType::LargeBox,lotYYMMDD,snYY3602 },
		{ PkgType::Reel,lotYYMMDD,snYY3602 },
		{ PkgType::SmallBox,lotYYMMDD,snYY3602 },
		{ PkgType::SoftTray,lotYYMMDD,snYY3602 },
		{ PkgType::Tray,lotYYMMDD,snYY3602 },
		{ PkgType::VacuumPack, lotYYMMDD,snYY },
	};

	// 4215/45/59：
	const CustomerProfile k_15_45_59_Profile{
		{ PkgType::LargeBox,{},snYY3602 },
		{ PkgType::Reel,{},snYY3602 },
		{ PkgType::SmallBox,{},snYY3602 },
		{ PkgType::SoftTray,{},snYY3602 },
		{ PkgType::Tray,{},snYY3602 },
		{ PkgType::VacuumPack, {},snYYMM },
	};

	// 4214/20/23/36/40/41/50/70/71/72：
	const CustomerProfile k_14_20_23_36_40_41_50_70_71_72_Profile{
		{ PkgType::LargeBox},
		{ PkgType::Reel},
		{ PkgType::SmallBox},
		{ PkgType::SoftTray},
		{ PkgType::Tray},
		{ PkgType::VacuumPack, {}, snYYMM },
	};
}

const CustomerProfile* FindCustomerProfile(const std::string& customerId)
{
	// 客户配置表：键 = MES 客户 ID，值 = 该客户每个包装方式的配置。
	// 新增客户 = 加一行；客户策略有变化 = 改这一行里对应的包装方式。没有类、没有继承。
	static const Registry<std::string, CustomerProfile> profiles{
		{ "CUR0042-11", k_11_12_51_56_66_Profile },
		{ "CUR0042-12", k_11_12_51_56_66_Profile },
		{ "CUR0042-51", k_11_12_51_56_66_Profile },
		{ "CUR0042-56", k_11_12_51_56_66_Profile },
		{ "CUR0042-66", k_11_12_51_56_66_Profile },
		
		// 429/18/48/64：
		{ "CUR0042-9",k_9_18_48_64_Profile },
		{ "CUR0042-18",k_9_18_48_64_Profile },
		{ "CUR0042-48",k_9_18_48_64_Profile },
		{ "CUR0042-64",k_9_18_48_64_Profile },

		// 4210/57：
		{ "CUR0042-10",k_10_57_Profile },
		{ "CUR0042-57",k_10_57_Profile },

		// 4224/30/58/68
		{ "CUR0042-24",k_24_30_58_68_Profile },
		{ "CUR0042-30",k_24_30_58_68_Profile },
		{ "CUR0042-58",k_24_30_58_68_Profile },
		{ "CUR0042-68",k_24_30_58_68_Profile },

		// 4221/63
		{ "CUR0042-21", k_21_63_Profile },
		{ "CUR0042-63", k_21_63_Profile },

		// 4215/45/59
		{ "CUR0042-15", k_15_45_59_Profile },
		{ "CUR0042-45", k_15_45_59_Profile },
		{ "CUR0042-59", k_15_45_59_Profile },

		// 4214/20/23/36/40/41/50/70/71/72
		{ "CUR0042-14", k_14_20_23_36_40_41_50_70_71_72_Profile },
		{ "CUR0042-20", k_14_20_23_36_40_41_50_70_71_72_Profile },
		{ "CUR0042-23", k_14_20_23_36_40_41_50_70_71_72_Profile },
		{ "CUR0042-36", k_14_20_23_36_40_41_50_70_71_72_Profile },
		{ "CUR0042-40", k_14_20_23_36_40_41_50_70_71_72_Profile },
		{ "CUR0042-41", k_14_20_23_36_40_41_50_70_71_72_Profile },
		{ "CUR0042-50", k_14_20_23_36_40_41_50_70_71_72_Profile },
		{ "CUR0042-70", k_14_20_23_36_40_41_50_70_71_72_Profile },
		{ "CUR0042-71", k_14_20_23_36_40_41_50_70_71_72_Profile },
		{ "CUR0042-72", k_14_20_23_36_40_41_50_70_71_72_Profile },
	};

	return profiles.find(customerId);
}
