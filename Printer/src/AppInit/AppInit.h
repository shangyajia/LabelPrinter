#pragma once

class AppInit
{
public:
	AppInit();
	void createDir();
	void initFromDB();
	void loadCfg();
	void saveLineLabels();
	static void saveCfg();
};
